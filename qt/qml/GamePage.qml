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

    actions: [
        Kirigami.Action {
            text: i18n("New Game")
            icon.name: "document-new"
            shortcut: StandardKey.New
            displayHint: Kirigami.DisplayHint.AlwaysHide
            enabled: !Game.paused
            onTriggered: {
                Game.endGame()
                Game.newGame()
            }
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
            text: i18n("Undo Move")
            icon.name: "edit-undo"
            shortcut: StandardKey.Undo
            displayHint: Kirigami.DisplayHint.IconOnly
            visible: Game.running
            enabled: Game.canUndo && !Game.paused
            onTriggered: Game.undo()
        },
        Kirigami.Action {
            text: i18n("Redo Move")
            icon.name: "edit-redo"
            shortcut: StandardKey.Redo
            displayHint: Kirigami.DisplayHint.IconOnly
            visible: Game.running
            enabled: Game.canRedo && !Game.paused
            onTriggered: Game.redo()
        },
        Kirigami.Action {
            text: i18n("Pause/Continue Game")
            icon.name: Game.paused ? "media-playback-start" : "media-playback-pause"
            shortcut: "Ctrl+P"
            displayHint: Kirigami.DisplayHint.IconOnly
            visible: Game.running
            enabled: !Game.celebrating
            onTriggered: Game.togglePause()
        },
        Kirigami.Action {
            text: i18n("Reset Level")
            icon.name: "view-refresh"
            displayHint: Kirigami.DisplayHint.AlwaysHide
            visible: Game.running
            enabled: Game.canUndo && !Game.paused && !Game.celebrating
            onTriggered: Game.restartLevel()
        },
        Kirigami.Action {
            text: i18n("End Game")
            icon.name: "process-stop"
            displayHint: Kirigami.DisplayHint.AlwaysHide
            visible: Game.running
            onTriggered: Game.endGame()
        }
    ]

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
