import QtQuick
import QtQuick.Window
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import QtQuick.Effects
import ArchTitan.TitanUI
import "components"
import "qrc:/ui"

/**
 * titan-sysmon — ArchTitan Liquid Glass System Monitor Sidebar.
 *
 * Pinned header + unified 3-ring hero gauge bar + animated 3-tab segmented
 * workspace (Overview / Hardware / THM) with live Liquid Glass transparency
 * reacting to AppearanceSettings.glassmorphism and TitanTheme.glassOpacity.
 */
Window {
    id: root

    width: 450
    height: 1080

    flags: Qt.FramelessWindowHint
    color: "transparent"
    visible: false
    title: "titan-sysmon"

    property bool panelOpen: false
    property int  activeTab: 0   // 0 = Overview, 1 = Hardware, 2 = THM

    onPanelOpenChanged: {
        if (typeof sysmon !== "undefined" && sysmon)
            sysmon.setPanelVisible(panelOpen);
    }

    // Live Liquid Glass state synced with ArchTitan Settings + Quick Settings slider
    readonly property bool liquidGlass: (typeof AppearanceSettings !== "undefined" && AppearanceSettings && AppearanceSettings.glassmorphism !== undefined)
                                        ? AppearanceSettings.glassmorphism
                                        : true
    readonly property real glassAlpha: liquidGlass
                                       ? Math.max(0.36, Math.min(0.88, TitanTheme.glassOpacity * 1.15))
                                       : 0.96

    function openPanel() {
        closeTimer.stop();
        panelOpen = true;
        root.visible = true;
        root.requestActivate();
    }
    function closePanel() {
        panelOpen = false;
        closeTimer.start();
    }
    function togglePanel() {
        if (panelOpen) closePanel();
        else openPanel();
    }

    function tempColor(t) {
        if (t >= 80) return TitanTheme.danger;
        if (t >= 50) return TitanTheme.warning;
        return TitanTheme.success;
    }
    function loadColor(pct) {
        if (pct >= 85) return TitanTheme.danger;
        if (pct >= 65) return TitanTheme.warning;
        return TitanTheme.accent;
    }
    function pressureColor(p) {
        var s = (p || "").toString().toUpperCase();
        if (s.indexOf("CRIT") >= 0 || s.indexOf("HIGH") >= 0) return TitanTheme.danger;
        if (s.indexOf("ELEV") >= 0 || s.indexOf("MOD") >= 0) return TitanTheme.warning;
        return TitanTheme.success;
    }

    Timer {
        id: closeTimer
        interval: 240
        onTriggered: if (!root.panelOpen) root.visible = false
    }

    // Keyboard navigation: Esc closes, 1/2/3 or Left/Right switch tabs
    Item {
        anchors.fill: parent
        focus: true
        Keys.onEscapePressed: root.closePanel()
        Keys.onPressed: function(event) {
            if (event.key === Qt.Key_1) { root.activeTab = 0; event.accepted = true; }
            else if (event.key === Qt.Key_2) { root.activeTab = 1; event.accepted = true; }
            else if (event.key === Qt.Key_3) { root.activeTab = 2; event.accepted = true; }
            else if (event.key === Qt.Key_Left) { root.activeTab = (root.activeTab + 2) % 3; event.accepted = true; }
            else if (event.key === Qt.Key_Right) { root.activeTab = (root.activeTab + 1) % 3; event.accepted = true; }
        }
    }

    // ── Slide-In Drawer Container ────────────────────────────────────────────
    Item {
        id: container
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: parent.width - 12
        x: root.panelOpen ? 6 : -(width + 16)
        opacity: root.panelOpen ? 1.0 : 0.0

        Behavior on x { NumberAnimation { duration: TitanTheme.durSlow; easing.type: TitanTheme.easingEmphasis } }
        Behavior on opacity { NumberAnimation { duration: TitanTheme.durBase; easing.type: TitanTheme.easingStandard } }

        // Solid-mode drop shadow host (disabled in Liquid Glass so Hyprland ignore_alpha blur stays razor-clean)
        Rectangle {
            anchors.fill: parent
            radius: 20
            visible: !root.liquidGlass
            color: TitanTheme.isDark
                   ? TitanTheme.alphaColor(TitanTheme.crust, 0.96)
                   : TitanTheme.alphaColor(TitanTheme.surface0, 0.98)

            layer.enabled: visible
            layer.effect: MultiEffect {
                shadowEnabled: true
                shadowColor: TitanTheme.scrim
                shadowBlur: 0.9
                shadowVerticalOffset: 10
                shadowHorizontalOffset: 4
                autoPaddingEnabled: true
            }
        }

        // ── Main Liquid Glass / Obsidian Panel Shell ─────────────────────────
        Rectangle {
            id: glassCard
            anchors.fill: parent
            radius: 20
            clip: true
            color: "transparent"

            // 1. Translucent vertical obsidian tint gradient
            Rectangle {
                anchors.fill: parent
                radius: glassCard.radius
                gradient: Gradient {
                    GradientStop {
                        position: 0.0
                        color: TitanTheme.isDark
                               ? TitanTheme.alphaColor(TitanTheme.mantle, root.liquidGlass ? Math.max(0.32, root.glassAlpha * 0.88) : 0.95)
                               : TitanTheme.alphaColor(TitanTheme.surface0, root.liquidGlass ? Math.max(0.46, root.glassAlpha * 0.94) : 0.98)
                    }
                    GradientStop {
                        position: 1.0
                        color: TitanTheme.isDark
                               ? TitanTheme.alphaColor(TitanTheme.crust, root.liquidGlass ? Math.min(0.92, root.glassAlpha * 1.14) : 0.97)
                               : TitanTheme.alphaColor(TitanTheme.base, root.liquidGlass ? Math.min(0.94, root.glassAlpha * 1.08) : 0.98)
                    }
                }
            }

            // 2. Pure linear optical top-down glass sheen (zero hard-cut ovals)
            Rectangle {
                anchors.fill: parent
                radius: glassCard.radius
                visible: root.liquidGlass
                gradient: Gradient {
                    GradientStop { position: 0.0; color: TitanTheme.alphaColor(TitanTheme.textHigh, TitanTheme.isDark ? 0.08 : 0.34) }
                    GradientStop { position: 0.18; color: TitanTheme.alphaColor(TitanTheme.textHigh, TitanTheme.isDark ? 0.02 : 0.08) }
                    GradientStop { position: 1.0; color: "transparent" }
                }
            }

            // 3. Subtle physical film grain
            Image {
                anchors.fill: parent
                anchors.margins: 12
                source: "qrc:/assets/noise.png"
                fillMode: Image.Tile
                opacity: root.liquidGlass ? 0.022 : 0.0
                visible: root.liquidGlass && status === Image.Ready
            }

            // 4. Outer Fresnel glass contour
            Rectangle {
                anchors.fill: parent
                radius: glassCard.radius
                color: "transparent"
                border.width: 1
                border.color: root.liquidGlass
                              ? (TitanTheme.isDark
                                 ? TitanTheme.alphaColor(TitanTheme.textHigh, 0.20)
                                 : TitanTheme.alphaColor(TitanTheme.textHigh, 0.65))
                              : (TitanTheme.isDark
                                 ? TitanTheme.alphaColor(TitanTheme.textHigh, 0.12)
                                 : TitanTheme.borderStrong)
                z: 20
            }

            // 5. Inner glass thickness bevel
            Rectangle {
                anchors.fill: parent
                anchors.margins: 1
                radius: glassCard.radius - 1
                visible: root.liquidGlass
                color: "transparent"
                border.width: 1
                border.color: TitanTheme.isDark
                              ? TitanTheme.alphaColor(TitanTheme.crust, 0.42)
                              : TitanTheme.alphaColor(TitanTheme.border, 0.30)
                z: 19
            }

            // 6. Top specular edge highlight
            Rectangle {
                anchors.top: parent.top
                anchors.topMargin: 1
                anchors.horizontalCenter: parent.horizontalCenter
                width: parent.width - glassCard.radius * 2
                height: 1
                z: 21
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0.0; color: "transparent" }
                    GradientStop { position: 0.5; color: TitanTheme.alphaColor(TitanTheme.textHigh, root.liquidGlass ? 0.34 : 0.16) }
                    GradientStop { position: 1.0; color: "transparent" }
                }
            }

            // ═════════════════════════════════════════════════════════════════
            //  PINNED TOP SECTION (Header + Hero Ring Strip + Segmented Tabs)
            // ═════════════════════════════════════════════════════════════════
            ColumnLayout {
                id: pinnedTop
                anchors {
                    top: parent.top
                    left: parent.left
                    right: parent.right
                    topMargin: 16
                    leftMargin: 14
                    rightMargin: 14
                }
                spacing: 12

                // ── 1. Compact Header ────────────────────────────────────────
                RowLayout {
                    Layout.fillWidth: true
                    spacing: 10

                    // Live pulse dot
                    Rectangle {
                        width: 8; height: 8; radius: 4
                        color: TitanTheme.success
                        Layout.alignment: Qt.AlignVCenter
                        SequentialAnimation on opacity {
                            running: root.panelOpen
                            loops: Animation.Infinite
                            NumberAnimation { to: 0.30; duration: 1000; easing.type: Easing.InOutSine }
                            NumberAnimation { to: 1.0;  duration: 1000; easing.type: Easing.InOutSine }
                        }
                    }

                    ColumnLayout {
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                        spacing: 1

                        Text {
                            text: "System Monitor"
                            color: TitanTheme.textHigh
                            font.family: TitanTheme.fontFamily
                            font.pixelSize: 16
                            font.weight: TitanTheme.weightBold
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }

                        Text {
                            text: (sysmon.cpuModel || "ArchTitan")
                                  + (sysmon.uptimeText !== "" ? (" · up " + sysmon.uptimeText) : "")
                            color: TitanTheme.textMid
                            font.family: TitanTheme.fontFamily
                            font.pixelSize: 10
                            elide: Text.ElideRight
                            Layout.fillWidth: true
                        }
                    }

                    // Live Power Profile Chip (power-profiles-daemon D-Bus; falls back to THM governor)
                    Rectangle {
                        readonly property string badgeText: sysmon.powerProfile !== ""
                                                            ? sysmon.powerProfile
                                                            : (sysmon.thmAvailable ? sysmon.thmGovernor : "")
                        readonly property color badgeAccent: {
                            var p = badgeText.toLowerCase();
                            if (p.indexOf("perf") >= 0)  return TitanTheme.danger;
                            if (p.indexOf("saver") >= 0) return TitanTheme.success;
                            return TitanTheme.accent;
                        }
                        visible: badgeText !== ""
                        Layout.alignment: Qt.AlignVCenter
                        implicitWidth: govText.implicitWidth + 14
                        implicitHeight: 22
                        radius: 11
                        color: TitanTheme.alphaColor(badgeAccent, 0.16)
                        border.width: 1
                        border.color: TitanTheme.alphaColor(badgeAccent, 0.38)

                        Text {
                            id: govText
                            anchors.centerIn: parent
                            text: parent.badgeText.toUpperCase()
                            color: parent.badgeAccent
                            font.family: TitanTheme.monoFamily
                            font.pixelSize: 9
                            font.weight: TitanTheme.weightSemiBold
                            font.letterSpacing: 0.5
                        }

                        MouseArea {
                            anchors.fill: parent
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.activeTab = 2
                        }
                    }

                    // Close Button
                    Rectangle {
                        Layout.alignment: Qt.AlignVCenter
                        width: 26; height: 26; radius: 13
                        color: closeArea.containsMouse
                               ? TitanTheme.alphaColor(TitanTheme.textHigh, 0.12)
                               : TitanTheme.alphaColor(TitanTheme.textHigh, 0.05)
                        border.width: 1
                        border.color: closeArea.containsMouse
                                      ? TitanTheme.alphaColor(TitanTheme.textHigh, 0.22)
                                      : TitanTheme.alphaColor(TitanTheme.textHigh, 0.08)

                        TitanIcon {
                            anchors.centerIn: parent
                            glyph: "\uf00d"
                            size: 11
                            color: closeArea.containsMouse ? TitanTheme.textHigh : TitanTheme.textMid
                        }
                        MouseArea {
                            id: closeArea
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: root.closePanel()
                        }
                    }
                }

                // ── 2. Unified 3-Ring Hero Telemetry Strip ───────────────────
                Rectangle {
                    Layout.fillWidth: true
                    implicitHeight: 112
                    radius: 14
                    color: root.liquidGlass
                           ? (TitanTheme.isDark
                              ? TitanTheme.alphaColor(TitanTheme.crust, Math.max(0.24, root.glassAlpha * 0.52))
                              : TitanTheme.alphaColor(TitanTheme.base, Math.max(0.32, root.glassAlpha * 0.55)))
                           : (TitanTheme.isDark
                              ? TitanTheme.alphaColor(TitanTheme.surface0, 0.72)
                              : TitanTheme.alphaColor(TitanTheme.base, 0.92))
                    border.width: 1
                    border.color: TitanTheme.alphaColor(TitanTheme.textHigh, root.liquidGlass ? (TitanTheme.isDark ? 0.10 : 0.24) : 0.08)

                    RowLayout {
                        anchors.fill: parent
                        anchors.leftMargin: 6
                        anchors.rightMargin: 6
                        spacing: 0

                        // CPU Ring
                        Item {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            GaugeRing {
                                anchors.centerIn: parent
                                width: 84; height: 84
                                value: sysmon.cpuUsage / 100.0
                                display: Math.round(sysmon.cpuUsage) + "%"
                                caption: "CPU"
                                ringColor: root.loadColor(sysmon.cpuUsage)
                            }
                        }

                        Rectangle {
                            width: 1
                            Layout.fillHeight: true
                            Layout.topMargin: 22
                            Layout.bottomMargin: 22
                            color: TitanTheme.alphaColor(TitanTheme.textHigh, 0.08)
                        }

                        // MEM Ring
                        Item {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            GaugeRing {
                                anchors.centerIn: parent
                                width: 84; height: 84
                                value: sysmon.ramUsedPct / 100.0
                                display: Math.round(sysmon.ramUsedPct) + "%"
                                caption: "MEM"
                                ringColor: sysmon.ramUsedPct >= 90 ? TitanTheme.danger
                                         : sysmon.ramUsedPct >= 75 ? TitanTheme.warning
                                         : TitanTheme.teal
                            }
                        }

                        Rectangle {
                            width: 1
                            Layout.fillHeight: true
                            Layout.topMargin: 22
                            Layout.bottomMargin: 22
                            color: TitanTheme.alphaColor(TitanTheme.textHigh, 0.08)
                        }

                        // TEMP Ring
                        Item {
                            Layout.fillWidth: true
                            Layout.fillHeight: true
                            GaugeRing {
                                anchors.centerIn: parent
                                width: 84; height: 84
                                value: sysmon.hasAnyTemp ? Math.min(1, sysmon.highestTemp / 100.0) : 0
                                display: sysmon.hasAnyTemp ? (Math.round(sysmon.highestTemp) + "°") : "—"
                                caption: "TEMP"
                                ringColor: sysmon.hasAnyTemp ? root.tempColor(sysmon.highestTemp) : TitanTheme.textLow
                            }
                        }
                    }
                }

                // ── 3. Animated 3-Tab Glass Segmented Control ────────────────
                Rectangle {
                    id: tabBar
                    Layout.fillWidth: true
                    implicitHeight: 34
                    radius: 10
                    color: TitanTheme.alphaColor(TitanTheme.crust, TitanTheme.isDark ? 0.36 : 0.08)
                    border.width: 1
                    border.color: TitanTheme.alphaColor(TitanTheme.textHigh, TitanTheme.isDark ? 0.08 : 0.14)

                    readonly property real segW: (width - 6) / 3

                    // Sliding active pill
                    Rectangle {
                        id: tabIndicator
                        y: 3
                        x: 3 + root.activeTab * tabBar.segW
                        width: tabBar.segW
                        height: parent.height - 6
                        radius: 7
                        color: TitanTheme.isDark
                               ? TitanTheme.alphaColor(TitanTheme.textHigh, 0.12)
                               : TitanTheme.alphaColor(TitanTheme.surface0, 0.92)
                        border.width: 1
                        border.color: TitanTheme.alphaColor(TitanTheme.textHigh, TitanTheme.isDark ? 0.14 : 0.25)

                        Behavior on x {
                            NumberAnimation { duration: 170; easing.type: TitanTheme.easingEmphasis }
                        }
                    }

                    Row {
                        anchors.fill: parent
                        anchors.margins: 3

                        Repeater {
                            model: [
                                { label: "Overview" },
                                { label: "Hardware" },
                                { label: sysmon.thmAvailable ? ("THM · " + sysmon.thmWorkloadCount) : "THM" }
                            ]
                            delegate: Item {
                                width: tabBar.segW
                                height: parent.height

                                Text {
                                    anchors.centerIn: parent
                                    text: modelData.label
                                    color: root.activeTab === index ? TitanTheme.textHigh : TitanTheme.textMid
                                    font.family: TitanTheme.fontFamily
                                    font.pixelSize: 11
                                    font.weight: root.activeTab === index ? TitanTheme.weightSemiBold : TitanTheme.weightMedium
                                }

                                MouseArea {
                                    anchors.fill: parent
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: root.activeTab = index
                                }
                            }
                        }
                    }
                }
            }

            // ═════════════════════════════════════════════════════════════════
            //  SCROLLING TAB CONTENT AREA
            // ═════════════════════════════════════════════════════════════════
            Flickable {
                id: flick
                anchors {
                    top: pinnedTop.bottom
                    left: parent.left
                    right: parent.right
                    bottom: parent.bottom
                    topMargin: 10
                }
                contentWidth: width
                contentHeight: tabStack.implicitHeight + 22
                clip: true
                boundsBehavior: Flickable.StopAtBounds

                QQC2.ScrollBar.vertical: QQC2.ScrollBar {
                    policy: QQC2.ScrollBar.AsNeeded
                    width: 4
                    contentItem: Rectangle {
                        implicitWidth: 3
                        radius: 2
                        color: TitanTheme.alphaColor(TitanTheme.textMid, 0.32)
                    }
                    background: Item {}
                }

                ColumnLayout {
                    id: tabStack
                    x: 14
                    y: 2
                    width: flick.width - 28
                    spacing: 10

                    // ╔═══════════════════════════════════════════════════════╗
                    // ║  TAB 0: OVERVIEW (CPU, Memory, Storage+Net, THM Bar)  ║
                    // ╚═══════════════════════════════════════════════════════╝
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 10
                        visible: root.activeTab === 0

                        // ── Processor Live Card ──────────────────────────────
                        Section {
                            title: "Processor"
                            glyph: "\uf2db"
                            accentColor: root.loadColor(sysmon.cpuUsage)
                            liquidGlass: root.liquidGlass
                            glassAlpha: root.glassAlpha
                            subtitle: {
                                if (sysmon.cpuFreqMhz > 0 && sysmon.cpuMaxFreqMhz > 0) {
                                    return (sysmon.cpuFreqMhz / 1000).toFixed(2) + " / "
                                           + (sysmon.cpuMaxFreqMhz / 1000).toFixed(2) + " GHz · "
                                           + sysmon.cpuCores + "T";
                                }
                                if (sysmon.cpuFreqMhz > 0) {
                                    return (sysmon.cpuFreqMhz / 1000).toFixed(2) + " GHz · " + sysmon.cpuCores + "T";
                                }
                                return sysmon.cpuCores + " threads";
                            }

                            Sparkline {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 54
                                points: sysmon.cpuHistory
                                lineColor: root.loadColor(sysmon.cpuUsage)
                            }

                            // Heat-colored per-core equalizer
                            ColumnLayout {
                                Layout.fillWidth: true
                                spacing: 5

                                RowLayout {
                                    Layout.fillWidth: true
                                    Text {
                                        text: "Threads"
                                        color: TitanTheme.textLow
                                        font.family: TitanTheme.fontFamily
                                        font.pixelSize: 10
                                        font.weight: TitanTheme.weightMedium
                                    }
                                    Item { Layout.fillWidth: true }
                                    Text {
                                        text: "Load " + (sysmon.loadAvg || "—")
                                        color: TitanTheme.textMid
                                        font.family: TitanTheme.monoFamily
                                        font.pixelSize: 10
                                    }
                                }

                                Row {
                                    id: coreRow
                                    Layout.fillWidth: true
                                    height: 28
                                    spacing: 3
                                    readonly property int n: sysmon.cpuCoreUsage.length

                                    Repeater {
                                        model: sysmon.cpuCoreUsage
                                        delegate: Item {
                                            width: coreRow.n > 0
                                                   ? (coreRow.width - (coreRow.n - 1) * coreRow.spacing) / coreRow.n
                                                   : 0
                                            height: coreRow.height

                                            Rectangle {
                                                anchors.fill: parent
                                                radius: 3
                                                color: TitanTheme.alphaColor(TitanTheme.textHigh, TitanTheme.isDark ? 0.07 : 0.08)
                                            }
                                            Rectangle {
                                                anchors.bottom: parent.bottom
                                                width: parent.width
                                                radius: 3
                                                color: root.loadColor(modelData)
                                                height: Math.max(3, Math.min(1, modelData / 100.0) * parent.height)
                                                Behavior on height { NumberAnimation { duration: TitanTheme.durBase } }
                                                Behavior on color { ColorAnimation { duration: TitanTheme.durFast } }
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        // ── Memory & PSI Card ────────────────────────────────
                        Section {
                            title: "Memory"
                            glyph: "\uf538"
                            accentColor: TitanTheme.teal
                            liquidGlass: root.liquidGlass
                            glassAlpha: root.glassAlpha
                            subtitle: sysmon.ramUsedGb.toFixed(1) + " / " + sysmon.ramTotalGb.toFixed(1) + " GB"

                            Sparkline {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 46
                                points: sysmon.ramHistory
                                lineColor: sysmon.ramUsedPct >= 90 ? TitanTheme.danger
                                         : sysmon.ramUsedPct >= 75 ? TitanTheme.warning
                                         : TitanTheme.teal
                            }

                            MeterRow {
                                Layout.fillWidth: true
                                visible: sysmon.hasSwap
                                label: "Swap"
                                valueText: sysmon.swapUsedGb.toFixed(1) + " / " + sysmon.swapTotalGb.toFixed(1) + " GB"
                                pct: sysmon.swapUsedPct
                                barColor: TitanTheme.mauve
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8
                                Text {
                                    text: "Pressure"
                                    color: TitanTheme.textLow
                                    font.family: TitanTheme.fontFamily
                                    font.pixelSize: 10
                                }
                                Rectangle {
                                    implicitWidth: memPresLbl.implicitWidth + 12
                                    implicitHeight: 19
                                    radius: 6
                                    color: TitanTheme.alphaColor(root.pressureColor(sysmon.pressureLevel), 0.16)
                                    border.width: 1
                                    border.color: TitanTheme.alphaColor(root.pressureColor(sysmon.pressureLevel), 0.36)
                                    Text {
                                        id: memPresLbl
                                        anchors.centerIn: parent
                                        text: (sysmon.pressureLevel || "NORMAL").toString()
                                        color: root.pressureColor(sysmon.pressureLevel)
                                        font.family: TitanTheme.monoFamily
                                        font.pixelSize: 9
                                        font.weight: TitanTheme.weightSemiBold
                                    }
                                }
                                Item { Layout.fillWidth: true }
                                Text {
                                    text: "PSI " + sysmon.memPressure.toFixed(1) + "%"
                                    color: TitanTheme.textMid
                                    font.family: TitanTheme.monoFamily
                                    font.pixelSize: 10
                                }
                            }
                        }

                        // ── 2-Column Compact Bento: Storage + Network ────────
                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 10

                            // Storage Mini Card
                            Section {
                                Layout.fillWidth: true
                                Layout.preferredWidth: 1
                                title: "Disk"
                                glyph: "\uf0a0"
                                accentColor: TitanTheme.success
                                liquidGlass: root.liquidGlass
                                glassAlpha: root.glassAlpha
                                subtitle: Math.round(sysmon.diskUsedPct) + "%"

                                TitanProgress {
                                    Layout.fillWidth: true
                                    implicitHeight: 5
                                    value: Math.max(0, Math.min(1, sysmon.diskUsedPct / 100.0))
                                    fillColor: sysmon.diskUsedPct >= 90 ? TitanTheme.danger
                                             : sysmon.diskUsedPct >= 75 ? TitanTheme.warning
                                             : TitanTheme.success
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: sysmon.diskFreeGb.toFixed(0) + " GB free"
                                    color: TitanTheme.textHigh
                                    font.family: TitanTheme.monoFamily
                                    font.pixelSize: 11
                                    font.weight: TitanTheme.weightSemiBold
                                }

                                Text {
                                    Layout.fillWidth: true
                                    text: "R " + sysmon.diskReadMbs.toFixed(1) + " · W " + sysmon.diskWriteMbs.toFixed(1)
                                    color: TitanTheme.textLow
                                    font.family: TitanTheme.monoFamily
                                    font.pixelSize: 10
                                    elide: Text.ElideRight
                                }
                            }

                            // Network Mini Card
                            Section {
                                Layout.fillWidth: true
                                Layout.preferredWidth: 1
                                title: "Network"
                                glyph: "\uf1eb"
                                accentColor: TitanTheme.info
                                liquidGlass: root.liquidGlass
                                glassAlpha: root.glassAlpha
                                subtitle: sysmon.netInterface !== "" ? sysmon.netInterface : "net"

                                Sparkline {
                                    Layout.fillWidth: true
                                    Layout.preferredHeight: 22
                                    points: sysmon.netHistory
                                    lineColor: TitanTheme.info
                                    showGrid: false
                                }

                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 4
                                    Text {
                                        text: "↓"
                                        color: TitanTheme.info
                                        font.family: TitanTheme.monoFamily
                                        font.pixelSize: 11
                                        font.weight: TitanTheme.weightBold
                                    }
                                    Text {
                                        text: sysmon.netDownText
                                        color: TitanTheme.textHigh
                                        font.family: TitanTheme.monoFamily
                                        font.pixelSize: 10
                                        font.weight: TitanTheme.weightSemiBold
                                        Layout.fillWidth: true
                                        elide: Text.ElideRight
                                    }
                                    Text {
                                        text: "↑"
                                        color: TitanTheme.peach
                                        font.family: TitanTheme.monoFamily
                                        font.pixelSize: 11
                                        font.weight: TitanTheme.weightBold
                                    }
                                    Text {
                                        text: sysmon.netUpText
                                        color: TitanTheme.textMid
                                        font.family: TitanTheme.monoFamily
                                        font.pixelSize: 10
                                        elide: Text.ElideRight
                                    }
                                }
                            }
                        }

                        // ── Compact THM Pulse Summary Strip (Click -> THM Tab) ─
                        Section {
                            title: "Titan Hardware Manager"
                            glyph: "\uf0e7"
                            accentColor: sysmon.thmAvailable ? TitanTheme.accent : TitanTheme.textLow
                            liquidGlass: root.liquidGlass
                            glassAlpha: root.glassAlpha
                            subtitle: sysmon.thmAvailable ? (sysmon.thmActiveWorkloads + " active ›") : "offline"

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 6
                                visible: sysmon.thmAvailable

                                Repeater {
                                    model: [
                                        { k: "MEM", v: sysmon.thmPressure || "NORMAL" },
                                        { k: "CPU", v: sysmon.thmCpuPressure || "NORMAL" },
                                        { k: "I/O", v: sysmon.thmIoPressure || "NORMAL" }
                                    ]
                                    delegate: Rectangle {
                                        Layout.fillWidth: true
                                        Layout.preferredWidth: 1
                                        implicitHeight: 26
                                        radius: 8
                                        color: TitanTheme.alphaColor(root.pressureColor(modelData.v), 0.14)
                                        border.width: 1
                                        border.color: TitanTheme.alphaColor(root.pressureColor(modelData.v), 0.32)

                                        Row {
                                            anchors.centerIn: parent
                                            spacing: 5
                                            Text {
                                                text: modelData.k
                                                color: TitanTheme.textMid
                                                font.family: TitanTheme.monoFamily
                                                font.pixelSize: 9
                                                font.weight: TitanTheme.weightSemiBold
                                            }
                                            Text {
                                                text: modelData.v
                                                color: root.pressureColor(modelData.v)
                                                font.family: TitanTheme.monoFamily
                                                font.pixelSize: 9
                                                font.weight: TitanTheme.weightBold
                                            }
                                        }
                                    }
                                }
                            }

                            Text {
                                visible: !sysmon.thmAvailable
                                text: "titan-hwm.service inactive · Click to inspect"
                                color: TitanTheme.textLow
                                font.family: TitanTheme.fontFamily
                                font.pixelSize: 11
                            }

                            MouseArea {
                                anchors.fill: parent
                                cursorShape: Qt.PointingHandCursor
                                onClicked: root.activeTab = 2
                            }
                        }
                    }

                    // ╔═══════════════════════════════════════════════════════╗
                    // ║  TAB 1: HARDWARE (GPU, Thermals, Storage, Network)    ║
                    // ╚═══════════════════════════════════════════════════════╝
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 10
                        visible: root.activeTab === 1

                        // ── Graphics (GPU) ───────────────────────────────────
                        Section {
                            title: "Graphics"
                            glyph: "\uf1b3"
                            accentColor: TitanTheme.info
                            liquidGlass: root.liquidGlass
                            glassAlpha: root.glassAlpha
                            subtitle: gpuModel.count > 0
                                      ? (gpuModel.count + (gpuModel.count === 1 ? " GPU" : " GPUs"))
                                      : "No telemetry"

                            Text {
                                visible: gpuModel.count === 0
                                text: "No active GPU utilization or DRM sensors detected."
                                color: TitanTheme.textLow
                                font.family: TitanTheme.fontFamily
                                font.pixelSize: 11
                                wrapMode: Text.WordWrap
                                Layout.fillWidth: true
                            }

                            Repeater {
                                model: gpuModel
                                delegate: ColumnLayout {
                                    Layout.fillWidth: true
                                    Layout.minimumWidth: 0
                                    spacing: 8

                                    RowLayout {
                                        Layout.fillWidth: true
                                        Text {
                                            text: model.name
                                            color: TitanTheme.textHigh
                                            font.family: TitanTheme.fontFamily
                                            font.pixelSize: 12
                                            font.weight: TitanTheme.weightSemiBold
                                            elide: Text.ElideRight
                                            Layout.fillWidth: true
                                        }
                                        Text {
                                            visible: model.hasTemp
                                            text: model.temp + "°C"
                                            color: root.tempColor(model.temp)
                                            font.family: TitanTheme.monoFamily
                                            font.pixelSize: 11
                                            font.weight: TitanTheme.weightSemiBold
                                        }
                                        Rectangle {
                                            implicitWidth: vendTxt.implicitWidth + 10
                                            implicitHeight: 18
                                            radius: 5
                                            color: TitanTheme.alphaColor(TitanTheme.info, 0.14)
                                            Text {
                                                id: vendTxt
                                                anchors.centerIn: parent
                                                text: model.vendor
                                                color: TitanTheme.info
                                                font.family: TitanTheme.monoFamily
                                                font.pixelSize: 9
                                                font.weight: TitanTheme.weightSemiBold
                                            }
                                        }
                                    }

                                    MeterRow {
                                        Layout.fillWidth: true
                                        label: "Core Load"
                                        valueText: model.util.toFixed(0) + "%"
                                        pct: model.util
                                        barColor: model.util >= 90 ? TitanTheme.danger : TitanTheme.info
                                    }

                                    MeterRow {
                                        Layout.fillWidth: true
                                        visible: model.hasMem
                                        label: "VRAM"
                                        valueText: model.memUsed + " / " + model.memTotal + " MB"
                                        pct: model.memPct
                                        barColor: TitanTheme.teal
                                    }

                                    Rectangle {
                                        Layout.fillWidth: true
                                        visible: index < gpuModel.count - 1
                                        height: 1
                                        color: TitanTheme.alphaColor(TitanTheme.textHigh, 0.08)
                                    }
                                }
                            }
                        }

                        // ── Thermals & Cooling ───────────────────────────────
                        Section {
                            title: "Thermals & Cooling"
                            glyph: "\uf2c9"
                            accentColor: sysmon.hasAnyTemp ? root.tempColor(sysmon.highestTemp) : TitanTheme.textMid
                            liquidGlass: root.liquidGlass
                            glassAlpha: root.glassAlpha
                            subtitle: sysmon.hasAnyTemp ? sysmon.tempStatus : "—"

                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 10

                                Repeater {
                                    model: [
                                        { label: "CPU Package", has: sysmon.hasCpuTemp, value: sysmon.cpuTemp },
                                        { label: "GPU Die",     has: sysmon.hasGpuTemp, value: sysmon.gpuTemp }
                                    ]
                                    delegate: Rectangle {
                                        Layout.fillWidth: true
                                        Layout.preferredWidth: 1
                                        implicitHeight: 62
                                        radius: 10
                                        color: TitanTheme.alphaColor(TitanTheme.crust, TitanTheme.isDark ? 0.34 : 0.06)
                                        border.width: 1
                                        border.color: TitanTheme.alphaColor(TitanTheme.textHigh, 0.08)

                                        ColumnLayout {
                                            anchors.centerIn: parent
                                            spacing: 2
                                            Text {
                                                Layout.alignment: Qt.AlignHCenter
                                                text: modelData.has ? (Math.round(modelData.value) + "°C") : "—"
                                                color: modelData.has ? root.tempColor(modelData.value) : TitanTheme.textLow
                                                font.family: TitanTheme.monoFamily
                                                font.pixelSize: 20
                                                font.weight: TitanTheme.weightBold
                                            }
                                            Text {
                                                Layout.alignment: Qt.AlignHCenter
                                                text: modelData.label
                                                color: TitanTheme.textMid
                                                font.family: TitanTheme.fontFamily
                                                font.pixelSize: 10
                                            }
                                        }
                                    }
                                }
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                visible: sysmon.hasFan
                                Text {
                                    text: "Cooling Fan"
                                    color: TitanTheme.textMid
                                    font.family: TitanTheme.fontFamily
                                    font.pixelSize: 11
                                }
                                Item { Layout.fillWidth: true }
                                Text {
                                    text: sysmon.fanRpm + " RPM"
                                    color: TitanTheme.textHigh
                                    font.family: TitanTheme.monoFamily
                                    font.pixelSize: 11
                                    font.weight: TitanTheme.weightSemiBold
                                }
                            }

                            Sparkline {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 48
                                points: sysmon.tempHistory
                                lineColor: root.tempColor(sysmon.highestTemp)
                                minValue: 0.0
                                maxValue: 1.0
                            }
                        }

                        // ── Storage Full Detail ──────────────────────────────
                        Section {
                            title: "Storage"
                            glyph: "\uf0a0"
                            accentColor: TitanTheme.success
                            liquidGlass: root.liquidGlass
                            glassAlpha: root.glassAlpha
                            subtitle: sysmon.diskName !== "" ? sysmon.diskName : "/"

                            MeterRow {
                                Layout.fillWidth: true
                                label: "Root Filesystem"
                                valueText: sysmon.diskUsedGb.toFixed(1) + " / " + sysmon.diskTotalGb.toFixed(1) + " GB"
                                pct: sysmon.diskUsedPct
                                barColor: sysmon.diskUsedPct >= 90 ? TitanTheme.danger
                                        : sysmon.diskUsedPct >= 75 ? TitanTheme.warning
                                        : TitanTheme.success
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                Text {
                                    text: "Available " + sysmon.diskFreeGb.toFixed(1) + " GB"
                                    color: TitanTheme.textMid
                                    font.family: TitanTheme.monoFamily
                                    font.pixelSize: 10
                                }
                                Item { Layout.fillWidth: true }
                                Text {
                                    text: "R " + sysmon.diskReadMbs.toFixed(1) + "  W " + sysmon.diskWriteMbs.toFixed(1) + " MB/s"
                                    color: TitanTheme.textHigh
                                    font.family: TitanTheme.monoFamily
                                    font.pixelSize: 10
                                }
                            }
                        }

                        // ── Network Full Detail ──────────────────────────────
                        Section {
                            title: "Network"
                            glyph: "\uf1eb"
                            accentColor: TitanTheme.info
                            liquidGlass: root.liquidGlass
                            glassAlpha: root.glassAlpha
                            subtitle: sysmon.netInterface !== "" ? sysmon.netInterface : "Active"

                            Sparkline {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 46
                                points: sysmon.netHistory
                                lineColor: TitanTheme.info
                            }

                            RowLayout {
                                Layout.fillWidth: true
                                Text {
                                    text: "↓ Down  " + sysmon.netDownText
                                    color: TitanTheme.info
                                    font.family: TitanTheme.monoFamily
                                    font.pixelSize: 11
                                    font.weight: TitanTheme.weightSemiBold
                                }
                                Item { Layout.fillWidth: true }
                                Text {
                                    text: "↑ Up  " + sysmon.netUpText
                                    color: TitanTheme.peach
                                    font.family: TitanTheme.monoFamily
                                    font.pixelSize: 11
                                    font.weight: TitanTheme.weightSemiBold
                                }
                            }
                        }
                    }

                    // ╔═══════════════════════════════════════════════════════╗
                    // ║  TAB 2: TITAN HARDWARE MANAGER (v3.11 3-Plane View)   ║
                    // ╚═══════════════════════════════════════════════════════╝
                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 10
                        visible: root.activeTab === 2

                        // Offline State
                        Section {
                            title: "Titan Hardware Manager"
                            glyph: "\uf0e7"
                            accentColor: TitanTheme.textLow
                            liquidGlass: root.liquidGlass
                            glassAlpha: root.glassAlpha
                            subtitle: "offline"
                            visible: !sysmon.thmAvailable

                            Text {
                                text: "THM daemon telemetry is currently offline."
                                color: TitanTheme.textHigh
                                font.family: TitanTheme.fontFamily
                                font.pixelSize: 12
                                font.weight: TitanTheme.weightMedium
                            }
                            Text {
                                text: "Start titan-hwm.service to monitor live CPU, Memory, and I/O pressure planes along with active workloads."
                                color: TitanTheme.textMid
                                font.family: TitanTheme.fontFamily
                                font.pixelSize: 11
                                wrapMode: Text.WordWrap
                                Layout.fillWidth: true
                            }
                        }

                        // Online: 3-Plane Pressure Matrix + Trend
                        Section {
                            title: "Orchestration Planes"
                            glyph: "\uf0e7"
                            accentColor: TitanTheme.accent
                            liquidGlass: root.liquidGlass
                            glassAlpha: root.glassAlpha
                            subtitle: sysmon.thmVersion !== "" ? ("v" + sysmon.thmVersion) : "active"
                            visible: sysmon.thmAvailable

                            // 3-Plane Tiles (MEM / CPU / I/O)
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8

                                Repeater {
                                    model: [
                                        {
                                            plane: "MEM",
                                            level: sysmon.thmPressure || "NORMAL",
                                            detail: "PSI " + sysmon.memPressure.toFixed(1) + "%"
                                        },
                                        {
                                            plane: "CPU",
                                            level: sysmon.thmCpuPressure || "NORMAL",
                                            detail: sysmon.thmHeadroomEngaged
                                                    ? (Math.round(sysmon.thmBackgroundCpuMaxPct) + "% cap")
                                                    : ("wt " + sysmon.thmWeightRatio)
                                        },
                                        {
                                            plane: "I/O",
                                            level: sysmon.thmIoPressure || "NORMAL",
                                            detail: sysmon.thmIoValid
                                                    ? ("PSI " + sysmon.thmIoPsi.toFixed(1) + "%")
                                                    : "idle"
                                        }
                                    ]
                                    delegate: Rectangle {
                                        Layout.fillWidth: true
                                        Layout.preferredWidth: 1
                                        implicitHeight: 62
                                        radius: 10
                                        color: TitanTheme.alphaColor(root.pressureColor(modelData.level), 0.12)
                                        border.width: 1
                                        border.color: TitanTheme.alphaColor(root.pressureColor(modelData.level), 0.32)

                                        ColumnLayout {
                                            anchors.centerIn: parent
                                            spacing: 2
                                            Text {
                                                Layout.alignment: Qt.AlignHCenter
                                                text: modelData.plane
                                                color: TitanTheme.textMid
                                                font.family: TitanTheme.fontFamily
                                                font.pixelSize: 9
                                                font.weight: TitanTheme.weightBold
                                                font.letterSpacing: 0.7
                                            }
                                            Text {
                                                Layout.alignment: Qt.AlignHCenter
                                                text: modelData.level
                                                color: root.pressureColor(modelData.level)
                                                font.family: TitanTheme.monoFamily
                                                font.pixelSize: 11
                                                font.weight: TitanTheme.weightBold
                                            }
                                            Text {
                                                Layout.alignment: Qt.AlignHCenter
                                                text: modelData.detail
                                                color: TitanTheme.textLow
                                                font.family: TitanTheme.monoFamily
                                                font.pixelSize: 9
                                            }
                                        }
                                    }
                                }
                            }

                            Sparkline {
                                Layout.fillWidth: true
                                Layout.preferredHeight: 42
                                points: sysmon.thmPressureHistory
                                lineColor: TitanTheme.accent
                            }

                            // Compact telemetry counters row
                            RowLayout {
                                Layout.fillWidth: true
                                spacing: 8
                                Text {
                                    text: sysmon.thmActiveWorkloads + " active · " + sysmon.thmClassifiedWorkloads + " classified"
                                    color: TitanTheme.textMid
                                    font.family: TitanTheme.monoFamily
                                    font.pixelSize: 10
                                }
                                Item { Layout.fillWidth: true }
                                Text {
                                    visible: sysmon.thmDepEdges > 0 || sysmon.thmDepShielded > 0
                                    text: sysmon.thmDepEdges + " links · " + sysmon.thmDepShielded + " shielded"
                                    color: TitanTheme.teal
                                    font.family: TitanTheme.monoFamily
                                    font.pixelSize: 10
                                }
                            }

                            // Last action bar
                            Rectangle {
                                Layout.fillWidth: true
                                visible: sysmon.thmLastAction !== ""
                                implicitHeight: 28
                                radius: 8
                                color: TitanTheme.alphaColor(TitanTheme.crust, TitanTheme.isDark ? 0.36 : 0.06)
                                border.width: 1
                                border.color: TitanTheme.alphaColor(TitanTheme.textHigh, 0.08)

                                RowLayout {
                                    anchors.fill: parent
                                    anchors.leftMargin: 10
                                    anchors.rightMargin: 10
                                    spacing: 6
                                    Text {
                                        text: "Last"
                                        color: TitanTheme.textLow
                                        font.family: TitanTheme.fontFamily
                                        font.pixelSize: 10
                                    }
                                    Text {
                                        Layout.fillWidth: true
                                        text: sysmon.thmLastAction + " · " + sysmon.thmLastActionTarget
                                        color: TitanTheme.textHigh
                                        font.family: TitanTheme.monoFamily
                                        font.pixelSize: 10
                                        elide: Text.ElideMiddle
                                    }
                                }
                            }
                        }

                        // Online: Tracked Workloads List
                        Section {
                            title: "Active Workloads"
                            glyph: "\uf085"
                            accentColor: TitanTheme.teal
                            liquidGlass: root.liquidGlass
                            glassAlpha: root.glassAlpha
                            subtitle: sysmon.thmWorkloadCount + " tracked"
                            visible: sysmon.thmAvailable

                            Text {
                                Layout.fillWidth: true
                                visible: !sysmon.thmWorkloads || sysmon.thmWorkloads.length === 0
                                text: "System is quiet — no active workload groups right now."
                                color: TitanTheme.textLow
                                font.family: TitanTheme.fontFamily
                                font.pixelSize: 11
                                wrapMode: Text.WordWrap
                            }

                            Repeater {
                                model: sysmon.thmWorkloads
                                delegate: WorkloadRow {
                                    Layout.fillWidth: true
                                    Layout.minimumWidth: 0
                                    workload: modelData
                                }
                            }
                        }
                    }

                    Item { implicitHeight: 6; Layout.fillWidth: true }
                }
            }
        }
    }
}
