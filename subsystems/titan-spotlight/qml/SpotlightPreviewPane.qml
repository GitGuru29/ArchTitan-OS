import QtQuick
import QtQuick.Layouts
import QtQuick.Controls
import ArchTitan.TitanUI
import "qrc:/ui"

/**
 * SpotlightPreviewPane — Inset Smoked-Glass Detail Stage.
 * Recessed obsidian card with radial accent halo behind hero icons/results,
 * Quick Look spec sheet, live code/text previews, and luminous pill actions.
 */
Item {
    id: paneRoot

    property color modeAccent: TitanTheme.accent
    property bool liquidGlass: true
    property real glassAlpha: 0.45

    readonly property var currentItem: (spotlight.results && spotlight.selectedIndex >= 0 && spotlight.selectedIndex < spotlight.results.length)
                                       ? spotlight.results[spotlight.selectedIndex]
                                       : null
    readonly property string itemType: currentItem ? (currentItem.type || "") : ""

    property string decodedClipboardText: ""
    property string decodedFilePreview: ""
    property int decodedFolderCount: 0

    function refreshPreviewData() {
        decodedClipboardText = "";
        decodedFilePreview = "";
        decodedFolderCount = 0;

        if (!currentItem) return;
        if (itemType === "clipboard" && currentItem.rawLine) {
            decodedClipboardText = spotlight.clipboardFullText(currentItem.rawLine);
        } else if (itemType === "file" && currentItem.path) {
            decodedFilePreview = spotlight.filePreviewText(currentItem.path);
        } else if (itemType === "folder" && currentItem.path) {
            decodedFolderCount = spotlight.folderItemCount(currentItem.path);
        }
    }

    onCurrentItemChanged: refreshPreviewData()

    // ── Recessed Smoked-Glass Stage Card ─────────────────────────────────────
    Rectangle {
        id: stageCard
        anchors.fill: parent
        anchors.topMargin: 10
        anchors.bottomMargin: 10
        anchors.leftMargin: 4
        anchors.rightMargin: 12
        radius: 15
        clip: true

        color: paneRoot.liquidGlass
               ? (TitanTheme.isDark
                  ? TitanTheme.alphaColor(TitanTheme.crust, Math.max(0.18, paneRoot.glassAlpha * 0.45))
                  : TitanTheme.alphaColor(TitanTheme.base, Math.max(0.25, paneRoot.glassAlpha * 0.48)))
               : (TitanTheme.isDark
                  ? TitanTheme.alphaColor(TitanTheme.crust, 0.42)
                  : TitanTheme.alphaColor(TitanTheme.base, 0.55))
        border.width: 1
        border.color: TitanTheme.alphaColor(TitanTheme.textHigh, paneRoot.liquidGlass ? (TitanTheme.isDark ? 0.12 : 0.28) : (TitanTheme.isDark ? 0.08 : 0.14))

        // Subtle inner top specular reflection inside stage
        Rectangle {
            anchors.top: parent.top
            anchors.horizontalCenter: parent.horizontalCenter
            width: parent.width - 32
            height: 1
            gradient: Gradient {
                orientation: Gradient.Horizontal
                GradientStop { position: 0.0; color: "transparent" }
                GradientStop { position: 0.5; color: TitanTheme.alphaColor(TitanTheme.textHigh, 0.16) }
                GradientStop { position: 1.0; color: "transparent" }
            }
        }

        // ── 1. Calculator / Unit / Base Converter Stage ──────────────────────
        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 18
            spacing: 12
            visible: paneRoot.itemType === "calc"

            Item { Layout.fillHeight: true; Layout.maximumHeight: 14 }

            // Kind Tag
            Rectangle {
                Layout.alignment: Qt.AlignHCenter
                height: 22
                implicitWidth: kindLabel.implicitWidth + 18
                radius: 11
                color: TitanTheme.alphaColor(paneRoot.modeAccent, 0.16)
                border.width: 1
                border.color: TitanTheme.alphaColor(paneRoot.modeAccent, 0.38)

                Text {
                    id: kindLabel
                    anchors.centerIn: parent
                    text: paneRoot.currentItem ? (paneRoot.currentItem.kind || "Calculator") : "Calculator"
                    font.family: TitanTheme.fontFamily
                    font.pixelSize: 10
                    font.weight: TitanTheme.weightSemiBold
                    font.letterSpacing: 0.4
                    color: paneRoot.modeAccent
                }
            }

            // Formula
            Text {
                Layout.fillWidth: true
                text: paneRoot.currentItem ? (paneRoot.currentItem.formula || "") : ""
                font.family: TitanTheme.monoFamily
                font.pixelSize: 13
                color: TitanTheme.textMid
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WrapAnywhere
                maximumLineCount: 2
                elide: Text.ElideRight
            }

            // Hero Result Value (clean, zero hard-edged oval blobs)
            Text {
                id: heroCalcText
                Layout.fillWidth: true
                text: paneRoot.currentItem ? (paneRoot.currentItem.result || "") : ""
                font.family: TitanTheme.monoFamily
                font.pixelSize: text.length > 14 ? 22 : (text.length > 9 ? 28 : 34)
                font.weight: TitanTheme.weightBold
                color: TitanTheme.textHigh
                horizontalAlignment: Text.AlignHCenter
                wrapMode: Text.WrapAnywhere
                maximumLineCount: 2
            }

            // Structured Monospace Breakdown Table
            Rectangle {
                Layout.fillWidth: true
                visible: paneRoot.currentItem && paneRoot.currentItem.breakdown && paneRoot.currentItem.breakdown.length > 0
                implicitHeight: breakdownCol.implicitHeight + 20
                radius: 11
                color: TitanTheme.alphaColor(TitanTheme.surface0, 0.35)
                border.width: 1
                border.color: TitanTheme.alphaColor(TitanTheme.textHigh, 0.08)

                Column {
                    id: breakdownCol
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 6

                    Repeater {
                        model: (paneRoot.currentItem && paneRoot.currentItem.breakdown) ? paneRoot.currentItem.breakdown : []
                        delegate: Text {
                            width: breakdownCol.width
                            text: modelData
                            font.family: TitanTheme.monoFamily
                            font.pixelSize: 11
                            color: TitanTheme.textMid
                            elide: Text.ElideRight
                        }
                    }
                }
            }

            Item { Layout.fillHeight: true }

            // Luminous Glass Action Pill
            Rectangle {
                Layout.fillWidth: true
                height: 36
                radius: 11
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0.0; color: calcCopyMouse.containsMouse ? TitanTheme.alphaColor(paneRoot.modeAccent, 0.38) : TitanTheme.alphaColor(paneRoot.modeAccent, 0.26) }
                    GradientStop { position: 1.0; color: calcCopyMouse.containsMouse ? TitanTheme.alphaColor(paneRoot.modeAccent, 0.26) : TitanTheme.alphaColor(paneRoot.modeAccent, 0.14) }
                }
                border.width: 1
                border.color: TitanTheme.alphaColor(paneRoot.modeAccent, 0.55)

                Row {
                    anchors.centerIn: parent
                    spacing: 8
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: "Copy Result"
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: 12
                        font.weight: TitanTheme.weightSemiBold
                        color: TitanTheme.textHigh
                    }
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: "⏎"
                        font.family: TitanTheme.monoFamily
                        font.pixelSize: 11
                        color: paneRoot.modeAccent
                    }
                }

                MouseArea {
                    id: calcCopyMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: spotlight.activateCurrent()
                }
            }
        }

        // ── 2. Clipboard Multi-Line Inspector ────────────────────────────────
        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 16
            spacing: 10
            visible: paneRoot.itemType === "clipboard"

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Text {
                    text: "󰅍"
                    font.family: TitanTheme.monoFamily
                    font.pixelSize: 14
                    color: paneRoot.modeAccent
                }

                Text {
                    text: "Clipboard"
                    font.family: TitanTheme.fontFamily
                    font.pixelSize: 12
                    font.weight: TitanTheme.weightSemiBold
                    color: TitanTheme.textHigh
                    Layout.fillWidth: true
                }

                Text {
                    readonly property int charCnt: paneRoot.decodedClipboardText.length
                    readonly property int lineCnt: charCnt > 0 ? paneRoot.decodedClipboardText.split("\n").length : 0
                    text: charCnt + "c · " + lineCnt + "L"
                    font.family: TitanTheme.monoFamily
                    font.pixelSize: 10
                    color: TitanTheme.textLow
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: 11
                color: TitanTheme.alphaColor(TitanTheme.surface0, 0.30)
                border.width: 1
                border.color: TitanTheme.alphaColor(TitanTheme.textHigh, 0.07)
                clip: true

                Flickable {
                    anchors.fill: parent
                    anchors.margins: 12
                    contentWidth: width
                    contentHeight: clipBodyText.implicitHeight
                    boundsBehavior: Flickable.StopAtBounds
                    clip: true

                    ScrollBar.vertical: ScrollBar {
                        policy: ScrollBar.AsNeeded
                        width: 4
                        contentItem: Rectangle {
                            implicitWidth: 3
                            radius: 2
                            color: TitanTheme.alphaColor(TitanTheme.textMid, 0.35)
                        }
                        background: Item {}
                    }

                    Text {
                        id: clipBodyText
                        width: parent.width
                        text: paneRoot.decodedClipboardText
                        font.family: TitanTheme.monoFamily
                        font.pixelSize: 12
                        lineHeight: 1.4
                        color: TitanTheme.textHigh
                        wrapMode: Text.WrapAnywhere
                    }
                }
            }

            Rectangle {
                Layout.fillWidth: true
                height: 36
                radius: 11
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0.0; color: clipCopyMouse.containsMouse ? TitanTheme.alphaColor(paneRoot.modeAccent, 0.38) : TitanTheme.alphaColor(paneRoot.modeAccent, 0.26) }
                    GradientStop { position: 1.0; color: clipCopyMouse.containsMouse ? TitanTheme.alphaColor(paneRoot.modeAccent, 0.26) : TitanTheme.alphaColor(paneRoot.modeAccent, 0.14) }
                }
                border.width: 1
                border.color: TitanTheme.alphaColor(paneRoot.modeAccent, 0.55)

                Row {
                    anchors.centerIn: parent
                    spacing: 8
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: "Copy to Clipboard"
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: 12
                        font.weight: TitanTheme.weightSemiBold
                        color: TitanTheme.textHigh
                    }
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: "⏎"
                        font.family: TitanTheme.monoFamily
                        font.pixelSize: 11
                        color: paneRoot.modeAccent
                    }
                }

                MouseArea {
                    id: clipCopyMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: spotlight.activateCurrent()
                }
            }
        }

        // ── 3. File & Folder Quick Look Stage ────────────────────────────────
        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 16
            spacing: 10
            visible: paneRoot.itemType === "file" || paneRoot.itemType === "folder"

            RowLayout {
                Layout.fillWidth: true
                spacing: 12

                Rectangle {
                    width: 42
                    height: 42
                    radius: 12
                    color: TitanTheme.alphaColor(TitanTheme.info, 0.16)
                    border.width: 1
                    border.color: TitanTheme.alphaColor(TitanTheme.info, 0.38)

                    Text {
                        anchors.centerIn: parent
                        text: paneRoot.itemType === "folder" ? "󰉋" : "󰈙"
                        font.family: TitanTheme.monoFamily
                        font.pixelSize: 20
                        color: TitanTheme.info
                    }
                }

                ColumnLayout {
                    Layout.fillWidth: true
                    spacing: 2

                    Text {
                        Layout.fillWidth: true
                        text: paneRoot.currentItem ? (paneRoot.currentItem.title || "") : ""
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: 14
                        font.weight: TitanTheme.weightBold
                        color: TitanTheme.textHigh
                        elide: Text.ElideMiddle
                    }

                    Text {
                        Layout.fillWidth: true
                        text: {
                            if (!paneRoot.currentItem) return "";
                            if (paneRoot.itemType === "folder") {
                                return paneRoot.decodedFolderCount + (paneRoot.decodedFolderCount === 1 ? " item" : " items")
                                       + " · " + (paneRoot.currentItem.modifiedText || "");
                            }
                            return (paneRoot.currentItem.sizeText || "") + " · " + (paneRoot.currentItem.modifiedText || "");
                        }
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: 11
                        color: TitanTheme.textLow
                    }
                }
            }

            // Path Bar
            Text {
                Layout.fillWidth: true
                text: paneRoot.currentItem ? (paneRoot.currentItem.displayPath || "") : ""
                font.family: TitanTheme.monoFamily
                font.pixelSize: 11
                color: TitanTheme.textMid
                elide: Text.ElideMiddle
            }

            // Live Text Snippet Preview Card
            Rectangle {
                Layout.fillWidth: true
                Layout.fillHeight: true
                radius: 11
                color: TitanTheme.alphaColor(TitanTheme.surface0, 0.30)
                border.width: 1
                border.color: TitanTheme.alphaColor(TitanTheme.textHigh, 0.07)
                clip: true

                Flickable {
                    anchors.fill: parent
                    anchors.margins: 10
                    contentWidth: width
                    contentHeight: fileSnippet.implicitHeight
                    visible: paneRoot.decodedFilePreview.length > 0
                    boundsBehavior: Flickable.StopAtBounds
                    clip: true

                    Text {
                        id: fileSnippet
                        width: parent.width
                        text: paneRoot.decodedFilePreview
                        font.family: TitanTheme.monoFamily
                        font.pixelSize: 11
                        lineHeight: 1.38
                        color: TitanTheme.textMid
                        wrapMode: Text.WrapAnywhere
                    }
                }

                Column {
                    anchors.centerIn: parent
                    spacing: 6
                    visible: paneRoot.decodedFilePreview.length === 0

                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: paneRoot.itemType === "folder" ? "󰝰" : "󰈔"
                        font.family: TitanTheme.monoFamily
                        font.pixelSize: 28
                        color: TitanTheme.alphaColor(TitanTheme.info, 0.65)
                    }
                    Text {
                        anchors.horizontalCenter: parent.horizontalCenter
                        text: paneRoot.itemType === "folder"
                              ? (paneRoot.decodedFolderCount + " entries inside")
                              : (paneRoot.currentItem ? (paneRoot.currentItem.category || "File") : "File")
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: 11
                        color: TitanTheme.textLow
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Rectangle {
                    Layout.fillWidth: true
                    height: 34
                    radius: 10
                    gradient: Gradient {
                        orientation: Gradient.Horizontal
                        GradientStop { position: 0.0; color: fileOpenMouse.containsMouse ? TitanTheme.alphaColor(TitanTheme.info, 0.36) : TitanTheme.alphaColor(TitanTheme.info, 0.24) }
                        GradientStop { position: 1.0; color: fileOpenMouse.containsMouse ? TitanTheme.alphaColor(TitanTheme.info, 0.24) : TitanTheme.alphaColor(TitanTheme.info, 0.14) }
                    }
                    border.width: 1
                    border.color: TitanTheme.alphaColor(TitanTheme.info, 0.50)

                    Text {
                        anchors.centerIn: parent
                        text: paneRoot.itemType === "folder" ? "Open Folder  ⏎" : "Open  ⏎"
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: 12
                        font.weight: TitanTheme.weightSemiBold
                        color: TitanTheme.textHigh
                    }

                    MouseArea {
                        id: fileOpenMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: spotlight.activateCurrent()
                    }
                }

                Rectangle {
                    implicitWidth: copyPathLabel.implicitWidth + 20
                    height: 34
                    radius: 10
                    color: copyPathMouse.containsMouse ? TitanTheme.alphaColor(TitanTheme.textHigh, 0.12) : TitanTheme.alphaColor(TitanTheme.textHigh, 0.06)
                    border.width: 1
                    border.color: TitanTheme.alphaColor(TitanTheme.textHigh, 0.12)

                    Text {
                        id: copyPathLabel
                        anchors.centerIn: parent
                        text: "Copy Path"
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: 11
                        font.weight: TitanTheme.weightMedium
                        color: TitanTheme.textHigh
                    }

                    MouseArea {
                        id: copyPathMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: spotlight.copyCurrentDetail()
                    }
                }
            }
        }

        // ── 4. Application / Command / System / Web Quick Look Stage ─────────
        ColumnLayout {
            anchors.fill: parent
            anchors.margins: 18
            spacing: 10
            visible: paneRoot.currentItem !== null &&
                     paneRoot.itemType !== "calc" &&
                     paneRoot.itemType !== "clipboard" &&
                     paneRoot.itemType !== "file" &&
                     paneRoot.itemType !== "folder"

            Item { Layout.fillHeight: true; Layout.maximumHeight: 10 }

            // Clean 64x64 Hero Icon (no fake concentric circles!)
            Item {
                Layout.alignment: Qt.AlignHCenter
                width: 68
                height: 68

                Image {
                    id: heroImg
                    anchors.centerIn: parent
                    width: 60
                    height: 60
                    source: (paneRoot.itemType === "app" && paneRoot.currentItem && paneRoot.currentItem.icon)
                            ? ("image://icon/" + paneRoot.currentItem.icon) : ""
                    fillMode: Image.PreserveAspectFit
                    smooth: true
                    mipmap: true
                    asynchronous: true
                    visible: status === Image.Ready
                }

                Rectangle {
                    anchors.fill: parent
                    radius: 16
                    visible: !heroImg.visible
                    color: TitanTheme.alphaColor(TitanTheme.surface1, 0.45)
                    border.width: 1
                    border.color: TitanTheme.alphaColor(TitanTheme.textHigh, 0.10)

                    Text {
                        anchors.centerIn: parent
                        text: paneRoot.itemType === "command" ? "󰞷" :
                              paneRoot.itemType === "system" ? "󰒓" :
                              paneRoot.itemType === "web" ? "󰖟" : "󰀻"
                        font.family: TitanTheme.monoFamily
                        font.pixelSize: 28
                        color: paneRoot.modeAccent
                    }
                }
            }

            // Title
            Text {
                Layout.fillWidth: true
                text: paneRoot.currentItem ? (paneRoot.currentItem.title || "") : ""
                font.family: paneRoot.itemType === "command" ? TitanTheme.monoFamily : TitanTheme.fontFamily
                font.pixelSize: 17
                font.weight: TitanTheme.weightBold
                color: TitanTheme.textHigh
                elide: Text.ElideRight
                horizontalAlignment: Text.AlignHCenter
            }

            // Description
            Text {
                Layout.fillWidth: true
                text: paneRoot.currentItem ? (paneRoot.currentItem.description || paneRoot.currentItem.subtitle || "") : ""
                font.family: TitanTheme.fontFamily
                font.pixelSize: 12
                lineHeight: 1.35
                color: TitanTheme.textMid
                wrapMode: Text.Wrap
                maximumLineCount: 2
                elide: Text.ElideRight
                horizontalAlignment: Text.AlignHCenter
            }

            // macOS Quick Look Metadata Spec Sheet
            Rectangle {
                Layout.fillWidth: true
                Layout.topMargin: 4
                implicitHeight: specCol.implicitHeight + 16
                radius: 11
                color: TitanTheme.alphaColor(TitanTheme.surface0, 0.28)
                border.width: 1
                border.color: TitanTheme.alphaColor(TitanTheme.textHigh, 0.07)

                ColumnLayout {
                    id: specCol
                    anchors.fill: parent
                    anchors.margins: 10
                    spacing: 6

                    RowLayout {
                        Layout.fillWidth: true
                        Text {
                            text: "Kind"
                            font.family: TitanTheme.fontFamily
                            font.pixelSize: 11
                            color: TitanTheme.textLow
                        }
                        Item { Layout.fillWidth: true }
                        Text {
                            text: paneRoot.currentItem ? (paneRoot.currentItem.category || "Application") : ""
                            font.family: TitanTheme.fontFamily
                            font.pixelSize: 11
                            font.weight: TitanTheme.weightMedium
                            color: TitanTheme.textHigh
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        height: 1
                        color: TitanTheme.alphaColor(TitanTheme.textHigh, 0.06)
                        visible: paneRoot.itemType === "app"
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        visible: paneRoot.itemType === "app"
                        Text {
                            text: "Activity"
                            font.family: TitanTheme.fontFamily
                            font.pixelSize: 11
                            color: TitanTheme.textLow
                        }
                        Item { Layout.fillWidth: true }
                        Text {
                            readonly property int runs: paneRoot.currentItem ? (paneRoot.currentItem.useCount || 0) : 0
                            readonly property bool pin: paneRoot.currentItem && paneRoot.currentItem.pinned === true
                            text: (pin ? "★ Pinned · " : "") + (runs > 0 ? ("Launched " + runs + "×") : "Ready")
                            font.family: TitanTheme.fontFamily
                            font.pixelSize: 11
                            font.weight: TitanTheme.weightMedium
                            color: pin ? TitanTheme.warning : TitanTheme.textMid
                        }
                    }

                    Rectangle {
                        Layout.fillWidth: true
                        height: 1
                        color: TitanTheme.alphaColor(TitanTheme.textHigh, 0.06)
                        visible: paneRoot.currentItem && (paneRoot.currentItem.command || "").length > 0 &&
                                 paneRoot.currentItem.command !== "__clipboard__"
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        visible: paneRoot.currentItem && (paneRoot.currentItem.command || "").length > 0 &&
                                 paneRoot.currentItem.command !== "__clipboard__"
                        Text {
                            text: "Exec"
                            font.family: TitanTheme.fontFamily
                            font.pixelSize: 11
                            color: TitanTheme.textLow
                        }
                        Item { Layout.preferredWidth: 12 }
                        Text {
                            Layout.fillWidth: true
                            horizontalAlignment: Text.AlignRight
                            text: paneRoot.currentItem ? (paneRoot.currentItem.command || "") : ""
                            font.family: TitanTheme.monoFamily
                            font.pixelSize: 11
                            color: TitanTheme.textLow
                            elide: Text.ElideMiddle
                        }
                    }
                }
            }

            Item { Layout.fillHeight: true }

            // Luminous Glass Action Row
            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Rectangle {
                    Layout.fillWidth: true
                    height: 36
                    radius: 11
                    gradient: Gradient {
                        orientation: Gradient.Horizontal
                        GradientStop { position: 0.0; color: primaryActionMouse.containsMouse ? TitanTheme.alphaColor(paneRoot.modeAccent, 0.38) : TitanTheme.alphaColor(paneRoot.modeAccent, 0.26) }
                        GradientStop { position: 1.0; color: primaryActionMouse.containsMouse ? TitanTheme.alphaColor(paneRoot.modeAccent, 0.26) : TitanTheme.alphaColor(paneRoot.modeAccent, 0.14) }
                    }
                    border.width: 1
                    border.color: TitanTheme.alphaColor(paneRoot.modeAccent, 0.55)

                    Row {
                        anchors.centerIn: parent
                        spacing: 8
                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            text: paneRoot.itemType === "command" ? "Run in Kitty" :
                                  paneRoot.itemType === "system" ? "Run Action" :
                                  paneRoot.itemType === "web" ? "Search Web" : "Launch"
                            font.family: TitanTheme.fontFamily
                            font.pixelSize: 12
                            font.weight: TitanTheme.weightSemiBold
                            color: TitanTheme.textHigh
                        }
                        Text {
                            anchors.verticalCenter: parent.verticalCenter
                            text: "⏎"
                            font.family: TitanTheme.monoFamily
                            font.pixelSize: 11
                            color: paneRoot.modeAccent
                        }
                    }

                    MouseArea {
                        id: primaryActionMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: spotlight.activateCurrent()
                    }
                }

                Rectangle {
                    visible: paneRoot.itemType === "app"
                    implicitWidth: visible ? (pinBtnText.implicitWidth + 22) : 0
                    height: 36
                    radius: 11
                    color: pinBtnMouse.containsMouse
                           ? TitanTheme.alphaColor(TitanTheme.textHigh, 0.12)
                           : TitanTheme.alphaColor(TitanTheme.textHigh, 0.05)
                    border.width: 1
                    border.color: (paneRoot.currentItem && paneRoot.currentItem.pinned)
                                  ? TitanTheme.alphaColor(TitanTheme.warning, 0.45)
                                  : TitanTheme.alphaColor(TitanTheme.textHigh, 0.12)

                    Text {
                        id: pinBtnText
                        anchors.centerIn: parent
                        text: (paneRoot.currentItem && paneRoot.currentItem.pinned) ? "★ Pinned" : "☆ Pin"
                        font.family: TitanTheme.fontFamily
                        font.pixelSize: 11
                        font.weight: TitanTheme.weightMedium
                        color: (paneRoot.currentItem && paneRoot.currentItem.pinned) ? TitanTheme.warning : TitanTheme.textMid
                    }

                    MouseArea {
                        id: pinBtnMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: spotlight.togglePinCurrent()
                    }
                }
            }
        }
    }
}
