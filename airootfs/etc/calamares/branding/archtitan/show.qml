import QtQuick 2.15
import QtQuick.Controls 2.15
import QtQuick.Layouts 1.15

Presentation {
    id: presentation

    Timer {
        interval: 7000
        running: true
        repeat: true
        onTriggered: presentation.goToNextSlide()
    }

    // ── Slide 1: Welcome ──────────────────────────────────────
    Slide {
        Rectangle {
            anchors.fill: parent
            color: "#101223"

            Image {
                anchors.fill: parent
                source: "bg.png"
                fillMode: Image.PreserveAspectCrop
                opacity: 0.50
            }

            // Top TDL 3.0 electric violet -> laser cyan hairline
            Rectangle {
                width: parent.width; height: 2
                anchors.top: parent.top
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0.0; color: "transparent" }
                    GradientStop { position: 0.35; color: "#8B5CF6" }
                    GradientStop { position: 0.65; color: "#00D2FF" }
                    GradientStop { position: 1.0; color: "transparent" }
                }
            }

            Rectangle {
                width: parent.width; height: 1
                anchors.bottom: parent.bottom
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0.0; color: "transparent" }
                    GradientStop { position: 0.5; color: "rgba(167,139,250,0.35)" }
                    GradientStop { position: 1.0; color: "transparent" }
                }
            }

            Column {
                anchors.centerIn: parent
                spacing: 22
                width: parent.width * 0.72

                // Logo ring
                Item {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 128; height: 128

                    Rectangle {
                        anchors.centerIn: parent
                        width: 128; height: 128; radius: 64
                        color: "transparent"
                        border.width: 1
                        border.color: "rgba(167,139,250,0.30)"
                    }
                    Rectangle {
                        anchors.centerIn: parent
                        width: 112; height: 112; radius: 56
                        color: "rgba(139,92,246,0.10)"
                        border.width: 1
                        border.color: "rgba(167,139,250,0.20)"
                    }
                    Image {
                        anchors.centerIn: parent
                        source: "logo.png"
                        width: 88; height: 88
                        fillMode: Image.PreserveAspectFit
                    }
                }

                // TDL 3.0 Obsidian-Indigo glass title card
                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: parent.width
                    height: 76
                    radius: 16
                    color: "rgba(26,30,56,0.72)"
                    border.width: 1
                    border.color: "rgba(167,139,250,0.28)"

                    Column {
                        anchors.centerIn: parent
                        spacing: 4
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: "WELCOME TO ARCHTITAN OS"
                            font.pointSize: 18
                            font.weight: Font.Bold
                            color: "#F8FAFC"
                            font.letterSpacing: 3
                        }
                        Text {
                            anchors.horizontalCenter: parent.horizontalCenter
                            text: "RISE, TITAN.  ·  TDL 3.0  ·  ARCH LINUX"
                            font.pointSize: 9
                            color: "#A78BFA"
                            font.letterSpacing: 3.5
                        }
                    }
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: "A powerful, developer-focused Wayland Linux distribution\nbuilt for performance, Liquid Glass cohesion, and speed."
                    font.pointSize: 11
                    color: "#CBD5E1"
                    horizontalAlignment: Text.AlignHCenter
                    lineHeight: 1.65
                    wrapMode: Text.WordWrap
                    width: parent.width
                }

                // Tag row
                Row {
                    anchors.horizontalCenter: parent.horizontalCenter
                    spacing: 12

                    Repeater {
                        model: ["Wayland", "TDL 3.0", "C++20 tpac", "Dev-Ready"]
                        Rectangle {
                            height: 26; radius: 13
                            width: tagText.implicitWidth + 24
                            color: "rgba(139,92,246,0.16)"
                            border.width: 1
                            border.color: "rgba(167,139,250,0.35)"
                            Text {
                                id: tagText
                                anchors.centerIn: parent
                                text: modelData
                                color: "#F8FAFC"
                                font.pointSize: 8
                                font.letterSpacing: 1
                            }
                        }
                    }
                }
            }
        }
    }

    // ── Slide 2: Hyprland Desktop ─────────────────────────────
    Slide {
        Rectangle {
            anchors.fill: parent
            color: "#101223"

            Image {
                anchors.fill: parent
                source: "bg.png"
                fillMode: Image.PreserveAspectCrop
                opacity: 0.42
            }

            Rectangle {
                width: parent.width; height: 2
                anchors.top: parent.top
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0.0; color: "transparent" }
                    GradientStop { position: 0.5; color: "#00D2FF" }
                    GradientStop { position: 1.0; color: "transparent" }
                }
            }

            Column {
                anchors.centerIn: parent
                spacing: 20
                width: parent.width * 0.75

                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 72; height: 72; radius: 36
                    color: "rgba(0,210,255,0.10)"
                    border.width: 1
                    border.color: "rgba(0,210,255,0.38)"
                    Text {
                        anchors.centerIn: parent
                        text: "⬡"
                        font.pointSize: 28
                        color: "#00D2FF"
                    }
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: "HYPRLAND + TITAN SHELL"
                    font.pointSize: 18
                    font.weight: Font.Bold
                    color: "#00D2FF"
                    font.letterSpacing: 3
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: "A blazing-fast Wayland compositor with GPU-accelerated\nanimations, dynamic tiling, and unified Liquid Glass overlays."
                    font.pointSize: 11
                    color: "#CBD5E1"
                    horizontalAlignment: Text.AlignHCenter
                    lineHeight: 1.6
                    wrapMode: Text.WordWrap
                    width: parent.width
                }

                Row {
                    anchors.horizontalCenter: parent.horizontalCenter
                    spacing: 10

                    Repeater {
                        model: [
                            { icon: "◈", title: "Control Center", sub: "Titan Pulse" },
                            { icon: "◉", title: "Spotlight",      sub: "Instant Search" },
                            { icon: "▣", title: "Kitty",          sub: "GPU Terminal" }
                        ]
                        Rectangle {
                            width: 120; height: 74; radius: 12
                            color: "rgba(26,30,56,0.72)"
                            border.width: 1
                            border.color: "rgba(167,139,250,0.24)"
                            Column {
                                anchors.centerIn: parent
                                spacing: 4
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.icon; font.pointSize: 18; color: "#00D2FF" }
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.title; font.pointSize: 9; font.weight: Font.Bold; color: "#F8FAFC" }
                                Text { anchors.horizontalCenter: parent.horizontalCenter; text: modelData.sub; font.pointSize: 8; color: "#94A3B8" }
                            }
                        }
                    }
                }
            }
        }
    }

    // ── Slide 3: Developer Tools ───────────────────────────────
    Slide {
        Rectangle {
            anchors.fill: parent
            color: "#101223"

            Image {
                anchors.fill: parent
                source: "bg.png"
                fillMode: Image.PreserveAspectCrop
                opacity: 0.42
            }

            Rectangle {
                width: parent.width; height: 2
                anchors.top: parent.top
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0.0; color: "transparent" }
                    GradientStop { position: 0.5; color: "#34D399" }
                    GradientStop { position: 1.0; color: "transparent" }
                }
            }

            Column {
                anchors.centerIn: parent
                spacing: 20
                width: parent.width * 0.75

                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 72; height: 72; radius: 36
                    color: "rgba(52,211,153,0.10)"
                    border.width: 1
                    border.color: "rgba(52,211,153,0.38)"
                    Text {
                        anchors.centerIn: parent
                        text: "⚡"
                        font.pointSize: 28
                        color: "#34D399"
                    }
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: "DEVELOPER POWERHOUSE"
                    font.pointSize: 18
                    font.weight: Font.Bold
                    color: "#34D399"
                    font.letterSpacing: 3
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: "Pre-configured with a complete development environment.\nCode from the moment you log in — zero setup required."
                    font.pointSize: 11
                    color: "#CBD5E1"
                    horizontalAlignment: Text.AlignHCenter
                    lineHeight: 1.6
                    wrapMode: Text.WordWrap
                    width: parent.width
                }

                Grid {
                    anchors.horizontalCenter: parent.horizontalCenter
                    columns: 3
                    spacing: 10

                    Repeater {
                        model: [
                            { icon: "◈", name: "VS Code" },
                            { icon: "◉", name: "Neovim" },
                            { icon: "▲", name: "Node.js" },
                            { icon: "◆", name: "Go + Rust" },
                            { icon: "⬡", name: "Docker" },
                            { icon: "✦", name: "tpac PM" }
                        ]
                        Rectangle {
                            width: 104; height: 52; radius: 10
                            color: "rgba(26,30,56,0.72)"
                            border.width: 1
                            border.color: "rgba(52,211,153,0.24)"
                            Row {
                                anchors.centerIn: parent
                                spacing: 8
                                Text { text: modelData.icon; font.pointSize: 14; color: "#34D399"; anchors.verticalCenter: parent.verticalCenter }
                                Text { text: modelData.name; font.pointSize: 9; font.weight: Font.Bold; color: "#F8FAFC"; anchors.verticalCenter: parent.verticalCenter }
                            }
                        }
                    }
                }
            }
        }
    }

    // ── Slide 4: Performance & Security ───────────────────────
    Slide {
        Rectangle {
            anchors.fill: parent
            color: "#101223"

            Image {
                anchors.fill: parent
                source: "bg.png"
                fillMode: Image.PreserveAspectCrop
                opacity: 0.42
            }

            Rectangle {
                width: parent.width; height: 2
                anchors.top: parent.top
                gradient: Gradient {
                    orientation: Gradient.Horizontal
                    GradientStop { position: 0.0; color: "transparent" }
                    GradientStop { position: 0.5; color: "#8B5CF6" }
                    GradientStop { position: 1.0; color: "transparent" }
                }
            }

            Column {
                anchors.centerIn: parent
                spacing: 20
                width: parent.width * 0.75

                Rectangle {
                    anchors.horizontalCenter: parent.horizontalCenter
                    width: 72; height: 72; radius: 36
                    color: "rgba(139,92,246,0.14)"
                    border.width: 1
                    border.color: "rgba(167,139,250,0.42)"
                    Text {
                        anchors.centerIn: parent
                        text: "🛡"
                        font.pointSize: 28
                        color: "#A78BFA"
                    }
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: "BUILT FOR PERFORMANCE"
                    font.pointSize: 18
                    font.weight: Font.Bold
                    color: "#A78BFA"
                    font.letterSpacing: 3
                }

                Text {
                    anchors.horizontalCenter: parent.horizontalCenter
                    text: "Titan Hardware Manager, Landlock sandboxing, and automatic hardware\ndetection keep your workstation fast, isolated, and reliable."
                    font.pointSize: 11
                    color: "#CBD5E1"
                    horizontalAlignment: Text.AlignHCenter
                    lineHeight: 1.6
                    wrapMode: Text.WordWrap
                    width: parent.width
                }

                Row {
                    anchors.horizontalCenter: parent.horizontalCenter
                    spacing: 10

                    Repeater {
                        model: [
                            { value: "THM v3",  label: "Resource Engine", color: "#A78BFA" },
                            { value: "Sandbox", label: "Landlock + BPF",  color: "#00D2FF" },
                            { value: "< 1 GB",  label: "Idle Footprint",  color: "#34D399" }
                        ]
                        Rectangle {
                            width: 118; height: 74; radius: 12
                            color: "rgba(26,30,56,0.72)"
                            border.width: 1
                            border.color: "rgba(167,139,250,0.24)"
                            Column {
                                anchors.centerIn: parent
                                spacing: 4
                                Text {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: modelData.value
                                    font.pointSize: 14
                                    font.weight: Font.Bold
                                    color: modelData.color
                                }
                                Text {
                                    anchors.horizontalCenter: parent.horizontalCenter
                                    text: modelData.label
                                    font.pointSize: 8
                                    color: "#94A3B8"
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
