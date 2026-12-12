import QtQuick
import QtQuick.Layouts
import ArchTitan.TitanUI
import "qrc:/ui"

/**
 * WorkloadRow — Clean THM v3 workload card with left state bar, category tag,
 * workspace/PID context, and tabular RAM + CPU readout.
 */
Item {
    id: root

    property var workload: ({})

    implicitWidth: 0
    implicitHeight: 48
    Layout.fillWidth: true
    Layout.minimumWidth: 0

    readonly property int wsNum: (root.workload.workspace !== undefined) ? root.workload.workspace : -2
    readonly property int procCount: root.workload.pids || 0
    readonly property real cpuPct: root.workload.cpuPct || 0
    readonly property string wsText: wsNum > 0 ? ("ws " + wsNum) : (wsNum === 0 ? "special" : "bg")

    readonly property string typeLabel: {
        var t = (root.workload.type || "").toString();
        if (t === "ANDROID_DEV") return "Android";
        if (t === "WEB_DEV")     return "Web";
        if (t === "SYSTEM_DEV")  return "Dev";
        if (t === "AI_TASK")     return "AI";
        if (t === "SERVICE")     return "Service";
        if (t === "VM")          return "VM";
        if (t === "CASUAL")      return "App";
        if (t === "NEUTRAL" || root.workload.observed) return "Tracked";
        return "Task";
    }
    readonly property color typeColor: {
        var t = (root.workload.type || "").toString();
        if (t === "AI_TASK")     return TitanTheme.mauve;
        if (t === "WEB_DEV")     return TitanTheme.info;
        if (t === "ANDROID_DEV") return TitanTheme.success;
        if (t === "SYSTEM_DEV")  return TitanTheme.teal;
        if (t === "VM")          return TitanTheme.accent;
        if (t === "SERVICE")     return TitanTheme.warning;
        return TitanTheme.textMid;
    }
    readonly property color stateColor: {
        var s = (root.workload.state || "").toString();
        if (s === "ACTIVE")               return TitanTheme.success;
        if (s === "BACKGROUND_EXECUTING") return TitanTheme.info;
        if (s === "IDLE")                 return TitanTheme.textLow;
        if (s === "AGING")                return TitanTheme.warning;
        if (s === "RECLAIMABLE")          return TitanTheme.danger;
        return TitanTheme.textMid;
    }

    Rectangle {
        anchors.fill: parent
        radius: 10
        color: TitanTheme.alphaColor(TitanTheme.crust, TitanTheme.isDark ? 0.34 : 0.06)
        border.width: 1
        border.color: TitanTheme.alphaColor(TitanTheme.textHigh, TitanTheme.isDark ? 0.07 : 0.10)
        clip: true

        // Crisp 3px left state bar
        Rectangle {
            anchors.left: parent.left
            anchors.leftMargin: 4
            anchors.verticalCenter: parent.verticalCenter
            width: 3
            height: 24
            radius: 2
            color: root.stateColor
        }

        RowLayout {
            anchors.fill: parent
            anchors.leftMargin: 13
            anchors.rightMargin: 10
            spacing: 8

            ColumnLayout {
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                spacing: 2

                RowLayout {
                    Layout.fillWidth: true
                    spacing: 6

                    Text {
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                        text: (root.workload.name || "").toString()
                        color: TitanTheme.textHigh
                        elide: Text.ElideMiddle
                        font.family: TitanTheme.monoFamily
                        font.pixelSize: 12
                        font.weight: TitanTheme.weightMedium
                    }

                    Rectangle {
                        implicitWidth: typeText.implicitWidth + 10
                        implicitHeight: 17
                        radius: 5
                        color: TitanTheme.alphaColor(root.typeColor, 0.15)

                        Text {
                            id: typeText
                            anchors.centerIn: parent
                            text: root.typeLabel
                            color: root.typeColor
                            font.family: TitanTheme.fontFamily
                            font.pixelSize: 9
                            font.weight: TitanTheme.weightSemiBold
                        }
                    }
                }

                Text {
                    Layout.fillWidth: true
                    Layout.minimumWidth: 0
                    text: "PID " + (root.workload.pid || 0)
                          + " · " + root.procCount + (root.procCount === 1 ? " proc" : " procs")
                          + " · " + root.wsText
                    color: TitanTheme.textLow
                    elide: Text.ElideRight
                    font.family: TitanTheme.fontFamily
                    font.pixelSize: 10
                }
            }

            ColumnLayout {
                Layout.alignment: Qt.AlignVCenter
                Layout.minimumWidth: 54
                spacing: 2

                Text {
                    Layout.alignment: Qt.AlignRight
                    text: (root.workload.memMb || 0) + " MB"
                    color: TitanTheme.textHigh
                    font.family: TitanTheme.monoFamily
                    font.pixelSize: 11
                    font.weight: TitanTheme.weightSemiBold
                }

                Text {
                    Layout.alignment: Qt.AlignRight
                    text: root.cpuPct >= 0.1
                          ? (root.cpuPct.toFixed(1) + "%")
                          : (root.workload.state || "").toString().replace(/_/g, " ").toLowerCase()
                    color: root.stateColor
                    font.family: TitanTheme.monoFamily
                    font.pixelSize: 10
                }
            }
        }
    }
}
