import QtQuick
import "../style"

/**
 * TitanSparkline — Mini GPU-smooth violet area graph for Header CPU/RAM/GPU.
 */
Canvas {
    id: root

    property var samples: []
    property color lineColor: TitanTheme.violetBright

    implicitWidth: 64
    implicitHeight: 16
    antialiasing: true

    onSamplesChanged: requestPaint()
    onLineColorChanged: requestPaint()
    onWidthChanged: requestPaint()
    onHeightChanged: requestPaint()

    onPaint: {
        const ctx = getContext("2d")
        ctx.clearRect(0, 0, width, height)
        if (!samples || samples.length < 2 || width <= 4 || height <= 4) return

        const n = samples.length
        const step = width / (n - 1)
        const pts = []
        for (let i = 0; i < n; ++i) {
            const v = Math.max(0, Math.min(100, Number(samples[i]) || 0))
            pts.push({
                x: i * step,
                y: height - 2 - (v / 100.0) * (height - 4)
            })
        }

        // Translucent violet fill under curve
        const grad = ctx.createLinearGradient(0, 0, 0, height)
        grad.addColorStop(0.0, Qt.rgba(lineColor.r, lineColor.g, lineColor.b, 0.36))
        grad.addColorStop(1.0, Qt.rgba(lineColor.r, lineColor.g, lineColor.b, 0.02))

        ctx.beginPath()
        ctx.moveTo(pts[0].x, height)
        ctx.lineTo(pts[0].x, pts[0].y)
        for (let i = 1; i < n; ++i) {
            const mx = (pts[i - 1].x + pts[i].x) * 0.5
            const my = (pts[i - 1].y + pts[i].y) * 0.5
            ctx.quadraticCurveTo(pts[i - 1].x, pts[i - 1].y, mx, my)
        }
        ctx.lineTo(pts[n - 1].x, pts[n - 1].y)
        ctx.lineTo(pts[n - 1].x, height)
        ctx.closePath()
        ctx.fillStyle = grad
        ctx.fill()

        // Crisp luminous line stroke
        ctx.beginPath()
        ctx.moveTo(pts[0].x, pts[0].y)
        for (let i = 1; i < n; ++i) {
            const mx = (pts[i - 1].x + pts[i].x) * 0.5
            const my = (pts[i - 1].y + pts[i].y) * 0.5
            ctx.quadraticCurveTo(pts[i - 1].x, pts[i - 1].y, mx, my)
        }
        ctx.lineTo(pts[n - 1].x, pts[n - 1].y)
        ctx.strokeStyle = lineColor
        ctx.lineWidth = 1.5
        ctx.stroke()
    }
}

