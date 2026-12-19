// Sancar -- a puzzle game about atoms and molecules.
// SPDX-License-Identifier: GPL-2.0-or-later

// What can be done while no game is played, as on the start screen of the
// GTK application: continue the saved game, or start a new one. A level
// to practice is chosen from the main menu.

import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import io.github.sabriunal.Sancar

ColumnLayout {
    spacing: Kirigami.Units.largeSpacing

    Kirigami.Heading {
        Layout.alignment: Qt.AlignHCenter
        visible: Game.hasSavedGame
        text: i18n("Saved Game")
    }

    Kirigami.FormLayout {
        Layout.alignment: Qt.AlignHCenter
        visible: Game.hasSavedGame

        Controls.Label {
            Kirigami.FormData.label: i18n("Level:")
            text: Game.savedGame.level ?? ""
        }
        Controls.Label {
            Kirigami.FormData.label: i18n("Molecule:")
            textFormat: Text.PlainText
            text: Game.savedGame.molecule ?? ""
        }
        Controls.Label {
            Kirigami.FormData.label: i18n("Score:")
            text: Game.savedGame.score ?? ""
        }
        Controls.Label {
            Kirigami.FormData.label: i18n("Time:")
            text: Game.savedGame.time ?? ""
        }
    }

    Controls.Label {
        Layout.fillWidth: true
        visible: text.length > 0
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        text: Game.idleText
        font.bold: true
    }

    Controls.Label {
        Layout.fillWidth: true
        visible: !Game.hasSavedGame
        horizontalAlignment: Text.AlignHCenter
        wrapMode: Text.Wrap
        text: i18n("Build the molecule by pushing its atoms. An atom slides until it hits a wall or another atom.")
    }

    Controls.Button {
        Layout.alignment: Qt.AlignHCenter
        Layout.preferredWidth: Kirigami.Units.gridUnit * 12
        visible: Game.hasSavedGame
        highlighted: true
        text: i18n("Continue")
        onClicked: Game.continueGame()
    }

    Controls.Button {
        Layout.alignment: Qt.AlignHCenter
        Layout.preferredWidth: Kirigami.Units.gridUnit * 12
        highlighted: !Game.hasSavedGame
        text: i18n("New Game")
        onClicked: Game.newGame()
    }
}
