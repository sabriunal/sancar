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

/* The board of the Qt application, played with the keys in its window,
 * as the GTK application's is in tests/gtk/test-board.c */

#include "config.h"

#include "sancar-test.h"

class BoardTest : public QObject
{
  Q_OBJECT

  TestWindow w;

  /* where the atoms are, to tell whether one moved */
  QList<int> places () const
  {
    QList<int> list;

    for (int r = 0; r < w.game->rows (); r++)
      for (int c = 0; c < w.game->cols (); c++)
        list.append (w.game->atomAt (r, c));
    return list;
  }

private Q_SLOTS:
  void initTestCase ()
  {
    QVERIFY (w.load ());
    QVERIFY (w.board () != nullptr);
  }

  /* each test starts with the first level, played for practice */
  void init ()
  {
    if (w.game->paused ())
      w.game->togglePause ();
    w.game->endGame ();
    w.game->practiceLevel (0);
    QTRY_VERIFY (w.game->running ());
    QVERIFY (w.idle ());
    QTRY_VERIFY (w.board ()->hasActiveFocus ());
  }

  void cleanupTestCase ()
  {
    w.game->endGame ();
  }

  /* an atom is chosen with the cursor and Return, and an arrow pushes it */
  void keyboardMove ()
  {
    QList<int> before = places ();
    int row, col;

    QVERIFY (w.choose (0));
    QVERIFY (w.place (0, &row, &col));
    w.key (Qt::Key_Left);
    QVERIFY (w.idle ());

    QVERIFY (places () != before);
    QVERIFY (w.game->atomAt (row, col) != 0);
    QVERIFY (w.game->canUndo ());
    /* the atom stays chosen, to be pushed again */
    QCOMPARE (w.board ()->property ("selected").toInt (), 0);
  }

  /* Escape lets the chosen atom go, and the arrows move the cursor again */
  void escapeReleases ()
  {
    QList<int> before = places ();

    QVERIFY (w.choose (0));
    w.key (Qt::Key_Escape);
    QCOMPARE (w.board ()->property ("selected").toInt (), -1);

    w.key (Qt::Key_Left);
    QVERIFY (w.idle ());
    QCOMPARE (places (), before);
    QVERIFY (!w.game->canUndo ());
  }

  /* a move is undone and made again with the keys of the main menu */
  void undoRedo ()
  {
    QList<int> before = places ();

    QVERIFY (w.push ({ 0, SancarGame::Left }));
    QList<int> after = places ();
    QVERIFY (after != before);

    w.key (Qt::Key_Z, Qt::ControlModifier);
    QVERIFY (w.idle ());
    QCOMPARE (places (), before);
    QVERIFY (w.game->canRedo ());

    w.key (Qt::Key_Z, Qt::ControlModifier | Qt::ShiftModifier);
    QVERIFY (w.idle ());
    QCOMPARE (places (), after);
    QVERIFY (!w.game->canRedo ());
  }

  /* while the game is paused, the keys of the board do nothing */
  void pausedIgnoresKeys ()
  {
    QList<int> before = places ();

    QVERIFY (w.choose (0));
    w.key (Qt::Key_P, Qt::ControlModifier);
    QTRY_VERIFY (w.game->paused ());

    w.key (Qt::Key_Left);
    QVERIFY (w.idle ());
    QCOMPARE (places (), before);
    QVERIFY (!w.game->canUndo ());

    /* the Pause key continues it, as Ctrl+P */
    w.key (Qt::Key_Pause);
    QTRY_VERIFY (!w.game->paused ());
  }

  /* the molecule is built with the keys: it is celebrated, and the
   * practice goes on with the next level */
  void moleculeBuilt ()
  {
    for (const Move &move : waterMoves)
      QVERIFY2 (w.push (move), qPrintable (QStringLiteral ("atom %1").arg (move.atom)));

    QTRY_COMPARE_WITH_TIMEOUT (w.game->levelNumber (), 2, 15000);
    QVERIFY (w.game->practice ());
    QVERIFY (!w.game->canUndo ());
  }
};

SANCAR_TEST_MAIN (BoardTest)

#include "test-board.moc"
