import QtQuick
import QtQuick.Layouts
import "../style"

/**
 * TitanMediaStrip — Compact Adaptive Now Playing Liquid Glass Strip.
 *
 * Auto-collapses to height 0 when no media is active so the Control Deck stays
 * compact. Features album cover, track/artist, prev/play-pause/next, and an
 * interactive 2px accent progress hairline along the bottom edge.
 */
Rectangle {
    id: root

    readonly property bool hasMedia:  (typeof mprisCtrl !== "undefined" && mprisCtrl) ? mprisCtrl.hasMedia : false
    readonly property bool isPlaying: (typeof mprisCtrl !== "undefined" && mprisCtrl) ? mprisCtrl.isPlaying : false
    readonly property string title:   (typeof mprisCtrl !== "undefined" && mprisCtrl && mprisCtrl.title.length > 0) ? mprisCtrl.title : "No Media"
    readonly property string artist:  (typeof mprisCtrl !== "undefined" && mprisCtrl) ? mprisCtrl.artist : ""
    readonly property string artUrl:  (typeof mprisCtrl !== "undefined" && mprisCtrl) ? mprisCtrl.artUrl : ""
    readonly property real progress:  (typeof mprisCtrl !== "undefined" && mprisCtrl) ? mprisCtrl.progress : 0.0

    visible: hasMedia
    Layout.fillWidth: true
    implicitHeight: hasMedia ? 60 : 0
    radius: TitanTheme.radiusCard
    color: TitanTheme.bgCard
    border.width: 1
    border.color: isPlaying ? TitanTheme.accentSubtle : TitanTheme.borderCard
    clip: true

    Behavior on border.color { ColorAnimation { duration: 180 } }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 10
        anchors.rightMargin: 10
        anchors.topMargin: 8
        anchors.bottomMargin: 10
        spacing: 10

        // Compact rounded-square album artwork
        Rectangle {
            Layout.preferredWidth: 40
            Layout.preferredHeight: 40
            radius: 9
            color: TitanTheme.bgPill
            border.width: 1
            border.color: TitanTheme.borderCard
            clip: true

            Image {
                id: artImg
                anchors.fill: parent
                source: root.artUrl
                fillMode: Image.PreserveAspectCrop
                asynchronous: true
                smooth: true
                visible: status === Image.Ready
            }

            Text {
                anchors.centerIn: parent
                visible: artImg.status !== Image.Ready
                text: "\udb81\udf5a" // music-note
                font.family: TitanTheme.monoFamily
                font.pixelSize: 16
                color: TitanTheme.accent
                renderType: Text.NativeRendering
            }
        }

        // Track title & artist
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 1

            Text {
                Layout.fillWidth: true
                text: root.title
                font.family: TitanTheme.fontFamily
                font.pixelSize: TitanTheme.sizeHeading
                font.weight: Font.DemiBold
                color: TitanTheme.textPrimary
                elide: Text.ElideRight
                renderType: Text.NativeRendering
            }

            Text {
                Layout.fillWidth: true
                text: root.artist.length > 0 ? root.artist
                    : ((typeof mprisCtrl !== "undefined" && mprisCtrl) ? mprisCtrl.playerName : "")
                font.family: TitanTheme.fontFamily
                font.pixelSize: TitanTheme.sizeSmall
                color: TitanTheme.textMuted
                elide: Text.ElideRight
                renderType: Text.NativeRendering
            }
        }

        // Prev / Play-Pause / Next controls
        RowLayout {
            spacing: 4

            Rectangle {
                Layout.preferredWidth: 28
                Layout.preferredHeight: 28
                radius: 8
                color: prevMa.containsMouse ? TitanTheme.bgCardHover : "transparent"

                Text {
                    anchors.centerIn: parent
                    text: "\udb81\udcae" // skip-previous
                    font.family: TitanTheme.monoFamily
                    font.pixelSize: 15
                    color: prevMa.containsMouse ? TitanTheme.textPrimary : TitanTheme.textSecondary
                    renderType: Text.NativeRendering
                }

                MouseArea {
                    id: prevMa
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: if (typeof mprisCtrl !== "undefined" && mprisCtrl) mprisCtrl.previous()
                }
            }

            Rectangle {
                Layout.preferredWidth: 32
                Layout.preferredHeight: 32
                radius: 10
                color: root.isPlaying
                    ? (playMa.containsMouse ? TitanTheme.accentFillHover : TitanTheme.accentFill)
                    : (playMa.containsMouse ? TitanTheme.bgCardHover : TitanTheme.bgPill)
                border.width: 1
                border.color: root.isPlaying ? TitanTheme.accentRim : TitanTheme.borderCard

                Text {
                    anchors.centerIn: parent
                    text: root.isPlaying ? "\udb80\udfe4" : "\udb81\udc0a" // pause / play
                    font.family: TitanTheme.monoFamily
                    font.pixelSize: 16
                    color: root.isPlaying ? TitanTheme.accent : TitanTheme.textPrimary
                    renderType: Text.NativeRendering
                }

                MouseArea {
                    id: playMa
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: if (typeof mprisCtrl !== "undefined" && mprisCtrl) mprisCtrl.playPause()
                }
            }

            Rectangle {
                Layout.preferredWidth: 28
                Layout.preferredHeight: 28
                radius: 8
                color: nextMa.containsMouse ? TitanTheme.bgCardHover : "transparent"

                Text {
                    anchors.centerIn: parent
                    text: "\udb81\udcad" // skip-next
                    font.family: TitanTheme.monoFamily
                    font.pixelSize: 15
                    color: nextMa.containsMouse ? TitanTheme.textPrimary : TitanTheme.textSecondary
                    renderType: Text.NativeRendering
                }

                MouseArea {
                    id: nextMa
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: if (typeof mprisCtrl !== "undefined" && mprisCtrl) mprisCtrl.next()
                }
            }
        }
    }

    // Interactive 2px accent progress hairline along bottom edge
    Item {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 6

        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: 2
            color: TitanTheme.bgTrack

            Rectangle {
                anchors.left: parent.left
                anchors.top: parent.top
                anchors.bottom: parent.bottom
                width: Math.max(0, Math.min(parent.width, parent.width * root.progress))
                color: TitanTheme.accent
                Behavior on width { NumberAnimation { duration: 180; easing.type: Easing.OutCubic } }
            }
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: (mouse) => {
                if (width > 0 && typeof mprisCtrl !== "undefined" && mprisCtrl) {
                    mprisCtrl.seek(Math.max(0.0, Math.min(1.0, mouse.x / width)))
                }
            }
        }
    }
}
