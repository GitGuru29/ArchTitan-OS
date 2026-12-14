#pragma once

#include <QColor>
#include <QEasingCurve>
#include <QFile>
#include <QHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QStandardPaths>
#include <QString>

#include <algorithm>
#include <cmath>

/**
 * TitanPalette — C++ access to the "Titan Design Language" (TDL) tokens.
 *
 * Full mirror of titan-ui/qml/style/TitanTheme.qml so that Qt Widgets apps
 * (titanfetch, titanbrowser, …) share the exact palette of the QML shell.
 * Colours resolve against ~/.config/archtitan/theme.json (written by
 * `titan-theme`) merged over the canonical Catppuccin Mocha fallback, so a
 * theme or wallpaper-accent change recolours the Widgets apps on their next
 * launch — the same source of truth the QML surfaces bind to at runtime.
 *
 * Header-only: add titan-ui/include to the include path,
 *
 *     #include "TitanPalette.h"
 *
 * then use e.g. TitanPalette::textHigh(), TitanPalette::hex(TitanPalette::accent())
 * or TitanPalette::qss(css) for stylesheet token substitution. The token set is
 * kept honest against TitanTheme.qml by scripts/palette-parity.py.
 *
 * The palette is resolved once per process: a Widgets app is a short-lived
 * consumer of the shell theme, not a live client of it (the QML surfaces are).
 */
namespace TitanPalette {
namespace detail {

// ── Canonical fallbacks (mirror of usr/share/archtitan/themes/mocha.json) ──
inline const QHash<QString, QColor> &mocha()
{
    static const QHash<QString, QColor> kMocha = {
        {QStringLiteral("accent"),   QColor(0x89, 0xB4, 0xFA)},
        {QStringLiteral("accent2"),  QColor(0xCB, 0xA6, 0xF7)},
        {QStringLiteral("crust"),    QColor(0x11, 0x11, 0x1B)},
        {QStringLiteral("mantle"),   QColor(0x18, 0x18, 0x25)},
        {QStringLiteral("base"),     QColor(0x1E, 0x1E, 0x2E)},
        {QStringLiteral("surface0"), QColor(0x31, 0x32, 0x44)},
        {QStringLiteral("surface1"), QColor(0x45, 0x47, 0x5A)},
        {QStringLiteral("surface2"), QColor(0x58, 0x5B, 0x70)},
        {QStringLiteral("surface3"), QColor(0x6C, 0x70, 0x86)},
        {QStringLiteral("border"),   QColor(0x25, 0x28, 0x38)},
        {QStringLiteral("textHigh"), QColor(0xCD, 0xD6, 0xF4)},
        {QStringLiteral("textMid"),  QColor(0xA6, 0xAD, 0xC8)},
        {QStringLiteral("textLow"),  QColor(0x7F, 0x84, 0x9C)},
        {QStringLiteral("success"),  QColor(0xA6, 0xE3, 0xA1)},
        {QStringLiteral("warning"),  QColor(0xF9, 0xE2, 0xAF)},
        {QStringLiteral("danger"),   QColor(0xF3, 0x8B, 0xA8)},
        {QStringLiteral("teal"),     QColor(0x94, 0xE2, 0xD5)},
        {QStringLiteral("mauve"),    QColor(0xCB, 0xA6, 0xF7)},
        {QStringLiteral("peach"),    QColor(0xFA, 0xB3, 0x87)},
        {QStringLiteral("pink"),     QColor(0xF5, 0xC2, 0xE7)},
    };
    return kMocha;
}

struct Snapshot {
    QHash<QString, QColor> pal;
    bool dark = true;
    double glassOpacity = 0.35;
    QString id = QStringLiteral("mocha");
    QString name = QStringLiteral("Catppuccin Mocha");
};

// Mirrors ThemeBackend::reload(): the top-level accent/accent2 keys win, then
// the "palette" object is merged over the Mocha fallback.
inline Snapshot load()
{
    Snapshot s;
    s.pal = mocha();

    const QString home = QStandardPaths::writableLocation(QStandardPaths::ConfigLocation);
    if (home.isEmpty())
        return s;

    QFile f(home + QStringLiteral("/archtitan/theme.json"));
    if (!f.open(QIODevice::ReadOnly))
        return s;

    const QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
    if (!doc.isObject())
        return s;

    const QJsonObject obj = doc.object();
    if (obj.value(QStringLiteral("id")).isString())
        s.id = obj.value(QStringLiteral("id")).toString();
    if (obj.value(QStringLiteral("name")).isString())
        s.name = obj.value(QStringLiteral("name")).toString();
    if (obj.contains(QStringLiteral("isDark")))
        s.dark = obj.value(QStringLiteral("isDark")).toBool(true);
    if (obj.contains(QStringLiteral("glassOpacity")))
        s.glassOpacity = obj.value(QStringLiteral("glassOpacity")).toDouble(0.35);

    for (const QString &key : {QStringLiteral("accent"), QStringLiteral("accent2")}) {
        const QString v = obj.value(key).toString();
        if (QColor::isValidColorName(v))
            s.pal.insert(key, QColor(v));
    }
    const QJsonObject palette = obj.value(QStringLiteral("palette")).toObject();
    for (auto it = palette.begin(); it != palette.end(); ++it) {
        const QString v = it.value().toString();
        if (QColor::isValidColorName(v))
            s.pal.insert(it.key(), QColor(v));
    }
    return s;
}

inline const Snapshot &snap()
{
    static const Snapshot s = load();
    return s;
}

inline QColor raw(const char *key)
{
    return snap().pal.value(QLatin1String(key));
}

} // namespace detail

// ── Mode / identity ────────────────────────────────────────────────────────
inline bool isDark()       { return detail::snap().dark; }
inline QString id()        { return detail::snap().id; }
inline QString name()      { return detail::snap().name; }

// ── Catppuccin Mocha surfaces ──────────────────────────────────────────────
inline QColor crust()    { return detail::raw("crust"); }
inline QColor mantle()   { return detail::raw("mantle"); }
inline QColor base()     { return detail::raw("base"); }
inline QColor surface0() { return detail::raw("surface0"); }
inline QColor surface1() { return detail::raw("surface1"); }
inline QColor surface2() { return detail::raw("surface2"); }
inline QColor surface3() { return detail::raw("surface3"); }

// ── Semantic background roles (mirror TitanTheme.bg0…bg4 + bgInset) ─────────
inline QColor bg0()     { return crust(); }
inline QColor bg1()     { return isDark() ? QColor(base().red(), base().green(), base().blue(), 179)
                                          : QColor(255, 255, 255, 215); } // base @ 0.702 vs crisp white frost @ 0.84
inline QColor bg2()     { return isDark() ? QColor(base().red(), base().green(), base().blue(), 153)
                                          : QColor(255, 255, 255, 230); } // card @ 0.90
inline QColor bg3()     { return isDark() ? base() : QColor(255, 255, 255, 245); }
inline QColor bg4()     { return isDark() ? surface0() : QColor(0, 0, 0, 13); } // hover / pill @ 0.05
inline QColor bgInset() { return isDark() ? QColor(crust().red(), crust().green(), crust().blue(), 128)
                                          : QColor(0, 0, 0, 15); } // recessed track @ 0.06

// ── Glass scalars ──────────────────────────────────────────────────────────
inline double glassOpacity() { return detail::snap().glassOpacity; }
inline double glassFactor()  { return detail::snap().glassOpacity / 0.35; }
inline double panelAlpha()   {
    return isDark()
        ? std::clamp(0.64 + detail::snap().glassOpacity * 0.24, 0.66, 0.88)
        : std::clamp(0.70 + detail::snap().glassOpacity * 0.22, 0.72, 0.92);
}

// ── Frosted glass & TDL 3.0 Spatial Glass surfaces ──────────────────────────
inline QColor glass()     { return isDark() ? QColor(crust().red(), crust().green(), crust().blue(), 184)
                                            : QColor(255, 255, 255, 215); }  // crust @ 0.722 vs 0.84
inline QColor glassAlt()  { return isDark() ? QColor(mantle().red(), mantle().green(), mantle().blue(), 112)
                                            : QColor(255, 255, 255, 192); } // mantle @ 0.439 vs 0.75
inline QColor glassCard() { return isDark() ? QColor(mantle().red(), mantle().green(), mantle().blue(), 102)
                                            : QColor(255, 255, 255, 204); } // mantle @ 0.400 vs 0.80
inline QColor bgPanel() {
    const int a = int(std::lround(panelAlpha() * 255.0));
    return isDark() ? QColor(crust().red(), crust().green(), crust().blue(), a)
                    : QColor(246, 249, 255, a); // tdl-allow
}
inline QColor bgPanelTopTint() {
    const QColor a = detail::raw("accent");
    return isDark() ? QColor(a.red(), a.green(), a.blue(), 38)
                    : QColor(0xFF, 0xFF, 0xFF, 150);
}
inline QColor bgCard() {
    const QColor s0 = surface0();
    return isDark() ? QColor(std::min(255, s0.red() + 10),
                             std::min(255, s0.green() + 12),
                             std::min(255, s0.blue() + 18), 145)
                    : QColor(255, 255, 255, 214);
}
inline QColor bgCardHover() {
    const QColor s0 = surface0();
    return isDark() ? QColor(std::min(255, s0.red() + 22),
                             std::min(255, s0.green() + 24),
                             std::min(255, s0.blue() + 32), 173)
                    : QColor(255, 255, 255, 238);
}
inline QColor bgCardPressed() {
    const QColor s1 = surface1();
    return isDark() ? QColor(std::min(255, s1.red() + 18),
                             std::min(255, s1.green() + 20),
                             std::min(255, s1.blue() + 28), 194)
                    : QColor(238, 242, 252, 235); // tdl-allow
}
inline QColor bgDock() {
    const int a = int(std::lround(std::min(0.92, panelAlpha() + 0.08) * 255.0));
    return isDark() ? QColor(mantle().red(), mantle().green(), mantle().blue(), a)
                    : QColor(246, 249, 255, 230); // tdl-allow
}
inline QColor bgTrack() {
    return isDark() ? QColor(0xFF, 0xFF, 0xFF, 31) : QColor(15, 23, 42, 26); // tdl-allow
}

// ── Borders & luminous rims ────────────────────────────────────────────────
inline QColor border()       { return isDark() ? detail::raw("border") : QColor(15, 23, 42, 24); } // tdl-allow
inline QColor borderSubtle() { return isDark() ? QColor(0xFF, 0xFF, 0xFF, 0x1A)
                                               : QColor(15, 23, 42, 18); } // tdl-allow
inline QColor borderHover()  {
    const QColor a  = detail::raw("accent");
    return isDark() ? QColor(0xFF, 0xFF, 0xFF, 76)
                    : QColor(a.red(), a.green(), a.blue(), 96);
}
inline QColor borderPanel()  {
    return isDark() ? QColor(0xFF, 0xFF, 0xFF, 56)
                    : QColor(0xFF, 0xFF, 0xFF, 232);
}
inline QColor borderTopSpec() {
    return isDark() ? QColor(0xFF, 0xFF, 0xFF, 115)
                    : QColor(0xFF, 0xFF, 0xFF, 250);
}
inline QColor borderCard()   {
    return isDark() ? QColor(0xFF, 0xFF, 0xFF, 36)
                    : QColor(15, 23, 42, 24); // tdl-allow
}
inline QColor borderActive() {
    const QColor al = detail::raw("accent").lighter(122);
    return QColor(al.red(), al.green(), al.blue(), 184);
}
inline QColor divider()      { return isDark() ? QColor(0xFF, 0xFF, 0xFF, 24) : QColor(15, 23, 42, 20); } // tdl-allow

// ── Text ───────────────────────────────────────────────────────────────────
inline QColor textHigh() { return detail::raw("textHigh"); }
inline QColor textMid()  { return detail::raw("textMid"); }
inline QColor textLow()  { return detail::raw("textLow"); }

// ── Semantic status ────────────────────────────────────────────────────────
inline QColor success() { return detail::raw("success"); }
inline QColor warning() { return detail::raw("warning"); }
inline QColor danger()        { return detail::raw("danger"); }
inline QColor dangerFill()    { const QColor d = danger(); return QColor(d.red(), d.green(), d.blue(), 46); }
inline QColor dangerRim()     { const QColor d = danger(); return QColor(d.red(), d.green(), d.blue(), 140); }
inline QColor dangerHover()   { return danger().lighter(108); }
inline QColor dangerPressed() { return danger().darker(110); }
inline QColor teal()    { return detail::raw("teal"); }
inline QColor peach()   { return detail::raw("peach"); }
inline QColor mauve()   { return detail::raw("mauve"); }
inline QColor pink()    { return detail::raw("pink"); }

// ── Accent (theme / wallpaper-adaptive) ────────────────────────────────────
inline QColor accent()  { return detail::raw("accent"); }
inline QColor accent2() { return detail::raw("accent2"); }

// `info` is derived from the accent unless the theme overrides it, exactly as
// ThemeBackend::info() does.
inline QColor info()
{
    const QColor c = detail::raw("info");
    return c.isValid() ? c : accent();
}

inline QColor accentFg()
{
    // WCAG relative luminance of the accent, then the crossover where Mocha
    // crust ink and pure white are equally legible (L = 0.1925 — derivation in
    // ThemeBackend::accentFg).
    const QColor a = accent();
    const auto lin = [](double v) {
        return v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4);
    };
    const double l = 0.2126 * lin(a.redF())
                   + 0.7152 * lin(a.greenF())
                   + 0.0722 * lin(a.blueF());
    return l > 0.1925 ? crust() : QColor(0xFF, 0xFF, 0xFF);
}

inline QColor accentLight()   { return accent().lighter(122); }
inline QColor accentSoft()    { const QColor a = accent(); return QColor(a.red(), a.green(), a.blue(), 46); }  // 0.18
inline QColor accentSofter()  { const QColor a = accent(); return QColor(a.red(), a.green(), a.blue(), 26); }  // 0.10
inline QColor accentEdge()    { const QColor a = accent(); return QColor(a.red(), a.green(), a.blue(), 140); } // 0.55
inline QColor accentFill()    { const QColor a = accent(); return QColor(a.red(), a.green(), a.blue(), isDark() ? 56 : 36); }
inline QColor accentGlow()    { const QColor a = accent(); return QColor(a.red(), a.green(), a.blue(), 115); }
inline QColor accentHover()   { return accent().lighter(108); }
inline QColor accentPressed() { return accent().darker(110); }

inline QColor borderStrong()  { return accentEdge(); }
inline QColor textOnAccent()  { return accentFg(); }

// ── Signature Multi-Tone Gradient Controls ─────────────────────────────────
inline QColor gradControlStart() {
    const QString tid = id();
    return (tid.startsWith(QLatin1String("archtitan")) || tid == QLatin1String("mocha"))
        ? QColor("#6366F1") // tdl-allow
        : accent().darker(106);
}
inline QColor gradControlEnd() {
    const QString tid = id();
    return (tid.startsWith(QLatin1String("archtitan")) || tid == QLatin1String("mocha"))
        ? QColor("#8B5CF6") // tdl-allow
        : (accent2().isValid() ? accent2() : accent().lighter(114));
}
inline QColor gradSliderStart() {
    const QString tid = id();
    return (tid.startsWith(QLatin1String("archtitan")) || tid == QLatin1String("mocha"))
        ? QColor("#00D2FF") // tdl-allow
        : (teal().isValid() ? teal() : accent2());
}
inline QColor gradSliderEnd() {
    const QString tid = id();
    return (tid.startsWith(QLatin1String("archtitan")) || tid == QLatin1String("mocha"))
        ? QColor("#8B5CF6") // tdl-allow
        : accent();
}
inline QColor onGradControl() {
    const QString tid = id();
    return (tid.startsWith(QLatin1String("archtitan")) || tid == QLatin1String("mocha"))
        ? QColor(0xFF, 0xFF, 0xFF)
        : accentFg();
}

// ── Interaction states ─────────────────────────────────────────────────────
inline QColor stateHover()    { return isDark() ? QColor(0xFF, 0xFF, 0xFF, 22) : QColor(15, 23, 42, 12); } // tdl-allow
inline QColor statePressed()  { return isDark() ? QColor(0xFF, 0xFF, 0xFF, 34) : QColor(15, 23, 42, 22); } // tdl-allow
inline QColor stateSelected() { return accentSoft(); }
inline QColor focusRing()     { return accent(); }
inline int focusRingWidth()   { return 2; }
inline int focusRingOffset()  { return 2; }
inline QColor scrim()         { return QColor(0x00, 0x00, 0x00, 140); }

// ── Typography ─────────────────────────────────────────────────────────────
inline QString fontFamily() { return QStringLiteral("Inter"); }
inline QString monoFamily() { return QStringLiteral("JetBrainsMono Nerd Font"); }
inline int sizeDisplay()   { return 32; }
inline int sizeHeadline()  { return 24; }
inline int sizeTitle()     { return 18; }
inline int sizeSubtitle()  { return 16; }
inline int sizeBody()      { return 14; }
inline int sizeLabel()     { return 12; }
inline int sizeCaption()   { return 11; }
inline double lineHeightTight() { return 1.2; }
inline double lineHeightBody()  { return 1.45; }
inline int weightRegular()  { return 400; }
inline int weightMedium()   { return 500; }
inline int weightSemiBold() { return 600; }
inline int weightBold()     { return 700; }

// ── Radii (desktop-first, not phone squircles) ─────────────────────────────
inline int radiusSm()      { return 6; }
inline int radiusMd()      { return 8; }
inline int radiusLg()      { return 12; }
inline int radiusXl()      { return 14; }
inline int radiusTile()    { return 15; }
inline int radiusBento()   { return 16; }
inline int radiusWindow()  { return 18; }
inline int radiusPanel()   { return 20; }
inline int radiusCard()    { return 12; }
inline int radiusControl() { return 8; }
inline int radiusSlider()  { return 26; }
inline int radiusRound()   { return 999; }
inline int radiusPill()    { return 999; }

// ── Spacing (4-point grid) ─────────────────────────────────────────────────
inline int space1() { return 4; }
inline int space2() { return 8; }
inline int space3() { return 12; }
inline int space4() { return 16; }
inline int space6() { return 24; }
inline int space8() { return 32; }

// ── Motion ─────────────────────────────────────────────────────────────────
inline int durFast()    { return 90; }
inline int durBase()    { return 160; }
inline int durSlow()    { return 240; }
inline int durShimmer() { return 1400; }
// QML `Easing.*` shares QEasingCurve::Type's values.
inline int easingStandard() { return QEasingCurve::OutCubic; }
inline int easingEnter()    { return QEasingCurve::OutCubic; }
inline int easingExit()     { return QEasingCurve::InCubic; }
inline int easingEmphasis() { return QEasingCurve::OutQuart; }
inline double pressScale() { return 0.98; }

// ── Helpers ────────────────────────────────────────────────────────────────
inline QString hex(const QColor &c)  { return c.name(QColor::HexRgb); }
inline QString hexa(const QColor &c) { return c.name(QColor::HexArgb); }
inline QColor alpha(const QColor &c, double a) { return QColor(c.red(), c.green(), c.blue(), int(std::lround(a * 255.0))); }

inline double contrastRatio(const QColor &fg, const QColor &bg)
{
    const auto lin = [](double v) {
        return v <= 0.04045 ? v / 12.92 : std::pow((v + 0.055) / 1.055, 2.4);
    };
    const double a = fg.alphaF();
    const double r = fg.redF() * a + bg.redF() * (1.0 - a);
    const double g = fg.greenF() * a + bg.greenF() * (1.0 - a);
    const double b = fg.blueF() * a + bg.blueF() * (1.0 - a);
    const double l1 = 0.2126 * lin(r) + 0.7152 * lin(g) + 0.0722 * lin(b);
    const double l2 = 0.2126 * lin(bg.redF()) + 0.7152 * lin(bg.greenF()) + 0.0722 * lin(bg.blueF());
    const double lighter = std::max(l1, l2);
    const double darker = std::min(l1, l2);
    return (lighter + 0.05) / (darker + 0.05);
}

// ── Stylesheet token substitution ──────────────────────────────────────────
inline QColor token(const QString &name)
{
    static const QHash<QString, QColor> map = {
        {QStringLiteral("accent"), accent()},
        {QStringLiteral("accent2"), accent2()},
        {QStringLiteral("accentFg"), accentFg()},
        {QStringLiteral("accentLight"), accentLight()},
        {QStringLiteral("accentSoft"), accentSoft()},
        {QStringLiteral("accentSofter"), accentSofter()},
        {QStringLiteral("accentEdge"), accentEdge()},
        {QStringLiteral("accentFill"), accentFill()},
        {QStringLiteral("accentGlow"), accentGlow()},
        {QStringLiteral("accentHover"), accentHover()},
        {QStringLiteral("accentPressed"), accentPressed()},
        {QStringLiteral("gradControlStart"), gradControlStart()},
        {QStringLiteral("gradControlEnd"), gradControlEnd()},
        {QStringLiteral("gradSliderStart"), gradSliderStart()},
        {QStringLiteral("gradSliderEnd"), gradSliderEnd()},
        {QStringLiteral("onGradControl"), onGradControl()},
        {QStringLiteral("crust"), crust()},
        {QStringLiteral("mantle"), mantle()},
        {QStringLiteral("base"), base()},
        {QStringLiteral("surface0"), surface0()},
        {QStringLiteral("surface1"), surface1()},
        {QStringLiteral("surface2"), surface2()},
        {QStringLiteral("surface3"), surface3()},
        {QStringLiteral("bg0"), bg0()},
        {QStringLiteral("bg1"), bg1()},
        {QStringLiteral("bg2"), bg2()},
        {QStringLiteral("bg3"), bg3()},
        {QStringLiteral("bg4"), bg4()},
        {QStringLiteral("bgInset"), bgInset()},
        {QStringLiteral("glass"), glass()},
        {QStringLiteral("glassAlt"), glassAlt()},
        {QStringLiteral("glassCard"), glassCard()},
        {QStringLiteral("bgPanel"), bgPanel()},
        {QStringLiteral("bgPanelTopTint"), bgPanelTopTint()},
        {QStringLiteral("bgCard"), bgCard()},
        {QStringLiteral("bgCardHover"), bgCardHover()},
        {QStringLiteral("bgCardPressed"), bgCardPressed()},
        {QStringLiteral("bgDock"), bgDock()},
        {QStringLiteral("bgTrack"), bgTrack()},
        {QStringLiteral("border"), border()},
        {QStringLiteral("borderSubtle"), borderSubtle()},
        {QStringLiteral("borderHover"), borderHover()},
        {QStringLiteral("borderStrong"), borderStrong()},
        {QStringLiteral("borderPanel"), borderPanel()},
        {QStringLiteral("borderTopSpec"), borderTopSpec()},
        {QStringLiteral("borderCard"), borderCard()},
        {QStringLiteral("borderActive"), borderActive()},
        {QStringLiteral("divider"), divider()},
        {QStringLiteral("stateHover"), stateHover()},
        {QStringLiteral("statePressed"), statePressed()},
        {QStringLiteral("stateSelected"), stateSelected()},
        {QStringLiteral("focusRing"), focusRing()},
        {QStringLiteral("scrim"), scrim()},
        {QStringLiteral("textHigh"), textHigh()},
        {QStringLiteral("textMid"), textMid()},
        {QStringLiteral("textLow"), textLow()},
        {QStringLiteral("textOnAccent"), textOnAccent()},
        {QStringLiteral("success"), success()},
        {QStringLiteral("warning"), warning()},
        {QStringLiteral("danger"), danger()},
        {QStringLiteral("dangerFill"), dangerFill()},
        {QStringLiteral("dangerRim"), dangerRim()},
        {QStringLiteral("dangerHover"), dangerHover()},
        {QStringLiteral("dangerPressed"), dangerPressed()},
        {QStringLiteral("info"), info()},
        {QStringLiteral("teal"), teal()},
        {QStringLiteral("peach"), peach()},
        {QStringLiteral("mauve"), mauve()},
        {QStringLiteral("pink"), pink()},
    };
    return map.value(name);
}

inline QString qss(const QString &css)
{
    static const QRegularExpression re(QStringLiteral("@([A-Za-z][A-Za-z0-9_]*)"));
    QString out;
    out.reserve(css.size());

    qsizetype last = 0;
    auto it = re.globalMatch(css);
    while (it.hasNext()) {
        const QRegularExpressionMatch m = it.next();
        const QString name = m.captured(1);

        QString value;
        if (name.endsWith(QStringLiteral("RGB"))) {
            const QColor c = token(name.chopped(3));
            if (c.isValid())
                value = QStringLiteral("%1, %2, %3").arg(c.red()).arg(c.green()).arg(c.blue());
        } else {
            const QColor c = token(name);
            if (c.isValid())
                value = c.alpha() == 255 ? hex(c) : hexa(c);
        }

        if (value.isEmpty())
            continue; // leave the unknown placeholder in place

        out += css.mid(last, m.capturedStart() - last);
        out += value;
        last = m.capturedEnd();
    }
    out += css.mid(last);
    return out;
}

} // namespace TitanPalette
