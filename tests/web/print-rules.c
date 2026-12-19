/* Sancar -- a puzzle game about atoms and molecules.
 * Copyright (C) 2026 Sabri Ünal
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * Prints what the rules of the core make of the levels: their walls and
 * shadows, the same pushes rules.js makes, and whether molecules are
 * built, for check-rules.py to compare. */

#include "goal.h"
#include "level-manager.h"
#include "playfield.h"
#include "rules.h"
#include "theme-manager.h"

#define N_PUSHES 5000
#define N_MOLECULES 200

typedef struct
{
  guint row, col;
} Place;

static const gint directions[4][2] = { { -1, 0 }, { 0, 1 }, { 1, 0 }, { 0, -1 } };

/* the same numbers as those of rules.js */
static guint32 state = 12345;

static guint next (guint n)
{
  state = state * 1103515245u + 12345u;
  return (state >> 16) % n;
}

static void print_tiles (PlayField *pf, TileType type, const gchar *what)
{
  guint row, col;

  for (row = 0; row < playfield_get_n_rows (pf); row++)
    for (col = 0; col < playfield_get_n_cols (pf); col++)
      {
        g_autoptr (Tile) tile = playfield_get_tile (pf, row, col);

        if (tile != NULL && tile_get_tile_type (tile) == type)
          g_print ("%s %u %u %s\n", what, row, col, g_quark_to_string (tile_get_base_id (tile)));
      }
}

static GArray *find_atoms (PlayField *pf)
{
  GArray *atoms = g_array_new (FALSE, FALSE, sizeof (Place));
  guint row, col;

  for (row = 0; row < playfield_get_n_rows (pf); row++)
    for (col = 0; col < playfield_get_n_cols (pf); col++)
      {
        g_autoptr (Tile) tile = playfield_get_tile (pf, row, col);
        Place place = { row, col };

        if (tile != NULL && tile_get_tile_type (tile) == TILE_TYPE_ATOM)
          g_array_append_val (atoms, place);
      }

  return atoms;
}

static void print_pushes (PlayField *pf, Goal *goal)
{
  g_autoptr (GArray) atoms = find_atoms (pf);
  gint i;

  for (i = 0; i < N_PUSHES; i++)
    {
      guint atom = next (atoms->len), direction = next (4), row, col;
      Place *at = &g_array_index (atoms, Place, atom);

      if (!playfield_find_slide (pf, at->row, at->col, directions[direction][0],
                                 directions[direction][1], &row, &col))
        {
          g_print ("push %u %u no\n", atom, direction);
          continue;
        }
      playfield_swap_tiles (pf, at->row, at->col, row, col);
      at->row = row;
      at->col = col;
      g_print ("push %u %u %u,%u %d\n", atom, direction, row, col, goal_reached (goal, pf, row, col));
    }
}

/* the molecule somewhere on the board, every other time with two of its
 * atoms changed for each other */
static void print_molecules (PlayField *goal_pf, Goal *goal, guint n_rows, guint n_cols)
{
  g_autoptr (GArray) atoms = find_atoms (goal_pf);
  gint i;
  guint j;

  for (i = 0; i < N_MOLECULES; i++)
    {
      g_autoptr (PlayField) pf = playfield_new ();
      guint top = next (n_rows - playfield_get_n_rows (goal_pf) + 1);
      guint left = next (n_cols - playfield_get_n_cols (goal_pf) + 1);

      playfield_set_matrix_size (pf, n_rows, n_cols);
      for (j = 0; j < atoms->len; j++)
        {
          Place *at = &g_array_index (atoms, Place, j);
          g_autoptr (Tile) tile = playfield_get_tile (goal_pf, at->row, at->col);

          playfield_set_tile (pf, top + at->row, left + at->col, tile);
        }
      if (i % 2 == 1)
        {
          Place *a = &g_array_index (atoms, Place, next (atoms->len));
          Place *b = &g_array_index (atoms, Place, next (atoms->len));

          playfield_swap_tiles (pf, top + a->row, left + a->col, top + b->row, left + b->col);
        }

      g_print ("molecule ");
      for (j = 0; j < atoms->len; j++)
        {
          Place *at = &g_array_index (atoms, Place, j);

          g_print ("%d", goal_reached (goal, pf, top + at->row, left + at->col));
        }
      g_print ("\n");
    }
}

int main (int argc, char *argv[])
{
  g_autoptr (LevelManager) lm = level_manager_new ();
  g_autoptr (ThemeManager) tm = theme_manager_new ();
  g_autoptr (Theme) theme = NULL;
  gint seconds;
  guint i;

  level_manager_init_levels (lm);
  theme_manager_init_themes (tm);
  theme = theme_manager_get_theme (tm, "default");

  for (i = 0; i < level_manager_get_n_levels (lm); i++)
    {
      g_autoptr (Level) level = level_manager_get_level (lm, i);
      g_autoptr (PlayField) environment = level_get_environment (level);
      g_autoptr (PlayField) scenario = level_get_scenario (level);
      g_autoptr (PlayField) goal_pf = level_get_goal (level);
      g_autoptr (PlayField) walls = playfield_generate_environment (environment, theme);
      g_autoptr (PlayField) shadows = playfield_generate_shadow (environment);
      g_autoptr (PlayField) pf = playfield_copy (scenario);
      g_autoptr (Goal) goal = goal_new (goal_pf);

      g_print ("level %s %s\n", level_get_name (level), level_get_formula (level));
      print_tiles (walls, TILE_TYPE_WALL, "wall");
      print_tiles (shadows, TILE_TYPE_SHADOW, "shadow");
      playfield_add_walls (pf, environment);
      print_pushes (pf, goal);
      print_molecules (goal_pf, goal, playfield_get_n_rows (pf), playfield_get_n_cols (pf));
    }

  for (seconds = -1; seconds <= LEVEL_TIME_LIMIT + 1; seconds++)
    g_print ("points %d %u\n", seconds, rules_level_points (seconds));

  return 0;
}
