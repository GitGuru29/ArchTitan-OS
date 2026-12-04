import QtQuick
import ArchTitan.TitanUI

/**
 * SpotlightFooter — Ultra-clean translucent ArchTitan status & shortcut footer (34px).
 */
Item {
    id: footerRoot
    height: 34

    property color modeAccent: TitanTheme.accent

    readonly property var currentItem: (spotlight.results && spotlight.selectedIndex >= 0 && spotlight.selectedIndex < spotlight.results.length)
                                       ? spotlight.results[spotlight.selectedIndex]
                                       : null
    readonly property string itemType: currentItem ? (currentItem.type || "") : ""

    // Soft fading top hairline
    Rectangle {
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        height: 1
        gradient: Gradient {
            orientation: Gradient.Horizontal
            GradientStop { position: 0.0; color: "transparent" }
            GradientStop { position: 0.15; color: TitanTheme.alphaColor(TitanTheme.textHigh, 0.09) }
            GradientStop { position: 0.85; color: TitanTheme.alphaColor(TitanTheme.textHigh, 0.09) }
            GradientStop { position: 1.0; color: "transparent" }
        }
    }

    Item {
        anchors.fill: parent
        anchors.leftMargin: 16
        anchors.rightMargin: 16

        // Left: Live Context Dot + Counter
        Row {
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            spacing: 8

            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: 6
                height: 6
                radius: 3
                color: footerRoot.modeAccent
                Behavior on color { ColorAnimation { duration: 180 } }
            }

            Text {
                anchors.verticalCenter: parent.verticalCenter
                text: {
                    const n = spotlight.results ? spotlight.results.length : 0;
                    if (spotlight.isClipboardMode) return "Clipboard · " + n;
                    if (spotlight.hasCalcResult) return spotlight.calcKind;
                    if (spotlight.isFileMode) return "Files · " + n;
                    if (spotlight.isCommandMode) return "Terminal";
                    return n + (n === 1 ? " match" : " matches");
                }
                font.family: TitanTheme.fontFamily
                font.pixelSize: 11
                font.weight: TitanTheme.weightMedium
                color: TitanTheme.textLow
            }
        }

        // Right: Minimal Keycap Hints
        Row {
            anchors.right: parent.right
            anchors.verticalCenter: parent.verticalCenter
            spacing: 14

            Row {
                spacing: 5
                anchors.verticalCenter: parent.verticalCenter
                visible: footerRoot.itemType === "app" || footerRoot.itemType === "file" || footerRoot.itemType === "folder"

                Rectangle {
                    height: 18
                    width: secKeyText.implicitWidth + 10
                    radius: 5
                    color: TitanTheme.alphaColor(TitanTheme.textHigh, 0.07)
                    border.width: 1
                    border.color: TitanTheme.alphaColor(TitanTheme.textHigh, 0.10)
                    anchors.verticalCenter: parent.verticalCenter
                    Text {
                        id: secKeyText
                        anchors.centerIn: parent
                        text: footerRoot.itemType === "app" ? "^P" : "^⏎"
                        font.family: TitanTheme.monoFamily
                        font.pixelSize: 9
                        font.weight: TitanTheme.weightSemiBold
                        color: TitanTheme.textMid
                    }
                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: footerRoot.itemType === "app"
                          ? ((footerRoot.currentItem && footerRoot.currentItem.pinned) ? "Unpin" : "Pin")
                          : "Reveal"
                    font.family: TitanTheme.fontFamily
                    font.pixelSize: 10
                    color: TitanTheme.textLow
                }
            }

            Row {
                spacing: 5
                anchors.verticalCenter: parent.verticalCenter
                Rectangle {
                    height: 18
                    width: clipKeyText.implicitWidth + 10
                    radius: 5
                    color: TitanTheme.alphaColor(TitanTheme.textHigh, 0.07)
                    border.width: 1
                    border.color: TitanTheme.alphaColor(TitanTheme.textHigh, 0.10)
                    anchors.verticalCenter: parent.verticalCenter
                    Text {
                        id: clipKeyText
                        anchors.centerIn: parent
                        text: "Alt+C"
                        font.family: TitanTheme.monoFamily
                        font.pixelSize: 9
                        font.weight: TitanTheme.weightSemiBold
                        color: TitanTheme.textMid
                    }
                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: spotlight.isClipboardMode ? "Search" : "Clip"
                    font.family: TitanTheme.fontFamily
                    font.pixelSize: 10
                    color: TitanTheme.textLow
                }
            }

            Row {
                spacing: 5
                anchors.verticalCenter: parent.verticalCenter
                Rectangle {
                    height: 18
                    width: 20
                    radius: 5
                    color: TitanTheme.alphaColor(footerRoot.modeAccent, 0.16)
                    border.width: 1
                    border.color: TitanTheme.alphaColor(footerRoot.modeAccent, 0.35)
                    anchors.verticalCenter: parent.verticalCenter
                    Text {
                        anchors.centerIn: parent
                        text: "⏎"
                        font.family: TitanTheme.monoFamily
                        font.pixelSize: 10
                        font.weight: TitanTheme.weightBold
                        color: TitanTheme.textHigh
                    }
                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: footerRoot.itemType === "calc" || footerRoot.itemType === "clipboard" ? "Copy" : "Open"
                    font.family: TitanTheme.fontFamily
                    font.pixelSize: 10
                    color: TitanTheme.textMid
                }
            }
        }
    }
}
