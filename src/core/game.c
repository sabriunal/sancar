/* Atomix -- a little puzzle game about atoms and molecules.
 * Copyright (C) 1999-2001 Jens Finke
 * Copyright (C) 2005 Guilherme de S. Pastore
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

#include <glib/gi18n.h>

#include "game.h"
#include "goal.h"
#include "level.h"

struct _AtomixGame
{
  GObject parent_instance;

  LevelManager *lm;
  GSettings *settings;
  AtomixGameView *view;

  GameState state;
  Level *level;
  Goal *goal;
  gint level_no;
  guint score;
  gboolean practice;            /* a game started from a chosen level: not scored */
  gboolean celebrating;         /* the molecule is built, the level ends soon */
  guint last_score;             /* score of the last scored game */
  gboolean has_last_score;
};

G_DEFINE_FINAL_TYPE (AtomixGame, atomix_game, G_TYPE_OBJECT)

enum
{
  CHANGED,
  LEVEL_FINISHED,
  ALL_LEVELS_FINISHED,
  GAME_ENDED,
  TIME_UP,
  N_SIGNALS
};

static guint signals[N_SIGNALS];

typedef enum
{
  GAME_ACTION_NEW,
  GAME_ACTION_END,
  GAME_ACTION_PAUSE,
  GAME_ACTION_CONTINUE,
  GAME_ACTION_UNDO,
  GAME_ACTION_FINISHED,
  GAME_ACTION_RESTART,
} GameAction;

static void changed (AtomixGame *self)
{
  /* atoms can be moved while a level is played, and not while paused */
  atomix_game_view_set_playable (self->view,
                                 (self->state == GAME_STATE_RUNNING ||
                                  self->state == GAME_STATE_RUNNING_UNMOVED) &&
                                 !self->celebrating);

  g_signal_emit (self, signals[CHANGED], 0);
}

/* ===============================================================

             Levels

-------------------------------------------------------------- */

static void set_level (AtomixGame *self, Level *level, gint level_no)
{
  PlayField *goal_pf;

  g_clear_object (&self->level);
  g_clear_object (&self->goal);

  if (level == NULL)
    return;

  self->level = level;
  self->level_no = level_no;
  goal_pf = level_get_goal (level);
  self->goal = goal_new (goal_pf);
  g_object_unref (goal_pf);
}

static gboolean set_next_level (AtomixGame *self)
{
  Level *next_level = level_manager_get_next_level (self->lm, self->level);

  set_level (self, next_level, self->level_no + 1);

  return next_level != NULL;
}

/* makes the level at the given position of the level sequence the
 * current one */
static gboolean load_level_at (AtomixGame *self, guint index)
{
  Level *level = level_manager_get_level (self->lm, index);

  if (level == NULL)
    return FALSE;

  set_level (self, level, index + 1);
  return TRUE;
}

static void setup_level (AtomixGame *self)
{
  PlayField *env_pf;
  PlayField *sce_pf;

  self->celebrating = FALSE;

  if (self->level == NULL)
    return;

  g_return_if_fail (self->goal != NULL);

  /* only a scored game has a time limit */
  env_pf = level_get_environment (self->level);
  sce_pf = level_get_scenario (self->level);
  atomix_game_view_start_level (self->view, env_pf, sce_pf, self->goal,
                                self->practice ? 0 : LEVEL_TIME_LIMIT);
  g_object_unref (env_pf);
  g_object_unref (sce_pf);
}

static void level_cleanup_view (AtomixGame *self)
{
  atomix_game_view_clear_level (self->view);
}

/* whether the level has been finished at least once */
gboolean atomix_game_is_level_finished (AtomixGame *self, Level *level)
{
  g_auto (GStrv) finished = NULL;

  g_return_val_if_fail (ATOMIX_IS_GAME (self), FALSE);
  g_return_val_if_fail (IS_LEVEL (level), FALSE);

  finished = g_settings_get_strv (self->settings, "finished-levels");
  return g_strv_contains ((const gchar * const *) finished, level_get_name (level));
}

static void mark_level_finished (AtomixGame *self, Level *level)
{
  g_auto (GStrv) finished = NULL;
  g_autoptr (GStrvBuilder) builder = NULL;

  if (atomix_game_is_level_finished (self, level))
    return;

  finished = g_settings_get_strv (self->settings, "finished-levels");
  builder = g_strv_builder_new ();
  g_strv_builder_addv (builder, (const gchar **) finished);
  g_strv_builder_add (builder, level_get_name (level));
  g_strfreev (finished);
  finished = g_strv_builder_end (builder);

  g_settings_set_strv (self->settings, "finished-levels", (const gchar * const *) finished);
}

/* the shortest time in which the level has been finished, in seconds,
 * or -1 if it has not been finished */
gint atomix_game_get_best_time (AtomixGame *self, Level *level)
{
  g_autoptr (GVariant) times = NULL;
  guint32 seconds;

  g_return_val_if_fail (ATOMIX_IS_GAME (self), -1);
  g_return_val_if_fail (IS_LEVEL (level), -1);

  times = g_settings_get_value (self->settings, "best-times");
  if (!g_variant_lookup (times, level_get_name (level), "u", &seconds))
    return -1;

  return (gint) seconds;
}

/* keeps the time in which the level was finished if it is the shortest
 * one; returns whether it beats an earlier time */
static gboolean record_time (AtomixGame *self, Level *level, gint seconds)
{
  g_autoptr (GVariant) times = NULL;
  GVariantBuilder builder;
  GVariantIter iter;
  const gchar *name;
  guint32 time;
  gint best = atomix_game_get_best_time (self, level);

  if (best >= 0 && best <= seconds)
    return FALSE;

  times = g_settings_get_value (self->settings, "best-times");
  g_variant_builder_init (&builder, G_VARIANT_TYPE ("a{su}"));
  g_variant_iter_init (&iter, times);
  while (g_variant_iter_next (&iter, "{&su}", &name, &time))
    if (g_strcmp0 (name, level_get_name (level)) != 0)
      g_variant_builder_add (&builder, "{su}", name, time);
  g_variant_builder_add (&builder, "{su}", level_get_name (level), (guint32) MAX (seconds, 0));
  g_settings_set_value (self->settings, "best-times", g_variant_builder_end (&builder));

  return best >= 0;
}

/* ===============================================================

             Saved game

-------------------------------------------------------------- */

/* the level the saved game continues at, or -1 */
gint atomix_game_get_saved_level (AtomixGame *self)
{
  gint index;

  g_return_val_if_fail (ATOMIX_IS_GAME (self), -1);

  index = g_settings_get_int (self->settings, "saved-level");
  if (index >= (gint) level_manager_get_n_levels (self->lm))
    return -1;

  return index;
}

guint atomix_game_get_saved_score (AtomixGame *self)
{
  g_return_val_if_fail (ATOMIX_IS_GAME (self), 0);

  return g_settings_get_uint (self->settings, "saved-score");
}

/* saves the scored game being played, to be continued later where it
 * was left: the level, the moves made on it and the time spent on it */
static void save_progress (AtomixGame *self)
{
  g_autoptr (GVariant) moves = NULL;
  gint index;

  if (self->level == NULL || self->practice)
    return;

  index = level_manager_get_level_index (self->lm, self->level);
  if (index < 0)
    return;

  g_settings_set_int (self->settings, "saved-level", index);
  g_settings_set_uint (self->settings, "saved-score", self->score);
  moves = g_variant_take_ref (atomix_game_view_save_moves (self->view));
  g_settings_set_value (self->settings, "saved-moves", moves);
  g_settings_set_int (self->settings, "saved-time",
                      CLAMP (atomix_game_view_get_elapsed (self->view), 0, SAVED_TIME_MAX));
}

static void clear_progress (AtomixGame *self)
{
  g_settings_set_int (self->settings, "saved-level", -1);
  g_settings_set_uint (self->settings, "saved-score", 0);
  g_settings_reset (self->settings, "saved-moves");
  g_settings_reset (self->settings, "saved-time");
}

/* saves a scored game being played, which is not ended when the
 * application closes: it can be continued next time */
void atomix_game_save (AtomixGame *self)
{
  g_return_if_fail (ATOMIX_IS_GAME (self));

  if (self->state != GAME_STATE_NOT_RUNNING && !self->practice)
    save_progress (self);
}

/* ===============================================================

             Game steering

-------------------------------------------------------------- */

static void set_game_not_running_state (AtomixGame *self)
{
  gboolean scored = !self->practice && self->state != GAME_STATE_NOT_RUNNING;

  atomix_game_view_show_logo (self->view, TRUE);

  /* a scored game has ended: it can no longer be continued */
  if (!self->practice)
    clear_progress (self);

  if (scored)
    {
      /* a game that earned no points is not told */
      self->last_score = self->score;
      self->has_last_score = self->score > 0;
      g_signal_emit (self, signals[GAME_ENDED], 0, self->score);
    }

  set_level (self, NULL, 0);
  self->score = 0;
  self->practice = FALSE;
  self->celebrating = FALSE;
  self->state = GAME_STATE_NOT_RUNNING;
}

/* Adds the points for the level just finished to the score and returns
 * them: one point for every second left of the five minutes a level
 * may take. */
static guint calculate_score (AtomixGame *self, gint seconds)
{
  guint points = rules_level_points (seconds);

  if (self->practice)
    return 0;

  self->score += points;

  return points;
}

static void level_finished (AtomixGame *self)
{
  gint seconds = atomix_game_view_get_elapsed (self->view);
  guint points = calculate_score (self, seconds);
  gboolean practice = self->practice;
  g_autofree gchar *name = g_strdup (level_get_name (self->level));
  gboolean new_best;

  mark_level_finished (self, self->level);
  new_best = record_time (self, self->level, seconds);

  if (level_manager_is_last_level (self->lm, self->level))
    {
      guint final_score = self->score;

      level_cleanup_view (self);
      set_game_not_running_state (self);
      if (practice)
        g_signal_emit (self, signals[LEVEL_FINISHED], 0, name, seconds, points, practice, new_best);
      else
        g_signal_emit (self, signals[ALL_LEVELS_FINISHED], 0, final_score);
    }
  else
    {
      level_cleanup_view (self);
      set_next_level (self);
      setup_level (self);
      self->state = GAME_STATE_RUNNING_UNMOVED;
      save_progress (self);
      g_signal_emit (self, signals[LEVEL_FINISHED], 0, name, seconds, points, practice, new_best);
    }
}

static void handle_action (AtomixGame *self, GameAction action)
{
  switch (self->state)
    {
    case GAME_STATE_NOT_RUNNING:
      if (action == GAME_ACTION_NEW && set_next_level (self))
        {
          /* a new game takes the place of the saved one */
          clear_progress (self);
          self->level_no = 1;
          self->score = 0;
          setup_level (self);
          self->state = GAME_STATE_RUNNING_UNMOVED;
        }
      break;

    case GAME_STATE_RUNNING_UNMOVED:
    case GAME_STATE_RUNNING:
      switch (action)
        {
        case GAME_ACTION_END:
          level_cleanup_view (self);
          set_game_not_running_state (self);
          break;

        case GAME_ACTION_PAUSE:
          if (self->celebrating)
            break;
          atomix_game_view_pause (self->view);
          self->state = GAME_STATE_PAUSED;
          break;

        case GAME_ACTION_FINISHED:
          level_finished (self);
          break;

        case GAME_ACTION_RESTART:
          if (self->celebrating || self->state == GAME_STATE_RUNNING_UNMOVED)
            break;
          level_cleanup_view (self);
          setup_level (self);
          self->state = GAME_STATE_RUNNING_UNMOVED;
          break;

        case GAME_ACTION_UNDO:
          atomix_game_view_undo (self->view);
          break;

        case GAME_ACTION_NEW:
        case GAME_ACTION_CONTINUE:
        default:
          break;
        }
      break;

    case GAME_STATE_PAUSED:
      if (action == GAME_ACTION_CONTINUE)
        {
          atomix_game_view_resume (self->view);
          self->state = atomix_game_view_can_undo (self->view) ? GAME_STATE_RUNNING
                                                               : GAME_STATE_RUNNING_UNMOVED;
        }
      else if (action == GAME_ACTION_END)
        {
          level_cleanup_view (self);
          set_game_not_running_state (self);
        }
      break;

    default:
      g_assert_not_reached ();
    }

  changed (self);
}

void atomix_game_start (AtomixGame *self)
{
  g_return_if_fail (ATOMIX_IS_GAME (self));

  handle_action (self, GAME_ACTION_NEW);
}

/* continues the saved game where it was left */
void atomix_game_resume (AtomixGame *self)
{
  gint index;
  g_autoptr (GVariant) moves = NULL;

  g_return_if_fail (ATOMIX_IS_GAME (self));

  index = atomix_game_get_saved_level (self);
  if (self->state != GAME_STATE_NOT_RUNNING || index < 0)
    return;

  if (!load_level_at (self, index))
    {
      clear_progress (self);
      changed (self);
      return;
    }

  self->score = atomix_game_get_saved_score (self);
  self->practice = FALSE;
  self->state = GAME_STATE_RUNNING_UNMOVED;
  setup_level (self);

  /* continue the level where it was left */
  moves = g_settings_get_value (self->settings, "saved-moves");
  if (!atomix_game_view_restore_moves (self->view, moves))
    g_warning ("Some moves of the saved game could not be made again");
  atomix_game_view_add_time (self->view, g_settings_get_int (self->settings, "saved-time"));
  self->state = atomix_game_view_can_undo (self->view) ? GAME_STATE_RUNNING
                                                       : GAME_STATE_RUNNING_UNMOVED;

  changed (self);
}

/* Starts a practice game at the given position of the level sequence.
 * A practice game earns no points, so that choosing levels cannot be used
 * to collect a high score. A scored game being played ends first, as with
 * End Game, and its score is kept. */
void atomix_game_practice (AtomixGame *self, guint index)
{
  g_return_if_fail (ATOMIX_IS_GAME (self));

  if (self->state == GAME_STATE_PAUSED)
    return;

  if (self->state != GAME_STATE_NOT_RUNNING)
    {
      level_cleanup_view (self);
      if (!self->practice)
        set_game_not_running_state (self);
    }

  if (!load_level_at (self, index))
    {
      set_game_not_running_state (self);
      changed (self);
      return;
    }

  self->score = 0;
  self->practice = TRUE;

  setup_level (self);
  self->state = GAME_STATE_RUNNING_UNMOVED;

  changed (self);
}

void atomix_game_end (AtomixGame *self)
{
  g_return_if_fail (ATOMIX_IS_GAME (self));

  handle_action (self, GAME_ACTION_END);
}

void atomix_game_toggle_pause (AtomixGame *self)
{
  g_return_if_fail (ATOMIX_IS_GAME (self));

  handle_action (self, self->state == GAME_STATE_PAUSED ? GAME_ACTION_CONTINUE
                                                        : GAME_ACTION_PAUSE);
}

void atomix_game_undo (AtomixGame *self)
{
  g_return_if_fail (ATOMIX_IS_GAME (self));

  handle_action (self, GAME_ACTION_UNDO);
}

/* makes an undone move again, while the level is played */
void atomix_game_redo (AtomixGame *self)
{
  g_return_if_fail (ATOMIX_IS_GAME (self));

  if (self->state == GAME_STATE_RUNNING || self->state == GAME_STATE_RUNNING_UNMOVED)
    atomix_game_view_redo (self->view);
}

void atomix_game_restart_level (AtomixGame *self)
{
  g_return_if_fail (ATOMIX_IS_GAME (self));

  handle_action (self, GAME_ACTION_RESTART);
}

/* ===============================================================

             Events of the view

-------------------------------------------------------------- */

/* while the built molecule is celebrated, the level cannot be changed */
static void on_molecule_built (AtomixGameView *view, AtomixGame *self)
{
  self->celebrating = TRUE;
  changed (self);
}

static void on_level_done (AtomixGameView *view, AtomixGame *self)
{
  self->celebrating = FALSE;
  handle_action (self, GAME_ACTION_FINISHED);
}

/* a move was made, undone or made again */
static void on_moves_changed (AtomixGameView *view, AtomixGame *self)
{
  if (self->state != GAME_STATE_RUNNING && self->state != GAME_STATE_RUNNING_UNMOVED)
    return;

  self->state = atomix_game_view_can_undo (view) ? GAME_STATE_RUNNING
                                                 : GAME_STATE_RUNNING_UNMOVED;
  changed (self);
}

static void on_time_limit_reached (AtomixGameView *view, AtomixGame *self)
{
  if (self->state == GAME_STATE_NOT_RUNNING || self->practice)
    return;

  g_signal_emit (self, signals[TIME_UP], 0);
}

/* ===============================================================

             Properties

-------------------------------------------------------------- */

GameState atomix_game_get_state (AtomixGame *self)
{
  g_return_val_if_fail (ATOMIX_IS_GAME (self), GAME_STATE_NOT_RUNNING);

  return self->state;
}

gboolean atomix_game_is_practice (AtomixGame *self)
{
  g_return_val_if_fail (ATOMIX_IS_GAME (self), FALSE);

  return self->practice;
}

gboolean atomix_game_is_celebrating (AtomixGame *self)
{
  g_return_val_if_fail (ATOMIX_IS_GAME (self), FALSE);

  return self->celebrating;
}

/* the level being played, or NULL */
Level *atomix_game_get_level (AtomixGame *self)
{
  g_return_val_if_fail (ATOMIX_IS_GAME (self), NULL);

  return self->level;
}

gint atomix_game_get_level_number (AtomixGame *self)
{
  g_return_val_if_fail (ATOMIX_IS_GAME (self), 0);

  return self->level_no;
}

guint atomix_game_get_score (AtomixGame *self)
{
  g_return_val_if_fail (ATOMIX_IS_GAME (self), 0);

  return self->score;
}

/* the score the last scored game ended with, if one has ended with
 * points */
gboolean atomix_game_get_last_score (AtomixGame *self, guint *score)
{
  g_return_val_if_fail (ATOMIX_IS_GAME (self), FALSE);

  if (score != NULL)
    *score = self->last_score;
  return self->has_last_score;
}

gboolean atomix_game_can_undo (AtomixGame *self)
{
  g_return_val_if_fail (ATOMIX_IS_GAME (self), FALSE);

  return self->state == GAME_STATE_RUNNING && !self->celebrating &&
         atomix_game_view_can_undo (self->view);
}

gboolean atomix_game_can_redo (AtomixGame *self)
{
  g_return_val_if_fail (ATOMIX_IS_GAME (self), FALSE);

  return (self->state == GAME_STATE_RUNNING || self->state == GAME_STATE_RUNNING_UNMOVED) &&
         !self->celebrating && atomix_game_view_can_redo (self->view);
}

/* ===============================================================

             Object

-------------------------------------------------------------- */

static void atomix_game_dispose (GObject *object)
{
  AtomixGame *self = ATOMIX_GAME (object);

  if (self->view != NULL)
    g_signal_handlers_disconnect_by_data (self->view, self);

  g_clear_object (&self->view);
  g_clear_object (&self->level);
  g_clear_object (&self->goal);
  g_clear_object (&self->lm);
  g_clear_object (&self->settings);

  G_OBJECT_CLASS (atomix_game_parent_class)->dispose (object);
}

static void atomix_game_class_init (AtomixGameClass *klass)
{
  GObjectClass *object_class = G_OBJECT_CLASS (klass);

  object_class->dispose = atomix_game_dispose;

  /**
   * AtomixGame::changed:
   *
   * Emitted when the state of the game, the level or the score change.
   */
  signals[CHANGED] =
    g_signal_new ("changed", G_TYPE_FROM_CLASS (klass), G_SIGNAL_RUN_LAST,
                  0, NULL, NULL, NULL, G_TYPE_NONE, 0);

  /**
   * AtomixGame::level-finished:
   * @name: the untranslated name of the molecule
   * @seconds: the time the level took
   * @points: the points it earned
   * @practice: whether it was played for practice
   * @new_best: whether the level was finished faster than ever before
   *
   * Emitted when a level is finished; the next one has started then,
   * unless it was the last one of a practice game.
   */
  signals[LEVEL_FINISHED] =
    g_signal_new ("level-finished", G_TYPE_FROM_CLASS (klass), G_SIGNAL_RUN_LAST,
                  0, NULL, NULL, NULL, G_TYPE_NONE,
                  5, G_TYPE_STRING, G_TYPE_INT, G_TYPE_UINT, G_TYPE_BOOLEAN, G_TYPE_BOOLEAN);

  /**
   * AtomixGame::all-levels-finished:
   * @score: the final score
   *
   * Emitted when the last level of a scored game is finished.
   */
  signals[ALL_LEVELS_FINISHED] =
    g_signal_new ("all-levels-finished", G_TYPE_FROM_CLASS (klass), G_SIGNAL_RUN_LAST,
                  0, NULL, NULL, NULL, G_TYPE_NONE, 1, G_TYPE_UINT);

  /**
   * AtomixGame::game-ended:
   * @score: the score of the game
   *
   * Emitted when a scored game ends, whether all its levels are finished
   * or not.
   */
  signals[GAME_ENDED] =
    g_signal_new ("game-ended", G_TYPE_FROM_CLASS (klass), G_SIGNAL_RUN_LAST,
                  0, NULL, NULL, NULL, G_TYPE_NONE, 1, G_TYPE_UINT);

  /**
   * AtomixGame::time-up:
   *
   * Emitted when a level of a scored game takes longer than it may to
   * earn points.
   */
  signals[TIME_UP] =
    g_signal_new ("time-up", G_TYPE_FROM_CLASS (klass), G_SIGNAL_RUN_LAST,
                  0, NULL, NULL, NULL, G_TYPE_NONE, 0);
}

static void atomix_game_init (AtomixGame *self)
{
  self->state = GAME_STATE_NOT_RUNNING;
}

/* a game of the levels of the level manager, which keeps its progress
 * in the settings and is played on the view */
AtomixGame *atomix_game_new (LevelManager *lm, GSettings *settings, AtomixGameView *view)
{
  AtomixGame *self;

  g_return_val_if_fail (IS_LEVEL_MANAGER (lm), NULL);
  g_return_val_if_fail (G_IS_SETTINGS (settings), NULL);
  g_return_val_if_fail (ATOMIX_IS_GAME_VIEW (view), NULL);

  self = g_object_new (ATOMIX_TYPE_GAME, NULL);
  self->lm = g_object_ref (lm);
  self->settings = g_object_ref (settings);
  self->view = g_object_ref (view);

  g_signal_connect (view, "moves-changed", G_CALLBACK (on_moves_changed), self);
  g_signal_connect (view, "molecule-built", G_CALLBACK (on_molecule_built), self);
  g_signal_connect (view, "level-done", G_CALLBACK (on_level_done), self);
  g_signal_connect (view, "time-limit-reached", G_CALLBACK (on_time_limit_reached), self);

  changed (self);

  return self;
}

/* the time a level took, in words: "14 seconds", "2 minutes",
 * "1 minute 5 seconds" */
static gchar *duration_text (gint seconds)
{
  gint minutes = seconds / 60;
  g_autofree gchar *min_text = NULL;
  g_autofree gchar *sec_text = NULL;

  seconds %= 60;
  /* Translators: a part of the time a level took */
  sec_text = g_strdup_printf (ngettext ("%d second", "%d seconds", seconds), seconds);
  if (minutes == 0)
    return g_steal_pointer (&sec_text);

  /* Translators: a part of the time a level took */
  min_text = g_strdup_printf (ngettext ("%d minute", "%d minutes", minutes), minutes);
  if (seconds == 0)
    return g_steal_pointer (&min_text);

  /* Translators: the time a level took, with its minutes and its seconds,
   * as "1 minute 5 seconds" */
  return g_strdup_printf (C_("duration", "%s %s"), min_text, sec_text);
}

/* What is told when a level is finished, as both applications tell it:
 * the molecule, the time it took in words, the points it earned in a
 * scored game, and whether it was its best time. */
gchar *atomix_game_level_finished_text (const gchar *name, gint seconds, guint points,
                                        gboolean practice, gboolean new_best)
{
  g_autofree gchar *time = duration_text (MAX (seconds, 0));
  g_autofree gchar *text = NULL;

  if (practice)
    /* Translators: shown when a practice level is finished: the molecule's
     * name and the time it took, as "14 seconds" or "1 minute 5 seconds" */
    text = g_strdup_printf (_("%s built in %s"), _(name), time);
  else
    /* Translators: shown when a level is finished: the molecule's name, the
     * time it took, as "14 seconds" or "1 minute 5 seconds", and the points
     * earned */
    text = g_strdup_printf (ngettext ("%s built in %s: %u point earned",
                                      "%s built in %s: %u points earned", points),
                            _(name), time, points);

  if (new_best)
    /* Translators: added to the message shown when a level is finished
     * faster than ever before; %s is that message */
    return g_strdup_printf (_("%s. A new best time!"), text);

  return g_steal_pointer (&text);
}
