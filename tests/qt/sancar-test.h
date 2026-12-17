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

/* What the tests of the Qt application share: its window, shown without
 * a screen, and the keys to play on its board. */

#pragma once

#include "application.h"
#include "sancar-game.h"

#include <QApplication>
#include <QQmlApplicationEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QTest>

/* the moves that build the molecule of the first level, water */
struct Move
{
  int atom;
  SancarGame::Direction direction;
};

static const Move waterMoves[] = {
  { 0, SancarGame::Left }, { 0, SancarGame::Down }, { 0, SancarGame::Right },
  { 0, SancarGame::Up }, { 0, SancarGame::Right }, { 0, SancarGame::Down },
  { 0, SancarGame::Left }, { 2, SancarGame::Down }, { 2, SancarGame::Left },
  { 0, SancarGame::Down }, { 0, SancarGame::Right }, { 1, SancarGame::Down },
  { 2, SancarGame::Right },
};

/* the window of the application, with its game */
class TestWindow
{
public:
  SancarGame *game = nullptr;
  QQmlApplicationEngine *engine = nullptr;
  QQuickWindow *window = nullptr;

  ~TestWindow ()
  {
    delete engine;
    delete game;
  }

  bool load ()
  {
    game = new SancarGame;
    engine = new QQmlApplicationEngine;
    sancarSetUpEngine (engine, game);
    engine->load (QUrl (QStringLiteral ("qrc:/qml/Main.qml")));
    if (engine->rootObjects ().isEmpty ())
      return false;

    window = qobject_cast<QQuickWindow *> (engine->rootObjects ().first ());
    if (window == nullptr)
      return false;
    window->show ();
    window->requestActivate ();
    return QTest::qWaitForWindowExposed (window);
  }

  template <typename T = QObject> T *find (const char *name) const
  {
    return window->findChild<T *> (QLatin1String (name));
  }

  /* an item shown in the window, a dialog's included, whose items are
   * not children of the window */
  static QQuickItem *findItem (QQuickItem *item, const QString &name)
  {
    if (item->objectName () == name)
      return item;
    for (QQuickItem *child : item->childItems ())
      if (QQuickItem *found = findItem (child, name))
        return found;
    return nullptr;
  }

  QQuickItem *findItem (const char *name) const
  {
    return findItem (window->contentItem (), QLatin1String (name));
  }

  QQuickItem *board () const
  {
    return find<QQuickItem> ("board");
  }

  void key (int key, Qt::KeyboardModifiers modifiers = Qt::NoModifier) const
  {
    QTest::keyClick (window, Qt::Key (key), modifiers);
  }

  /* the row and the column of an atom on the board */
  bool place (int atom, int *row, int *col) const
  {
    for (int r = 0; r < game->rows (); r++)
      for (int c = 0; c < game->cols (); c++)
        if (game->atomAt (r, c) == atom)
          {
            *row = r;
            *col = c;
            return true;
          }
    return false;
  }

  /* the board is waiting for no atom to slide */
  bool idle () const
  {
    return QTest::qWaitFor ([this] () { return !board ()->property ("busy").toBool (); }, 5000);
  }

  static int directionKey (SancarGame::Direction direction)
  {
    switch (direction)
      {
      case SancarGame::Up:
        return Qt::Key_Up;
      case SancarGame::Right:
        return Qt::Key_Right;
      case SancarGame::Down:
        return Qt::Key_Down;
      default:
        return Qt::Key_Left;
      }
  }

  /* moves the cursor of the keys to a place of the board, with the arrows */
  void moveCursor (int row, int col) const
  {
    QQuickItem *b = board ();

    for (int i = 0; i < game->rows () + game->cols (); i++)
      {
        int r = b->property ("cursorRow").toInt ();
        int c = b->property ("cursorCol").toInt ();

        if (r < row)
          key (Qt::Key_Down);
        else if (r > row)
          key (Qt::Key_Up);
        else if (c < col)
          key (Qt::Key_Right);
        else if (c > col)
          key (Qt::Key_Left);
        else
          return;
      }
  }

  /* chooses an atom with the keys, as a player does: the cursor is taken
   * to it, and Return chooses it */
  bool choose (int atom) const
  {
    int row, col;

    if (!place (atom, &row, &col))
      return false;
    if (board ()->property ("selected").toInt () >= 0)
      key (Qt::Key_Escape);
    moveCursor (row, col);
    key (Qt::Key_Return);
    return board ()->property ("selected").toInt () == atom;
  }

  /* pushes an atom with the keys, and lets it go once it stopped */
  bool push (const Move &move) const
  {
    if (!idle () || !choose (move.atom))
      return false;
    key (directionKey (move.direction));
    if (!idle ())
      return false;
    key (Qt::Key_Escape);
    return true;
  }
};

/* the tests run in a place of their own, without a screen: the scores
 * and the settings of the user are not touched */
#define SANCAR_TEST_MAIN(TestClass)                                     \
  int main (int argc, char *argv[])                                     \
  {                                                                     \
    QTemporaryDir home;                                                 \
    qputenv ("XDG_DATA_HOME", home.filePath ("data").toUtf8 ());        \
    qputenv ("XDG_CONFIG_HOME", home.filePath ("config").toUtf8 ());    \
    qputenv ("XDG_CACHE_HOME", home.filePath ("cache").toUtf8 ());      \
    qputenv ("XDG_STATE_HOME", home.filePath ("state").toUtf8 ());      \
    if (qEnvironmentVariableIsEmpty ("QT_QPA_PLATFORM"))                \
      qputenv ("QT_QPA_PLATFORM", "offscreen");                         \
    qputenv ("QT_QUICK_BACKEND", "software");                           \
    qputenv ("QML_DISABLE_DISK_CACHE", "1");                            \
    QApplication app (argc, argv);                                      \
    sancarSetUpApplication ();                                          \
    TestClass test;                                                     \
    return QTest::qExec (&test, argc, argv);                            \
  }
