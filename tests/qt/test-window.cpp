/* Sancar -- a puzzle game about atoms and molecules.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301, USA.
 */

/* The window of the Qt application and its shortcuts: the statistics on
 * a narrow window, the main menu, the level list, the keyboard
 * shortcuts and closing the window, as tests/gtk/test-window.c tests
 * those of the GTK application */

#include "config.h"

#include "sancar-test.h"

class WindowTest : public QObject
{
  Q_OBJECT

  TestWindow w;

  /* an object of the window: an item, or a popup, as the panel of the
   * statistics is, which is not an item of the window */
  static QObject *findObject (QObject *object, const QString &name)
  {
    if (object->objectName () == name)
      return object;
    for (QObject *child : object->children ())
      if (QObject *found = findObject (child, name))
        return found;
    if (auto *item = qobject_cast<QQuickItem *> (object))
      for (QQuickItem *child : item->childItems ())
        if (QObject *found = findObject (child, name))
          return found;
    return nullptr;
  }

  QObject *findObject (const char *name) const
  {
    return findObject (w.window, QLatin1String (name));
  }

  /* the button of the main menu whose menu is open, as Kirigami makes it */
  static QQuickItem *openMenuButton (QQuickItem *item)
  {
    if (item->isVisible ()
        && QByteArray (item->metaObject ()->className ()).startsWith ("PrivateActionToolButton")
        && item->property ("checked").toBool ())
      {
        QObject *menu = item->property ("menu").value<QObject *> ();

        if (menu != nullptr && menu->property ("visible").toBool ())
          return item;
      }
    for (QQuickItem *child : item->childItems ())
      if (QQuickItem *found = openMenuButton (child))
        return found;
    return nullptr;
  }

  QQuickItem *openMenuButton () const
  {
    return openMenuButton (w.window->contentItem ());
  }

private Q_SLOTS:
  void initTestCase ()
  {
    QVERIFY (w.load ());
  }

  /* each test starts with the first level, played for practice, on a
   * wide window */
  void init ()
  {
    w.window->resize (1000, 700);
    if (w.game->paused ())
      w.game->togglePause ();
    w.game->endGame ();
    w.game->practiceLevel (0);
    QTRY_VERIFY (w.game->running ());
    QVERIFY (w.idle ());
    QTRY_VERIFY (w.board ()->hasActiveFocus ());
  }

  /* on a narrow window the statistics are in a panel, which F9 shows and
   * hides, and Escape hides */
  void statisticsPanel ()
  {
    QObject *panel;

    w.window->resize (360, 640);
    panel = findObject ("statsPanel");
    QVERIFY (panel != nullptr);
    QVERIFY (!panel->property ("opened").toBool ());
    /* the page of the game, which holds the panel, takes the narrow
     * layout */
    QTRY_VERIFY (!panel->parent ()->property ("sidebar").toBool ());
    /* without a screen, the window takes keys again a moment after it
     * is resized */
    QTest::qWait (300);

    w.key (Qt::Key_F9);
    QTRY_VERIFY (panel->property ("opened").toBool ());
    w.key (Qt::Key_F9);
    QTRY_VERIFY (!panel->property ("visible").toBool ());

    w.key (Qt::Key_F9);
    QTRY_VERIFY (panel->property ("opened").toBool ());
    w.key (Qt::Key_Escape);
    QTRY_VERIFY (!panel->property ("visible").toBool ());
  }

  /* on a wide window the statistics are beside the board, and F9 does not
   * show the panel */
  void statisticsBeside ()
  {
    QObject *panel = findObject ("statsPanel");

    QVERIFY (panel != nullptr);
    w.key (Qt::Key_F9);
    QTest::qWait (300);
    QVERIFY (!panel->property ("visible").toBool ());
  }

  /* F10 opens the main menu, as in the GTK application, and Escape
   * closes it */
  void mainMenu ()
  {
    QVERIFY (openMenuButton () == nullptr);

    w.key (Qt::Key_F10);
    QTRY_VERIFY (openMenuButton () != nullptr);

    QObject *menu = openMenuButton ()->property ("menu").value<QObject *> ();
    w.key (Qt::Key_Escape);
    QTRY_VERIFY (!menu->property ("visible").toBool ());
  }

  /* Ctrl+L shows the level list, and the level chosen in it is played
   * for practice, in place of the list */
  void levelList ()
  {
    QQuickItem *row = nullptr;

    w.key (Qt::Key_L, Qt::ControlModifier);
    QTRY_VERIFY (w.findItem ("levelsPage") != nullptr);
    QTRY_VERIFY ((row = w.findItem ("level-2")) != nullptr);

    /* the row is clicked once the page has slid in, where it stays */
    QPointF place;
    QTRY_VERIFY_WITH_TIMEOUT ([&] () {
                                QPointF now = row->mapToScene (QPointF (row->width () / 2, row->height () / 2));
                                bool still = now == place && row->height () > 0;
                                place = now;
                                QTest::qWait (100);
                                return still;
                              } (), 5000);
    QTest::mouseClick (w.window, Qt::LeftButton, Qt::NoModifier, place.toPoint ());
    QTRY_COMPARE (w.game->levelName (), QStringLiteral ("Methanol"));
    QVERIFY (w.game->practice ());
    QTRY_VERIFY (w.findItem ("levelsPage") == nullptr);
  }

  /* Ctrl+? shows the keyboard shortcuts, and Escape closes them */
  void shortcutsDialog ()
  {
    QObject *dialog = w.find ("shortcutsDialog");

    QVERIFY (dialog != nullptr);
    w.key (Qt::Key_Slash, Qt::ControlModifier | Qt::ShiftModifier);
    QTRY_VERIFY (dialog->property ("opened").toBool ());

    w.key (Qt::Key_Escape);
    QTRY_VERIFY (!dialog->property ("visible").toBool ());
  }

  /* Ctrl+W closes the window, as Ctrl+Q does; the last test, since the
   * window does not come back */
  void closeWindow ()
  {
    w.key (Qt::Key_W, Qt::ControlModifier);
    QTRY_VERIFY (!w.window->isVisible ());
  }
};

SANCAR_TEST_MAIN (WindowTest)

#include "test-window.moc"
