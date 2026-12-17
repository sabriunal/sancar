// Sancar -- a puzzle game about atoms and molecules.
// SPDX-License-Identifier: GPL-2.0-or-later

// The molecule to build. As in the GTK application, it shrinks when its
// place is too small for it, but does not grow.

import QtQuick
import io.github.sabriunal.Sancar

Item {
    id: goal

    readonly property int tile: Game.tileSize
    readonly property real fit: Game.goalCols > 0
        ? Math.min(width / (Game.goalCols * tile), height / (Game.goalRows * tile), 1) : 1
    // where the molecule is in its place
    property int alignment: Qt.AlignCenter

    implicitWidth: Game.goalCols * tile
    implicitHeight: Game.goalRows * tile

    Item {
        width: Game.goalCols * goal.tile
        height: Game.goalRows * goal.tile
        // scaled from its top left corner, then placed
        transformOrigin: Item.TopLeft
        scale: goal.fit
        x: (goal.width - width * goal.fit) / 2
        y: goal.alignment & Qt.AlignTop ? 0 : (goal.height - height * goal.fit) / 2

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
