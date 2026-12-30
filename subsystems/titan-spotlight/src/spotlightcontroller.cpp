#include <QtConcurrentRun>
#include "spotlightcontroller.h"
#include "clipboard.h"

#include <QProcess>
#include <QRegularExpression>
#include <QUrl>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QDateTime>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QStandardPaths>
#include <algorithm>
#include <cmath>

SpotlightController::SpotlightController(QObject *parent)
    : QObject(parent)
{
    loadPreferences();
    m_fileDebounce.setSingleShot(true);
    m_fileDebounce.setInterval(80);
    connect(&m_fileDebounce, &QTimer::timeout, this, &SpotlightController::startFileSearch);
    connect(&m_fileWorker, &QFutureWatcherBase::finished, this, &SpotlightController::finishFileSearch);
    connect(&m_clipWorker, &QFutureWatcherBase::finished, this, &SpotlightController::finishClipboardRefresh);

    // Standard ArchTitan system quick actions
    auto addSysAction = [this](const QString &title, const QString &subtitle, const QString &icon,
                               const QString &command, const QString &keywords, const QString &audioIcon = {}) {
        QVariantMap item;
        item[QStringLiteral("type")] = QStringLiteral("system");
        item[QStringLiteral("title")] = title;
        item[QStringLiteral("subtitle")] = subtitle;
        item[QStringLiteral("icon")] = icon;
        item[QStringLiteral("command")] = command;
        item[QStringLiteral("keywords")] = keywords;
        item[QStringLiteral("category")] = QStringLiteral("System");
        item[QStringLiteral("badge")] = QStringLiteral("SYS");
        if (!audioIcon.isEmpty()) item["audioIcon"] = audioIcon;
        m_systemActions.append(item);
    };

    addSysAction(QStringLiteral("ArchTitan Settings"), QStringLiteral("System preferences, display, themes & hardware"),
                 QStringLiteral("preferences-system"), QStringLiteral("archtitan-settings"),
                 QStringLiteral("settings control panel display theme hardware preferences"));
    addSysAction(QStringLiteral("Titan System Monitor"), QStringLiteral("Live CPU, GPU, memory & THM sidebar"),
                 QStringLiteral("utilities-system-monitor"), QStringLiteral("titan-shell --sysmon"),
                 QStringLiteral("sysmon monitor cpu gpu memory thm sidebar"));
    addSysAction(QStringLiteral("Quick Settings"), QStringLiteral("Wi-Fi, Bluetooth, audio, night light & notifications"),
                 QStringLiteral("preferences-system-network"), QStringLiteral("titan-shell --quicksettings"),
                 QStringLiteral("wifi bluetooth audio notifications quicksettings drawer"));
    addSysAction(QStringLiteral("Task Manager (btop)"), QStringLiteral("Interactive terminal process & resource monitor"),
                 QStringLiteral("utilities-system-monitor"), QStringLiteral("kitty -e btop"),
                 QStringLiteral("btop htop task manager processes cpu ram"));
    addSysAction(QStringLiteral("File Manager"), QStringLiteral("Browse filesystem in terminal"),
                 QStringLiteral("system-file-manager"), QStringLiteral("kitty -e ranger"),
                 QStringLiteral("files ranger explore directories home"));
    addSysAction("Sound", "Audio settings (ArchTitan Settings -> Audio)", "audio-volume-high",
                 "archtitan-settings --page audio", "audio sound devices output settings", "speaker");
    addSysAction("Switch audio output", "Choose speakers or headphones", "audio-headphones",
                 "pavucontrol --tab=3", "sound speakers headphones sink", "headphones");
    addSysAction("Mute microphone", "Mute the default input", "microphone-sensitivity-muted",
                 "wpctl set-mute @DEFAULT_AUDIO_SOURCE@ 1", "audio sound mic input", "mic");
    addSysAction("Open volume mixer", "Adjust volume by application", "multimedia-volume-control",
                 "pavucontrol --tab=1", "volume audio sound mixer pavucontrol", "mixer");
    addSysAction("Unmute microphone", "Enable the default input", "audio-input-microphone",
                 "wpctl set-mute @DEFAULT_AUDIO_SOURCE@ 0", "unmute mic input");
    addSysAction(QStringLiteral("Full Screen Screenshot"), QStringLiteral("One-shot full screen capture (Print / Super+Ctrl+S)"),
                 QStringLiteral("applets-screenshooter"), QStringLiteral("titan-screenshot --full"),
                 QStringLiteral("screenshot fullscreen full screen capture print grim"));
    addSysAction(QStringLiteral("Take Screenshot (Area)"), QStringLiteral("Interactive area snip (Super+Shift+S)"),
                 QStringLiteral("applets-screenshooter"), QStringLiteral("titan-screenshot --area"),
                 QStringLiteral("screenshot snip area region capture screen grim slurp"));
    addSysAction(QStringLiteral("Clipboard History"), QStringLiteral("Browse and paste recently copied items"),
                 QStringLiteral("edit-paste"), QStringLiteral("__clipboard__"),
                 QStringLiteral("clipboard paste history cliphist copy"));
    addSysAction(QStringLiteral("Lock Screen"), QStringLiteral("Lock current Wayland session"),
                 QStringLiteral("system-lock-screen"), QStringLiteral("hyprlock || swaylock -f -c 0b0e14"),
                 QStringLiteral("lock session security"));
    addSysAction(QStringLiteral("Sleep / Suspend"), QStringLiteral("Suspend machine into low-power sleep"),
                 QStringLiteral("system-suspend"), QStringLiteral("systemctl suspend -i"),
                 QStringLiteral("sleep suspend standby"));
    addSysAction(QStringLiteral("Restart System"), QStringLiteral("Safely reboot ArchTitan OS"),
                 QStringLiteral("system-reboot"), QStringLiteral("systemctl reboot -i"),
                 QStringLiteral("reboot restart reset"));
    addSysAction(QStringLiteral("Shut Down"), QStringLiteral("Power off system completely"),
                 QStringLiteral("system-shutdown"), QStringLiteral("systemctl poweroff -i"),
                 QStringLiteral("shutdown poweroff turn off"));

    updateResults();
}

bool SpotlightController::expanded() const
{
    if (m_isClipboardMode || m_browseWhenEmpty) return true;
    return !m_query.trimmed().isEmpty();
}

bool SpotlightController::isFileMode() const
{
    const QString t = m_query.trimmed();
    return t.startsWith(QStringLiteral("~/")) ||
           t.startsWith(QLatin1Char('/')) ||
           t.startsWith(QStringLiteral("f:"), Qt::CaseInsensitive) ||
           t.startsWith(QStringLiteral("@file"), Qt::CaseInsensitive);
}

bool SpotlightController::isCommandMode() const
{
    const QString t = m_query.trimmed();
    return t.startsWith(QLatin1Char('>')) || t.startsWith(QLatin1Char('$'));
}

void SpotlightController::loadPreferences()
{
    const QString cfgDir = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation) + QStringLiteral("/archtitan");
    QFile file(cfgDir + QStringLiteral("/spotlight.json"));
    if (!file.open(QIODevice::ReadOnly)) return;

    const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
    if (!doc.isObject()) return;

    const QJsonObject root = doc.object();
    const QString mode = root.value(QStringLiteral("viewMode")).toString().trimmed().toLower();
    if (mode == QStringLiteral("grid") || mode == QStringLiteral("bento") || mode == QStringLiteral("list")) {
        m_viewMode = mode;
    }

    m_pinnedIds.clear();
    m_pinnedSet.clear();
    const QJsonArray pinnedArr = root.value(QStringLiteral("pinned")).toArray();
    for (const QJsonValue &v : pinnedArr) {
        const QString id = v.toString().trimmed();
        if (!id.isEmpty() && !m_pinnedSet.contains(id)) {
            m_pinnedIds.append(id);
            m_pinnedSet.insert(id);
        }
    }

    m_usage.clear();
    const QJsonObject usageObj = root.value(QStringLiteral("usage")).toObject();
    for (auto it = usageObj.begin(); it != usageObj.end(); ++it) {
        const QJsonObject entry = it.value().toObject();
        UsageStats stats;
        stats.count = entry.value(QStringLiteral("count")).toInt(0);
        stats.lastUsedEpoch = static_cast<qint64>(entry.value(QStringLiteral("lastUsed")).toDouble(0));
        if (stats.count > 0) {
            m_usage.insert(it.key(), stats);
        }
    }
}

void SpotlightController::savePreferences() const
{
    const QString cfgDir = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation) + QStringLiteral("/archtitan");
    QDir().mkpath(cfgDir);
    QFile file(cfgDir + QStringLiteral("/spotlight.json"));
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) return;

    QJsonObject root;
    root[QStringLiteral("viewMode")] = m_viewMode;

    QJsonArray pinnedArr;
    for (const QString &id : m_pinnedIds) {
        pinnedArr.append(id);
    }
    root[QStringLiteral("pinned")] = pinnedArr;

    QJsonObject usageObj;
    for (auto it = m_usage.constBegin(); it != m_usage.constEnd(); ++it) {
        QJsonObject entry;
        entry[QStringLiteral("count")] = it.value().count;
        entry[QStringLiteral("lastUsed")] = static_cast<double>(it.value().lastUsedEpoch);
        usageObj[it.key()] = entry;
    }
    root[QStringLiteral("usage")] = usageObj;

    file.write(QJsonDocument(root).toJson(QJsonDocument::Indented));
}

void SpotlightController::recordAppUsage(const QString &appId)
{
    if (appId.isEmpty()) return;
    UsageStats &s = m_usage[appId];
    s.count += 1;
    s.lastUsedEpoch = QDateTime::currentSecsSinceEpoch();
    savePreferences();
}

int SpotlightController::frecencyBonus(const QString &appId) const
{
    int bonus = m_pinnedSet.contains(appId) ? 260 : 0;
    const auto it = m_usage.constFind(appId);
    if (it == m_usage.constEnd() || it.value().count <= 0) return bonus;

    const qint64 now = QDateTime::currentSecsSinceEpoch();
    const double ageHours = qMax(0.0, static_cast<double>(now - it.value().lastUsedEpoch) / 3600.0);
    // Smooth half-life of ~72 hours
    const double recencyWeight = std::exp(-ageHours / 104.0);
    const double freqScore = std::log2(1.0 + static_cast<double>(it.value().count)) * 120.0;
    bonus += static_cast<int>(freqScore * (0.45 + 0.55 * recencyWeight));
    return qMin(bonus, 750);
}

QString SpotlightController::classifyAppGroup(const AppEntry &entry)
{
    const QString combined = (entry.categories.join(QLatin1Char(' ')) + QLatin1Char(' ') +
                              entry.name + QLatin1Char(' ') + entry.exec + QLatin1Char(' ') +
                              entry.comment).toLower();

    if (combined.contains(QStringLiteral("chat")) || combined.contains(QStringLiteral("social")) ||
        combined.contains(QStringLiteral("whatsapp")) || combined.contains(QStringLiteral("telegram")) ||
        combined.contains(QStringLiteral("discord")) || combined.contains(QStringLiteral("slack")) ||
        combined.contains(QStringLiteral("signal")) || combined.contains(QStringLiteral("thunderbird")) ||
        combined.contains(QStringLiteral("mail")) || combined.contains(QStringLiteral("messenger"))) {
        return QStringLiteral("SOCIAL");
    }
    if (combined.contains(QStringLiteral("office")) || combined.contains(QStringLiteral("finance")) ||
        combined.contains(QStringLiteral("spreadsheet")) || combined.contains(QStringLiteral("libreoffice")) ||
        combined.contains(QStringLiteral("calendar")) || combined.contains(QStringLiteral("notes")) ||
        combined.contains(QStringLiteral("obsidian")) || combined.contains(QStringLiteral("notion"))) {
        return QStringLiteral("PRODUCTIVITY");
    }
    if (combined.contains(QStringLiteral("audiovideo")) || combined.contains(QStringLiteral("audio")) ||
        combined.contains(QStringLiteral("video")) || combined.contains(QStringLiteral("player")) ||
        combined.contains(QStringLiteral("music")) || combined.contains(QStringLiteral("game")) ||
        combined.contains(QStringLiteral("vlc")) || combined.contains(QStringLiteral("mpv")) ||
        combined.contains(QStringLiteral("spotify")) || combined.contains(QStringLiteral("steam"))) {
        return QStringLiteral("ENTERTAINMENT");
    }
    if (combined.contains(QStringLiteral("webbrowser")) || combined.contains(QStringLiteral("browser")) ||
        combined.contains(QStringLiteral("chrome")) || combined.contains(QStringLiteral("firefox")) ||
        combined.contains(QStringLiteral("brave")) || combined.contains(QStringLiteral("pdf")) ||
        combined.contains(QStringLiteral("evince")) || combined.contains(QStringLiteral("zathura"))) {
        return QStringLiteral("INTERNET");
    }
    if (combined.contains(QStringLiteral("development")) || combined.contains(QStringLiteral("ide")) ||
        combined.contains(QStringLiteral("texteditor")) || combined.contains(QStringLiteral("graphics")) ||
        combined.contains(QStringLiteral("code")) || combined.contains(QStringLiteral("vscode")) ||
        combined.contains(QStringLiteral("antigravity")) || combined.contains(QStringLiteral("gimp")) ||
        combined.contains(QStringLiteral("inkscape")) || combined.contains(QStringLiteral("blender")) ||
        combined.contains(QStringLiteral("nvim")) || combined.contains(QStringLiteral("vim"))) {
        return QStringLiteral("DEVELOPMENT");
    }
    if (combined.contains(QStringLiteral("utility")) || combined.contains(QStringLiteral("terminal")) ||
        combined.contains(QStringLiteral("kitty")) || combined.contains(QStringLiteral("alacritty")) ||
        combined.contains(QStringLiteral("filemanager")) || combined.contains(QStringLiteral("thunar")) ||
        combined.contains(QStringLiteral("dolphin")) || combined.contains(QStringLiteral("ranger")) ||
        combined.contains(QStringLiteral("screenshot"))) {
        return QStringLiteral("UTILITIES");
    }
    if (combined.contains(QStringLiteral("system")) || combined.contains(QStringLiteral("settings")) ||
        combined.contains(QStringLiteral("preferences")) || combined.contains(QStringLiteral("monitor")) ||
        combined.contains(QStringLiteral("pavucontrol"))) {
        return QStringLiteral("SYSTEM");
    }
    return QStringLiteral("OTHER");
}

QString SpotlightController::formatGroupLabel(const QString &group)
{
    if (group == QStringLiteral("DEVELOPMENT")) return QStringLiteral("Developer");
    if (group == QStringLiteral("INTERNET")) return QStringLiteral("Internet");
    if (group == QStringLiteral("UTILITIES")) return QStringLiteral("Utilities");
    if (group == QStringLiteral("SYSTEM")) return QStringLiteral("System");
    if (group == QStringLiteral("PRODUCTIVITY")) return QStringLiteral("Productivity");
    if (group == QStringLiteral("ENTERTAINMENT")) return QStringLiteral("Media");
    if (group == QStringLiteral("SOCIAL")) return QStringLiteral("Social");
    return QStringLiteral("Application");
}

QVariantMap SpotlightController::makeAppItem(const AppEntry &entry, const QString &section,
                                             bool isPinned, int useCount, const QString &group)
{
    QVariantMap item;
    item[QStringLiteral("type")] = QStringLiteral("app");
    item[QStringLiteral("id")] = entry.id;
    item[QStringLiteral("title")] = entry.name;

    QString sub = entry.genericName;
    if (sub.isEmpty()) sub = entry.comment;
    if (sub.isEmpty()) sub = formatGroupLabel(group);
    item[QStringLiteral("subtitle")] = sub;
    item[QStringLiteral("description")] = !entry.comment.isEmpty() ? entry.comment : sub;
    item[QStringLiteral("icon")] = entry.icon;
    item[QStringLiteral("exec")] = entry.exec;
    item[QStringLiteral("command")] = entry.exec;
    item[QStringLiteral("terminal")] = entry.terminal;
    item[QStringLiteral("category")] = formatGroupLabel(group);
    item[QStringLiteral("badge")] = formatGroupLabel(group);
    item[QStringLiteral("section")] = section;
    item[QStringLiteral("pinned")] = isPinned;
    item[QStringLiteral("useCount")] = useCount;
    return item;
}

QVariantMap SpotlightController::makeFileItem(const FileEntry &entry, const QString &section)
{
    QVariantMap item;
    item[QStringLiteral("type")] = entry.isDir ? QStringLiteral("folder") : QStringLiteral("file");
    item[QStringLiteral("title")] = entry.name;
    item[QStringLiteral("subtitle")] = entry.parentDir;
    item[QStringLiteral("path")] = entry.path;
    item[QStringLiteral("displayPath")] = entry.displayPath;
    item[QStringLiteral("parentDir")] = entry.parentDir;
    item[QStringLiteral("extension")] = entry.extension.toUpper();
    item[QStringLiteral("sizeText")] = entry.isDir ? QStringLiteral("Folder") : FileIndexer::formatSize(entry.sizeBytes);
    item[QStringLiteral("modifiedText")] = FileIndexer::formatRelativeTime(entry.modifiedEpoch);
    item[QStringLiteral("isDir")] = entry.isDir;
    item[QStringLiteral("icon")] = entry.isDir ? QStringLiteral("folder") : QStringLiteral("text-x-generic");
    item[QStringLiteral("category")] = entry.isDir ? QStringLiteral("Folder")
                                                   : (entry.extension.isEmpty() ? QStringLiteral("File")
                                                                                : entry.extension.toUpper() + QStringLiteral(" File"));
    item[QStringLiteral("badge")] = entry.isDir ? QStringLiteral("DIR")
                                                : (entry.extension.isEmpty() ? QStringLiteral("FILE")
                                                                             : entry.extension.toUpper().left(5));
    item[QStringLiteral("section")] = section;
    return item;
}

int SpotlightController::gridColumns() const
{
    return 1;
}

void SpotlightController::setViewMode(const QString &mode)
{
    const QString normalized = mode.trimmed().toLower();
    if (normalized != QStringLiteral("grid") &&
        normalized != QStringLiteral("bento") &&
        normalized != QStringLiteral("list")) {
        return;
    }
    if (m_viewMode == normalized) return;
    m_viewMode = normalized;
    savePreferences();
    emit viewModeChanged();
}

void SpotlightController::cycleViewMode()
{
    setViewMode(m_viewMode == QStringLiteral("list") ? QStringLiteral("grid") : QStringLiteral("list"));
}

void SpotlightController::setActiveCategory(const QString &category)
{
    const QString up = category.trimmed().toUpper();
    if (m_activeCategory == up) return;
    m_activeCategory = up;
    emit activeCategoryChanged();
    updateResults();
}

void SpotlightController::cycleCategory(int delta)
{
    Q_UNUSED(delta);
    toggleClipboardMode();
}

void SpotlightController::setQuery(const QString &q)
{
    if (m_query == q) return;
    m_query = q;
    if (!m_query.trimmed().isEmpty()) {
        m_browseWhenEmpty = false;
    }
    emit queryChanged();
    updateResults();
}

void SpotlightController::setSelectedIndex(int idx)
{
    if (m_results.isEmpty()) {
        if (m_selectedIndex != 0) {
            m_selectedIndex = 0;
            emit selectedIndexChanged();
        }
        return;
    }
    if (idx < 0) idx = 0;
    if (idx >= m_results.size()) idx = m_results.size() - 1;
    if (m_selectedIndex != idx) {
        m_selectedIndex = idx;
        emit selectedIndexChanged();
    }
}

void SpotlightController::setClipboardMode(bool enabled)
{
    if (m_isClipboardMode != enabled) {
        m_isClipboardMode = enabled;
        if (enabled) {
            m_clipDecodeCache.clear();
            m_clipLoaded = false;
            startClipboardRefresh();
        }
        emit clipboardModeChanged();
        emit viewModeChanged();
        updateResults();
    }
}

void SpotlightController::toggleClipboardMode()
{
    setClipboardMode(!m_isClipboardMode);
}

void SpotlightController::openBrowseMode()
{
    if (!m_browseWhenEmpty && !expanded()) {
        m_browseWhenEmpty = true;
        updateResults();
    }
}

void SpotlightController::selectNext()
{
    if (!expanded()) {
        openBrowseMode();
        return;
    }
    if (m_results.isEmpty()) return;
    setSelectedIndex((m_selectedIndex + 1) % m_results.size());
}

void SpotlightController::selectPrev()
{
    if (!expanded()) {
        openBrowseMode();
        return;
    }
    if (m_results.isEmpty()) return;
    setSelectedIndex((m_selectedIndex - 1 + m_results.size()) % m_results.size());
}

void SpotlightController::selectRight()
{
    selectNext();
}

void SpotlightController::selectLeft()
{
    selectPrev();
}

void SpotlightController::selectDown()
{
    selectNext();
}

void SpotlightController::selectUp()
{
    selectPrev();
}

void SpotlightController::selectPageDown()
{
    if (m_results.isEmpty()) return;
    setSelectedIndex(qMin(m_results.size() - 1, m_selectedIndex + 6));
}

void SpotlightController::selectPageUp()
{
    if (m_results.isEmpty()) return;
    setSelectedIndex(qMax(0, m_selectedIndex - 6));
}

void SpotlightController::reset()
{
    m_query.clear();
    m_isClipboardMode = false;
    m_browseWhenEmpty = false;
    m_activeCategory = QStringLiteral("ALL");
    m_selectedIndex = 0;
    m_calcResult = CalcResult();
    m_clipDecodeCache.clear();
    m_clipLoaded = false;
    m_filePreviewCache.clear();
    emit queryChanged();
    emit calcResultChanged();
    emit clipboardModeChanged();
    emit activeCategoryChanged();
    emit viewModeChanged();
    updateResults();
}

void SpotlightController::refreshApps()
{
    m_indexer.scan();
    m_fileIndexer = std::make_shared<FileIndexer>();
    m_clipLoaded = false;
    updateResults();
}

void SpotlightController::togglePinCurrent()
{
    togglePin(m_selectedIndex);
}

void SpotlightController::togglePin(int index)
{
    if (index < 0 || index >= m_results.size()) return;
    const QVariantMap item = m_results.at(index).toMap();
    if (item.value(QStringLiteral("type")).toString() != QStringLiteral("app")) return;

    const QString id = item.value(QStringLiteral("id")).toString();
    if (id.isEmpty()) return;

    if (m_pinnedSet.contains(id)) {
        m_pinnedSet.remove(id);
        m_pinnedIds.removeAll(id);
    } else {
        m_pinnedSet.insert(id);
        m_pinnedIds.prepend(id);
    }
    savePreferences();
    const int keepIdx = m_selectedIndex;
    updateResults();
    setSelectedIndex(qMin(keepIdx, qMax(0, static_cast<int>(m_results.size()) - 1)));
}

QString SpotlightController::clipboardFullText(const QString &rawLine)
{
    if (rawLine.isEmpty()) return {};
    if (m_clipDecodeCache.contains(rawLine)) {
        return m_clipDecodeCache.value(rawLine);
    }
    QString decoded = ClipboardManager::decodePreview(rawLine, 4000);
    if (decoded.isEmpty()) {
        const int tabIdx = rawLine.indexOf(QLatin1Char('\t'));
        decoded = tabIdx >= 0 ? rawLine.mid(tabIdx + 1).trimmed() : rawLine;
    }
    m_clipDecodeCache.insert(rawLine, decoded);
    return decoded;
}

QString SpotlightController::filePreviewText(const QString &filePath)
{
    if (filePath.isEmpty()) return {};
    if (m_filePreviewCache.contains(filePath)) {
        return m_filePreviewCache.value(filePath);
    }
    const QString preview = FileIndexer::readTextPreview(filePath, 18, 1800);
    m_filePreviewCache.insert(filePath, preview);
    return preview;
}

int SpotlightController::folderItemCount(const QString &dirPath)
{
    return FileIndexer::folderItemCount(dirPath);
}

void SpotlightController::startClipboardRefresh()
{
    if (m_clipLoading) return;
    m_clipLoading = true;
    m_clipWorker.setFuture(QtConcurrent::run([]() {
        return ClipboardManager::getRecent(60);
    }));
}

void SpotlightController::finishClipboardRefresh()
{
    m_clipLoading = false;
    QString selectedRaw;
    if (m_selectedIndex >= 0 && m_selectedIndex < m_results.size()) {
        selectedRaw = m_results.at(m_selectedIndex).toMap().value(QStringLiteral("rawLine")).toString();
    }
    m_clipEntries = m_clipWorker.result();
    m_clipLoaded = true;

    const QString trimmed = m_query.trimmed();
    if (m_isClipboardMode || trimmed.startsWith(QStringLiteral("@clip"), Qt::CaseInsensitive)) {
        updateResults();
        if (!selectedRaw.isEmpty()) {
            for (int i = 0; i < m_results.size(); ++i) {
                if (m_results.at(i).toMap().value(QStringLiteral("rawLine")).toString() == selectedRaw) {
                    setSelectedIndex(i);
                    break;
                }
            }
        }
    }
}

void SpotlightController::startFileSearch()
{
    if (m_fileBusy || m_fileQuery.isEmpty()) return;
    m_fileBusy = true;
    m_runningGeneration = m_generation;
    const int limit = isFileMode() ? 25 : 6;
    m_fileWorker.setFuture(QtConcurrent::run([index = m_fileIndexer, query = m_fileQuery, limit]() {
        index->ensureIndexed();
        return index->search(query, limit);
    }));
}

void SpotlightController::finishFileSearch()
{
    m_fileBusy = false;
    if (m_runningGeneration != m_generation) {
        if (!m_fileDebounce.isActive()) startFileSearch();
        return;
    }

    m_fileQuery.clear();
    const auto hits = m_fileWorker.result();
    if (hits.isEmpty() && !isFileMode()) return;
    // Keep an explicitly selected web action selected when files arrive.
    int pos = m_results.size();
    if (pos && m_results.last().toMap()["type"] == "web") --pos;
    const bool keepWeb = pos > 0 && m_selectedIndex == pos;
    bool first = true;
    for (const auto &hit : hits) {
        QVariantMap item = makeFileItem(hit.entry, "Files & Folders");
        item["isFirstInSection"] = first;
        first = false;
        m_results.insert(pos++, item);
    }
    if (keepWeb) m_selectedIndex = pos;
    emit resultsChanged();
    if (keepWeb) emit selectedIndexChanged();
}

void SpotlightController::updateResults()
{
    ++m_generation;
    m_fileDebounce.stop();
    m_fileQuery.clear();
    m_results.clear();

    const QString trimmed = m_query.trimmed();

    // 1. Math / Unit / Base conversion check
    CalcResult newCalc = SpotlightCalculator::evaluate(trimmed);
    const bool calcChanged = (newCalc.valid != m_calcResult.valid ||
                              newCalc.formattedResult != m_calcResult.formattedResult ||
                              newCalc.formula != m_calcResult.formula);
    m_calcResult = newCalc;
    if (calcChanged) {
        emit calcResultChanged();
    }

    auto finalizeAndEmit = [this]() {
        // Annotate section boundaries for crisp QML section headers
        QString prevSection;
        for (int i = 0; i < m_results.size(); ++i) {
            QVariantMap m = m_results.at(i).toMap();
            const QString sec = m.value(QStringLiteral("section")).toString();
            m[QStringLiteral("isFirstInSection")] = (sec != prevSection);
            prevSection = sec;
            m_results[i] = m;
        }

        const bool nowExpanded = expanded();
        if (nowExpanded != m_lastExpanded) {
            m_lastExpanded = nowExpanded;
            emit expandedChanged();
        }

        m_selectedIndex = 0;
        emit selectedIndexChanged();
        emit resultsChanged();
    };

    // 2. Clipboard Mode (explicit flag or @clip prefix)
    if (m_isClipboardMode || trimmed.startsWith(QStringLiteral("@clip"), Qt::CaseInsensitive)) {
        QString filter = trimmed;
        if (filter.startsWith(QStringLiteral("@clip"), Qt::CaseInsensitive)) {
            filter = filter.mid(5).trimmed();
        }
        if (!m_clipLoaded) {
            startClipboardRefresh();
        }
        for (const auto &c : m_clipEntries) {
            if (m_results.size() >= 40) break;
            if (!filter.isEmpty() && !c.preview.contains(filter, Qt::CaseInsensitive)) {
                continue;
            }
            QVariantMap item;
            item[QStringLiteral("type")] = QStringLiteral("clipboard");
            item[QStringLiteral("title")] = c.preview;
            item[QStringLiteral("subtitle")] = QStringLiteral("Press ⏎ to copy to clipboard");
            item[QStringLiteral("icon")] = QStringLiteral("edit-paste");
            item[QStringLiteral("rawLine")] = c.rawLine;
            item[QStringLiteral("category")] = QStringLiteral("Clipboard");
            item[QStringLiteral("badge")] = QStringLiteral("CLIP");
            item[QStringLiteral("section")] = QStringLiteral("Clipboard History");
            m_results.append(item);
        }
        finalizeAndEmit();
        return;
    }

    // 3. Idle Compact State (empty query and not browsing)
    if (trimmed.isEmpty() && !m_browseWhenEmpty) {
        finalizeAndEmit();
        return;
    }

    // 4. Empty-query Browse Mode (user pressed ↓ from compact bar: show Pinned + Recent/Frecency Apps + Quick Actions)
    if (trimmed.isEmpty() && m_browseWhenEmpty) {
        const QList<AppEntry> allApps = m_indexer.applications();
        QHash<QString, AppEntry> byId;
        for (const AppEntry &a : allApps) byId.insert(a.id, a);

        QSet<QString> addedIds;

        // Pinned Apps first
        for (const QString &pinId : m_pinnedIds) {
            if (!byId.contains(pinId)) continue;
            const AppEntry &a = byId[pinId];
            const int cnt = m_usage.value(a.id).count;
            m_results.append(makeAppItem(a, QStringLiteral("Pinned"), true, cnt, classifyAppGroup(a)));
            addedIds.insert(a.id);
        }

        // Frequently / Recently Used Apps
        struct RankedApp {
            AppEntry entry;
            int score;
        };
        QList<RankedApp> ranked;
        for (const AppEntry &a : allApps) {
            if (addedIds.contains(a.id)) continue;
            const int bonus = frecencyBonus(a.id);
            ranked.append({a, bonus});
        }
        std::stable_sort(ranked.begin(), ranked.end(), [](const RankedApp &a, const RankedApp &b) {
            return a.score > b.score;
        });

        int countAdded = 0;
        for (const auto &ra : ranked) {
            if (countAdded >= 14) break;
            const int cnt = m_usage.value(ra.entry.id).count;
            const QString sec = cnt > 0 ? QStringLiteral("Frequently Used") : QStringLiteral("Applications");
            m_results.append(makeAppItem(ra.entry, sec, false, cnt, classifyAppGroup(ra.entry)));
            ++countAdded;
        }

        // Top quick system actions
        for (int i = 0; i < qMin(4, m_systemActions.size()); ++i) {
            QVariantMap sys = m_systemActions.at(i);
            sys[QStringLiteral("section")] = QStringLiteral("Quick actions");
            m_results.append(sys);
        }

        finalizeAndEmit();
        return;
    }

    // 5. Explicit Shell Command (> or $)
    if (trimmed.startsWith(QLatin1Char('>')) || trimmed.startsWith(QLatin1Char('$'))) {
        const QString cmd = trimmed.mid(1).trimmed();
        if (!cmd.isEmpty()) {
            QVariantMap item;
            item[QStringLiteral("type")] = QStringLiteral("command");
            item[QStringLiteral("title")] = cmd;
            item[QStringLiteral("subtitle")] = QStringLiteral("Run in Kitty terminal");
            item[QStringLiteral("icon")] = QStringLiteral("utilities-terminal");
            item[QStringLiteral("command")] = cmd;
            item[QStringLiteral("category")] = QStringLiteral("Terminal Command");
            item[QStringLiteral("badge")] = QStringLiteral("CMD");
            item[QStringLiteral("section")] = QStringLiteral("Command");
            m_results.append(item);
        }
        finalizeAndEmit();
        return;
    }

    // 6. Explicit File Search Mode (~/, /, f:, @file)
    if (isFileMode()) {
        QString fileQ = trimmed;
        if (fileQ.startsWith(QStringLiteral("@file"), Qt::CaseInsensitive)) {
            fileQ = fileQ.mid(5).trimmed();
        } else if (fileQ.startsWith(QStringLiteral("f:"), Qt::CaseInsensitive)) {
            fileQ = fileQ.mid(2).trimmed();
        }
        m_fileQuery = fileQ.isEmpty() ? QStringLiteral("~/") : fileQ;
        m_fileDebounce.start();
        finalizeAndEmit();
        return;
    }

    // 7. Calculator / Unit / Base Converter (Always #1 Top Hit when valid!)
    if (m_calcResult.valid) {
        QVariantMap calcItem;
        calcItem[QStringLiteral("type")] = QStringLiteral("calc");
        calcItem[QStringLiteral("title")] = m_calcResult.formattedResult;
        calcItem[QStringLiteral("subtitle")] = m_calcResult.formula + QStringLiteral("  ·  ") + m_calcResult.subtitle;
        calcItem[QStringLiteral("formula")] = m_calcResult.formula;
        calcItem[QStringLiteral("result")] = m_calcResult.formattedResult;
        calcItem[QStringLiteral("copyValue")] = m_calcResult.copyValue;
        calcItem[QStringLiteral("kind")] = m_calcResult.kind;
        calcItem[QStringLiteral("breakdown")] = m_calcResult.breakdown;
        calcItem[QStringLiteral("icon")] = QStringLiteral("accessories-calculator");
        calcItem[QStringLiteral("category")] = m_calcResult.kind;
        calcItem[QStringLiteral("badge")] = QStringLiteral("CALC");
        calcItem[QStringLiteral("section")] = m_calcResult.kind;
        m_results.append(calcItem);
    }

    // Promote the audio controls together, ahead of fuzzy application matches.
    const bool audioGroup = trimmed.compare("audio", Qt::CaseInsensitive) == 0
                            || trimmed.compare("sound", Qt::CaseInsensitive) == 0;
    if (audioGroup) {
        for (auto action : m_systemActions) {
            if (!action.contains("audioIcon")) continue;
            action["section"] = m_results.isEmpty() ? "Top hit" : "Quick actions";
            m_results.append(action);
        }
    }

    // 8. Applications (fuzzy + frecency ranked)
    QList<SearchResult> appResults = m_indexer.search(trimmed, 40);
    for (auto &sr : appResults) {
        sr.score += frecencyBonus(sr.entry.id);
    }
    std::sort(appResults.begin(), appResults.end(), [](const SearchResult &a, const SearchResult &b) {
        if (a.score != b.score) return a.score > b.score;
        return a.entry.name.compare(b.entry.name, Qt::CaseInsensitive) < 0;
    });

    const int appCap = m_calcResult.valid ? 6 : 12;
    for (int i = 0; i < qMin(appCap, static_cast<int>(appResults.size())); ++i) {
        const AppEntry &e = appResults.at(i).entry;
        const bool isPinned = m_pinnedSet.contains(e.id);
        const int useCount = m_usage.value(e.id).count;
        const QString sec = (m_results.isEmpty() && i == 0 && appResults.at(i).score >= 900)
                                ? QStringLiteral("Top hit")
                                : QStringLiteral("Applications");
        m_results.append(makeAppItem(e, sec, isPinned, useCount, classifyAppGroup(e)));
    }

    // 9. System Quick Actions
    for (const auto &sys : m_systemActions) {
        if (audioGroup && sys.contains("audioIcon")) continue;
        const QString title = sys.value(QStringLiteral("title")).toString();
        const QString kw = sys.value(QStringLiteral("keywords")).toString();
        if (title.contains(trimmed, Qt::CaseInsensitive) || kw.contains(trimmed, Qt::CaseInsensitive)) {
            QVariantMap copy = sys;
            copy[QStringLiteral("section")] = QStringLiteral("Quick actions");
            m_results.append(copy);
        }
    }

    // 10. Local Files & Folders (for queries >= 2 chars when not pure math)
    if (trimmed.length() >= 2 && !m_calcResult.valid) {
        m_fileQuery = trimmed;
        m_fileDebounce.start();
    }

    // 11. Web Search Fallback
    if (!trimmed.isEmpty() && !m_calcResult.valid) {
        QVariantMap webItem;
        webItem[QStringLiteral("type")] = QStringLiteral("web");
        webItem[QStringLiteral("title")] = QStringLiteral("Search web for \"%1\"").arg(trimmed);
        webItem[QStringLiteral("subtitle")] = QStringLiteral("DuckDuckGo · Open in default browser");
        webItem[QStringLiteral("icon")] = QStringLiteral("applications-internet");
        webItem[QStringLiteral("query")] = trimmed;
        webItem[QStringLiteral("category")] = QStringLiteral("Web Search");
        webItem[QStringLiteral("badge")] = QStringLiteral("WEB");
        webItem[QStringLiteral("section")] = QStringLiteral("Web");
        m_results.append(webItem);
    }

    finalizeAndEmit();
}

void SpotlightController::copyCalcResult()
{
    if (!m_calcResult.valid) return;
    ClipboardManager::copyText(m_calcResult.copyValue.isEmpty() ? m_calcResult.formattedResult : m_calcResult.copyValue);
    emit closeRequested();
}

void SpotlightController::copyCurrentDetail()
{
    if (m_selectedIndex < 0 || m_selectedIndex >= m_results.size()) return;
    const QVariantMap item = m_results.at(m_selectedIndex).toMap();
    const QString type = item.value(QStringLiteral("type")).toString();
    if (type == QStringLiteral("calc")) {
        ClipboardManager::copyText(item.value(QStringLiteral("copyValue")).toString());
    } else if (type == QStringLiteral("file") || type == QStringLiteral("folder")) {
        ClipboardManager::copyText(item.value(QStringLiteral("path")).toString());
    } else if (type == QStringLiteral("command") || type == QStringLiteral("system") || type == QStringLiteral("app")) {
        ClipboardManager::copyText(item.value(QStringLiteral("command")).toString());
    } else if (type == QStringLiteral("clipboard")) {
        ClipboardManager::selectEntry(item.value(QStringLiteral("rawLine")).toString());
    }
    emit closeRequested();
}

void SpotlightController::activateCurrent()
{
    if (m_selectedIndex >= 0 && m_selectedIndex < m_results.size()) {
        activate(m_selectedIndex);
    } else if (m_calcResult.valid) {
        copyCalcResult();
    }
}

void SpotlightController::secondaryActivateCurrent()
{
    if (m_selectedIndex < 0 || m_selectedIndex >= m_results.size()) return;
    const QVariantMap item = m_results.at(m_selectedIndex).toMap();
    const QString type = item.value(QStringLiteral("type")).toString();
    if (type == QStringLiteral("app")) {
        togglePinCurrent();
        return;
    }
    executeAction(item, true);
    emit closeRequested();
}

void SpotlightController::activate(int index)
{
    if (index < 0 || index >= m_results.size()) return;
    const QVariantMap item = m_results.at(index).toMap();

    // Special in-place switch to clipboard mode
    if (item.value(QStringLiteral("type")).toString() == QStringLiteral("system") &&
        item.value(QStringLiteral("command")).toString() == QStringLiteral("__clipboard__")) {
        m_query.clear();
        emit queryChanged();
        setClipboardMode(true);
        return;
    }

    executeAction(item, false);
    emit closeRequested();
}

void SpotlightController::executeAction(const QVariantMap &item, bool secondary)
{
    const QString type = item.value(QStringLiteral("type")).toString();

    if (type == QStringLiteral("calc")) {
        const QString val = secondary
                                ? item.value(QStringLiteral("result")).toString()
                                : item.value(QStringLiteral("copyValue")).toString();
        ClipboardManager::copyText(val.isEmpty() ? m_calcResult.formattedResult : val);
    } else if (type == QStringLiteral("app")) {
        recordAppUsage(item.value(QStringLiteral("id")).toString());
        const QString exec = item.value(QStringLiteral("exec")).toString();
        const bool isTerminal = item.value(QStringLiteral("terminal")).toBool();
        if (isTerminal) {
            QProcess::startDetached(QStringLiteral("titan-exec-hook"),
                                    {QStringLiteral("kitty"), QStringLiteral("-e"), QStringLiteral("sh"), QStringLiteral("-c"), exec});
        } else {
            const QString cmd = QStringLiteral("titan-exec-hook %1").arg(exec);
            QProcess::startDetached(QStringLiteral("bash"), {QStringLiteral("-c"), cmd});
        }
    } else if (type == QStringLiteral("file") || type == QStringLiteral("folder")) {
        const QString path = item.value(QStringLiteral("path")).toString();
        if (secondary) {
            const QString parent = QFileInfo(path).absolutePath();
            QProcess::startDetached(QStringLiteral("xdg-open"), {parent});
        } else {
            QProcess::startDetached(QStringLiteral("xdg-open"), {path});
        }
    } else if (type == QStringLiteral("system")) {
        const QString cmd = item.value(QStringLiteral("command")).toString();
        QProcess::startDetached(QStringLiteral("bash"), {QStringLiteral("-c"), cmd});
    } else if (type == QStringLiteral("command")) {
        const QString cmd = item.value(QStringLiteral("command")).toString();
        if (secondary) {
            ClipboardManager::copyText(cmd);
        } else {
            QProcess::startDetached(QStringLiteral("titan-exec-hook"),
                                    {QStringLiteral("kitty"), QStringLiteral("-e"), QStringLiteral("bash"), QStringLiteral("-c"),
                                     cmd + QStringLiteral("; echo ''; read -p 'Press Enter to close...'")});
        }
    } else if (type == QStringLiteral("clipboard")) {
        ClipboardManager::selectEntry(item.value(QStringLiteral("rawLine")).toString());
    } else if (type == QStringLiteral("web")) {
        const QString q = item.value(QStringLiteral("query")).toString();
        const QString url = QStringLiteral("https://duckduckgo.com/?q=") + QString::fromUtf8(QUrl::toPercentEncoding(q));
        if (!QStandardPaths::findExecutable(QStringLiteral("titan-browser")).isEmpty()) {
            QProcess::startDetached(QStringLiteral("titan-exec-hook"), {QStringLiteral("titan-browser"), url});
        } else if (!QStandardPaths::findExecutable(QStringLiteral("titanbrowser")).isEmpty()) {
            QProcess::startDetached(QStringLiteral("titan-exec-hook"), {QStringLiteral("titanbrowser"), url});
        } else {
            QProcess::startDetached(QStringLiteral("xdg-open"), {url});
        }
    }
}
