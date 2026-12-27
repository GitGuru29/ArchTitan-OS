#include "toplevelcapture.h"

#include <QUrl>
#include <poll.h>
#include <QImage>
#include <QDebug>
#include <QElapsedTimer>
#include <QMutex>
#include <QVector>
#include <QFileInfo>

#include <wayland-client.h>
#include <sys/mman.h>
#include <unistd.h>
#include <fcntl.h>
#include <string.h>
#include <errno.h>

#include "ext-foreign-toplevel-list-v1-client-protocol.h"
#include "ext-image-capture-source-v1-client-protocol.h"
#include "ext-image-copy-capture-v1-client-protocol.h"

// ── Minimal Wayland state ───────────────────────────────────────────────────
struct TlInfo {
    ext_foreign_toplevel_handle_v1 *handle = nullptr;
    QString appId;
    QString title;
    QString identifier;
};

struct CaptureState {
    QMutex mutex;
    wl_display *display = nullptr;
    wl_registry *registry = nullptr;
    wl_shm *shm = nullptr;
    ext_foreign_toplevel_list_v1 *list = nullptr;
    ext_image_copy_capture_manager_v1 *copyMgr = nullptr;
    ext_foreign_toplevel_image_capture_source_manager_v1 *srcMgr = nullptr;
    QVector<TlInfo> toplevels;
    bool inited = false;
    bool failed = false;
};

static CaptureState g_state;

static void handleClosed(void *data, ext_foreign_toplevel_handle_v1 *handle) {
    auto *st = static_cast<CaptureState*>(data);
    for (int i = 0; i < st->toplevels.size(); ++i) {
        if (st->toplevels[i].handle == handle) { st->toplevels.removeAt(i); break; }
    }
    ext_foreign_toplevel_handle_v1_destroy(handle);
}
static void handleDone(void*, ext_foreign_toplevel_handle_v1*) {}
static void handleTitle(void *data, ext_foreign_toplevel_handle_v1 *handle, const char *title) {
    auto *st = static_cast<CaptureState*>(data);
    for (auto &t : st->toplevels) if (t.handle == handle) { t.title = QString::fromUtf8(title); return; }
}
static void handleAppId(void *data, ext_foreign_toplevel_handle_v1 *handle, const char *appId) {
    auto *st = static_cast<CaptureState*>(data);
    for (auto &t : st->toplevels) if (t.handle == handle) { t.appId = QString::fromUtf8(appId); return; }
}
static void handleIdentifier(void *data, ext_foreign_toplevel_handle_v1 *handle, const char *id) {
    auto *st = static_cast<CaptureState*>(data);
    for (auto &t : st->toplevels) if (t.handle == handle) { t.identifier = QString::fromUtf8(id); return; }
}
static const ext_foreign_toplevel_handle_v1_listener kTlListener = {
    .closed = handleClosed,
    .done = handleDone,
    .title = handleTitle,
    .app_id = handleAppId,
    .identifier = handleIdentifier,
};

static void handleToplevel(void *data, ext_foreign_toplevel_list_v1*, ext_foreign_toplevel_handle_v1 *handle) {
    auto *st = static_cast<CaptureState*>(data);
    TlInfo t; t.handle = handle;
    st->toplevels.push_back(t);
    ext_foreign_toplevel_handle_v1_add_listener(handle, &kTlListener, st);
}
static void handleFinished(void*, ext_foreign_toplevel_list_v1*) {}
static const ext_foreign_toplevel_list_v1_listener kListListener = {
    .toplevel = handleToplevel,
    .finished = handleFinished,
};

static void regGlobal(void *data, wl_registry *reg, uint32_t name, const char *iface, uint32_t ver) {
    auto *st = static_cast<CaptureState*>(data);
    if (strcmp(iface, wl_shm_interface.name) == 0) {
        st->shm = static_cast<wl_shm*>(wl_registry_bind(reg, name, &wl_shm_interface, 1));
    } else if (strcmp(iface, ext_foreign_toplevel_list_v1_interface.name) == 0) {
        st->list = static_cast<ext_foreign_toplevel_list_v1*>(
            wl_registry_bind(reg, name, &ext_foreign_toplevel_list_v1_interface, qMin(ver, 1u)));
    } else if (strcmp(iface, ext_image_copy_capture_manager_v1_interface.name) == 0) {
        st->copyMgr = static_cast<ext_image_copy_capture_manager_v1*>(
            wl_registry_bind(reg, name, &ext_image_copy_capture_manager_v1_interface, 1));
    } else if (strcmp(iface, ext_foreign_toplevel_image_capture_source_manager_v1_interface.name) == 0) {
        st->srcMgr = static_cast<ext_foreign_toplevel_image_capture_source_manager_v1*>(
            wl_registry_bind(reg, name, &ext_foreign_toplevel_image_capture_source_manager_v1_interface, 1));
    }
}
static void regRemove(void*, wl_registry*, uint32_t) {}
static const wl_registry_listener kRegListener = { regGlobal, regRemove };

static bool ensureWayland() {
    if (g_state.inited) return !g_state.failed;
    g_state.inited = true;

    // Use a dedicated Wayland connection (avoid Qt's display threading issues).
    g_state.display = wl_display_connect(nullptr);
    if (!g_state.display) {
        qWarning() << "[toplevel-capture] wl_display_connect failed";
        g_state.failed = true;
        return false;
    }
    g_state.registry = wl_display_get_registry(g_state.display);
    wl_registry_add_listener(g_state.registry, &kRegListener, &g_state);
    wl_display_roundtrip(g_state.display);
    wl_display_roundtrip(g_state.display); // get toplevel events

    if (!g_state.shm || !g_state.list || !g_state.copyMgr || !g_state.srcMgr) {
        qWarning() << "[toplevel-capture] missing globals shm=" << (bool)g_state.shm
                   << "list=" << (bool)g_state.list
                   << "copyMgr=" << (bool)g_state.copyMgr
                   << "srcMgr=" << (bool)g_state.srcMgr;
        g_state.failed = true;
        return false;
    }
    qInfo() << "[toplevel-capture] ready, toplevels=" << g_state.toplevels.size();
    return true;
}

struct FrameState {
    wl_buffer *buffer = nullptr;
    void *data = nullptr;
    size_t size = 0;
    uint32_t width = 0;
    uint32_t height = 0;
    uint32_t stride = 0;
    uint32_t format = WL_SHM_FORMAT_XRGB8888;
    bool hasFormat = false;
    bool configured = false;
    bool done = false;
    bool failed = false;
    bool readyFlag = false;
};

static int createShmFile(size_t size) {
    char name[] = "/tmp/titan-cap-XXXXXX";
    int fd = mkstemp(name);
    if (fd < 0) return -1;
    unlink(name);
    if (ftruncate(fd, size) < 0) { close(fd); return -1; }
    return fd;
}

// Buffer constraints are session events, delivered before the first frame.
using Session = ext_image_copy_capture_session_v1;
static const ext_image_copy_capture_session_v1_listener kSessionListener = {
    .buffer_size = [](void *data, Session*, uint32_t width, uint32_t height) {
        auto &f = *static_cast<FrameState*>(data);
        f.width = width;
        f.height = height;
    },
    .shm_format = [](void *data, Session*, uint32_t format) {
        auto &f = *static_cast<FrameState*>(data);
        if (format == WL_SHM_FORMAT_XRGB8888 || format == WL_SHM_FORMAT_ARGB8888) {
            f.format = format;
            f.hasFormat = true;
        }
    },
    .dmabuf_device = [](void*, Session*, wl_array*) {},
    .dmabuf_format = [](void*, Session*, uint32_t, wl_array*) {},
    .done = [](void *data, Session*) { static_cast<FrameState*>(data)->configured = true; },
    .stopped = [](void *data, Session*) { static_cast<FrameState*>(data)->failed = true; },
};

static void frameDamage(void*, ext_image_copy_capture_frame_v1*, int32_t, int32_t, int32_t, int32_t) {}
static void framePresentation(void*, ext_image_copy_capture_frame_v1*, uint32_t, uint32_t, uint32_t) {}
static void frameReady(void *data, ext_image_copy_capture_frame_v1*) {
    auto *f = static_cast<FrameState*>(data);
    f->done = true; f->readyFlag = true;
}
static void frameFailed(void *data, ext_image_copy_capture_frame_v1*, uint32_t) {
    auto *f = static_cast<FrameState*>(data);
    f->done = true; f->failed = true;
}
static void frameTransform(void*, ext_image_copy_capture_frame_v1*, uint32_t) {}

static const ext_image_copy_capture_frame_v1_listener kFrameListener = {
    .transform = frameTransform,
    .damage = frameDamage,
    .presentation_time = framePresentation,
    .ready = frameReady,
    .failed = frameFailed,
};

static QImage captureOne(ext_foreign_toplevel_handle_v1 *handle, QSize target) {
    if (!g_state.display || !g_state.copyMgr || !g_state.srcMgr || !g_state.shm) return {};

    ext_image_capture_source_v1 *source =
        ext_foreign_toplevel_image_capture_source_manager_v1_create_source(g_state.srcMgr, handle);
    if (!source) return {};

    ext_image_copy_capture_session_v1 *session =
        ext_image_copy_capture_manager_v1_create_session(g_state.copyMgr, source, 0 /* options */);
    if (!session) { ext_image_capture_source_v1_destroy(source); return {}; }

    FrameState fs;
    ext_image_copy_capture_session_v1_add_listener(session, &kSessionListener, &fs);
    wl_display_roundtrip(g_state.display);
    if (fs.failed || !fs.configured || !fs.hasFormat || !fs.width || !fs.height
        || quint64(fs.width) * fs.height > 12 * 1024 * 1024) {
        ext_image_copy_capture_session_v1_destroy(session);
        ext_image_capture_source_v1_destroy(source);
        return {};
    }

    // Freeze the negotiated dimensions. A resize can send new constraints mid-frame.
    const int width = fs.width;
    const int height = fs.height;
    const auto format = fs.format;
    auto *frame = ext_image_copy_capture_session_v1_create_frame(session);
    ext_image_copy_capture_frame_v1_add_listener(frame, &kFrameListener, &fs);
    fs.stride = width * 4;
    fs.size = size_t(fs.stride) * height;
    int fd = createShmFile(fs.size);
    if (fd < 0) {
        ext_image_copy_capture_frame_v1_destroy(frame);
        ext_image_copy_capture_session_v1_destroy(session);
        ext_image_capture_source_v1_destroy(source);
        return {};
    }
    fs.data = mmap(nullptr, fs.size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (fs.data == MAP_FAILED) {
        close(fd);
        ext_image_copy_capture_frame_v1_destroy(frame);
        ext_image_copy_capture_session_v1_destroy(session);
        ext_image_capture_source_v1_destroy(source);
        return {};
    }

    wl_shm_pool *pool = wl_shm_create_pool(g_state.shm, fd, (int)fs.size);
    fs.buffer = wl_shm_pool_create_buffer(pool, 0, width, height, fs.stride, format);
    wl_shm_pool_destroy(pool);
    close(fd);

    ext_image_copy_capture_frame_v1_attach_buffer(frame, fs.buffer);
    ext_image_copy_capture_frame_v1_damage_buffer(frame, 0, 0, width, height);
    ext_image_copy_capture_frame_v1_capture(frame);
    wl_display_flush(g_state.display);

    QElapsedTimer timer; timer.start();
    pollfd fdEvent{wl_display_get_fd(g_state.display), POLLIN, 0};
    while (!fs.done && !fs.failed) {
        const int remaining = 350 - int(timer.elapsed());
        if (remaining <= 0 || poll(&fdEvent, 1, remaining) <= 0) break;
        if (wl_display_dispatch(g_state.display) < 0) break;
    }

    QImage out;
    if (fs.readyFlag) {
        const auto qfmt = format == WL_SHM_FORMAT_XRGB8888
            ? QImage::Format_RGB32 : QImage::Format_ARGB32_Premultiplied;
        QImage img(static_cast<uchar*>(fs.data), width, height, fs.stride, qfmt);
        if (!target.isValid() || target.isEmpty()) target = QSize(800, 500);
        out = width > target.width() || height > target.height()
            ? img.scaled(target, Qt::KeepAspectRatio, Qt::SmoothTransformation) : img.copy();
    }

    if (fs.buffer) wl_buffer_destroy(fs.buffer);
    if (fs.data && fs.data != MAP_FAILED) munmap(fs.data, fs.size);
    ext_image_copy_capture_frame_v1_destroy(frame);
    ext_image_copy_capture_session_v1_destroy(session);
    ext_image_capture_source_v1_destroy(source);
    return out;
}

static ext_foreign_toplevel_handle_v1 *findToplevel(const QString &appId, const QString &title) {
    // Prefer exact app_id + title match, then app_id only, then title.
    ext_foreign_toplevel_handle_v1 *best = nullptr;
    int bestScore = -1;
    for (const auto &t : g_state.toplevels) {
        if (!t.handle) continue;
        int score = 0;
        if (!appId.isEmpty() && t.appId.compare(appId, Qt::CaseInsensitive) == 0) score += 10;
        if (!title.isEmpty() && t.title == title) score += 20;
        else if (!title.isEmpty() && !t.title.isEmpty() && t.title.contains(title, Qt::CaseInsensitive)) score += 5;
        if (score > bestScore) { bestScore = score; best = t.handle; }
    }
    return (bestScore > 0) ? best : nullptr;
}

QImage ToplevelImageProvider::requestImage(const QString &id, QSize *size, const QSize &requestedSize)
{
    QMutexLocker locker(&g_state.mutex);
    if (!ensureWayland()) return {};

    // A sync request produces an event even when the desktop is completely idle.
    if (wl_display_roundtrip(g_state.display) < 0) return {};
    const auto parts = id.split('|');
    const auto appId = QUrl::fromPercentEncoding(parts.value(0).toUtf8());
    const auto title = QUrl::fromPercentEncoding(parts.value(1).toUtf8());
    auto *handle = findToplevel(appId, title);
    if (!handle) return {};
    const QImage img = captureOne(handle, requestedSize);
    if (size) *size = img.size();
    return img;
}
