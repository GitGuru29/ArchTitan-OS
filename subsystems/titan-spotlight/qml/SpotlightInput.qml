import QtQuick
import ArchTitan.TitanUI

Rectangle {
    id: inputRoot
    height: 54
    radius: 16
    color: TitanTheme.alphaColor(TitanTheme.textHigh, TitanTheme.isDark ? 0.058 : 0.04)
    border.color: TitanTheme.alphaColor(TitanTheme.textHigh, 0.25)
    signal previewPressed()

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

        Item {
            id: modeGlyph
            width: 34
            height: 28
            anchors.verticalCenter: parent.verticalCenter

            Rectangle {
                visible: !inputRoot.isSpecialMode
                x: 5
                y: 2
                width: 19
                height: 19
                radius: width / 2
                color: "transparent"
                border.width: 2
                border.color: TitanTheme.textHigh
                Rectangle {
                    x: 14
                    y: 18
                    width: 12
                    height: 2
                    rotation: 45
                    radius: 1
                    color: TitanTheme.textHigh
                }
            }
            Text {
                visible: inputRoot.isSpecialMode
                anchors.centerIn: parent
                text: spotlight.isClipboardMode ? "󰅍" : spotlight.hasCalcResult ? "󰃬"
                      : spotlight.isCommandMode ? "󰞷" : "󰉋"
                font.family: TitanTheme.monoFamily
                font.pixelSize: 23
                color: inputRoot.modeAccent
            }
        }

        // Remove the clipboard filter without clearing the query.
        Rectangle {
            id: clipTag
            anchors.verticalCenter: parent.verticalCenter
            visible: spotlight.isClipboardMode && inputRoot.width > 425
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
            width: Math.max(30, parent.width
                   - modeGlyph.width - 14
                   - (clipTag.visible ? (clipTag.width + 14) : 0)
                   - (rightControls.width > 0 ? (rightControls.width + 14) : 0))

            TextInput {
                id: textInput
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.verticalCenter: parent.verticalCenter
                font.family: TitanTheme.fontFamily
                font.pixelSize: 22
                font.weight: TitanTheme.weightSemiBold
                cursorDelegate: Rectangle {
                    width: 2
                    color: inputRoot.modeAccent
                    visible: textInput.activeFocus
                }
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
                          : "Search apps, files, calculations or >commands"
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
                    } else if (ctrl && event.key === Qt.Key_I) {
                        inputRoot.previewPressed();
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
                visible: spotlight.hasCalcResult && inputRoot.width > 500
                height: 26
                width: visible ? Math.min(inputRoot.width * 0.38, Math.ceil(calcPillMetrics.advanceWidth) + 18) : 0
                radius: 7
                color: TitanTheme.alphaColor(TitanTheme.teal, 0.16)
                border.width: 1
                border.color: TitanTheme.alphaColor(TitanTheme.teal, 0.36)

                TextMetrics {
                    id: calcPillMetrics
                    font: calcPillText.font
                    text: calcPillText.text
                }

                Text {
                    id: calcPillText
                    width: Math.max(0, parent.width - 16)
                    elide: Text.ElideRight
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

            Rectangle {
                anchors.verticalCenter: parent.verticalCenter
                width: 43
                height: 27
                radius: 7
                color: TitanTheme.alphaColor(TitanTheme.textHigh, escMouse.containsMouse ? 0.15 : 0.06)
                border.color: TitanTheme.alphaColor(TitanTheme.textHigh, 0.2)

                Text {
                    anchors.centerIn: parent
                    text: "esc"
                    color: TitanTheme.textHigh
                    font.family: TitanTheme.fontFamily
                    font.pixelSize: 14
                }
                MouseArea {
                    id: escMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: inputRoot.escapePressed()
                }
            }
        }
    }
}
