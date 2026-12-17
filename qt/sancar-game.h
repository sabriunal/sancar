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

#pragma once

#include "core.h"

#include <QAbstractListModel>
#include <QElapsedTimer>
#include <QObject>
#include <QTimer>
#include <QVariantList>
#include <QVariantMap>
#include <QVector>

/* The atoms of the level being played, for the board: where each one
 * is, which image shows it, and how long its last move takes. */
class AtomModel : public QAbstractListModel
{
  Q_OBJECT

public:
  enum Roles
  {
    RowRole = Qt::UserRole + 1,
    ColRole,
    SourceRole,
    DurationRole,
  };

  struct Atom
  {
    int row;
    int col;
    QString source;
    int duration;               /* of its last move, in milliseconds */
  };

  using QAbstractListModel::QAbstractListModel;

  int rowCount (const QModelIndex &parent = QModelIndex ()) const override;
  QVariant data (const QModelIndex &index, int role) const override;
  QHash<int, QByteArray> roleNames () const override;

  void setAtoms (const QVector<Atom> &atoms);
  void moveAtom (int index, int row, int col, int duration);
  void setSource (int index, const QString &source);
  const Atom &at (int index) const { return m_atoms[index]; }
  int count () const { return m_atoms.size (); }
  int indexAt (int row, int col) const;

private:
  QVector<Atom> m_atoms;
};

/* The game, for the QML of the application: the core plays it on a view
 * that this object makes, and keeps the level being played: its walls,
 * its atoms and the molecule to build, its moves and its clock. */
class SancarGame : public QObject
{
  Q_OBJECT

  Q_PROPERTY (bool running READ running NOTIFY changed)
  Q_PROPERTY (bool paused READ paused NOTIFY changed)
  Q_PROPERTY (bool practice READ practice NOTIFY changed)
  Q_PROPERTY (bool celebrating READ celebrating NOTIFY changed)
  Q_PROPERTY (bool playable READ playable NOTIFY changed)
  Q_PROPERTY (bool canUndo READ canUndo NOTIFY changed)
  Q_PROPERTY (bool canRedo READ canRedo NOTIFY changed)
  Q_PROPERTY (int score READ score NOTIFY changed)
  Q_PROPERTY (int levelNumber READ levelNumber NOTIFY changed)
  Q_PROPERTY (QString levelName READ levelName NOTIFY changed)
  Q_PROPERTY (QString levelFormula READ levelFormula NOTIFY changed)
  Q_PROPERTY (bool hasSavedGame READ hasSavedGame NOTIFY changed)
  /* the saved game: its level, molecule, score and time */
  Q_PROPERTY (QVariantMap savedGame READ savedGame NOTIFY changed)
  /* what is told while no game is played */
  Q_PROPERTY (QString idleText READ idleText NOTIFY changed)
  Q_PROPERTY (QVariantList levels READ levels NOTIFY changed)

  Q_PROPERTY (int elapsed READ elapsed NOTIFY elapsedChanged)
  Q_PROPERTY (int timeLimit READ timeLimit NOTIFY levelChanged)

  Q_PROPERTY (int tileSize READ tileSize CONSTANT)
  Q_PROPERTY (int floorSize READ floorSize CONSTANT)
  Q_PROPERTY (int rowOffset READ rowOffset NOTIFY levelChanged)
  Q_PROPERTY (int colOffset READ colOffset NOTIFY levelChanged)
  Q_PROPERTY (int rows READ rows NOTIFY levelChanged)
  Q_PROPERTY (int cols READ cols NOTIFY levelChanged)
  Q_PROPERTY (QVariantList tiles READ tiles NOTIFY levelChanged)
  Q_PROPERTY (QVariantList goalAtoms READ goalAtoms NOTIFY levelChanged)
  Q_PROPERTY (int goalRows READ goalRows NOTIFY levelChanged)
  Q_PROPERTY (int goalCols READ goalCols NOTIFY levelChanged)
  Q_PROPERTY (AtomModel *atoms READ atoms CONSTANT)

  Q_PROPERTY (QString floorSource READ floorSource NOTIFY themeChanged)
  Q_PROPERTY (QString cursorSource READ cursorSource NOTIFY themeChanged)
  Q_PROPERTY (QStringList arrowSources READ arrowSources NOTIFY themeChanged)

public:
  /* the directions an atom is pushed in, in the order of the arrows */
  enum Direction
  {
    Up,
    Right,
    Down,
    Left,
  };
  Q_ENUM (Direction)

  explicit SancarGame (QObject *parent = nullptr);
  ~SancarGame () override;

  bool running () const;
  bool paused () const;
  bool practice () const;
  bool celebrating () const;
  bool playable () const { return m_playable; }
  bool canUndo () const;
  bool canRedo () const;
  int score () const;
  int levelNumber () const;
  QString levelName () const;
  QString levelFormula () const;
  bool hasSavedGame () const;
  QVariantMap savedGame () const;
  QString idleText () const;
  QVariantList levels () const;

  int elapsed () const;
  int timeLimit () const { return m_timeLimit; }

  int tileSize () const;
  int floorSize () const { return 15; }
  int rowOffset () const;
  int colOffset () const;
  int rows () const;
  int cols () const;
  QVariantList tiles () const { return m_tiles; }
  QVariantList goalAtoms () const { return m_goalAtoms; }
  int goalRows () const { return m_goalRows; }
  int goalCols () const { return m_goalCols; }
  AtomModel *atoms () { return &m_atoms; }

  QString floorSource () const;
  QString cursorSource () const;
  QStringList arrowSources () const;

  /* the theme of the given name, for the images */
  Theme *theme (const QString &name) const;

  Q_INVOKABLE void newGame ();
  Q_INVOKABLE void continueGame ();
  Q_INVOKABLE void practiceLevel (int index);
  Q_INVOKABLE void endGame ();
  Q_INVOKABLE void togglePause ();
  Q_INVOKABLE void undo ();
  Q_INVOKABLE void redo ();
  Q_INVOKABLE void restartLevel ();
  Q_INVOKABLE void save ();

  /* the atom at a place of the level, or -1 */
  Q_INVOKABLE int atomAt (int row, int col) const;
  Q_INVOKABLE bool canPush (int atom, int direction) const;
  /* pushes an atom: how long it takes to slide, in milliseconds, or -1
   * if it cannot move */
  Q_INVOKABLE int push (int atom, int direction);
  /* the atoms of the built molecule have been celebrated */
  Q_INVOKABLE void celebrationDone ();
  Q_INVOKABLE QString formatTime (int seconds) const;

Q_SIGNALS:
  void changed ();
  void levelChanged ();
  void elapsedChanged ();
  void themeChanged ();
  /* the molecule is built: its atoms are celebrated after the delay */
  void moleculeBuilt (int delay);
  void message (const QString &text);

private:
  /* the view of the game, called by the core */
  static const SancarViewFuncs viewFuncs;
  static void startLevel (gpointer data, PlayField *env, PlayField *sce, Goal *goal, gint timeLimit);
  static void clearLevel (gpointer data);
  static void showLogo (gpointer data, gboolean visible);
  static void setPlayable (gpointer data, gboolean playable);
  static void pauseLevel (gpointer data);
  static void resumeLevel (gpointer data);
  static gint getElapsed (gpointer data);
  static void addTime (gpointer data, gint seconds);
  static gboolean viewCanUndo (gpointer data);
  static gboolean viewCanRedo (gpointer data);
  static void viewUndo (gpointer data);
  static void viewRedo (gpointer data);
  static GVariant *saveMoves (gpointer data);
  static gboolean restoreMoves (gpointer data, GVariant *moves);

  /* the events of the game */
  static void onChanged (AtomixGame *game, SancarGame *self);
  static void onLevelFinished (AtomixGame *game, const gchar *name, gint seconds, guint points,
                               gboolean practice, gboolean newBest, SancarGame *self);
  static void onAllLevelsFinished (AtomixGame *game, guint score, SancarGame *self);
  static void onGameEnded (AtomixGame *game, guint score, SancarGame *self);
  static void onTimeUp (AtomixGame *game, SancarGame *self);

  QString source (Tile *tile) const;
  void updateSources ();
  QString source (const QStringList &images) const;
  void emitViewSignal (const char *signal);
  void replayMove (int atom, int fromRow, int fromCol, int toRow, int toCol);
  void startClock ();
  void stopClock ();
  void onTick ();

  LevelManager *m_lm = nullptr;
  ThemeManager *m_tm = nullptr;
  Theme *m_theme = nullptr;
  GSettings *m_settings = nullptr;
  AtomixScores *m_scores = nullptr;
  SancarViewBridge *m_view = nullptr;
  AtomixGame *m_game = nullptr;

  PlayField *m_env = nullptr;   /* the walls and the floor */
  PlayField *m_sce = nullptr;   /* the atoms, and the walls they stop at */
  Goal *m_goal = nullptr;
  UndoHistory *m_history = nullptr;
  AtomModel m_atoms;
  QVariantList m_tiles;
  QVariantList m_goalAtoms;
  /* the tiles shown: the walls and shadows, the atoms and the atoms of
   * the molecule, in the order of their lists, to draw them again with
   * another theme */
  QVector<Tile *> m_tileObjects;
  QVector<Tile *> m_atomObjects;
  QVector<Tile *> m_goalObjects;
  int m_goalRows = 0;
  int m_goalCols = 0;
  bool m_playable = false;
  bool m_paused = false;

  qint64 m_clockMs = 0;         /* the time counted before the clock started */
  QElapsedTimer m_clock;
  bool m_clockRunning = false;
  int m_timeLimit = 0;
  bool m_limitReached = false;
  int m_lastElapsed = -1;
  QTimer m_tick;
};
