// Sancar -- a puzzle game about atoms and molecules.
// SPDX-License-Identifier: GPL-2.0-or-later

// The molecule to build, as large as the place it has allows.

import QtQuick
import io.github.sabriunal.Sancar

Item {
    id: goal

    readonly property int tile: Game.tileSize
    readonly property real fit: Game.goalCols > 0
        ? Math.min(width / (Game.goalCols * tile), height / (Game.goalRows * tile), 1.5) : 1

    Item {
        width: Game.goalCols * goal.tile
        height: Game.goalRows * goal.tile
        anchors.centerIn: parent
        scale: goal.fit

        Repeater {
            model: Game.goalAtoms

            Image {
                required property var modelData

                x: modelData.col * goal.tile
                y: modelData.row * goal.tile
                width: goal.tile
                height: goal.tile
                source: modelData.source
                sourceSize: Qt.size(goal.tile * 4, goal.tile * 4)
                smooth: true
                mipmap: true
            }
        }
    }
}
