import QtQuick
import QtQuick.Layouts
import "../style"

/**
 * TitanLiquidityCard — Signature ArchTitan "Titan Pulse" THM Orchestration Card.
 *
 * Visualizes live system resource telemetry (CPU, RAM, GPU, Power) with a smooth,
 * low-cost multi-ribbon luminous indigo/violet liquid energy wave driven by real load,
 * and allows switching THM performance profiles with applied/pending/unavailable/failed feedback.
 */
Rectangle {
    id: root

    property bool animateWave: true
    property bool editMode: false
    property bool canMoveUp: false
    property bool canMoveDown: false
    property string sizeMode: "standard"

    signal moveUpRequested()
    signal moveDownRequested()
    signal removeRequested()

    property bool showProfileMenu: false

    readonly property string profile:     (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.thmProfile : "Balanced"
    readonly property string profileDesc: (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.thmProfileDesc : "Balance performance & power."
    readonly property string thmState:    (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.thmState : "applied"
    readonly property string thmError:    (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.thmError : ""
    readonly property var profiles:       (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.thmProfiles : ["Balanced", "Performance", "Power Saver"]
    readonly property bool reducedMotion: (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.reducedMotion : false

    readonly property int cpuPct: (typeof systemCtrl !== "undefined" && systemCtrl) ? systemCtrl.cpuUsage : 0
    readonly property int ramPct: (typeof systemCtrl !== "undefined" && systemCtrl) ? systemCtrl.ramUsage : 0
    readonly property int gpuPct: (typeof ccCtrl !== "undefined" && ccCtrl) ? ccCtrl.gpuUsage : 0
    readonly property bool hasBat:(typeof systemCtrl !== "undefined" && systemCtrl) ? systemCtrl.hasBattery : false
    readonly property int batPct: (typeof systemCtrl !== "undefined" && systemCtrl) ? systemCtrl.batteryPercent : 100

    readonly property real loadEnergy: Math.max(0.12, Math.min(1.0, (cpuPct + ramPct + gpuPct) / 210.0))
    readonly property real targetMode: profile === "Power Saver" ? 0.0 : (profile === "Performance" ? 2.0 : 1.0)
    readonly property color modeAccent: profile === "Power Saver" ? "#38BDF8"
                                      : (profile === "Performance" ? "#E879F9" : TitanTheme.violetBright)

    Layout.fillWidth: true
    implicitHeight: sizeMode === "compactPanel" ? 270 : (sizeMode === "compact" ? 168 : (sizeMode === "expanded" ? 236 : 190))
    radius: TitanTheme.radiusCard
    color: TitanTheme.bgCard
    border.width: 1
    border.color: editMode ? TitanTheme.borderHover : TitanTheme.borderCard
    clip: true

    // Subtle top specular glass sheen (reacts to active Titan Pulse mode)
    Rectangle {
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        height: 1
        color: Qt.rgba(root.modeAccent.r, root.modeAccent.g, root.modeAccent.b, 0.34)
        Behavior on color { ColorAnimation { duration: 360 } }
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.margins: 14
        spacing: 6

        // ── Top Row: Pulse Icon + Title + Profile Dropdown Pill ──────────────
        RowLayout {
            Layout.fillWidth: true
            spacing: 10

            TitanIcon {
                name: "pulse"
                size: 22
                color: root.modeAccent
                Behavior on color { ColorAnimation { duration: 360 } }
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0

                RowLayout {
                    spacing: 8
                    Text {
                        text: "Titan Pulse"
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: TitanTheme.sizeTitle
                        font.weight: Font.DemiBold
                        color: TitanTheme.textPrimary
                        renderType: Text.NativeRendering
                    }

                    // THM state badge (pending / unavailable / failed)
                    Rectangle {
                        visible: root.thmState !== "applied"
                        Layout.preferredWidth: stTxt.implicitWidth + 12
                        Layout.preferredHeight: 18
                        radius: 9
                        color: root.thmState === "failed" ? TitanTheme.dangerFill : TitanTheme.accentFill
                        border.width: 1
                        border.color: root.thmState === "failed" ? TitanTheme.dangerRim : TitanTheme.borderHover

                        Text {
                            id: stTxt
                            anchors.centerIn: parent
                            text: root.thmState === "pending" ? "Applying..."
                                : (root.thmState === "failed" ? "Failed" : "Unavailable")
                            font.family: TitanTheme.fontFamily
                            font.pixelSize: 10
                            font.weight: Font.Medium
                            color: root.thmState === "failed" ? TitanTheme.danger : TitanTheme.violetBright
                            renderType: Text.NativeRendering
                        }
                    }
                }

                Text {
                    Layout.fillWidth: true
                    text: root.thmError.length > 0 ? root.thmError : root.profileDesc
                    font.family: TitanTheme.fontFamily
                    font.pixelSize: TitanTheme.sizeSmall
                    color: root.thmError.length > 0 ? TitanTheme.danger : TitanTheme.textMuted
                    elide: Text.ElideRight
                    renderType: Text.NativeRendering
                }
            }

            // Profile selector pill ("Balanced v")
            Rectangle {
                visible: !root.editMode
                Layout.preferredHeight: 30
                Layout.preferredWidth: profRow.implicitWidth + 20
                radius: TitanTheme.radiusPill
                color: profMa.containsMouse || root.showProfileMenu ? TitanTheme.accentFill : TitanTheme.bgInset
                border.width: 1
                border.color: profMa.containsMouse || root.showProfileMenu ? TitanTheme.borderActive : TitanTheme.borderCard

                RowLayout {
                    id: profRow
                    anchors.centerIn: parent
                    spacing: 6

                    Text {
                        text: root.profile
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: TitanTheme.sizeBody
                        font.weight: Font.Medium
                        color: TitanTheme.textPrimary
                        renderType: Text.NativeRendering
                    }

                    TitanIcon {
                        name: root.showProfileMenu ? "chevron-up" : "chevron-down"
                        size: 12
                        color: TitanTheme.textSecondary
                    }
                }

                MouseArea {
                    id: profMa
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: root.showProfileMenu = !root.showProfileMenu
                }
            }

            // Edit Mode card controls
            RowLayout {
                visible: root.editMode
                spacing: 4
                Rectangle {
                    visible: root.canMoveUp
                    width: 22; height: 22; radius: 6
                    color: TitanTheme.bgInset
                    TitanIcon { anchors.centerIn: parent; name: "chevron-up"; size: 12; color: TitanTheme.textPrimary }
                    MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: root.moveUpRequested() }
                }
                Rectangle {
                    visible: root.canMoveDown
                    width: 22; height: 22; radius: 6
                    color: TitanTheme.bgInset
                    TitanIcon { anchors.centerIn: parent; name: "chevron-down"; size: 12; color: TitanTheme.textPrimary }
                    MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: root.moveDownRequested() }
                }
                Rectangle {
                    width: 22; height: 22; radius: 6
                    color: TitanTheme.bgInset
                    TitanIcon { anchors.centerIn: parent; name: "close"; size: 11; color: TitanTheme.danger }
                    MouseArea { anchors.fill: parent; cursorShape: Qt.PointingHandCursor; onClicked: root.removeRequested() }
                }
            }
        }

        // ── Center: Flowing Luminous Indigo/Violet Liquid Wave OR Profile Picker ──
        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            // 100% GPU-Accelerated Volumetric Silk-Liquid Aurora Shader (VSync Locked, Zero CPU Lag!)
            ShaderEffect {
                id: pulseShader
                anchors.fill: parent
                visible: !root.showProfileMenu
                blending: true

                property real uPhase: 1.2
                property real uMode: root.targetMode
                property real uEnergy: root.loadEnergy
                property real uAspect: height > 0 ? (width / height) : 3.5

                fragmentShader: Qt.resolvedUrl("../shaders/titan_pulse.frag.qsb")

                // Smoothly react even when reducedMotion is enabled
                Behavior on uMode {
                    enabled: root.reducedMotion
                    NumberAnimation { duration: 360; easing.type: Easing.InOutCubic }
                }

                // Native Qt6 VSync FrameAnimation: silky 60-144 FPS locked, 0% CPU when hidden
                FrameAnimation {
                    running: root.visible && root.animateWave && !root.reducedMotion && !root.showProfileMenu
                    onTriggered: {
                        const dt = Math.min(0.05, Math.max(0.001, frameTime))
                        // Smoothly morph mode & energy without phase discontinuities
                        pulseShader.uMode   += (root.targetMode - pulseShader.uMode) * Math.min(1.0, dt * 4.2)
                        pulseShader.uEnergy += (root.loadEnergy - pulseShader.uEnergy) * Math.min(1.0, dt * 3.0)

                        // Distinct fluid velocity per mode:
                        //   Power Saver (0) -> 0.42x calm hypnotic tide
                        //   Balanced    (1) -> 1.15x graceful ArchTitan silk flow
                        //   Performance (2) -> 2.45x blazing overdrive current
                        const m = Math.max(0.0, Math.min(2.0, pulseShader.uMode))
                        const speed = (m < 1.0)
                            ? (0.42 + m * (1.15 - 0.42))
                            : (1.15 + (m - 1.0) * (2.45 - 1.15))

                        pulseShader.uPhase += dt * speed * (0.85 + pulseShader.uEnergy * 0.65)
                        // Wrap cleanly far away to preserve float precision over multi-day uptime
                        if (pulseShader.uPhase > 6283.185) pulseShader.uPhase -= 6283.185
                    }
                }
            }

            // Inline THM Profile Selector Grid (when dropdown pill clicked)
            Flow {
                visible: root.showProfileMenu
                anchors.fill: parent
                anchors.topMargin: 4
                spacing: 6

                Repeater {
                    model: root.profiles
                    Rectangle {
                        readonly property bool isSelected: modelData === root.profile
                        width: pLbl.implicitWidth + 22
                        height: 28
                        radius: TitanTheme.radiusPill
                        color: isSelected ? TitanTheme.violet : (pmMa.containsMouse ? TitanTheme.bgCardHover : TitanTheme.bgInset)
                        border.width: 1
                        border.color: isSelected ? TitanTheme.borderActive : TitanTheme.borderCard

                        Text {
                            id: pLbl
                            anchors.centerIn: parent
                            text: modelData
                            font.family: TitanTheme.fontFamily
                            font.pixelSize: TitanTheme.sizeSmall
                            font.weight: isSelected ? Font.DemiBold : Font.Medium
                            color: isSelected ? "#FFFFFF" : TitanTheme.textPrimary
                            renderType: Text.NativeRendering
                        }

                        MouseArea {
                            id: pmMa
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                root.showProfileMenu = false
                                if (typeof ccCtrl !== "undefined" && ccCtrl) ccCtrl.setThmProfile(modelData)
                            }
                        }
                    }
                }
            }
        }

        // ── Bottom Row: 4 Live Telemetry Readouts (click to open System Monitor) ──
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 36
            radius: 10
            color: teleRowMa.containsMouse && !root.editMode ? TitanTheme.bgCardHover : "transparent"
            Behavior on color { ColorAnimation { duration: 120 } }

            MouseArea {
                id: teleRowMa
                anchors.fill: parent
                enabled: !root.editMode
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: if (typeof ccCtrl !== "undefined" && ccCtrl) ccCtrl.openSysmonTab("overview")
            }

            RowLayout {
                anchors.fill: parent
                spacing: 0

                component StatPill: Item {
                    property string icon: ""
                    property string label: ""
                    property string val: ""
                    Layout.fillWidth: true
                    Layout.preferredHeight: 32

                    RowLayout {
                        anchors.centerIn: parent
                        spacing: 7

                        TitanIcon { name: parent.parent.icon; size: 17; color: root.modeAccent }
                        ColumnLayout {
                            spacing: 0
                            Text { text: parent.parent.parent.label; font.family: TitanTheme.fontFamily; font.pixelSize: 10; color: TitanTheme.textMuted; renderType: Text.NativeRendering }
                            Text { text: parent.parent.parent.val; font.family: TitanTheme.monoFamily; font.pixelSize: 13; font.weight: Font.DemiBold; color: TitanTheme.textPrimary; renderType: Text.NativeRendering }
                        }
                    }
                }

                StatPill { icon: "cpu";  label: "CPU";   val: root.cpuPct + "%" }
                StatPill { icon: "ram";  label: "RAM";   val: root.ramPct + "%" }
                StatPill { icon: "gpu";  label: "GPU";   val: root.gpuPct + "%" }
                StatPill { icon: "bolt"; label: "Power"; val: root.hasBat ? (root.batPct + "%") : "AC" }
            }
        }
    }
}

