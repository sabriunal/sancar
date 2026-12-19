// Sancar -- a puzzle game about atoms and molecules.
// SPDX-License-Identifier: GPL-2.0-or-later

// The best scores; after a game that made one of them, the player of the
// new score is named here.

import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import io.github.sabriunal.Sancar

Kirigami.Dialog {
    id: dialog

    title: Game.hasNewScore ? i18n("Congratulations!") : i18n("Best Scores")
    preferredWidth: Kirigami.Units.gridUnit * 22
    padding: Kirigami.Units.largeSpacing
    standardButtons: Game.hasNewScore ? Kirigami.Dialog.NoButton : Kirigami.Dialog.Close
    showCloseButton: !Game.hasNewScore
    closePolicy: Game.hasNewScore ? Controls.Popup.NoAutoClose : Controls.Popup.CloseOnEscape | Controls.Popup.CloseOnPressOutside

    customFooterActions: Game.hasNewScore ? [doneAction] : []

    Kirigami.Action {
        id: doneAction
        text: i18n("_Done").replace("_", "&")
        icon.name: "dialog-ok"
        onTriggered: dialog.close()
    }

    onClosed: Game.scoresClosed()

    ColumnLayout {
        spacing: Kirigami.Units.smallSpacing

        Controls.Label {
            Layout.fillWidth: true
            visible: Game.hasNewScore
            text: i18n("A new best score")
            horizontalAlignment: Text.AlignHCenter
            font.bold: true
        }

        Kirigami.PlaceholderMessage {
            Layout.fillWidth: true
            Layout.margins: Kirigami.Units.gridUnit
            visible: Game.bestScores.length === 0
            icon.name: "games-highscores"
            text: i18n("No Scores Yet")
            explanation: i18n("Play some games and your scores will show up here.")
        }

        // the names of the columns, over the list
        RowLayout {
            Layout.fillWidth: true
            visible: Game.bestScores.length > 0
            spacing: Kirigami.Units.largeSpacing
            opacity: 0.7

            Controls.Label {
                Layout.fillWidth: true
                Layout.leftMargin: Kirigami.Units.gridUnit * 2
                text: i18n("Player")
                font: Kirigami.Theme.smallFont
            }
            Controls.Label {
                text: i18n("Score")
                font: Kirigami.Theme.smallFont
            }
        }

        Repeater {
            model: Game.bestScores

            delegate: RowLayout {
                id: row

                required property var modelData

                Layout.fillWidth: true
                Layout.minimumHeight: Kirigami.Units.gridUnit * 2
                spacing: Kirigami.Units.largeSpacing

                Controls.Label {
                    Layout.preferredWidth: Kirigami.Units.gridUnit * 1.5
                    text: row.modelData.rank
                    horizontalAlignment: Text.AlignRight
                    font.bold: row.modelData.isNew
                    opacity: row.modelData.isNew ? 1 : 0.7
                }

                Controls.TextField {
                    id: nameField
                    // for the tests
                    objectName: "playerName"

                    Layout.fillWidth: true
                    visible: row.modelData.isNew
                    text: row.modelData.player
                    maximumLength: 100
                    font.bold: true
                    Accessible.name: i18n("Player")
                    onTextEdited: Game.setPlayerName(text)
                    onAccepted: dialog.close()

                    // the name is typed as soon as the dialog shows
                    Connections {
                        target: dialog
                        function onOpened() {
                            if (nameField.visible) {
                                nameField.forceActiveFocus()
                                nameField.selectAll()
                            }
                        }
                    }
                }

                Controls.Label {
                    Layout.fillWidth: true
                    visible: !row.modelData.isNew
                    // a name is not markup
                    textFormat: Text.PlainText
                    text: row.modelData.player
                    elide: Text.ElideRight
                }

                Controls.Label {
                    text: row.modelData.points
                    font.bold: row.modelData.isNew
                }
            }
        }
    }
}
