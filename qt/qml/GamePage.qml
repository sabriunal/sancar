// Sancar -- a puzzle game about atoms and molecules.
// SPDX-License-Identifier: GPL-2.0-or-later

// The game: the start card while no game is played, then the board, the
// molecule to build and the progress of the game.

import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import io.github.sabriunal.Sancar

Kirigami.Page {
    id: page

    title: Game.running ? Game.levelName : i18n("Sancar")
    padding: Kirigami.Units.largeSpacing

    // the labels of the GTK application, with "_" before the mnemonic
    function mnemonic(text) {
        return text.replace("_", "&")
    }

    // the actions in the order of the main menu of the GTK application;
    // those of the moves are buttons of the tool bar too. They are
    // disabled, not hidden, while no game is played.
    actions: [
        Kirigami.Action {
            text: i18n("New Game")
            icon.name: "document-new"
            shortcut: "Ctrl+N"
            displayHint: Kirigami.DisplayHint.AlwaysHide
            enabled: !Game.paused
            onTriggered: {
                Game.endGame()
                Game.newGame()
            }
        },
        Kirigami.Action {
            text: i18n("End Game")
            icon.name: "process-stop"
            displayHint: Kirigami.DisplayHint.AlwaysHide
            enabled: Game.running
            onTriggered: Game.endGame()
        },
        Kirigami.Action {
            text: i18n("Pause/Continue Game")
            icon.name: Game.paused ? "media-playback-start" : "media-playback-pause"
            shortcut: "Ctrl+P"
            displayHint: Kirigami.DisplayHint.IconOnly
            enabled: Game.running && !Game.celebrating
            onTriggered: Game.togglePause()
        },
        Kirigami.Action {
            separator: true
        },
        Kirigami.Action {
            text: i18n("Select Level…")
            icon.name: "view-list-details"
            shortcut: "Ctrl+L"
            displayHint: Kirigami.DisplayHint.AlwaysHide
            enabled: !Game.paused
            onTriggered: applicationWindow().showLevels()
        },
        Kirigami.Action {
            text: i18n("Reset Level")
            icon.name: "view-refresh"
            displayHint: Kirigami.DisplayHint.AlwaysHide
            enabled: Game.running && Game.canUndo && !Game.paused && !Game.celebrating
            onTriggered: Game.restartLevel()
        },
        Kirigami.Action {
            text: i18n("Undo Move")
            icon.name: "edit-undo"
            shortcut: StandardKey.Undo
            displayHint: Kirigami.DisplayHint.IconOnly
            enabled: Game.running && Game.canUndo && !Game.paused
            onTriggered: Game.undo()
        },
        Kirigami.Action {
            text: i18n("Redo Move")
            icon.name: "edit-redo"
            shortcut: StandardKey.Redo
            displayHint: Kirigami.DisplayHint.IconOnly
            enabled: Game.running && Game.canRedo && !Game.paused
            onTriggered: Game.redo()
        },
        Kirigami.Action {
            separator: true
        },
        Kirigami.Action {
            text: page.mnemonic(i18n("_Appearance"))
            icon.name: "preferences-desktop-theme"
            displayHint: Kirigami.DisplayHint.AlwaysHide

            Kirigami.Action {
                text: page.mnemonic(i18n("Follow _System"))
                checkable: true
                checked: Game.style === "system"
                Controls.ActionGroup.group: styleGroup
                onTriggered: Game.style = "system"
            }
            Kirigami.Action {
                text: page.mnemonic(i18n("_Light"))
                checkable: true
                checked: Game.style === "light"
                Controls.ActionGroup.group: styleGroup
                onTriggered: Game.style = "light"
            }
            Kirigami.Action {
                text: page.mnemonic(i18n("_Dark"))
                checkable: true
                checked: Game.style === "dark"
                Controls.ActionGroup.group: styleGroup
                onTriggered: Game.style = "dark"
            }
            Kirigami.Action {
                separator: true
            }
            Kirigami.Action {
                text: page.mnemonic(i18n("High _Contrast"))
                checkable: true
                checked: Game.highContrast
                onTriggered: Game.highContrast = checked
            }
        },
        Kirigami.Action {
            text: page.mnemonic(i18n("_Fullscreen"))
            icon.name: "view-fullscreen"
            shortcut: "F11"
            displayHint: Kirigami.DisplayHint.AlwaysHide
            checkable: true
            checked: applicationWindow().visibility === Window.FullScreen
            onTriggered: applicationWindow().toggleFullScreen()
        },
        Kirigami.Action {
            separator: true
        },
        Kirigami.Action {
            text: page.mnemonic(i18n("_Scores"))
            icon.name: "games-highscores"
            displayHint: Kirigami.DisplayHint.AlwaysHide
            onTriggered: applicationWindow().showScores()
        },
        Kirigami.Action {
            text: page.mnemonic(i18n("_Keyboard Shortcuts"))
            icon.name: "input-keyboard"
            displayHint: Kirigami.DisplayHint.AlwaysHide
            onTriggered: applicationWindow().showShortcuts()
        },
        Kirigami.Action {
            text: i18n("About Sancar")
            icon.name: "help-about"
            shortcut: "Shift+F1"
            displayHint: Kirigami.DisplayHint.AlwaysHide
            onTriggered: applicationWindow().showAbout()
        }
    ]

    Controls.ActionGroup {
        id: styleGroup
    }

    // the shortcuts that have no item in the menu
    Shortcut {
        sequence: "Ctrl+Y"
        enabled: Game.running && Game.canRedo && !Game.paused
        onActivated: Game.redo()
    }
    Shortcut {
        sequences: ["Ctrl+?", "Ctrl+Shift+/"]
        onActivated: applicationWindow().showShortcuts()
    }
    Shortcut {
        sequence: StandardKey.Quit
        context: Qt.ApplicationShortcut
        onActivated: applicationWindow().close()
    }

    StartCard {
        anchors.centerIn: parent
        width: Math.min(parent.width, Kirigami.Units.gridUnit * 24)
        visible: !Game.running
    }

    // on a window wider than tall, the molecule is beside the board;
    // otherwise it is below it
    GridLayout {
        id: layout

        readonly property bool wide: page.width > page.height

        anchors.fill: parent
        visible: Game.running
        flow: wide ? GridLayout.LeftToRight : GridLayout.TopToBottom
        columnSpacing: Kirigami.Units.largeSpacing
        rowSpacing: Kirigami.Units.largeSpacing

        Board {
            id: board

            Layout.fillWidth: true
            Layout.fillHeight: true
            focus: true
        }

        SidePanel {
            Layout.fillHeight: layout.wide
            Layout.fillWidth: !layout.wide
            Layout.preferredWidth: layout.wide ? Kirigami.Units.gridUnit * 14 : -1
        }
    }

    Kirigami.PlaceholderMessage {
        anchors.centerIn: parent
        width: parent.width - Kirigami.Units.gridUnit * 4
        visible: Game.paused
        text: i18n("Paused")
        helpfulAction: Kirigami.Action {
            text: i18n("Continue")
            icon.name: "media-playback-start"
            onTriggered: Game.togglePause()
        }
    }

    // the board keeps the keys when a game starts or continues
    Connections {
        target: Game
        function onChanged() {
            if (Game.running && !Game.paused)
                board.forceActiveFocus()
        }
    }
}
