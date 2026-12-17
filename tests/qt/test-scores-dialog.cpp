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

/* The best scores of the Qt application, as the GTK application's are
 * tested in tests/gtk/test-scores-dialog.c: shown when a game ends with
 * one of them, with the name of its player to give */

#include "config.h"

#include "sancar-test.h"

#include <QFile>
#include <QSignalSpy>
#include <QStandardPaths>

class ScoresDialogTest : public QObject
{
  Q_OBJECT

  TestWindow w;
  QObject *dialog = nullptr;

  bool opened () const
  {
    return dialog->property ("opened").toBool ();
  }

  /* a scored game, ended at the second level with the points of the
   * first */
  void scoreGame ()
  {
    w.game->newGame ();
    QTRY_VERIFY (w.game->running ());
    QTRY_VERIFY (w.board ()->hasActiveFocus ());
    for (const Move &move : waterMoves)
      QVERIFY (w.push (move));
    QTRY_COMPARE_WITH_TIMEOUT (w.game->levelNumber (), 2, 15000);
    QVERIFY (w.game->score () > 0);
  }

  /* the file the scores are kept in, in the data directory of the test */
  static QByteArray scoresFile ()
  {
    QFile file (qEnvironmentVariable ("XDG_DATA_HOME") + QStringLiteral ("/sancar/scores/atomix"));

    if (!file.open (QIODevice::ReadOnly))
      return QByteArray ();
    return file.readAll ();
  }

private Q_SLOTS:
  void initTestCase ()
  {
    QVERIFY (w.load ());
    dialog = w.find ("scoresDialog");
    QVERIFY (dialog != nullptr);
  }

  /* each test starts without a game, and with the dialog closed */
  void init ()
  {
    if (opened ())
      QMetaObject::invokeMethod (dialog, "close");
    QTRY_VERIFY (!opened ());
    w.game->endGame ();
  }

  /* without scores, the dialog says there are none */
  void empty ()
  {
    QVERIFY (QMetaObject::invokeMethod (w.window, "showScores"));
    QTRY_VERIFY (opened ());
    QVERIFY (w.game->bestScores ().isEmpty ());
    QVERIFY (!w.game->hasNewScore ());

    w.key (Qt::Key_Escape);
    QTRY_VERIFY (!opened ());
  }

  /* a game that ends with one of the best scores shows them, and the
   * name typed is that of its player */
  void newBestNamed ()
  {
    scoreGame ();
    if (QTest::currentTestFailed ())
      return;
    int points = w.game->score ();

    w.game->endGame ();
    QTRY_VERIFY (opened ());
    QVERIFY (w.game->hasNewScore ());

    QQuickItem *name = w.findItem ("playerName");
    QVERIFY (name != nullptr);
    QTRY_VERIFY (name->hasActiveFocus ());
    for (char c : QByteArrayLiteral ("Ayse"))
      QTest::keyClick (w.window, c);
    w.key (Qt::Key_Return);
    QTRY_VERIFY (!opened ());
    /* the dialog is closed once it faded out */
    QTRY_VERIFY (!w.game->hasNewScore ());

    QVariantList best = w.game->bestScores ();
    QCOMPARE (best.size (), 1);
    QCOMPARE (best[0].toMap ()[QStringLiteral ("player")].toString (), QStringLiteral ("Ayse"));
    QCOMPARE (best[0].toMap ()[QStringLiteral ("points")].toInt (), points);
    QVERIFY (scoresFile ().contains ("Ayse"));
  }

  /* a level chosen to practice ends the scored game, whose score is kept
   * and told, without the dialog over the level chosen */
  void practiceKeepsScore ()
  {
    QSignalSpy kept (w.game, &SancarGame::scoreKept);

    scoreGame ();
    if (QTest::currentTestFailed ())
      return;

    w.game->practiceLevel (2);
    QTRY_COMPARE (kept.count (), 1);
    QVERIFY (w.game->practice ());
    QCOMPARE (w.game->levelNumber (), 3);
    QTest::qWait (300);
    QVERIFY (!opened ());
    QCOMPARE (w.game->bestScores ().size (), 2);

    w.game->endGame ();
  }
};

SANCAR_TEST_MAIN (ScoresDialogTest)

#include "test-scores-dialog.moc"
