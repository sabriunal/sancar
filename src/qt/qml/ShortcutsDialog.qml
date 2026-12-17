// Sancar -- a puzzle game about atoms and molecules.
// SPDX-License-Identifier: GPL-2.0-or-later

// The keyboard shortcuts, as in the dialog of the GTK application.

import QtQuick
import QtQuick.Controls as Controls
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import io.github.sabriunal.Sancar

Kirigami.Dialog {
    id: dialog

    title: i18n("_Keyboard Shortcuts").replace("_", "")
    preferredWidth: Kirigami.Units.gridUnit * 28
    padding: Kirigami.Units.largeSpacing
    standardButtons: Kirigami.Dialog.Close

    readonly property var sections: [
        {
            title: i18nc("shortcut window", "Game"),
            shortcuts: [
                [i18nc("shortcut window", "New game"), ["Ctrl+N"]],
                [i18nc("shortcut window", "Pause or continue the game"), ["Ctrl+P", "Pause"]],
                [i18nc("shortcut window", "Select level"), ["Ctrl+L"]],
                [i18nc("shortcut window", "Undo move"), ["Ctrl+Z"]],
                [i18nc("shortcut window", "Redo move"), ["Ctrl+Shift+Z", "Ctrl+Y"]],
                [i18nc("shortcut window", "Show or hide the statistics"), ["F9"]]
            ]
        },
        {
            title: i18nc("shortcut window", "Play with keyboard"),
            shortcuts: [
                [i18nc("shortcut window", "Move the cursor or the selected atom"), ["Left", "Up", "Right", "Down"]],
                [i18nc("shortcut window", "Go to the next or the previous atom"), ["Tab", "Shift+Tab"]],
                [i18nc("shortcut window", "Select or release an atom"), ["Return", "Space"]],
                [i18nc("shortcut window", "Release the selected atom"), ["Esc"]]
            ]
        },
        {
            title: i18nc("shortcut window", "General"),
            shortcuts: [
                [i18nc("shortcut window", "Toggle main menu"), ["F10"]],
                [i18nc("shortcut window", "Toggle fullscreen"), ["F11"]],
                [i18nc("shortcut window", "Keyboard shortcuts"), ["Ctrl+?"]],
                [i18nc("shortcut window", "About"), ["Shift+F1"]],
                [i18nc("shortcut window", "Close window"), ["Ctrl+W"]],
                [i18nc("shortcut window", "Quit"), ["Ctrl+Q"]]
            ]
        }
    ]

    ColumnLayout {
        spacing: Kirigami.Units.largeSpacing

        Repeater {
            model: dialog.sections

            delegate: ColumnLayout {
                id: section

                required property var modelData

                Layout.fillWidth: true
                spacing: Kirigami.Units.smallSpacing

                Kirigami.Heading {
                    level: 4
                    text: section.modelData.title
                }

                Repeater {
                    model: section.modelData.shortcuts

                    delegate: RowLayout {
                        id: shortcut

                        required property var modelData

                        Layout.fillWidth: true
                        spacing: Kirigami.Units.largeSpacing

                        Controls.Label {
                            Layout.fillWidth: true
                            text: shortcut.modelData[0]
                            wrapMode: Text.Wrap
                        }

                        Repeater {
                            model: shortcut.modelData[1]

                            delegate: Rectangle {
                                id: key

                                required property string modelData

                                implicitWidth: keyLabel.implicitWidth + Kirigami.Units.largeSpacing
                                implicitHeight: keyLabel.implicitHeight + Kirigami.Units.smallSpacing
                                radius: Kirigami.Units.cornerRadius
                                color: Kirigami.Theme.alternateBackgroundColor
                                border.color: Kirigami.ColorUtils.linearInterpolation(
                                    Kirigami.Theme.backgroundColor, Kirigami.Theme.textColor, 0.2)

                                Controls.Label {
                                    id: keyLabel
                                    anchors.centerIn: parent
                                    text: Game.keyText(key.modelData)
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}
