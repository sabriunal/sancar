// Sancar -- a puzzle game about atoms and molecules.
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.kirigamiaddons.formcard as FormCard
import io.github.sabriunal.Sancar

Kirigami.ApplicationWindow {
    id: root

    // the visibility to go back to from fullscreen
    property int windowedVisibility: Window.Windowed

    title: i18n("Sancar")
    width: Game.windowWidth
    height: Game.windowHeight
    minimumWidth: 360
    minimumHeight: 294

    pageStack.initialPage: GamePage {}
    pageStack.globalToolBar.style: Kirigami.ApplicationHeaderStyle.ToolBar
    pageStack.globalToolBar.showNavigationButtons: Kirigami.ApplicationHeaderStyle.ShowBackButton

    Component.onCompleted: {
        if (Game.windowMaximized)
            showMaximized()
    }

    // the size is kept for next time, however the application quits
    Connections {
        target: Qt.application
        function onAboutToQuit() {
            const fullScreen = root.visibility === Window.FullScreen
            const maximized = fullScreen ? root.windowedVisibility === Window.Maximized
                                         : root.visibility === Window.Maximized
            // in fullscreen, the size is that of the screen
            if (fullScreen)
                Game.saveWindow(Game.windowWidth, Game.windowHeight, maximized)
            else
                Game.saveWindow(root.width, root.height, maximized)
        }
    }

    Component {
        id: levelsPage
        LevelsPage {
            // for the tests
            objectName: "levelsPage"
            onLevelChosen: index => {
                root.pageStack.layers.pop()
                Game.practiceLevel(index)
            }
        }
    }

    Component {
        id: aboutPage
        FormCard.AboutPage {}
    }

    ScoresDialog {
        id: scoresDialog
        // for the tests
        objectName: "scoresDialog"
    }

    ShortcutsDialog {
        id: shortcutsDialog
        // for the tests
        objectName: "shortcutsDialog"
    }

    function showLevels() {
        if (pageStack.layers.depth === 1 && !Game.paused)
            pageStack.layers.push(levelsPage)
    }

    function showAbout() {
        if (pageStack.layers.depth === 1)
            pageStack.layers.push(aboutPage)
    }

    function showScores() {
        scoresDialog.open()
    }

    function showShortcuts() {
        shortcutsDialog.open()
    }

    function toggleFullScreen() {
        if (visibility === Window.FullScreen) {
            visibility = windowedVisibility
        } else {
            windowedVisibility = visibility === Window.Maximized ? Window.Maximized : Window.Windowed
            showFullScreen()
        }
    }

    // what happened in the game: a level finished, the time is up
    Connections {
        target: Game
        function onMessage(text) {
            root.showPassiveNotification(text)
        }
        function onNewBestScore() {
            scoresDialog.open()
        }
        function onScoreKept(text) {
            root.showPassiveNotification(text, "long", i18n("_Scores").replace("_", ""),
                                         () => scoresDialog.open())
        }
    }
}
