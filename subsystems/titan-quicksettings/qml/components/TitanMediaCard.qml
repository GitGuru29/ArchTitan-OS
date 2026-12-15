import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import "../style"

/**
 * TitanMediaCard — ArchTitan Native MPRIS Now Playing & Media Controls Card.
 *
 * Driven strictly by real MPRIS telemetry via `mprisCtrl` (playerctl):
 * live album artwork, track title, artist, source player badge, interactive
 * seek bar, and Previous / Play-Pause / Next controls with honest idle state.
 */
Rectangle {
    id: root

    readonly property bool   hasMedia:   (typeof mprisCtrl !== "undefined" && mprisCtrl) ? mprisCtrl.hasMedia : false
    readonly property bool   isPlaying:  (typeof mprisCtrl !== "undefined" && mprisCtrl) ? mprisCtrl.isPlaying : false
    readonly property string trackTitle: (typeof mprisCtrl !== "undefined" && mprisCtrl && mprisCtrl.title.length > 0) ? mprisCtrl.title : "No media playing"
    readonly property string trackArtist:(typeof mprisCtrl !== "undefined" && mprisCtrl && mprisCtrl.artist.length > 0) ? mprisCtrl.artist : "Start playback to control media"
    readonly property string playerName: (typeof mprisCtrl !== "undefined" && mprisCtrl) ? mprisCtrl.playerName : ""
    readonly property string artUrl:     (typeof mprisCtrl !== "undefined" && mprisCtrl) ? mprisCtrl.artUrl : ""
    readonly property real   progress:   (typeof mprisCtrl !== "undefined" && mprisCtrl) ? mprisCtrl.progress : 0.0
    readonly property bool   hasLength:  (typeof mprisCtrl !== "undefined" && mprisCtrl) ? (mprisCtrl.length > 0) : false
    readonly property string posText:    (typeof mprisCtrl !== "undefined" && mprisCtrl) ? mprisCtrl.positionText : "0:00"
    readonly property string lenText:    (typeof mprisCtrl !== "undefined" && mprisCtrl) ? mprisCtrl.lengthText : "0:00"

    Layout.fillWidth: true
    implicitHeight: 86
    radius: 18
    color: TitanTheme.bgCard
    border.width: 1
    border.color: isPlaying ? TitanTheme.borderHover : TitanTheme.borderCard
    clip: true

    Behavior on border.color { ColorAnimation { duration: 180 } }

    // Subtle ambient violet sheen on left edge while playing
    Rectangle {
        visible: root.isPlaying
        anchors.fill: parent
        radius: parent.radius
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0.0; color: Qt.rgba(0.545, 0.361, 0.965, 0.14) }
            GradientStop { position: 0.45; color: "transparent" }
            GradientStop { position: 1.0; color: "transparent" }
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 12
        anchors.topMargin: 10
        anchors.bottomMargin: 10
        spacing: 12

        // ── Album Art / Music Emblem ─────────────────────────────────────────
        Rectangle {
            Layout.preferredWidth: 54
            Layout.preferredHeight: 54
            radius: 13
            clip: true
            border.width: 1
            border.color: root.isPlaying ? TitanTheme.borderActive : TitanTheme.borderCard
            gradient: Gradient {
                GradientStop {
                    position: 0.0
                    color: TitanTheme.isDark ? Qt.rgba(0.36, 0.22, 0.72, 0.55) : TitanTheme.accentFill
                }
                GradientStop {
                    position: 1.0
                    color: TitanTheme.isDark ? Qt.rgba(0.10, 0.08, 0.22, 0.90) : TitanTheme.bgInset
                }
            }

            Image {
                id: artImg
                anchors.fill: parent
                source: root.artUrl
                fillMode: Image.PreserveAspectCrop
                asynchronous: true
                smooth: true
                visible: status === Image.Ready && root.artUrl.length > 0
            }

            TitanIcon {
                anchors.centerIn: parent
                visible: !artImg.visible
                name: "music"
                size: 22
                color: root.hasMedia ? TitanTheme.violetBright : TitanTheme.textMuted
            }
        }

        // ── Metadata + Interactive Seek Bar ──────────────────────────────────
        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 2

            RowLayout {
                Layout.fillWidth: true
                spacing: 6

                Text {
                    Layout.fillWidth: true
                    text: root.trackTitle
                    font.family: TitanTheme.fontFamily
                    font.pixelSize: TitanTheme.sizeHeading
                    font.weight: Font.DemiBold
                    color: root.hasMedia ? TitanTheme.textPrimary : TitanTheme.textSecondary
                    elide: Text.ElideRight
                    renderType: Text.NativeRendering
                }

                Rectangle {
                    visible: root.hasMedia && root.playerName.length > 0
                    Layout.preferredWidth: Math.min(72, pBadge.implicitWidth + 10)
                    Layout.preferredHeight: 16
                    radius: 8
                    color: TitanTheme.accentFill
                    border.width: 1
                    border.color: TitanTheme.borderCard

                    Text {
                        id: pBadge
                        anchors.centerIn: parent
                        width: parent.width - 8
                        horizontalAlignment: Text.AlignHCenter
                        text: root.playerName
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: 9
                        font.weight: Font.Medium
                        color: TitanTheme.violetBright
                        elide: Text.ElideRight
                        renderType: Text.NativeRendering
                    }
                }
            }

            Text {
                Layout.fillWidth: true
                text: root.trackArtist
                font.family: TitanTheme.fontFamily
                font.pixelSize: TitanTheme.sizeSmall
                color: TitanTheme.textMuted
                elide: Text.ElideRight
                renderType: Text.NativeRendering
            }

            Item { Layout.fillHeight: true }

            // Interactive seek track + timestamps (shown when media has duration)
            RowLayout {
                visible: root.hasMedia && root.hasLength
                Layout.fillWidth: true
                spacing: 6

                Text {
                    text: root.posText
                    font.family: TitanTheme.monoFamily
                    font.pixelSize: 9
                    color: TitanTheme.textMuted
                    renderType: Text.NativeRendering
                }

                Item {
                    id: seekBar
                    Layout.fillWidth: true
                    Layout.preferredHeight: 14

                    Rectangle {
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.left: parent.left
                        anchors.right: parent.right
                        height: 4
                        radius: 2
                        color: TitanTheme.bgTrack

                        Rectangle {
                            anchors.left: parent.left
                            anchors.top: parent.top
                            anchors.bottom: parent.bottom
                            width: Math.max(0, Math.min(parent.width, parent.width * root.progress))
                            radius: 2
                            gradient: Gradient {
                                orientation: Gradient.Horizontal
                                GradientStop { position: 0.0; color: TitanTheme.gradSliderStart }
                                GradientStop { position: 1.0; color: TitanTheme.gradSliderEnd }
                            }
                        }
                    }

                    MouseArea {
                        anchors.fill: parent
                        cursorShape: Qt.PointingHandCursor
                        onClicked: (m) => {
                            if (width > 0 && typeof mprisCtrl !== "undefined" && mprisCtrl) {
                                mprisCtrl.seek(Math.max(0.0, Math.min(1.0, m.x / width)))
                            }
                        }
                    }
                }

                Text {
                    text: root.lenText
                    font.family: TitanTheme.monoFamily
                    font.pixelSize: 9
                    color: TitanTheme.textMuted
                    renderType: Text.NativeRendering
                }
            }
        }

        // ── Transport Controls (Prev / Play-Pause / Next) ────────────────────
        RowLayout {
            spacing: 4

            // Previous
            Rectangle {
                Layout.preferredWidth: 28
                Layout.preferredHeight: 28
                radius: 9
                color: prevMa.containsMouse && root.hasMedia ? TitanTheme.bgCardHover : "transparent"
                opacity: root.hasMedia ? 1.0 : 0.35

                TitanIcon {
                    anchors.centerIn: parent
                    name: "prev"
                    size: 14
                    color: TitanTheme.textPrimary
                    filled: true
                }

                MouseArea {
                    id: prevMa
                    anchors.fill: parent
                    enabled: root.hasMedia
                    hoverEnabled: true
                    cursorShape: root.hasMedia ? Qt.PointingHandCursor : Qt.ArrowCursor
                    onClicked: if (typeof mprisCtrl !== "undefined" && mprisCtrl) mprisCtrl.previous()
                }
            }

            // Play / Pause (Glowing Violet Pill Circle)
            Rectangle {
                Layout.preferredWidth: 34
                Layout.preferredHeight: 34
                radius: 17
                opacity: root.hasMedia ? 1.0 : 0.40
                border.width: 1
                border.color: root.isPlaying ? TitanTheme.borderActive : TitanTheme.borderHover
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop {
                        position: 0.0
                        color: root.isPlaying ? TitanTheme.gradControlEnd
                             : (playMa.containsMouse ? Qt.lighter(TitanTheme.gradControlStart, 1.08) : TitanTheme.gradControlStart)
                    }
                    GradientStop {
                        position: 1.0
                        color: root.isPlaying ? TitanTheme.gradControlStart
                             : (playMa.containsMouse ? Qt.lighter(TitanTheme.gradControlEnd, 1.08) : TitanTheme.gradControlEnd)
                    }
                }
                scale: playMa.pressed ? 0.92 : 1.0
                Behavior on scale { NumberAnimation { duration: 90 } }

                TitanIcon {
                    anchors.centerIn: parent
                    anchors.horizontalCenterOffset: root.isPlaying ? 0 : 1
                    name: root.isPlaying ? "pause" : "play"
                    size: 15
                    color: TitanTheme.onGradControl
                    filled: true
                }

                MouseArea {
                    id: playMa
                    anchors.fill: parent
                    enabled: root.hasMedia
                    hoverEnabled: true
                    cursorShape: root.hasMedia ? Qt.PointingHandCursor : Qt.ArrowCursor
                    onClicked: if (typeof mprisCtrl !== "undefined" && mprisCtrl) mprisCtrl.playPause()
                }
            }

            // Next
            Rectangle {
                Layout.preferredWidth: 28
                Layout.preferredHeight: 28
                radius: 9
                color: nextMa.containsMouse && root.hasMedia ? TitanTheme.bgCardHover : "transparent"
                opacity: root.hasMedia ? 1.0 : 0.35

                TitanIcon {
                    anchors.centerIn: parent
                    name: "next"
                    size: 14
                    color: TitanTheme.textPrimary
                    filled: true
                }

                MouseArea {
                    id: nextMa
                    anchors.fill: parent
                    enabled: root.hasMedia
                    hoverEnabled: true
                    cursorShape: root.hasMedia ? Qt.PointingHandCursor : Qt.ArrowCursor
                    onClicked: if (typeof mprisCtrl !== "undefined" && mprisCtrl) mprisCtrl.next()
                }
            }
        }
    }
}

