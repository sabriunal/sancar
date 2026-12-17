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

    // The layouts of the GTK application, at the same widths: on a wide
    // window the statistics and the molecule are in a sidebar beside the
    // board. On a narrower one the molecule is beside the board, or below
    // it once the window is a little taller than wide, and the statistics
    // are in a panel shown with a button of the tool bar.
    readonly property real windowWidth: applicationWindow().width
    readonly property real windowRatio: windowWidth / Math.max(applicationWindow().height, 1)
    readonly property bool sidebar: windowWidth > 980
    readonly property bool moleculeBelow: !sidebar
        && ((windowWidth <= 600 && windowRatio <= 5 / 6) || windowRatio <= 19 / 20)

    onSidebarChanged: if (sidebar) statsPanel.close()

    title: Game.running ? Game.levelName : i18n("Sancar")
    padding: 0

    // the labels of the GTK application, with "_" before the mnemonic
    function mnemonic(text) {
        return text.replace("_", "&")
    }

    // the actions in the order of the main menu of the GTK application;
    // those of the moves are buttons of the tool bar too. They are
    // disabled, not hidden, while no game is played. There are no
    // separators: the menu does not show them, and the tool bar would
    // show one between its buttons.
    actions: [
        Kirigami.Action {
            text: i18n("Statistics")
            icon.name: "view-statistics"
            displayHint: Kirigami.DisplayHint.IconOnly
            visible: !page.sidebar
            enabled: Game.running
            // on a wide window, the statistics are always beside the board
            shortcut: page.sidebar ? "" : "F9"
            checkable: true
            checked: statsPanel.opened
            onTriggered: statsPanel.opened ? statsPanel.close() : statsPanel.open()
        },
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
            // as the GTK application, whatever the platform takes for redo
            shortcut: "Ctrl+Shift+Z"
            displayHint: Kirigami.DisplayHint.IconOnly
            enabled: Game.running && Game.canRedo && !Game.paused
            onTriggered: Game.redo()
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
        sequence: "Pause"
        enabled: Game.running && !Game.celebrating
        onActivated: Game.togglePause()
    }
    Shortcut {
        sequence: StandardKey.Quit
        context: Qt.ApplicationShortcut
        onActivated: applicationWindow().close()
    }
    // there is one window: it closes as the application quits
    Shortcut {
        sequence: "Ctrl+W"
        onActivated: applicationWindow().close()
    }
    // F10 opens the main menu, as in the GTK application: that of the
    // overflow button of the tool bar, which Kirigami makes
    Shortcut {
        sequence: "F10"
        onActivated: {
            const button = page.findMenuButton(applicationWindow().pageStack)
            if (button) {
                button.checked = !button.checked
                button.toggled()
            }
        }
    }

    function findMenuButton(item) {
        if (item.visible && item.menuActions !== undefined && item.menuActions.length > 0
                && item.action && item.action.icon.name === "overflow-menu")
            return item
        for (let i = 0; i < item.children.length; i++) {
            const found = findMenuButton(item.children[i])
            if (found)
                return found
        }
        return null
    }

    StartCard {
        anchors.centerIn: parent
        width: Math.min(parent.width, Kirigami.Units.gridUnit * 24)
        visible: !Game.running
    }

    RowLayout {
        anchors.fill: parent
        visible: Game.running
        spacing: 0

        // the board, and the molecule when there is no sidebar
        GridLayout {
            readonly property int margin: page.sidebar || page.moleculeBelow ? 12 : 6

            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: margin
            flow: page.moleculeBelow ? GridLayout.TopToBottom : GridLayout.LeftToRight
            columnSpacing: page.moleculeBelow ? 12 : 6
            rowSpacing: columnSpacing

            Board {
                id: board
                // for the tests
                objectName: "board"

                Layout.fillWidth: true
                Layout.fillHeight: true
                focus: true
            }

            GoalView {
                visible: !page.sidebar
                Layout.fillWidth: page.moleculeBelow
                Layout.fillHeight: !page.moleculeBelow
                Layout.preferredWidth: implicitWidth
                Layout.preferredHeight: implicitHeight
                Layout.minimumWidth: Kirigami.Units.gridUnit * 3
                Layout.minimumHeight: Kirigami.Units.gridUnit * 3
            }
        }

        Kirigami.Separator {
            visible: page.sidebar
            Layout.fillHeight: true
        }

        // the sidebar: the statistics, and the molecule below them
        ColumnLayout {
            visible: page.sidebar
            Layout.fillHeight: true
            Layout.preferredWidth: Math.max(220, Math.min(page.width * 0.25, 280))
            Layout.maximumWidth: Layout.preferredWidth
            Layout.margins: 18
            spacing: 12

            StatsCard {
                Layout.fillWidth: true
            }

            GoalView {
                Layout.fillWidth: true
                Layout.fillHeight: true
                Layout.topMargin: 12
                alignment: Qt.AlignTop
            }
        }
    }

    // the statistics on a narrow window, over the board
    Controls.Drawer {
        id: statsPanel
        // for the tests
        objectName: "statsPanel"

        edge: Qt.RightEdge
        // opened with its button only: a swipe on the board pushes atoms
        interactive: opened
        dragMargin: 0
        width: Math.min(applicationWindow().width * 0.8, 280)
        height: applicationWindow().height - y

        // below the tool bar, as the page is
        onAboutToShow: y = page.mapToItem(parent, 0, 0).y

        // the panel takes the keys while it is open: F9 closes it again
        Shortcut {
            sequence: "F9"
            enabled: statsPanel.opened
            onActivated: statsPanel.close()
        }

        StatsCard {
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.margins: 18
        }
    }

    // While the game is paused, the board is dimmed, and what says so is
    // on a card over it, to be seen with any style
    Rectangle {
        anchors.fill: parent
        visible: Game.paused
        color: Qt.rgba(0, 0, 0, 0.45)

        // the board under it is not played
        MouseArea {
            anchors.fill: parent
        }

        Rectangle {
            anchors.centerIn: parent
            width: Math.min(parent.width - Kirigami.Units.gridUnit * 2, Kirigami.Units.gridUnit * 18)
            height: pausedMessage.implicitHeight + Kirigami.Units.gridUnit * 2
            radius: Kirigami.Units.cornerRadius * 2
            Kirigami.Theme.colorSet: Kirigami.Theme.View
            Kirigami.Theme.inherit: false
            color: Kirigami.Theme.backgroundColor

            Kirigami.PlaceholderMessage {
                id: pausedMessage

                anchors.centerIn: parent
                width: parent.width - Kirigami.Units.gridUnit * 2
                icon.name: "media-playback-pause"
                text: i18n("Paused")
                helpfulAction: Kirigami.Action {
                    text: i18n("Continue")
                    icon.name: "media-playback-start"
                    onTriggered: Game.togglePause()
                }
            }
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
