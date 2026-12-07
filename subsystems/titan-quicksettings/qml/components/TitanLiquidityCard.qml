import QtQuick
import QtQuick.Layouts
import "../style"

/**
 * TitanLiquidityCard — Signature ArchTitan "Glass Liquidity" THM Orchestration Card.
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

    readonly property real loadEnergy: Math.max(0.18, Math.min(1.0, (cpuPct + ramPct + gpuPct) / 220.0))

    Layout.fillWidth: true
    implicitHeight: sizeMode === "compact" ? 148 : (sizeMode === "expanded" ? 210 : 166)
    radius: TitanTheme.radiusCard
    color: TitanTheme.bgCard
    border.width: 1
    border.color: editMode ? TitanTheme.borderHover : TitanTheme.borderCard
    clip: true

    // Subtle top specular glass sheen
    Rectangle {
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        height: 1
        color: Qt.rgba(0.84, 0.78, 1.0, 0.16)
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
                color: TitanTheme.violetBright
            }

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 0

                RowLayout {
                    spacing: 8
                    Text {
                        text: "Glass Liquidity"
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

            // Flowing multi-ribbon Liquid Energy Canvas
            Canvas {
                id: waveCanvas
                anchors.fill: parent
                visible: !root.showProfileMenu
                antialiasing: true

                property real phase: 0.0

                Timer {
                    interval: 33 // ~30 FPS low-cost smooth animation
                    running: root.visible && root.animateWave && !root.reducedMotion && !root.showProfileMenu
                    repeat: true
                    onTriggered: {
                        waveCanvas.phase += 0.045 + root.loadEnergy * 0.04
                        waveCanvas.requestPaint()
                    }
                }

                onWidthChanged: requestPaint()
                onHeightChanged: requestPaint()

                onPaint: {
                    const ctx = getContext("2d")
                    ctx.clearRect(0, 0, width, height)
                    if (width <= 8 || height <= 8) return

                    const midY = height * 0.52
                    const amp  = Math.min(height * 0.34, 10 + root.loadEnergy * 18)

                    function drawRibbon(phaseOff, freq, ampScale, gradLeft, gradMid, gradRight, lineW, fillAlpha) {
                        const grad = ctx.createLinearGradient(0, 0, width, 0)
                        grad.addColorStop(0.0, gradLeft)
                        grad.addColorStop(0.5, gradMid)
                        grad.addColorStop(1.0, gradRight)

                        ctx.beginPath()
                        const steps = 48
                        for (let i = 0; i <= steps; ++i) {
                            const t = i / steps
                            const x = t * width
                            const env = Math.sin(t * Math.PI) // smooth taper at edges
                            const y = midY
                                    + Math.sin(t * Math.PI * freq + phase + phaseOff) * amp * ampScale * (0.45 + 0.55 * env)
                                    + Math.cos(t * Math.PI * (freq * 0.6) - phase * 0.7 + phaseOff) * (amp * 0.25 * ampScale)
                            if (i === 0) ctx.moveTo(x, y)
                            else ctx.lineTo(x, y)
                        }
                        ctx.strokeStyle = grad
                        ctx.lineWidth = lineW
                        ctx.stroke()

                        if (fillAlpha > 0) {
                            ctx.lineTo(width, height)
                            ctx.lineTo(0, height)
                            ctx.closePath()
                            const fg = ctx.createLinearGradient(0, midY - amp, 0, height)
                            fg.addColorStop(0.0, Qt.rgba(0.545, 0.361, 0.965, fillAlpha))
                            fg.addColorStop(1.0, Qt.rgba(0.15, 0.10, 0.35, 0.0))
                            ctx.fillStyle = fg
                            ctx.fill()
                        }
                    }

                    // Soft ambient indigo-cyan glow ribbon (thick outer aura)
                    drawRibbon(0.0, 2.0, 1.0,
                               "rgba(56, 189, 248, 0.25)", "rgba(99, 102, 241, 0.55)", "rgba(139, 92, 246, 0.35)",
                               7.0, 0.22)
                    // Bright electric violet main ribbon
                    drawRibbon(1.5, 2.6, 1.1,
                               "rgba(99, 102, 241, 0.45)", "rgba(192, 132, 252, 0.98)", "rgba(168, 85, 247, 0.55)",
                               3.2, 0.14)
                    // Crisp luminous cyan-white specular wave
                    drawRibbon(3.1, 3.2, 0.72,
                               "rgba(56, 189, 248, 0.70)", "rgba(196, 181, 253, 0.95)", "rgba(167, 139, 250, 0.65)",
                               1.8, 0.0)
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

        // ── Bottom Row: 4 Live Telemetry Readouts evenly distributed across full width ──
        RowLayout {
            Layout.fillWidth: true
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

                    TitanIcon { name: parent.parent.icon; size: 17; color: TitanTheme.violetBright }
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

