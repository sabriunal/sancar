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

#include "config.h"

#include "sancar-game.h"

#include <KColorSchemeManager>
#include <QAccessibilityHints>
#include <QGuiApplication>
#include <QKeySequence>
#include <QPalette>
#include <QStyleHints>

/* how long an atom takes to slide, as on the GTK board: a fixed part
 * plus a part for each tile it passes */
static const int SLIDE_BASE_TIME = 80;          /* milliseconds */
static const int SLIDE_TIME_PER_TILE = 22;      /* milliseconds */
static const int SLIDE_MAX_TIME = 400;          /* milliseconds */

/* a string of the core, which is UTF-8 */
static QString fromUtf8 (const gchar *text)
{
  return QString::fromUtf8 (text != nullptr ? text : "");
}

/* ===============================================================

             The atoms

-------------------------------------------------------------- */

int AtomModel::rowCount (const QModelIndex &parent) const
{
  return parent.isValid () ? 0 : m_atoms.size ();
}

QVariant AtomModel::data (const QModelIndex &index, int role) const
{
  if (!index.isValid () || index.row () >= m_atoms.size ())
    return QVariant ();

  const Atom &atom = m_atoms[index.row ()];
  switch (role)
    {
    case RowRole:
      return atom.row;
    case ColRole:
      return atom.col;
    case SourceRole:
      return atom.source;
    case DurationRole:
      return atom.duration;
    default:
      return QVariant ();
    }
}

QHash<int, QByteArray> AtomModel::roleNames () const
{
  return {
    { RowRole, "row" },
    { ColRole, "col" },
    /* not "source", which an Image has already */
    { SourceRole, "image" },
    { DurationRole, "duration" },
  };
}

void AtomModel::setAtoms (const QVector<Atom> &atoms)
{
  beginResetModel ();
  m_atoms = atoms;
  endResetModel ();
}

void AtomModel::moveAtom (int index, int row, int col, int duration)
{
  Atom &atom = m_atoms[index];

  /* the duration first, so that the move takes it */
  atom.duration = duration;
  Q_EMIT dataChanged (this->index (index), this->index (index), { DurationRole });
  atom.row = row;
  atom.col = col;
  Q_EMIT dataChanged (this->index (index), this->index (index), { RowRole, ColRole });
}

void AtomModel::setSource (int index, const QString &source)
{
  m_atoms[index].source = source;
  Q_EMIT dataChanged (this->index (index), this->index (index), { SourceRole });
}

int AtomModel::indexAt (int row, int col) const
{
  for (int i = 0; i < m_atoms.size (); i++)
    if (m_atoms[i].row == row && m_atoms[i].col == col)
      return i;

  return -1;
}

/* ===============================================================

             The game

-------------------------------------------------------------- */

const SancarViewFuncs SancarGame::viewFuncs = {
  SancarGame::startLevel,
  SancarGame::clearLevel,
  SancarGame::showLogo,
  SancarGame::setPlayable,
  SancarGame::pauseLevel,
  SancarGame::resumeLevel,
  SancarGame::getElapsed,
  SancarGame::addTime,
  SancarGame::viewCanUndo,
  SancarGame::viewCanRedo,
  SancarGame::viewUndo,
  SancarGame::viewRedo,
  SancarGame::saveMoves,
  SancarGame::restoreMoves,
};

/* the theme that suits the colours of the window, light or dark, with
 * high contrast if it is chosen or the system asks for it */
static const char *themeName (bool highContrast)
{
  bool dark = QGuiApplication::palette ().color (QPalette::Window).lightness () < 128;

  highContrast = highContrast ||
                 QGuiApplication::styleHints ()->accessibility ()->contrastPreference ()
                   == Qt::ContrastPreference::HighContrast;
  if (highContrast)
    return dark ? "default-hc-dark" : "default-hc";

  return dark ? "default-dark" : "default";
}

/* the desktop of KDE has colour schemes of its own, which the window
 * follows while the style of the system is chosen */
static bool inKdeSession ()
{
  return qEnvironmentVariable ("XDG_CURRENT_DESKTOP").contains (QLatin1String ("KDE"),
                                                                Qt::CaseInsensitive);
}

SancarGame::SancarGame (QObject *parent)
  : QObject (parent)
{
  g_autofree gchar *scoresPath = atomix_scores_get_user_path ();

  m_lm = level_manager_new ();
  level_manager_init_levels (m_lm);
  m_tm = theme_manager_new ();
  theme_manager_init_themes (m_tm);
  m_settings = g_settings_new (APP_ID);
  /* the colours of the window, and the theme of the board that suits them */
  applyStyle ();
  if (m_theme == nullptr)
    m_theme = theme_manager_get_theme (m_tm, "default");
  m_scores = atomix_scores_new (scoresPath);
  m_history = undo_history_new ();

  m_view = sancar_view_bridge_new (&viewFuncs, this);
  m_game = atomix_game_new (m_lm, m_settings, ATOMIX_GAME_VIEW (m_view));
  g_signal_connect (m_game, "changed", G_CALLBACK (onChanged), this);
  g_signal_connect (m_game, "level-finished", G_CALLBACK (onLevelFinished), this);
  g_signal_connect (m_game, "all-levels-finished", G_CALLBACK (onAllLevelsFinished), this);
  g_signal_connect (m_game, "game-ended", G_CALLBACK (onGameEnded), this);
  g_signal_connect (m_game, "time-up", G_CALLBACK (onTimeUp), this);

  m_tick.setInterval (200);
  connect (&m_tick, &QTimer::timeout, this, &SancarGame::onTick);

  /* the window follows the style of the system, or the one chosen; the
   * board follows the colours of the window, and the contrast */
  connect (QGuiApplication::styleHints (), &QStyleHints::colorSchemeChanged,
           this, &SancarGame::applyStyle);
  connect (QGuiApplication::styleHints ()->accessibility (),
           &QAccessibilityHints::contrastPreferenceChanged, this, &SancarGame::updateTheme);
  qApp->installEventFilter (this);
  g_signal_connect (m_settings, "changed::style", G_CALLBACK (onSettingChanged), this);
  g_signal_connect (m_settings, "changed::high-contrast", G_CALLBACK (onSettingChanged), this);
}

bool SancarGame::eventFilter (QObject *object, QEvent *event)
{
  if (object == qApp && event->type () == QEvent::ApplicationPaletteChange)
    updateTheme ();

  return QObject::eventFilter (object, event);
}

/* ===============================================================

             The appearance

-------------------------------------------------------------- */

QString SancarGame::style () const
{
  g_autofree gchar *style = g_settings_get_string (m_settings, "style");

  return fromUtf8 (style);
}

void SancarGame::setStyle (const QString &style)
{
  g_settings_set_string (m_settings, "style", style.toUtf8 ().constData ());
}

bool SancarGame::highContrast () const
{
  return g_settings_get_boolean (m_settings, "high-contrast");
}

void SancarGame::setHighContrast (bool highContrast)
{
  g_settings_set_boolean (m_settings, "high-contrast", highContrast);
}

void SancarGame::onSettingChanged (GSettings *, const gchar *key, SancarGame *self)
{
  if (g_str_equal (key, "style"))
    self->applyStyle ();
  else
    self->updateTheme ();
  Q_EMIT self->appearanceChanged ();
}

/* The colours of the window: Breeze, light or dark, as chosen or as the
 * system asks; on the desktop of KDE, with the style of the system, the
 * colour scheme of the user. */
void SancarGame::applyStyle ()
{
  QString style = this->style ();
  bool dark = QGuiApplication::styleHints ()->colorScheme () == Qt::ColorScheme::Dark;
  QString scheme;

  if (style == QLatin1String ("light"))
    dark = false;
  else if (style == QLatin1String ("dark"))
    dark = true;

  if (style != QLatin1String ("system") || !inKdeSession ())
    scheme = dark ? QStringLiteral ("BreezeDark") : QStringLiteral ("BreezeLight");

  KColorSchemeManager::instance ()->setAutosaveChanges (false);
  KColorSchemeManager::instance ()->activateSchemeId (scheme);
  updateTheme ();
}

/* the board drawn with the theme that suits the window */
void SancarGame::updateTheme ()
{
  const char *name = themeName (highContrast ());
  Theme *theme;

  if (m_tm == nullptr || (m_theme != nullptr && g_str_equal (theme_get_name (m_theme), name)))
    return;

  theme = theme_manager_get_theme (m_tm, name);
  if (theme == nullptr)
    return;
  g_clear_object (&m_theme);
  m_theme = theme;
  updateSources ();
  Q_EMIT themeChanged ();
}

/* ===============================================================

             The scores and the window

-------------------------------------------------------------- */

QVariantList SancarGame::bestScores () const
{
  g_autoptr (GPtrArray) best = atomix_scores_get_best (m_scores, ATOMIX_SCORES_SHOWN);
  QVariantList list;

  for (guint i = 0; i < best->len; i++)
    {
      AtomixScore *score = static_cast<AtomixScore *> (g_ptr_array_index (best, i));

      list.append (QVariantMap {
        { QStringLiteral ("rank"), int (i + 1) },
        { QStringLiteral ("player"), fromUtf8 (score->user) },
        { QStringLiteral ("points"), qlonglong (score->score) },
        { QStringLiteral ("isNew"), score == m_newScore },
      });
    }

  return list;
}

void SancarGame::setPlayerName (const QString &name)
{
  g_autoptr (GError) error = nullptr;

  if (m_newScore == nullptr)
    return;

  if (!atomix_scores_set_user (m_scores, m_newScore, name.toUtf8 ().constData (), &error)
      && !m_nameUnwritten)
    {
      g_warning ("Couldn’t write the name of the player: %s", error->message);
      m_nameUnwritten = true;
    }
}

void SancarGame::scoresClosed ()
{
  if (m_newScore == nullptr)
    return;

  m_newScore = nullptr;
  Q_EMIT scoresChanged ();
}

int SancarGame::windowWidth () const
{
  return g_settings_get_int (m_settings, "window-width");
}

int SancarGame::windowHeight () const
{
  return g_settings_get_int (m_settings, "window-height");
}

bool SancarGame::windowMaximized () const
{
  return g_settings_get_boolean (m_settings, "window-maximized");
}

void SancarGame::saveWindow (int width, int height, bool maximized)
{
  g_settings_set_boolean (m_settings, "window-maximized", maximized);
  if (!maximized)
    {
      g_settings_set_int (m_settings, "window-width", width);
      g_settings_set_int (m_settings, "window-height", height);
    }
}

QString SancarGame::keyText (const QString &keys) const
{
  return QKeySequence (keys, QKeySequence::PortableText).toString (QKeySequence::NativeText);
}

SancarGame::~SancarGame ()
{
  qApp->removeEventFilter (this);
  g_signal_handlers_disconnect_by_data (m_settings, this);
  g_signal_handlers_disconnect_by_data (m_game, this);
  g_clear_object (&m_game);
  clearLevel (this);
  g_clear_object (&m_view);
  g_clear_pointer (&m_history, undo_history_free);
  g_clear_object (&m_scores);
  g_clear_object (&m_settings);
  g_clear_object (&m_theme);
  g_clear_object (&m_tm);
  g_clear_object (&m_lm);
}

Theme *SancarGame::theme (const QString &name) const
{
  if (name == fromUtf8 (theme_get_name (m_theme)))
    return m_theme;

  /* an image of a theme no longer shown */
  return theme_manager_get_theme (m_tm, name.toUtf8 ().constData ());
}

/* The image of a tile, made by the image provider of the theme: its
 * images, drawn one over the other. The theme is named, so that the
 * images change with it. */
QString SancarGame::source (const QStringList &images) const
{
  return QStringLiteral ("image://tile/%1/%2").arg (fromUtf8 (theme_get_name (m_theme)),
                                                    images.join (QLatin1Char (',')));
}

QString SancarGame::source (Tile *tile) const
{
  g_autoptr (GArray) layers = theme_get_tile_layers (m_theme, tile);
  QStringList images;

  for (guint i = 0; i < layers->len; i++)
    images << fromUtf8 (g_quark_to_string (g_array_index (layers, GQuark, i)));

  return source (images);
}

/* draws the tiles shown with the theme */
void SancarGame::updateSources ()
{
  for (int i = 0; i < m_tileObjects.size (); i++)
    {
      QVariantMap tile = m_tiles[i].toMap ();

      tile[QStringLiteral ("source")] = source (m_tileObjects[i]);
      m_tiles[i] = tile;
    }
  for (int i = 0; i < m_goalObjects.size (); i++)
    {
      QVariantMap atom = m_goalAtoms[i].toMap ();

      atom[QStringLiteral ("source")] = source (m_goalObjects[i]);
      m_goalAtoms[i] = atom;
    }
  for (int i = 0; i < m_atomObjects.size (); i++)
    m_atoms.setSource (i, source (m_atomObjects[i]));

  Q_EMIT levelChanged ();
}

QString SancarGame::floorSource () const
{
  return source (QStringList { QStringLiteral ("floor") });
}

QString SancarGame::cursorSource () const
{
  return source (QStringList { QStringLiteral ("cursor") });
}

QStringList SancarGame::arrowSources () const
{
  QStringList sources;

  for (const char *name : { "arrow-top", "arrow-right", "arrow-bottom", "arrow-left" })
    sources << source (QStringList { QString::fromLatin1 (name) });

  return sources;
}

/* ===============================================================

             The state of the game

-------------------------------------------------------------- */

bool SancarGame::running () const
{
  return atomix_game_get_state (m_game) != GAME_STATE_NOT_RUNNING;
}

bool SancarGame::paused () const
{
  return atomix_game_get_state (m_game) == GAME_STATE_PAUSED;
}

bool SancarGame::practice () const
{
  return atomix_game_is_practice (m_game);
}

bool SancarGame::celebrating () const
{
  return atomix_game_is_celebrating (m_game);
}

bool SancarGame::canUndo () const
{
  return atomix_game_can_undo (m_game);
}

bool SancarGame::canRedo () const
{
  return atomix_game_can_redo (m_game);
}

int SancarGame::score () const
{
  return (int) atomix_game_get_score (m_game);
}

int SancarGame::levelNumber () const
{
  return atomix_game_get_level_number (m_game);
}

QString SancarGame::levelName () const
{
  Level *level = atomix_game_get_level (m_game);

  return level != nullptr ? fromUtf8 (_(level_get_name (level))) : QString ();
}

QString SancarGame::levelFormula () const
{
  Level *level = atomix_game_get_level (m_game);

  return level != nullptr ? fromUtf8 (level_get_formula (level)) : QString ();
}

bool SancarGame::hasSavedGame () const
{
  return atomix_game_get_saved_level (m_game) >= 0;
}

QVariantMap SancarGame::savedGame () const
{
  gint index = atomix_game_get_saved_level (m_game);
  g_autoptr (Level) level = nullptr;
  int seconds;

  if (index < 0)
    return QVariantMap ();

  level = level_manager_get_level (m_lm, index);
  seconds = qMax (g_settings_get_int (m_settings, "saved-time"), 0);

  return {
    { QStringLiteral ("level"), index + 1 },
    { QStringLiteral ("molecule"), level != nullptr ? fromUtf8 (_(level_get_name (level))) : QString () },
    { QStringLiteral ("score"), (int) atomix_game_get_saved_score (m_game) },
    { QStringLiteral ("time"), formatClock (seconds) },
  };
}

QString SancarGame::idleText () const
{
  guint lastScore;

  if (atomix_game_get_last_score (m_game, &lastScore))
    {
      g_autofree gchar *text = g_strdup_printf (ngettext ("The last game ended with %u point.",
                                                          "The last game ended with %u points.",
                                                          lastScore),
                                                lastScore);
      return fromUtf8 (text);
    }

  if (!hasSavedGame ())
    return fromUtf8 (_("Start a new game, or choose a level to practice."));

  return QString ();
}

/* as the level list of the GTK application tells it */
QString SancarGame::levelsDescription () const
{
  guint nLevels = level_manager_get_n_levels (m_lm);
  guint nFinished = 0;
  g_autofree gchar *count = nullptr;

  for (guint i = 0; i < nLevels; i++)
    {
      g_autoptr (Level) level = level_manager_get_level (m_lm, i);

      if (level != nullptr && atomix_game_is_level_finished (m_game, level))
        nFinished++;
    }

  /* Translators: in the Select Level dialog; %u are numbers of levels */
  count = g_strdup_printf (ngettext ("%u of %u level finished.", "%u of %u levels finished.", nLevels),
                           nFinished, nLevels);
  if (running () && !practice ())
    return fromUtf8 (count) + QLatin1Char (' ')
           + fromUtf8 (_("A level chosen here is played for practice and earns no points. "
                         "The current game ends, and its score is kept."));

  return fromUtf8 (count) + QLatin1Char (' ')
         + fromUtf8 (_("A level chosen here is played for practice and earns no points."));
}

/* the levels, with their molecule, its formula, the best time and
 * whether they were finished, for the list to choose one from */
QVariantList SancarGame::levels () const
{
  Level *current = atomix_game_get_level (m_game);
  QVariantList list;

  for (guint i = 0; i < level_manager_get_n_levels (m_lm); i++)
    {
      g_autoptr (Level) level = level_manager_get_level (m_lm, i);
      gint best;

      if (level == nullptr)
        continue;

      best = atomix_game_get_best_time (m_game, level);
      list << QVariantMap {
        { QStringLiteral ("index"), (int) i },
        { QStringLiteral ("name"), fromUtf8 (_(level_get_name (level))) },
        { QStringLiteral ("formula"), fromUtf8 (level_get_formula (level)) },
        { QStringLiteral ("best"), best >= 0 ? formatTime (best) : QString () },
        { QStringLiteral ("finished"), (bool) atomix_game_is_level_finished (m_game, level) },
        { QStringLiteral ("current"), current != nullptr
                                      && level_manager_get_level_index (m_lm, current) == (gint) i },
      };
    }

  return list;
}

QString SancarGame::formatTime (int seconds) const
{
  return QStringLiteral ("%1:%2").arg (seconds / 60).arg (seconds % 60, 2, 10, QLatin1Char ('0'));
}

QString SancarGame::formatClock (int seconds) const
{
  return QStringLiteral ("%1:%2").arg (seconds / 60, 2, 10, QLatin1Char ('0'))
                                 .arg (seconds % 60, 2, 10, QLatin1Char ('0'));
}

/* ===============================================================

             The level on the board

-------------------------------------------------------------- */

int SancarGame::tileSize () const
{
  gint width, height;

  theme_get_tile_size (m_theme, &width, &height);
  return width;
}

int SancarGame::rows () const
{
  return m_env != nullptr ? (int) playfield_get_n_rows (m_env) : 0;
}

int SancarGame::cols () const
{
  return m_env != nullptr ? (int) playfield_get_n_cols (m_env) : 0;
}

/* the level is in the middle of the floor */
int SancarGame::rowOffset () const
{
  return floorSize () / 2 - rows () / 2;
}

int SancarGame::colOffset () const
{
  return floorSize () / 2 - cols () / 2;
}

int SancarGame::atomAt (int row, int col) const
{
  return m_atoms.indexAt (row, col);
}

static void directionSteps (int direction, gint *rowStep, gint *colStep)
{
  *rowStep = direction == SancarGame::Up ? -1 : direction == SancarGame::Down ? 1 : 0;
  *colStep = direction == SancarGame::Left ? -1 : direction == SancarGame::Right ? 1 : 0;
}

bool SancarGame::canPush (int atom, int direction) const
{
  gint rowStep, colStep;
  guint destRow, destCol;

  if (m_sce == nullptr || atom < 0 || atom >= m_atoms.count ())
    return false;

  directionSteps (direction, &rowStep, &colStep);
  return playfield_find_slide (m_sce, m_atoms.at (atom).row, m_atoms.at (atom).col,
                               rowStep, colStep, &destRow, &destCol);
}

static int slideDuration (int fromRow, int fromCol, int toRow, int toCol)
{
  int tiles = qMax (qAbs (toRow - fromRow), qAbs (toCol - fromCol));

  return qMin (SLIDE_BASE_TIME + tiles * SLIDE_TIME_PER_TILE, SLIDE_MAX_TIME);
}

void SancarGame::emitViewSignal (const char *signal)
{
  g_signal_emit_by_name (m_view, signal);
}

/* The atom slides until an atom or a wall is in the way. The molecule
 * may be built then: the clock stops, and its atoms are celebrated once
 * the atom is in its place. */
int SancarGame::push (int atom, int direction)
{
  gint rowStep, colStep;
  guint destRow, destCol;
  int row, col, duration;

  if (!m_playable || m_paused || celebrating () || m_sce == nullptr
      || atom < 0 || atom >= m_atoms.count ())
    return -1;

  row = m_atoms.at (atom).row;
  col = m_atoms.at (atom).col;
  directionSteps (direction, &rowStep, &colStep);
  if (!playfield_find_slide (m_sce, row, col, rowStep, colStep, &destRow, &destCol))
    return -1;

  undo_history_push (m_history, GINT_TO_POINTER (atom + 1), row, col, destRow, destCol);
  playfield_swap_tiles (m_sce, row, col, destRow, destCol);
  duration = slideDuration (row, col, destRow, destCol);
  m_atoms.moveAtom (atom, destRow, destCol, duration);
  emitViewSignal ("moves-changed");

  if (goal_reached (m_goal, m_sce, destRow, destCol))
    {
      stopClock ();
      emitViewSignal ("molecule-built");
      Q_EMIT moleculeBuilt (duration);
    }

  return duration;
}

void SancarGame::celebrationDone ()
{
  if (celebrating ())
    emitViewSignal ("level-done");
}

/* slides an atom back, or again, for undo and redo */
void SancarGame::replayMove (int atom, int fromRow, int fromCol, int toRow, int toCol)
{
  playfield_swap_tiles (m_sce, fromRow, fromCol, toRow, toCol);
  m_atoms.moveAtom (atom, toRow, toCol, slideDuration (fromRow, fromCol, toRow, toCol));
}

/* ===============================================================

             The clock

-------------------------------------------------------------- */

int SancarGame::elapsed () const
{
  qint64 ms = m_clockMs + (m_clockRunning ? m_clock.elapsed () : 0);

  return (int) (ms / 1000);
}

void SancarGame::startClock ()
{
  if (m_clockRunning)
    return;

  m_clock.start ();
  m_clockRunning = true;
  m_tick.start ();
}

void SancarGame::stopClock ()
{
  if (!m_clockRunning)
    return;

  m_clockMs += m_clock.elapsed ();
  m_clockRunning = false;
  m_tick.stop ();
  onTick ();
}

/* tells the time as it passes, and when the time limit is reached */
void SancarGame::onTick ()
{
  int seconds = elapsed ();

  if (seconds != m_lastElapsed)
    {
      m_lastElapsed = seconds;
      Q_EMIT elapsedChanged ();
    }

  if (m_timeLimit > 0 && !m_limitReached && seconds >= m_timeLimit)
    {
      m_limitReached = true;
      emitViewSignal ("time-limit-reached");
    }
}

/* ===============================================================

             The view of the game

-------------------------------------------------------------- */

void SancarGame::startLevel (gpointer data, PlayField *baseEnv, PlayField *sce,
                             Goal *goal, gint timeLimit)
{
  SancarGame *self = static_cast<SancarGame *> (data);
  g_autoptr (PlayField) shadow = nullptr;
  g_autoptr (PlayField) goalField = nullptr;
  QVector<AtomModel::Atom> atoms;
  guint row, col;

  clearLevel (self);

  self->m_env = playfield_generate_environment (baseEnv, self->m_theme);
  self->m_sce = playfield_copy (sce);
  self->m_goal = GOAL (g_object_ref (goal));
  shadow = playfield_generate_shadow (baseEnv);

  /* the shadow is one row and one column larger than the level */
  for (row = 0; row <= playfield_get_n_rows (self->m_env); row++)
    for (col = 0; col <= playfield_get_n_cols (self->m_env); col++)
      {
        PlayField *fields[] = { self->m_sce, self->m_env, shadow };

        for (PlayField *field : fields)
          {
            g_autoptr (Tile) tile = nullptr;

            if (field != shadow && (row >= playfield_get_n_rows (self->m_env)
                                    || col >= playfield_get_n_cols (self->m_env)))
              continue;

            tile = playfield_get_tile (field, row, col);
            if (tile == nullptr)
              continue;

            switch (tile_get_tile_type (tile))
              {
              case TILE_TYPE_ATOM:
                atoms << AtomModel::Atom { (int) row, (int) col, self->source (tile), 0 };
                self->m_atomObjects << TILE (g_object_ref (tile));
                break;
              case TILE_TYPE_WALL:
              case TILE_TYPE_SHADOW:
                self->m_tiles << QVariantMap {
                  { QStringLiteral ("row"), (int) row },
                  { QStringLiteral ("col"), (int) col },
                  { QStringLiteral ("source"), self->source (tile) },
                  { QStringLiteral ("shadow"), tile_get_tile_type (tile) == TILE_TYPE_SHADOW },
                };
                self->m_tileObjects << TILE (g_object_ref (tile));
                break;
              default:
                break;
              }
          }
      }
  self->m_atoms.setAtoms (atoms);

  /* atoms stop at the walls */
  playfield_add_walls (self->m_sce, self->m_env);

  /* the molecule to build */
  goalField = goal_get_playfield (goal);
  self->m_goalRows = playfield_get_n_rows (goalField);
  self->m_goalCols = playfield_get_n_cols (goalField);
  for (row = 0; row < playfield_get_n_rows (goalField); row++)
    for (col = 0; col < playfield_get_n_cols (goalField); col++)
      {
        g_autoptr (Tile) tile = playfield_get_tile (goalField, row, col);

        if (tile == nullptr || tile_get_tile_type (tile) != TILE_TYPE_ATOM)
          continue;

        self->m_goalAtoms << QVariantMap {
          { QStringLiteral ("row"), (int) row },
          { QStringLiteral ("col"), (int) col },
          { QStringLiteral ("source"), self->source (tile) },
        };
        self->m_goalObjects << TILE (g_object_ref (tile));
      }

  undo_history_clear (self->m_history);
  self->emitViewSignal ("moves-changed");

  self->m_timeLimit = timeLimit;
  self->m_limitReached = false;
  self->m_clockMs = 0;
  self->m_paused = false;
  self->startClock ();

  Q_EMIT self->levelChanged ();
  Q_EMIT self->elapsedChanged ();
}

void SancarGame::clearLevel (gpointer data)
{
  SancarGame *self = static_cast<SancarGame *> (data);

  self->stopClock ();
  self->m_atoms.setAtoms ({});
  self->m_tiles.clear ();
  self->m_goalAtoms.clear ();
  for (QVector<Tile *> *objects : { &self->m_tileObjects, &self->m_atomObjects, &self->m_goalObjects })
    {
      for (Tile *tile : *objects)
        g_object_unref (tile);
      objects->clear ();
    }
  self->m_goalRows = self->m_goalCols = 0;
  g_clear_object (&self->m_env);
  g_clear_object (&self->m_sce);
  g_clear_object (&self->m_goal);
  if (self->m_history != nullptr)
    undo_history_clear (self->m_history);

  Q_EMIT self->levelChanged ();
}

void SancarGame::showLogo (gpointer data, gboolean visible)
{
  /* the start page takes the place of the board while no game is played */
}

void SancarGame::setPlayable (gpointer data, gboolean playable)
{
  SancarGame *self = static_cast<SancarGame *> (data);

  self->m_playable = playable;
  Q_EMIT self->changed ();
}

void SancarGame::pauseLevel (gpointer data)
{
  SancarGame *self = static_cast<SancarGame *> (data);

  self->stopClock ();
  self->m_paused = true;
}

void SancarGame::resumeLevel (gpointer data)
{
  SancarGame *self = static_cast<SancarGame *> (data);

  self->m_paused = false;
  self->startClock ();
}

gint SancarGame::getElapsed (gpointer data)
{
  return static_cast<SancarGame *> (data)->elapsed ();
}

void SancarGame::addTime (gpointer data, gint seconds)
{
  SancarGame *self = static_cast<SancarGame *> (data);

  self->m_clockMs += (qint64) seconds * 1000;
  self->onTick ();
}

gboolean SancarGame::viewCanUndo (gpointer data)
{
  return undo_history_can_undo (static_cast<SancarGame *> (data)->m_history);
}

gboolean SancarGame::viewCanRedo (gpointer data)
{
  return undo_history_can_redo (static_cast<SancarGame *> (data)->m_history);
}

void SancarGame::viewUndo (gpointer data)
{
  SancarGame *self = static_cast<SancarGame *> (data);
  UndoMove *move;

  if (self->celebrating () || self->m_sce == nullptr)
    return;

  move = undo_history_undo (self->m_history);
  if (move == nullptr)
    return;

  self->replayMove (GPOINTER_TO_INT (move->item) - 1, move->dest_row, move->dest_col,
                    move->src_row, move->src_col);
  g_free (move);
  self->emitViewSignal ("moves-changed");
}

void SancarGame::viewRedo (gpointer data)
{
  SancarGame *self = static_cast<SancarGame *> (data);
  UndoMove *move;

  if (self->celebrating () || self->m_sce == nullptr)
    return;

  move = undo_history_redo (self->m_history);
  if (move == nullptr)
    return;

  self->replayMove (GPOINTER_TO_INT (move->item) - 1, move->src_row, move->src_col,
                    move->dest_row, move->dest_col);
  g_free (move);
  self->emitViewSignal ("moves-changed");
}

/* the moves made on the level, the first one first */
GVariant *SancarGame::saveMoves (gpointer data)
{
  SancarGame *self = static_cast<SancarGame *> (data);
  GVariantBuilder builder;
  GList *moves;

  g_variant_builder_init (&builder, G_VARIANT_TYPE ("a(uuuu)"));
  moves = undo_history_get_moves (self->m_history);
  for (GList *l = moves; l != nullptr; l = l->next)
    {
      UndoMove *move = static_cast<UndoMove *> (l->data);

      g_variant_builder_add (&builder, "(uuuu)",
                             move->src_row, move->src_col, move->dest_row, move->dest_col);
    }
  g_list_free (moves);

  return g_variant_builder_end (&builder);
}

/* makes the saved moves again at once, on the level just started */
gboolean SancarGame::restoreMoves (gpointer data, GVariant *moves)
{
  SancarGame *self = static_cast<SancarGame *> (data);
  GVariantIter iter;
  guint srcRow, srcCol, destRow, destCol;
  gboolean allMade = TRUE;

  if (self->m_sce == nullptr || !g_variant_is_of_type (moves, G_VARIANT_TYPE ("a(uuuu)")))
    return FALSE;

  g_variant_iter_init (&iter, moves);
  while (g_variant_iter_next (&iter, "(uuuu)", &srcRow, &srcCol, &destRow, &destCol))
    {
      int atom = -1;

      if (playfield_can_move (self->m_sce, srcRow, srcCol, destRow, destCol))
        atom = self->m_atoms.indexAt (srcRow, srcCol);

      if (atom < 0)
        {
          allMade = FALSE;
          break;
        }

      playfield_swap_tiles (self->m_sce, srcRow, srcCol, destRow, destCol);
      self->m_atoms.moveAtom (atom, destRow, destCol, 0);
      undo_history_push (self->m_history, GINT_TO_POINTER (atom + 1),
                         srcRow, srcCol, destRow, destCol);
    }

  self->emitViewSignal ("moves-changed");
  return allMade;
}

/* ===============================================================

             The events of the game

-------------------------------------------------------------- */

void SancarGame::onChanged (AtomixGame *, SancarGame *self)
{
  Q_EMIT self->changed ();
}

void SancarGame::onLevelFinished (AtomixGame *, const gchar *name, gint seconds, guint points,
                                  gboolean practice, gboolean newBest, SancarGame *self)
{
  g_autofree gchar *time = g_strdup_printf ("%d:%02d", seconds / 60, seconds % 60);
  g_autofree gchar *title = nullptr;

  if (practice)
    title = g_strdup_printf (_("%s built in %s"), _(name), time);
  else
    title = g_strdup_printf (ngettext ("%s built in %s: %u point",
                                       "%s built in %s: %u points", points),
                             _(name), time, points);

  if (newBest)
    {
      gchar *text = g_strdup_printf (_("%s, a new best time"), title);

      g_free (title);
      title = text;
    }

  Q_EMIT self->message (fromUtf8 (title));
}

void SancarGame::onAllLevelsFinished (AtomixGame *, guint score, SancarGame *self)
{
  g_autofree gchar *body = g_strdup_printf (_("Your score is %u."), score);

  Q_EMIT self->message (fromUtf8 (_("Congratulations! You have finished all Sancar levels."))
                        + QLatin1Char (' ') + fromUtf8 (body));
}

/* the score is kept, and shown if it is one of the best */
void SancarGame::onGameEnded (AtomixGame *, guint score, SancarGame *self)
{
  g_autoptr (GError) error = nullptr;
  AtomixScore *added;

  if (score == 0)
    return;

  added = atomix_scores_add (self->m_scores, score, &error);
  if (error != nullptr)
    g_warning ("Couldn’t write the score: %s", error->message);

  self->m_newScore = nullptr;

  /* The game ended because a level was chosen to practice, which the
   * list of levels told: the score is told, and the best scores are
   * shown only if asked for, not over the level chosen. */
  if (self->m_practiceChosen)
    {
      g_autofree gchar *text = g_strdup_printf (ngettext ("The last game ended with %u point.",
                                                          "The last game ended with %u points.",
                                                          score),
                                                score);

      Q_EMIT self->scoresChanged ();
      Q_EMIT self->scoreKept (fromUtf8 (text));
      return;
    }

  if (added != nullptr && atomix_scores_is_best (self->m_scores, added, ATOMIX_SCORES_SHOWN))
    self->m_newScore = added;
  Q_EMIT self->scoresChanged ();
  if (self->m_newScore != nullptr)
    Q_EMIT self->newBestScore ();
}

void SancarGame::onTimeUp (AtomixGame *, SancarGame *self)
{
  Q_EMIT self->message (fromUtf8 (_("Time is up: this level earns no points")));
}

/* ===============================================================

             Playing

-------------------------------------------------------------- */

void SancarGame::newGame ()
{
  atomix_game_start (m_game);
}

void SancarGame::continueGame ()
{
  atomix_game_resume (m_game);
}

void SancarGame::practiceLevel (int index)
{
  if (index < 0)
    return;

  /* a scored game being played ends first */
  m_practiceChosen = true;
  atomix_game_practice (m_game, index);
  m_practiceChosen = false;
}

void SancarGame::endGame ()
{
  atomix_game_end (m_game);
}

void SancarGame::togglePause ()
{
  atomix_game_toggle_pause (m_game);
  m_paused = atomix_game_get_state (m_game) == GAME_STATE_PAUSED;
  Q_EMIT changed ();
}

void SancarGame::undo ()
{
  atomix_game_undo (m_game);
}

void SancarGame::redo ()
{
  atomix_game_redo (m_game);
}

void SancarGame::restartLevel ()
{
  atomix_game_restart_level (m_game);
}

/* keeps the game being played, to continue it next time */
void SancarGame::save ()
{
  atomix_game_save (m_game);
  g_settings_sync ();
}
