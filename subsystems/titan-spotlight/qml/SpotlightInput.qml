import QtQuick
import ArchTitan.TitanUI
import "qrc:/ui"

/**
 * SpotlightInput — Clean, unboxed macOS Spotlight / Raycast search bar (56px).
 * Zero decorative clutter: pure glyph, crisp typography, subtle inline badges only when active.
 */
Item {
    id: inputRoot
    height: 56

    property color modeAccent: TitanTheme.accent
    property alias text: textInput.text
    property alias inputItem: textInput

    signal escapePressed()
    signal returnPressed()
    signal secondaryReturnPressed()
    signal upPressed()
    signal downPressed()
    signal pageUpPressed()
    signal pageDownPressed()

    function syncFromController() {
        if (textInput.text !== spotlight.query) {
            textInput.text = spotlight.query;
        }
    }

    Connections {
        target: spotlight
        function onQueryChanged() {
            inputRoot.syncFromController();
        }
    }

    readonly property bool isSpecialMode: spotlight.isClipboardMode || spotlight.hasCalcResult || spotlight.isCommandMode || spotlight.isFileMode

    Row {
        anchors.fill: parent
        anchors.leftMargin: 18
        anchors.rightMargin: 16
        spacing: 14

        // 1. Clean Unboxed Search / Mode Icon
        Text {
            id: modeGlyph
            anchors.verticalCenter: parent.verticalCenter
            text: {
                if (spotlight.isClipboardMode) return "󰅍";
                if (spotlight.hasCalcResult) return "󰃬";
                if (spotlight.isCommandMode) return "󰞷";
                if (spotlight.isFileMode) return "󰉋";
                return "󰍉";
            }
            font.family: TitanTheme.monoFamily
            font.pixelSize: 20
            color: inputRoot.isSpecialMode ? inputRoot.modeAccent : TitanTheme.textMid

            Behavior on color { ColorAnimation { duration: 120 } }
        }

        // 2. Removable Clipboard Mode Tag (only visible in Clipboard mode)
        Rectangle {
            id: clipTag
            anchors.verticalCenter: parent.verticalCenter
            visible: spotlight.isClipboardMode
            height: 24
            width: visible ? (clipTagRow.implicitWidth + 14) : 0
            radius: 6
            color: TitanTheme.alphaColor(inputRoot.modeAccent, 0.16)
            border.width: 1
            border.color: TitanTheme.alphaColor(inputRoot.modeAccent, 0.38)

            Row {
                id: clipTagRow
                anchors.centerIn: parent
                spacing: 6

                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: "Clipboard"
                    font.family: TitanTheme.fontFamily
                    font.pixelSize: 11
                    font.weight: TitanTheme.weightSemiBold
                    color: inputRoot.modeAccent
                }

                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: "✕"
                    font.family: TitanTheme.fontFamily
                    font.pixelSize: 9
                    font.weight: TitanTheme.weightBold
                    color: inputRoot.modeAccent
                }
            }

            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.PointingHandCursor
                onClicked: {
                    spotlight.isClipboardMode = false;
                    textInput.forceActiveFocus();
                }
            }
        }

        // 3. Main TextInput
        Item {
            id: inputContainer
            anchors.verticalCenter: parent.verticalCenter
            height: parent.height
            width: Math.max(120, parent.width
                   - modeGlyph.width - 14
                   - (clipTag.visible ? (clipTag.width + 14) : 0)
                   - (rightControls.width > 0 ? (rightControls.width + 12) : 0))

            TextInput {
                id: textInput
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                font.family: TitanTheme.fontFamily
                font.pixelSize: 18
                font.weight: TitanTheme.weightRegular
                color: TitanTheme.textHigh
                selectionColor: TitanTheme.alphaColor(TitanTheme.accent, 0.40)
                selectedTextColor: TitanTheme.textHigh
                clip: true
                focus: true

                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.left: parent.left
                    anchors.right: parent.right
                    text: spotlight.isClipboardMode
                          ? "Search clipboard history..."
                          : "Search apps, files, math, or >command..."
                    font.family: textInput.font.family
                    font.pixelSize: 17
                    font.weight: TitanTheme.weightRegular
                    color: TitanTheme.textLow
                    elide: Text.ElideRight
                    visible: !textInput.text && !textInput.inputMethodComposing
                }

                onTextChanged: {
                    if (spotlight.query !== text) {
                        spotlight.query = text;
                    }
                }

                Keys.onPressed: function(event) {
                    const ctrl = (event.modifiers & Qt.ControlModifier) !== 0;
                    const alt = (event.modifiers & Qt.AltModifier) !== 0;

                    if (event.key === Qt.Key_Escape) {
                        inputRoot.escapePressed();
                        event.accepted = true;
                    } else if (event.key === Qt.Key_Return || event.key === Qt.Key_Enter) {
                        if (ctrl) inputRoot.secondaryReturnPressed();
                        else inputRoot.returnPressed();
                        event.accepted = true;
                    } else if (event.key === Qt.Key_Up) {
                        inputRoot.upPressed();
                        event.accepted = true;
                    } else if (event.key === Qt.Key_Down) {
                        inputRoot.downPressed();
                        event.accepted = true;
                    } else if (event.key === Qt.Key_PageUp) {
                        inputRoot.pageUpPressed();
                        event.accepted = true;
                    } else if (event.key === Qt.Key_PageDown) {
                        inputRoot.pageDownPressed();
                        event.accepted = true;
                    } else if (event.key === Qt.Key_Tab) {
                        inputRoot.downPressed();
                        event.accepted = true;
                    } else if (event.key === Qt.Key_Backtab) {
                        inputRoot.upPressed();
                        event.accepted = true;
                    } else if (event.key === Qt.Key_Backspace && textInput.text.length === 0 && spotlight.isClipboardMode) {
                        spotlight.isClipboardMode = false;
                        event.accepted = true;
                    } else if (ctrl && event.key === Qt.Key_P) {
                        spotlight.togglePinCurrent();
                        event.accepted = true;
                    } else if (ctrl && event.key === Qt.Key_L) {
                        textInput.text = "";
                        event.accepted = true;
                    } else if (alt && event.key === Qt.Key_C) {
                        spotlight.toggleClipboardMode();
                        event.accepted = true;
                    } else if (ctrl && event.key >= Qt.Key_1 && event.key <= Qt.Key_9) {
                        const targetIdx = event.key - Qt.Key_1;
                        if (targetIdx < spotlight.results.length) {
                            spotlight.activate(targetIdx);
                        }
                        event.accepted = true;
                    }
                }
            }
        }

        // 4. Right Side: Instant Calc Answer OR Subtle Unboxed Clear/Shortcut
        Row {
            id: rightControls
            anchors.verticalCenter: parent.verticalCenter
            spacing: 10

            // Inline calculation pill (only when math/conversion matches)
            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                visible: spotlight.hasCalcResult
                height: 26
                width: visible ? (calcPillText.implicitWidth + 16) : 0
                radius: 7
                color: TitanTheme.alphaColor(TitanTheme.teal, 0.16)
                border.width: 1
                border.color: TitanTheme.alphaColor(TitanTheme.teal, 0.36)

                Text {
                    id: calcPillText
                    anchors.centerIn: parent
                    text: "= " + spotlight.calcResult
                    font.family: TitanTheme.monoFamily
                    font.pixelSize: 12
                    font.weight: TitanTheme.weightSemiBold
                    color: TitanTheme.teal
                }

                MouseArea {
                    anchors.fill: parent
                    cursorShape: Qt.PointingHandCursor
                    onClicked: spotlight.copyCalcResult()
                }
            }

            // Quiet unboxed Esc / Browse hint when idle & empty (zero circular button clutter!)
            Text {
                anchors.verticalCenter: parent.verticalCenter
                visible: !spotlight.expanded && textInput.text.length === 0 && !spotlight.isClipboardMode
                text: "↓"
                font.family: TitanTheme.monoFamily
                font.pixelSize: 13
                color: browseHintMouse.containsMouse ? TitanTheme.textHigh : TitanTheme.textLow
                opacity: browseHintMouse.containsMouse ? 1.0 : 0.65

                MouseArea {
                    id: browseHintMouse
                    anchors.fill: parent
                    anchors.margins: -6
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        spotlight.openBrowseMode();
                        textInput.forceActiveFocus();
                    }
                }
            }

            // Clean Clear X (only when typing)
            Text {
                anchors.verticalCenter: parent.verticalCenter
                visible: textInput.text.length > 0
                text: "✕"
                font.family: TitanTheme.fontFamily
                font.pixelSize: 12
                font.weight: TitanTheme.weightMedium
                color: clearMouse.containsMouse ? TitanTheme.textHigh : TitanTheme.textLow

                MouseArea {
                    id: clearMouse
                    anchors.fill: parent
                    anchors.margins: -6
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        textInput.text = "";
                        textInput.forceActiveFocus();
                    }
                }
            }
        }
    }
}
