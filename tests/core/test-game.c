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

#define G_SETTINGS_ENABLE_BACKEND
#include <gio/gsettingsbackend.h>

#include "game.h"
#include "level.h"

/* ===============================================================

             A view that only remembers what the game asks of it

-------------------------------------------------------------- */

#define TEST_TYPE_VIEW (test_view_get_type ())
G_DECLARE_FINAL_TYPE (TestView, test_view, TEST, VIEW, GObject)

struct _TestView
{
  GObject parent_instance;

  guint n_started;
  gint time_limit;
  gboolean logo_visible;
  gboolean playable;
  gboolean paused;
  gint elapsed;
  gint added_time;
  gboolean can_undo;
  gboolean can_redo;
  guint n_undone;
  GVariant *moves;              /* the moves made, as the board saves them */
  GVariant *restored;           /* the moves it was asked to make again */
};

static void test_view_iface_init (AtomixGameViewInterface *iface);

G_DEFINE_FINAL_TYPE_WITH_CODE (TestView, test_view, G_TYPE_OBJECT,
                               G_IMPLEMENT_INTERFACE (ATOMIX_TYPE_GAME_VIEW, test_view_iface_init))

static void view_start_level (AtomixGameView *view, PlayField *env, PlayField *sce,
                              Goal *goal, gint time_limit)
{
  TestView *self = TEST_VIEW (view);

  g_assert_true (IS_PLAYFIELD (env));
  g_assert_true (IS_PLAYFIELD (sce));
  g_assert_true (IS_GOAL (goal));

  self->n_started++;
  self->time_limit = time_limit;
  self->logo_visible = FALSE;
  self->paused = FALSE;
  self->elapsed = 0;
  self->can_undo = FALSE;
  self->can_redo = FALSE;
}

static void view_clear_level (AtomixGameView *view)
{
  TEST_VIEW (view)->can_undo = FALSE;
}

static void view_show_logo (AtomixGameView *view, gboolean visible)
{
  TEST_VIEW (view)->logo_visible = visible;
}

static void view_set_playable (AtomixGameView *view, gboolean playable)
{
  TEST_VIEW (view)->playable = playable;
}

static void view_pause (AtomixGameView *view)
{
  TEST_VIEW (view)->paused = TRUE;
}

static void view_resume (AtomixGameView *view)
{
  TEST_VIEW (view)->paused = FALSE;
}

static gint view_get_elapsed (AtomixGameView *view)
{
  return TEST_VIEW (view)->elapsed;
}

static void view_add_time (AtomixGameView *view, gint seconds)
{
  TEST_VIEW (view)->added_time += seconds;
  TEST_VIEW (view)->elapsed += seconds;
}

static gboolean view_can_undo (AtomixGameView *view)
{
  return TEST_VIEW (view)->can_undo;
}

static gboolean view_can_redo (AtomixGameView *view)
{
  return TEST_VIEW (view)->can_redo;
}

static void view_undo (AtomixGameView *view)
{
  TEST_VIEW (view)->n_undone++;
}

static void view_redo (AtomixGameView *view)
{
}

static GVariant *view_save_moves (AtomixGameView *view)
{
  TestView *self = TEST_VIEW (view);

  if (self->moves == NULL)
    return g_variant_new_array (G_VARIANT_TYPE ("(uuuu)"), NULL, 0);

  return g_variant_ref (self->moves);
}

static gboolean view_restore_moves (AtomixGameView *view, GVariant *moves)
{
  TestView *self = TEST_VIEW (view);

  g_clear_pointer (&self->restored, g_variant_unref);
  self->restored = g_variant_ref (moves);
  self->can_undo = g_variant_n_children (moves) > 0;

  return TRUE;
}

static void test_view_iface_init (AtomixGameViewInterface *iface)
{
  iface->start_level = view_start_level;
  iface->clear_level = view_clear_level;
  iface->show_logo = view_show_logo;
  iface->set_playable = view_set_playable;
  iface->pause = view_pause;
  iface->resume = view_resume;
  iface->get_elapsed = view_get_elapsed;
  iface->add_time = view_add_time;
  iface->can_undo = view_can_undo;
  iface->can_redo = view_can_redo;
  iface->undo = view_undo;
  iface->redo = view_redo;
  iface->save_moves = view_save_moves;
  iface->restore_moves = view_restore_moves;
}

static void test_view_finalize (GObject *object)
{
  TestView *self = TEST_VIEW (object);

  g_clear_pointer (&self->moves, g_variant_unref);
  g_clear_pointer (&self->restored, g_variant_unref);

  G_OBJECT_CLASS (test_view_parent_class)->finalize (object);
}

static void test_view_class_init (TestViewClass *klass)
{
  G_OBJECT_CLASS (klass)->finalize = test_view_finalize;
}

static void test_view_init (TestView *self)
{
  self->logo_visible = TRUE;
}

/* the player makes a move */
static void view_move (TestView *view)
{
  view->can_undo = TRUE;
  g_signal_emit_by_name (view, "moves-changed");
}

/* the player builds the molecule in the seconds given */
static void view_build_molecule (TestView *view, gint seconds)
{
  view->elapsed = seconds;
  g_signal_emit_by_name (view, "molecule-built");
  g_signal_emit_by_name (view, "level-done");
}

/* ===============================================================

             The game

-------------------------------------------------------------- */

static LevelManager *lm;

typedef struct
{
  GSettings *settings;
  TestView *view;
  AtomixGame *game;

  /* what the game told */
  guint n_changed;
  guint n_finished;
  gchar *finished_name;
  gint finished_seconds;
  guint finished_points;
  gboolean finished_practice;
  gboolean finished_new_best;
  gint all_finished_score;
  gint ended_score;
  guint n_time_up;
} Fixture;

static void on_changed (AtomixGame *game, Fixture *f)
{
  f->n_changed++;
}

static void on_level_finished (AtomixGame *game, const gchar *name, gint seconds, guint points,
                               gboolean practice, gboolean new_best, Fixture *f)
{
  f->n_finished++;
  g_free (f->finished_name);
  f->finished_name = g_strdup (name);
  f->finished_seconds = seconds;
  f->finished_points = points;
  f->finished_practice = practice;
  f->finished_new_best = new_best;
}

static void on_all_levels_finished (AtomixGame *game, guint score, Fixture *f)
{
  f->all_finished_score = score;
}

static void on_game_ended (AtomixGame *game, guint score, Fixture *f)
{
  f->ended_score = score;
}

static void on_time_up (AtomixGame *game, Fixture *f)
{
  f->n_time_up++;
}

static AtomixGame *new_game (Fixture *f)
{
  AtomixGame *game = atomix_game_new (lm, f->settings, ATOMIX_GAME_VIEW (f->view));

  g_signal_connect (game, "changed", G_CALLBACK (on_changed), f);
  g_signal_connect (game, "level-finished", G_CALLBACK (on_level_finished), f);
  g_signal_connect (game, "all-levels-finished", G_CALLBACK (on_all_levels_finished), f);
  g_signal_connect (game, "game-ended", G_CALLBACK (on_game_ended), f);
  g_signal_connect (game, "time-up", G_CALLBACK (on_time_up), f);

  return game;
}

static void fixture_set_up (Fixture *f, gconstpointer data)
{
  g_autoptr (GSettingsBackend) backend = g_memory_settings_backend_new ();

  f->settings = g_settings_new_with_backend (APP_ID, backend);
  f->view = g_object_new (TEST_TYPE_VIEW, NULL);
  f->game = new_game (f);
  f->all_finished_score = -1;
  f->ended_score = -1;
}

static void fixture_tear_down (Fixture *f, gconstpointer data)
{
  g_clear_object (&f->game);
  g_clear_object (&f->view);
  g_clear_object (&f->settings);
  g_free (f->finished_name);
}

static void test_not_running (Fixture *f, gconstpointer data)
{
  g_assert_cmpint (atomix_game_get_state (f->game), ==, GAME_STATE_NOT_RUNNING);
  g_assert_null (atomix_game_get_level (f->game));
  g_assert_cmpint (atomix_game_get_saved_level (f->game), ==, -1);
  g_assert_false (atomix_game_get_last_score (f->game, NULL));
  g_assert_false (f->view->playable);
  g_assert_true (f->view->logo_visible);

  /* nothing to pause, undo or end */
  atomix_game_toggle_pause (f->game);
  atomix_game_undo (f->game);
  atomix_game_end (f->game);
  g_assert_cmpint (atomix_game_get_state (f->game), ==, GAME_STATE_NOT_RUNNING);
  g_assert_cmpint (f->ended_score, ==, -1);
}

static void test_start (Fixture *f, gconstpointer data)
{
  atomix_game_start (f->game);

  g_assert_cmpint (atomix_game_get_state (f->game), ==, GAME_STATE_RUNNING_UNMOVED);
  g_assert_cmpint (atomix_game_get_level_number (f->game), ==, 1);
  g_assert_cmpstr (level_get_name (atomix_game_get_level (f->game)), ==, "Water");
  g_assert_cmpuint (atomix_game_get_score (f->game), ==, 0);
  g_assert_false (atomix_game_is_practice (f->game));
  g_assert_cmpuint (f->view->n_started, ==, 1);
  g_assert_cmpint (f->view->time_limit, ==, LEVEL_TIME_LIMIT);
  g_assert_true (f->view->playable);
  g_assert_false (f->view->logo_visible);

  /* a move makes undo possible */
  g_assert_false (atomix_game_can_undo (f->game));
  view_move (f->view);
  g_assert_cmpint (atomix_game_get_state (f->game), ==, GAME_STATE_RUNNING);
  g_assert_true (atomix_game_can_undo (f->game));
  atomix_game_undo (f->game);
  g_assert_cmpuint (f->view->n_undone, ==, 1);
}

static void test_finish_level (Fixture *f, gconstpointer data)
{
  g_auto (GStrv) finished = NULL;
  g_autoptr (Level) water = level_manager_get_level (lm, 0);

  atomix_game_start (f->game);
  view_move (f->view);
  view_build_molecule (f->view, 100);

  /* one point for each second left of the five minutes */
  g_assert_cmpuint (f->n_finished, ==, 1);
  g_assert_cmpstr (f->finished_name, ==, "Water");
  g_assert_cmpint (f->finished_seconds, ==, 100);
  g_assert_cmpuint (f->finished_points, ==, 200);
  g_assert_false (f->finished_practice);
  g_assert_false (f->finished_new_best);
  g_assert_cmpuint (atomix_game_get_score (f->game), ==, 200);

  /* the next level has started, with the game saved at it */
  g_assert_cmpint (atomix_game_get_level_number (f->game), ==, 2);
  g_assert_cmpint (atomix_game_get_state (f->game), ==, GAME_STATE_RUNNING_UNMOVED);
  g_assert_cmpuint (f->view->n_started, ==, 2);
  g_assert_cmpint (atomix_game_get_saved_level (f->game), ==, 1);
  g_assert_cmpuint (atomix_game_get_saved_score (f->game), ==, 200);

  /* the level is marked finished, with its time */
  finished = g_settings_get_strv (f->settings, "finished-levels");
  g_assert_true (g_strv_contains ((const gchar * const *) finished, "Water"));
  g_assert_true (atomix_game_is_level_finished (f->game, water));
  g_assert_cmpint (atomix_game_get_best_time (f->game, water), ==, 100);
}

static void test_time_up (Fixture *f, gconstpointer data)
{
  atomix_game_start (f->game);

  g_signal_emit_by_name (f->view, "time-limit-reached");
  g_assert_cmpuint (f->n_time_up, ==, 1);

  /* the level can still be finished, without points */
  view_build_molecule (f->view, 400);
  g_assert_cmpuint (f->finished_points, ==, 0);
  g_assert_cmpuint (atomix_game_get_score (f->game), ==, 0);
}

static void test_best_time (Fixture *f, gconstpointer data)
{
  g_autoptr (Level) water = level_manager_get_level (lm, 0);

  atomix_game_practice (f->game, 0);
  view_build_molecule (f->view, 50);
  g_assert_false (f->finished_new_best);

  /* a slower time is not kept, a faster one is */
  atomix_game_practice (f->game, 0);
  view_build_molecule (f->view, 80);
  g_assert_false (f->finished_new_best);
  g_assert_cmpint (atomix_game_get_best_time (f->game, water), ==, 50);

  atomix_game_practice (f->game, 0);
  view_build_molecule (f->view, 30);
  g_assert_true (f->finished_new_best);
  g_assert_cmpint (atomix_game_get_best_time (f->game, water), ==, 30);
}

static void test_practice (Fixture *f, gconstpointer data)
{
  atomix_game_practice (f->game, 4);

  g_assert_true (atomix_game_is_practice (f->game));
  g_assert_cmpint (atomix_game_get_level_number (f->game), ==, 5);
  g_assert_cmpint (f->view->time_limit, ==, 0);

  /* no points, no time limit and no saved game */
  g_signal_emit_by_name (f->view, "time-limit-reached");
  g_assert_cmpuint (f->n_time_up, ==, 0);
  view_build_molecule (f->view, 10);
  g_assert_cmpuint (f->finished_points, ==, 0);
  g_assert_true (f->finished_practice);
  g_assert_cmpuint (atomix_game_get_score (f->game), ==, 0);
  g_assert_cmpint (atomix_game_get_saved_level (f->game), ==, -1);
  atomix_game_save (f->game);
  g_assert_cmpint (atomix_game_get_saved_level (f->game), ==, -1);

  /* the practice goes on with the next level */
  g_assert_cmpint (atomix_game_get_level_number (f->game), ==, 6);
}

static void test_practice_last_level (Fixture *f, gconstpointer data)
{
  guint n_levels = level_manager_get_n_levels (lm);

  atomix_game_practice (f->game, n_levels - 1);
  view_build_molecule (f->view, 10);

  g_assert_cmpuint (f->n_finished, ==, 1);
  g_assert_true (f->finished_practice);
  g_assert_cmpint (f->all_finished_score, ==, -1);
  g_assert_cmpint (f->ended_score, ==, -1);
  g_assert_cmpint (atomix_game_get_state (f->game), ==, GAME_STATE_NOT_RUNNING);
  g_assert_true (f->view->logo_visible);
}

/* practicing ends the scored game being played, and keeps its score */
static void test_practice_ends_game (Fixture *f, gconstpointer data)
{
  guint score;

  atomix_game_start (f->game);
  view_build_molecule (f->view, 0);
  atomix_game_practice (f->game, 2);

  g_assert_cmpint (f->ended_score, ==, 300);
  g_assert_true (atomix_game_get_last_score (f->game, &score));
  g_assert_cmpuint (score, ==, 300);
  g_assert_true (atomix_game_is_practice (f->game));
  g_assert_cmpint (atomix_game_get_saved_level (f->game), ==, -1);
}

static void test_all_levels (Fixture *f, gconstpointer data)
{
  guint n_levels = level_manager_get_n_levels (lm);
  guint i;

  atomix_game_start (f->game);
  for (i = 0; i < n_levels; i++)
    view_build_molecule (f->view, 290);

  g_assert_cmpuint (f->n_finished, ==, n_levels - 1);
  g_assert_cmpint (f->all_finished_score, ==, 10 * n_levels);
  g_assert_cmpint (f->ended_score, ==, 10 * n_levels);
  g_assert_cmpint (atomix_game_get_state (f->game), ==, GAME_STATE_NOT_RUNNING);
  g_assert_cmpint (atomix_game_get_saved_level (f->game), ==, -1);
}

static void test_pause (Fixture *f, gconstpointer data)
{
  atomix_game_start (f->game);
  view_move (f->view);

  atomix_game_toggle_pause (f->game);
  g_assert_cmpint (atomix_game_get_state (f->game), ==, GAME_STATE_PAUSED);
  g_assert_true (f->view->paused);
  g_assert_false (f->view->playable);
  g_assert_false (atomix_game_can_undo (f->game));

  /* a level cannot be chosen while paused */
  atomix_game_practice (f->game, 3);
  g_assert_false (atomix_game_is_practice (f->game));

  atomix_game_toggle_pause (f->game);
  g_assert_cmpint (atomix_game_get_state (f->game), ==, GAME_STATE_RUNNING);
  g_assert_false (f->view->paused);
  g_assert_true (f->view->playable);
}

/* while the built molecule is celebrated, nothing changes the level */
static void test_celebrating (Fixture *f, gconstpointer data)
{
  atomix_game_start (f->game);
  view_move (f->view);
  g_signal_emit_by_name (f->view, "molecule-built");

  g_assert_true (atomix_game_is_celebrating (f->game));
  g_assert_false (f->view->playable);
  g_assert_false (atomix_game_can_undo (f->game));

  atomix_game_toggle_pause (f->game);
  g_assert_cmpint (atomix_game_get_state (f->game), ==, GAME_STATE_RUNNING);
  atomix_game_restart_level (f->game);
  g_assert_cmpuint (f->view->n_started, ==, 1);

  g_signal_emit_by_name (f->view, "level-done");
  g_assert_false (atomix_game_is_celebrating (f->game));
  g_assert_cmpint (atomix_game_get_level_number (f->game), ==, 2);
}

static void test_restart (Fixture *f, gconstpointer data)
{
  atomix_game_start (f->game);

  /* nothing to start again before a move */
  atomix_game_restart_level (f->game);
  g_assert_cmpuint (f->view->n_started, ==, 1);

  view_move (f->view);
  atomix_game_restart_level (f->game);
  g_assert_cmpuint (f->view->n_started, ==, 2);
  g_assert_cmpint (atomix_game_get_state (f->game), ==, GAME_STATE_RUNNING_UNMOVED);
  g_assert_cmpint (atomix_game_get_level_number (f->game), ==, 1);
}

/* a game ended without points has no last score to tell, even after
 * one with points */
static void test_end_without_points (Fixture *f, gconstpointer data)
{
  atomix_game_start (f->game);
  view_build_molecule (f->view, 200);
  atomix_game_end (f->game);
  g_assert_true (atomix_game_get_last_score (f->game, NULL));

  atomix_game_start (f->game);
  atomix_game_end (f->game);
  g_assert_cmpint (f->ended_score, ==, 0);
  g_assert_false (atomix_game_get_last_score (f->game, NULL));
}

/* the message of a finished level tells the time in words */
static void test_level_finished_text (void)
{
  struct {
    gint seconds;
    guint points;
    gboolean practice, new_best;
    const gchar *text;
  } cases[] = {
    { 14, 286, FALSE, FALSE, "Water built in 14 seconds: 286 points earned" },
    { 1, 1, FALSE, FALSE, "Water built in 1 second: 1 point earned" },
    { 120, 180, FALSE, TRUE, "Water built in 2 minutes: 180 points earned. A new best time!" },
    { 65, 0, TRUE, FALSE, "Water built in 1 minute 5 seconds" },
    { 61, 0, TRUE, TRUE, "Water built in 1 minute 1 second. A new best time!" },
  };

  for (guint i = 0; i < G_N_ELEMENTS (cases); i++)
    {
      g_autofree gchar *text = atomix_game_level_finished_text ("Water", cases[i].seconds,
                                                                cases[i].points, cases[i].practice,
                                                                cases[i].new_best);

      g_assert_cmpstr (text, ==, cases[i].text);
    }
}

static void test_end (Fixture *f, gconstpointer data)
{
  guint score;

  atomix_game_start (f->game);
  view_build_molecule (f->view, 200);
  atomix_game_end (f->game);

  g_assert_cmpint (f->ended_score, ==, 100);
  g_assert_true (atomix_game_get_last_score (f->game, &score));
  g_assert_cmpuint (score, ==, 100);
  g_assert_cmpint (atomix_game_get_state (f->game), ==, GAME_STATE_NOT_RUNNING);
  g_assert_cmpint (atomix_game_get_saved_level (f->game), ==, -1);
  g_assert_true (f->view->logo_visible);
  g_assert_false (f->view->playable);
}

/* a game left is saved, and continues where it was left */
static void test_save_resume (Fixture *f, gconstpointer data)
{
  g_autoptr (GVariant) saved = NULL;
  g_autoptr (AtomixGame) game = NULL;
  g_autoptr (TestView) view = NULL;

  atomix_game_start (f->game);
  view_build_molecule (f->view, 120);
  view_move (f->view);
  f->view->moves = g_variant_ref_sink (g_variant_new_parsed ("[(uint32 2, uint32 3, uint32 2, uint32 8)]"));
  f->view->elapsed = 45;
  atomix_game_save (f->game);

  g_assert_cmpint (atomix_game_get_saved_level (f->game), ==, 1);
  g_assert_cmpuint (atomix_game_get_saved_score (f->game), ==, 180);
  g_assert_cmpint (g_settings_get_int (f->settings, "saved-time"), ==, 45);
  saved = g_settings_get_value (f->settings, "saved-moves");
  g_assert_true (g_variant_equal (saved, f->view->moves));

  /* another game, as after the application starts again */
  view = g_object_new (TEST_TYPE_VIEW, NULL);
  game = atomix_game_new (lm, f->settings, ATOMIX_GAME_VIEW (view));
  atomix_game_resume (game);

  g_assert_cmpint (atomix_game_get_level_number (game), ==, 2);
  g_assert_cmpuint (atomix_game_get_score (game), ==, 180);
  g_assert_false (atomix_game_is_practice (game));
  g_assert_cmpint (atomix_game_get_state (game), ==, GAME_STATE_RUNNING);
  g_assert_nonnull (view->restored);
  g_assert_true (g_variant_equal (view->restored, saved));
  g_assert_cmpint (view->added_time, ==, 45);
}

static void test_new_game_replaces_saved (Fixture *f, gconstpointer data)
{
  g_settings_set_int (f->settings, "saved-level", 5);
  g_settings_set_uint (f->settings, "saved-score", 900);
  g_assert_cmpint (atomix_game_get_saved_level (f->game), ==, 5);

  atomix_game_start (f->game);
  g_assert_cmpint (atomix_game_get_saved_level (f->game), ==, -1);
  g_assert_cmpuint (atomix_game_get_saved_score (f->game), ==, 0);
  g_assert_cmpint (atomix_game_get_level_number (f->game), ==, 1);
}

static void test_saved_level_out_of_range (Fixture *f, gconstpointer data)
{
  g_settings_set_int (f->settings, "saved-level", 1000);

  g_assert_cmpint (atomix_game_get_saved_level (f->game), ==, -1);
  atomix_game_resume (f->game);
  g_assert_cmpint (atomix_game_get_state (f->game), ==, GAME_STATE_NOT_RUNNING);
}

/* a game left open for days is saved with the longest time the settings
 * hold */
static void test_save_long_time (Fixture *f, gconstpointer data)
{
  atomix_game_start (f->game);
  f->view->elapsed = G_MAXINT;
  atomix_game_save (f->game);
  g_assert_cmpint (g_settings_get_int (f->settings, "saved-time"), ==, SAVED_TIME_MAX);
}

int main (int argc, char *argv[])
{
  int result;

  /* the levels of the user are not read */
  g_test_init (&argc, &argv, G_TEST_OPTION_ISOLATE_DIRS, NULL);

  lm = level_manager_new ();
  level_manager_init_levels (lm);

#define ADD(path, func) \
  g_test_add (path, Fixture, NULL, fixture_set_up, func, fixture_tear_down)

  ADD ("/game/not-running", test_not_running);
  ADD ("/game/start", test_start);
  ADD ("/game/finish-level", test_finish_level);
  ADD ("/game/time-up", test_time_up);
  ADD ("/game/best-time", test_best_time);
  ADD ("/game/practice", test_practice);
  ADD ("/game/practice-last-level", test_practice_last_level);
  ADD ("/game/practice-ends-game", test_practice_ends_game);
  ADD ("/game/all-levels", test_all_levels);
  ADD ("/game/pause", test_pause);
  ADD ("/game/celebrating", test_celebrating);
  ADD ("/game/restart", test_restart);
  ADD ("/game/end", test_end);
  g_test_add_func ("/game/level-finished-text", test_level_finished_text);
  ADD ("/game/end-without-points", test_end_without_points);
  ADD ("/game/save-resume", test_save_resume);
  ADD ("/game/save-long-time", test_save_long_time);
  ADD ("/game/new-game-replaces-saved", test_new_game_replaces_saved);
  ADD ("/game/saved-level-out-of-range", test_saved_level_out_of_range);

  result = g_test_run ();
  g_object_unref (lm);

  return result;
}
