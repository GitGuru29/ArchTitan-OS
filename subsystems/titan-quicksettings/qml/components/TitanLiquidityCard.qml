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
    implicitHeight: sizeMode === "compact" ? 176 : (sizeMode === "expanded" ? 248 : 214)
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

            // Realistic Volumetric Translucent Fluid Silk Aurora Wave
            Canvas {
                id: waveCanvas
                anchors.fill: parent
                visible: !root.showProfileMenu
                antialiasing: true
                renderStrategy: Canvas.Threaded

                property real t: 0.0
                property real smoothEnergy: root.loadEnergy
                property real smoothSpeed: 1.0

                Timer {
                    interval: 22 // ~45 FPS silky smooth fluid motion; 0% CPU when hidden
                    running: root.visible && root.animateWave && !root.reducedMotion && !root.showProfileMenu
                    repeat: true
                    onTriggered: {
                        const isPerf  = root.profile === "Performance"
                        const isSaver = root.profile === "Power Saver"
                        const targetSpeed = isPerf ? 1.55 : (isSaver ? 0.58 : 1.0)
                        // Smooth physical momentum damping
                        waveCanvas.smoothEnergy += (root.loadEnergy - waveCanvas.smoothEnergy) * 0.06
                        waveCanvas.smoothSpeed  += (targetSpeed - waveCanvas.smoothSpeed) * 0.05
                        waveCanvas.t += 0.028 * waveCanvas.smoothSpeed * (0.75 + waveCanvas.smoothEnergy * 0.75)
                        waveCanvas.requestPaint()
                    }
                }

                onWidthChanged: requestPaint()
                onHeightChanged: requestPaint()

                onPaint: {
                    const ctx = getContext("2d")
                    ctx.save()
                    ctx.globalCompositeOperation = "source-over"
                    ctx.clearRect(0, 0, width, height)
                    if (width <= 12 || height <= 12) { ctx.restore(); return }

                    const w = width
                    const h = height
                    const midY = h * 0.50
                    const energy = waveCanvas.smoothEnergy
                    const ampBase = Math.min(h * 0.36, 15 + energy * 16)
                    const time = waveCanvas.t
                    const isPerf  = root.profile === "Performance"
                    const isSaver = root.profile === "Power Saver"

                    // Soft radial under-glow behind the liquid core
                    const bgGlow = ctx.createRadialGradient(w * 0.52, midY, 4, w * 0.52, midY, w * 0.55)
                    if (isSaver) {
                        bgGlow.addColorStop(0.0, "rgba(56, 189, 248, 0.16)")
                        bgGlow.addColorStop(0.55, "rgba(79, 70, 229, 0.09)")
                    } else if (isPerf) {
                        bgGlow.addColorStop(0.0, "rgba(192, 132, 252, 0.22)")
                        bgGlow.addColorStop(0.55, "rgba(124, 58, 237, 0.12)")
                    } else {
                        bgGlow.addColorStop(0.0, "rgba(139, 92, 246, 0.19)")
                        bgGlow.addColorStop(0.55, "rgba(56, 189, 248, 0.08)")
                    }
                    bgGlow.addColorStop(1.0, "rgba(0, 0, 0, 0.0)")
                    ctx.fillStyle = bgGlow
                    ctx.fillRect(0, 0, w, h)

                    // Switch to additive optical blending for realistic glowing liquid glass layers
                    ctx.globalCompositeOperation = "lighter"

                    const steps = 64

                    // Multi-octave Gerstner-inspired wave elevation function
                    function waveY(u, phaseOff, f1, f2, f3, ampScale) {
                        const env = 0.28 + 0.72 * Math.pow(Math.sin(u * Math.PI), 0.75)
                        const y1 = Math.sin(u * Math.PI * f1 + time * 1.15 + phaseOff)
                        const y2 = Math.sin(u * Math.PI * f2 - time * 0.82 + phaseOff * 1.6) * 0.48
                        const y3 = Math.cos(u * Math.PI * f3 + time * 0.55 - phaseOff * 0.7) * 0.24
                        return midY + (y1 + y2 + y3) * ampBase * ampScale * env
                    }

                    // Volumetric twisting silk-liquid ribbon (filled closed band + glowing rim)
                    function drawSilkBand(opts) {
                        const topPts = []
                        const botPts = []
                        for (let i = 0; i <= steps; ++i) {
                            const u = i / steps
                            const x = u * w
                            const yc = waveY(u, opts.phase, opts.f1, opts.f2, opts.f3, opts.amp)
                            // Organic twisting thickness so the silk folds & pinches naturally in 3D
                            const twist = Math.sin(u * Math.PI * opts.twistFreq + time * opts.twistSpeed + opts.phase)
                            const edgeFade = 0.22 + 0.78 * Math.sin(u * Math.PI)
                            const halfThick = (opts.baseThick + opts.varThick * (0.5 + 0.5 * twist)) * edgeFade
                            topPts.push({ x: x, y: yc - halfThick })
                            botPts.push({ x: x, y: yc + halfThick })
                        }

                        // Fill translucent volumetric liquid interior
                        const fillGrad = ctx.createLinearGradient(0, 0, w, 0)
                        fillGrad.addColorStop(0.0,  opts.c0)
                        fillGrad.addColorStop(0.35, opts.c1)
                        fillGrad.addColorStop(0.70, opts.c2)
                        fillGrad.addColorStop(1.0,  opts.c3)

                        ctx.beginPath()
                        ctx.moveTo(topPts[0].x, topPts[0].y)
                        for (let i = 1; i <= steps; ++i) ctx.lineTo(topPts[i].x, topPts[i].y)
                        for (let i = steps; i >= 0; --i) ctx.lineTo(botPts[i].x, botPts[i].y)
                        ctx.closePath()
                        ctx.fillStyle = fillGrad
                        ctx.fill()

                        // Luminous soft halo along upper crest
                        if (opts.haloW > 0) {
                            const haloGrad = ctx.createLinearGradient(0, 0, w, 0)
                            haloGrad.addColorStop(0.0, opts.h0)
                            haloGrad.addColorStop(0.5, opts.h1)
                            haloGrad.addColorStop(1.0, opts.h2)
                            ctx.beginPath()
                            ctx.moveTo(topPts[0].x, topPts[0].y)
                            for (let i = 1; i <= steps; ++i) ctx.lineTo(topPts[i].x, topPts[i].y)
                            ctx.strokeStyle = haloGrad
                            ctx.lineWidth = opts.haloW
                            ctx.stroke()
                        }

                        // Razor-sharp refractive specular filament along top & bottom edges
                        if (opts.specW > 0) {
                            const specGrad = ctx.createLinearGradient(0, 0, w, 0)
                            specGrad.addColorStop(0.0,  "rgba(186, 230, 253, 0.08)")
                            specGrad.addColorStop(0.28, opts.s1)
                            specGrad.addColorStop(0.68, opts.s2)
                            specGrad.addColorStop(1.0,  "rgba(196, 181, 253, 0.08)")
                            ctx.beginPath()
                            ctx.moveTo(topPts[0].x, topPts[0].y)
                            for (let i = 1; i <= steps; ++i) ctx.lineTo(topPts[i].x, topPts[i].y)
                            ctx.strokeStyle = specGrad
                            ctx.lineWidth = opts.specW
                            ctx.stroke()
                        }
                    }

                    // Layer 1: Broad deep sapphire-indigo liquid undercurrent
                    drawSilkBand({
                        phase: 0.2, f1: 1.8, f2: 2.9, f3: 4.1, amp: 0.85,
                        twistFreq: 2.2, twistSpeed: 0.7, baseThick: 6.5, varThick: 12.0,
                        c0: "rgba(37, 99, 235, 0.04)",
                        c1: isSaver ? "rgba(56, 189, 248, 0.24)" : "rgba(56, 189, 248, 0.22)",
                        c2: isSaver ? "rgba(99, 102, 241, 0.22)" : "rgba(124, 58, 237, 0.26)",
                        c3: "rgba(139, 92, 246, 0.04)",
                        haloW: 6.0,
                        h0: "rgba(56, 189, 248, 0.02)", h1: "rgba(99, 102, 241, 0.22)", h2: "rgba(139, 92, 246, 0.02)",
                        specW: 0
                    })

                    // Layer 2: Primary sweeping electric cyan → violet translucent silk body
                    drawSilkBand({
                        phase: 1.45, f1: 2.2, f2: 3.4, f3: 5.0, amp: 0.96,
                        twistFreq: 2.8, twistSpeed: -0.9, baseThick: 4.5, varThick: 9.5,
                        c0: "rgba(56, 189, 248, 0.06)",
                        c1: isPerf ? "rgba(139, 92, 246, 0.34)" : "rgba(96, 165, 250, 0.32)",
                        c2: isPerf ? "rgba(217, 70, 239, 0.34)" : "rgba(168, 85, 247, 0.34)",
                        c3: "rgba(192, 132, 252, 0.06)",
                        haloW: 4.5,
                        h0: "rgba(56, 189, 248, 0.06)",
                        h1: isPerf ? "rgba(217, 70, 239, 0.38)" : "rgba(167, 139, 250, 0.36)",
                        h2: "rgba(168, 85, 247, 0.06)",
                        specW: 1.5,
                        s1: "rgba(186, 230, 253, 0.85)",
                        s2: isPerf ? "rgba(245, 208, 254, 0.92)" : "rgba(221, 214, 254, 0.88)"
                    })

                    // Layer 3: Crossing iridescent counter-wave (creates realistic glass interference caustics)
                    drawSilkBand({
                        phase: 3.3, f1: 2.6, f2: 1.9, f3: 4.4, amp: 0.78,
                        twistFreq: 3.3, twistSpeed: 1.15, baseThick: 2.8, varThick: 7.2,
                        c0: "rgba(99, 102, 241, 0.04)",
                        c1: isSaver ? "rgba(45, 212, 191, 0.28)" : "rgba(129, 140, 248, 0.30)",
                        c2: isPerf  ? "rgba(232, 121, 249, 0.32)" : "rgba(192, 132, 252, 0.30)",
                        c3: "rgba(124, 58, 237, 0.04)",
                        haloW: 2.8,
                        h0: "rgba(99, 102, 241, 0.04)", h1: "rgba(216, 180, 254, 0.32)", h2: "rgba(124, 58, 237, 0.04)",
                        specW: 1.15,
                        s1: "rgba(147, 197, 253, 0.78)",
                        s2: "rgba(243, 232, 255, 0.90)"
                    })

                    // Layer 4: Fine luminous caustic liquid thread riding the surface
                    ctx.beginPath()
                    for (let i = 0; i <= steps; ++i) {
                        const u = i / steps
                        const x = u * w
                        const y = waveY(u, 4.7, 3.1, 4.6, 2.3, 0.58)
                        if (i === 0) ctx.moveTo(x, y)
                        else ctx.lineTo(x, y)
                    }
                    const threadGrad = ctx.createLinearGradient(0, 0, w, 0)
                    threadGrad.addColorStop(0.0,  "rgba(56, 189, 248, 0.0)")
                    threadGrad.addColorStop(0.25, "rgba(125, 211, 252, 0.72)")
                    threadGrad.addColorStop(0.60, "rgba(245, 243, 255, 0.88)")
                    threadGrad.addColorStop(0.88, "rgba(192, 132, 252, 0.65)")
                    threadGrad.addColorStop(1.0,  "rgba(139, 92, 246, 0.0)")
                    ctx.strokeStyle = threadGrad
                    ctx.lineWidth = 1.25
                    ctx.stroke()

                    // Subtle drifting luminous fluid micro-sparks along the wave stream
                    for (let p = 0; p < 8; ++p) {
                        const u = ((p * 0.137 + time * (0.045 + (p % 3) * 0.012)) % 1.0)
                        const px = u * w
                        const py = waveY(u, 1.45 + p * 0.4, 2.2, 3.4, 5.0, 0.82) + Math.sin(time * 2.1 + p) * 6.0
                        const fade = Math.sin(u * Math.PI)
                        const rad = (1.3 + (p % 3) * 0.55) * (0.7 + energy * 0.4)
                        const sp = ctx.createRadialGradient(px, py, 0, px, py, rad * 3.2)
                        sp.addColorStop(0.0, "rgba(245, 243, 255, " + (0.75 * fade).toFixed(2) + ")")
                        sp.addColorStop(0.45, "rgba(167, 139, 250, " + (0.35 * fade).toFixed(2) + ")")
                        sp.addColorStop(1.0, "rgba(139, 92, 246, 0.0)")
                        ctx.fillStyle = sp
                        ctx.beginPath()
                        ctx.arc(px, py, rad * 3.2, 0, Math.PI * 2)
                        ctx.fill()
                    }

                    ctx.restore()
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

