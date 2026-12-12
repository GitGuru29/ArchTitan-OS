import QtQuick
import ArchTitan.TitanUI
import "qrc:/ui"

/**
 * Sparkline — Smooth quadratic-bezier telemetry sparkline with subtle mid-gridline,
 * vertical area gradient, and live right-edge indicator dot.
 */
Canvas {
    id: root

    property var   points: []
    property color lineColor: TitanTheme.accent
    property color fillTop: TitanTheme.alphaColor(root.lineColor, 0.24)
    property color fillBottom: "transparent"
    property real  strokeWidth: 1.8
    property real  minValue: 0.0
    property real  maxValue: 1.0
    property bool  showGrid: true

    antialiasing: true
    renderStrategy: Canvas.Cooperative

    onPointsChanged: requestPaint()
    onWidthChanged: requestPaint()
    onHeightChanged: requestPaint()
    onLineColorChanged: requestPaint()

    function yFor(v) {
        var lo = root.minValue;
        var hi = root.maxValue;
        var t = hi > lo ? (v - lo) / (hi - lo) : 0;
        t = Math.max(0, Math.min(1, t));
        return (root.height - 5) - t * (root.height - 10);
    }

    onPaint: {
        var ctx = getContext("2d");
        ctx.reset();
        var n = root.points ? root.points.length : 0;

        // Subtle horizontal 50% reference hairline
        if (root.showGrid) {
            var midY = Math.round(root.height * 0.5) + 0.5;
            ctx.save();
            ctx.beginPath();
            ctx.moveTo(0, midY);
            ctx.lineTo(root.width, midY);
            ctx.lineWidth = 1;
            ctx.strokeStyle = TitanTheme.alphaColor(TitanTheme.textHigh, TitanTheme.isDark ? 0.06 : 0.08).toString();
            ctx.stroke();
            ctx.restore();
        }

        if (n < 2)
            return;

        var padLeft = 2;
        var padRight = 5;
        var usableW = Math.max(1, root.width - padLeft - padRight);
        var step = usableW / (n - 1);

        var xs = [];
        var ys = [];
        for (var i = 0; i < n; ++i) {
            xs.push(padLeft + i * step);
            ys.push(yFor(root.points[i]));
        }

        function traceSmoothCurve() {
            ctx.beginPath();
            ctx.moveTo(xs[0], ys[0]);
            for (var k = 0; k < n - 1; ++k) {
                var xc = (xs[k] + xs[k + 1]) * 0.5;
                var yc = (ys[k] + ys[k + 1]) * 0.5;
                ctx.quadraticCurveTo(xs[k], ys[k], xc, yc);
            }
            ctx.lineTo(xs[n - 1], ys[n - 1]);
        }

        // Smooth area fill
        ctx.save();
        traceSmoothCurve();
        ctx.lineTo(xs[n - 1], root.height);
        ctx.lineTo(xs[0], root.height);
        ctx.closePath();
        var g = ctx.createLinearGradient(0, 0, 0, root.height);
        g.addColorStop(0, root.fillTop.toString());
        g.addColorStop(1, root.fillBottom.toString());
        ctx.fillStyle = g;
        ctx.fill();
        ctx.restore();

        // Crisp stroke
        ctx.save();
        traceSmoothCurve();
        ctx.lineWidth = root.strokeWidth;
        ctx.lineJoin = "round";
        ctx.lineCap = "round";
        ctx.strokeStyle = root.lineColor.toString();
        ctx.stroke();
        ctx.restore();

        // Live endpoint indicator dot
        var lastX = xs[n - 1];
        var lastY = ys[n - 1];
        ctx.save();
        ctx.beginPath();
        ctx.arc(lastX, lastY, 2.8, 0, Math.PI * 2);
        ctx.fillStyle = root.lineColor.toString();
        ctx.fill();
        ctx.restore();
    }
}
