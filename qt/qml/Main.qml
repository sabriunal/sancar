// Sancar -- a puzzle game about atoms and molecules.
// SPDX-License-Identifier: GPL-2.0-or-later

import QtQuick
import org.kde.kirigami as Kirigami
import io.github.sabriunal.Sancar

Kirigami.ApplicationWindow {
    id: root

    title: i18n("Sancar")
    width: 1000
    height: 700
    minimumWidth: 360
    minimumHeight: 480

    pageStack.initialPage: GamePage {}
    pageStack.globalToolBar.style: Kirigami.ApplicationHeaderStyle.ToolBar
    pageStack.globalToolBar.showNavigationButtons: Kirigami.ApplicationHeaderStyle.ShowBackButton

    Component {
        id: levelsPage
        LevelsPage {}
    }

    function showLevels() {
        if (pageStack.layers.depth === 1 && !Game.paused)
            pageStack.layers.push(levelsPage)
    }

    // what happened in the game: a level finished, the time is up
    Connections {
        target: Game
        function onMessage(text) {
            root.showPassiveNotification(text)
        }
    }
}
