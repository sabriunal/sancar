/* Atomix -- a little puzzle game about atoms and molecules.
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

/* Finds a way to build the molecule, whose moves are given as hints.
 *
 * The search goes through the positions of the atoms, best first: a
 * position is the better the fewer moves led to it and the fewer moves
 * the atoms seem to need to build the molecule at the best place for
 * it. An atom seems to need as many moves to a cell as it would take
 * going straight between the walls, if it could stop anywhere. These
 * estimates count more than the moves made, which finds a way quickly,
 * though not always the shortest one. Atoms that look the same can take
 * each other's place, so a position keeps them in order. The search
 * gives up after a number of positions. */

#include "solver.h"
#include "tile.h"

#include <string.h>

/* how many positions the search may go through */
#define MAX_POSITIONS 1000000

/* how much more an estimated move counts than a move made */
#define ESTIMATE_WEIGHT 10

struct _SolverProblem
{
  guint n_rows, n_cols;
  guint8 *walls;		/* n_rows × n_cols, 1 for a wall */

  guint n_atoms;
  guint8 *kinds;		/* the kind of each atom, in increasing order */
  guint *kind_start;		/* the first atom of each kind */
  guint *kind_end;		/* the atom after the last one of each kind */
  guint16 *start;		/* the cell of each atom: row × n_cols + col */
  guint n_kinds;

  guint n_goal;			/* the atoms of the molecule */
  gint *goal_row, *goal_col;	/* their place in the molecule */
  guint8 *goal_kind;

  guint n_anchors;		/* the cells where the molecule can be built */
  guint *anchors;		/* at, as its top left corner */

  guint8 *distances;		/* the estimated moves from each cell to each
				 * cell, row by row of destinations */
};

/* a position in the search */
typedef struct _Node Node;
struct _Node
{
  Node *parent;			/* the position before, NULL for the first */
  guint16 cell;			/* the move from it: the atom's cell */
  guint8 direction;		/* and the direction it was pushed in */
  guint16 moves;		/* the number of moves to it */
  guint16 estimate;		/* the moves it seems to need, 0 when done */
  guint16 cells[];		/* the cell of each atom */
};

static const gint row_steps[4] = { -1, 1, 0, 0 };
static const gint col_steps[4] = { 0, 0, -1, 1 };

/* ---------------------------------------------------------------- problem */

/* the kind of the atom: atoms of the same kind look the same */
static gint find_kind (GPtrArray *kinds, Tile *tile, gboolean add)
{
  guint i;

  for (i = 0; i < kinds->len; i++)
    if (tile_is_equal (g_ptr_array_index (kinds, i), tile))
      return i;

  if (!add)
    return -1;

  g_ptr_array_add (kinds, g_object_ref (tile));
  return kinds->len - 1;
}

/* The moves from every cell to every other one, going straight between
 * the walls and stopping anywhere: a lower bound of the moves an atom
 * needs, as it stops only where something stops it. */
static void compute_distances (SolverProblem *problem)
{
  guint n_cells = problem->n_rows * problem->n_cols;
  g_autofree guint *queue = g_new (guint, n_cells);
  guint to;

  problem->distances = g_malloc (n_cells * n_cells);
  memset (problem->distances, G_MAXUINT8, n_cells * n_cells);

  for (to = 0; to < n_cells; to++)
    {
      guint8 *distance = problem->distances + to * n_cells;
      guint head = 0, tail = 0;

      if (problem->walls[to])
        continue;

      distance[to] = 0;
      queue[tail++] = to;
      while (head < tail)
        {
          guint cell = queue[head++];
          guint direction;

          for (direction = 0; direction < 4; direction++)
            {
              gint row = cell / problem->n_cols;
              gint col = cell % problem->n_cols;

              while (TRUE)
                {
                  guint next;

                  row += row_steps[direction];
                  col += col_steps[direction];
                  if (row < 0 || col < 0 ||
                      row >= (gint) problem->n_rows || col >= (gint) problem->n_cols)
                    break;
                  next = row * problem->n_cols + col;
                  if (problem->walls[next])
                    break;
                  if (distance[next] == G_MAXUINT8)
                    {
                      distance[next] = MIN (distance[cell] + 1, G_MAXUINT8 - 1);
                      queue[tail++] = next;
                    }
                }
            }
        }
    }
}

SolverProblem *solver_problem_new (PlayField *scenario, PlayField *goal)
{
  SolverProblem *problem;
  g_autoptr (GPtrArray) kinds = g_ptr_array_new_with_free_func (g_object_unref);
  g_autoptr (GArray) atoms = g_array_new (FALSE, FALSE, sizeof (guint32));
  guint n_goal_rows, n_goal_cols, row, col, i;

  g_return_val_if_fail (IS_PLAYFIELD (scenario), NULL);
  g_return_val_if_fail (IS_PLAYFIELD (goal), NULL);

  problem = g_new0 (SolverProblem, 1);
  problem->n_rows = playfield_get_n_rows (scenario);
  problem->n_cols = playfield_get_n_cols (scenario);
  problem->walls = g_new0 (guint8, problem->n_rows * problem->n_cols);

  /* the atoms, each as its kind and its cell */
  for (row = 0; row < problem->n_rows; row++)
    for (col = 0; col < problem->n_cols; col++)
      {
        g_autoptr (Tile) tile = playfield_get_tile (scenario, row, col);
        guint cell = row * problem->n_cols + col;

        if (tile == NULL)
          continue;

        if (tile_get_tile_type (tile) == TILE_TYPE_WALL)
          problem->walls[cell] = 1;
        else if (tile_get_tile_type (tile) == TILE_TYPE_ATOM)
          {
            guint32 atom = ((guint32) find_kind (kinds, tile, TRUE) << 16) | cell;

            g_array_append_val (atoms, atom);
          }
      }

  /* the atoms of a kind come together, in the order of their cells */
  {
    guint32 *data = (guint32 *) atoms->data;
    guint j, k;

    for (j = 1; j < atoms->len; j++)
      for (k = j; k > 0 && data[k - 1] > data[k]; k--)
        {
          guint32 swap = data[k];

          data[k] = data[k - 1];
          data[k - 1] = swap;
        }
  }

  /* the estimate keeps atoms in 64-bit masks */
  if (atoms->len > 64)
    g_array_set_size (atoms, 0);

  problem->n_atoms = atoms->len;
  problem->n_kinds = kinds->len;
  problem->kinds = g_new (guint8, MAX (problem->n_atoms, 1));
  problem->start = g_new (guint16, MAX (problem->n_atoms, 1));
  problem->kind_start = g_new0 (guint, MAX (problem->n_kinds, 1));
  problem->kind_end = g_new0 (guint, MAX (problem->n_kinds, 1));
  for (i = 0; i < atoms->len; i++)
    {
      guint32 atom = g_array_index (atoms, guint32, i);

      problem->kinds[i] = atom >> 16;
      problem->start[i] = atom & 0xffff;
      if (i == 0 || problem->kinds[i - 1] != problem->kinds[i])
        problem->kind_start[problem->kinds[i]] = i;
      problem->kind_end[problem->kinds[i]] = i + 1;
    }

  /* the atoms of the molecule; an atom the level does not have makes the
   * molecule impossible to build */
  n_goal_rows = playfield_get_n_rows (goal);
  n_goal_cols = playfield_get_n_cols (goal);
  problem->goal_row = g_new (gint, n_goal_rows * n_goal_cols + 1);
  problem->goal_col = g_new (gint, n_goal_rows * n_goal_cols + 1);
  problem->goal_kind = g_new (guint8, n_goal_rows * n_goal_cols + 1);
  for (row = 0; row < n_goal_rows; row++)
    for (col = 0; col < n_goal_cols; col++)
      {
        g_autoptr (Tile) tile = playfield_get_tile (goal, row, col);
        gint kind;

        if (tile == NULL || tile_get_tile_type (tile) != TILE_TYPE_ATOM)
          continue;

        kind = find_kind (kinds, tile, FALSE);
        if (kind < 0)
          {
            problem->n_goal = 0;
            problem->n_anchors = 0;
            return problem;
          }

        if (problem->n_goal == 64)
          {
            problem->n_goal = 0;
            problem->n_anchors = 0;
            return problem;
          }

        problem->goal_row[problem->n_goal] = row;
        problem->goal_col[problem->n_goal] = col;
        problem->goal_kind[problem->n_goal] = kind;
        problem->n_goal++;
      }

  /* the places where the molecule fits between the walls */
  problem->anchors = g_new (guint, problem->n_rows * problem->n_cols + 1);
  for (row = 0; row + n_goal_rows <= problem->n_rows; row++)
    for (col = 0; col + n_goal_cols <= problem->n_cols; col++)
      {
        gboolean fits = TRUE;

        for (i = 0; i < problem->n_goal && fits; i++)
          fits = !problem->walls[(row + problem->goal_row[i]) * problem->n_cols +
                                 col + problem->goal_col[i]];
        if (fits)
          problem->anchors[problem->n_anchors++] = row * problem->n_cols + col;
      }

  compute_distances (problem);

  return problem;
}

void solver_problem_free (SolverProblem *problem)
{
  if (problem == NULL)
    return;

  g_free (problem->walls);
  g_free (problem->kinds);
  g_free (problem->kind_start);
  g_free (problem->kind_end);
  g_free (problem->start);
  g_free (problem->goal_row);
  g_free (problem->goal_col);
  g_free (problem->goal_kind);
  g_free (problem->anchors);
  g_free (problem->distances);
  g_free (problem);
}

/* ---------------------------------------------------------------- search */

typedef struct
{
  SolverProblem *problem;
  gsize node_size;
  gint16 *occupied;		/* the kind of the atom in each cell, or -1 */
} Search;

static guint node_hash (gconstpointer key)
{
  const Node *node = key;
  const guint16 *cells = node->cells;
  guint hash = 5381;
  guint i;

  /* the cells end with G_MAXUINT16 */
  for (i = 0; cells[i] != G_MAXUINT16; i++)
    hash = hash * 33 + cells[i];

  return hash;
}

static gboolean node_equal (gconstpointer a, gconstpointer b)
{
  const guint16 *ca = ((const Node *) a)->cells;
  const guint16 *cb = ((const Node *) b)->cells;
  guint i;

  for (i = 0; ca[i] != G_MAXUINT16; i++)
    if (ca[i] != cb[i])
      return FALSE;

  return TRUE;
}

/* the moves an atom seems to need from one cell to another */
static guint estimate_moves (SolverProblem *problem, guint from, guint to)
{
  return problem->distances[to * problem->n_rows * problem->n_cols + from];
}

/* the moves the atoms seem to need to build the molecule, at the place
 * where they seem to need the fewest; 0 when it is built. Each cell of
 * the molecule takes an atom of its own: the cells are given the nearest
 * atoms that are still free, the nearest pairs first. */
static guint estimate (SolverProblem *problem, const Node *node)
{
  guint best = G_MAXUINT, i, j, a;
  guint64 taken;

  for (i = 0; i < problem->n_anchors && best > 0; i++)
    {
      guint anchor = problem->anchors[i];
      guint total = 0, placed = 0;
      guint64 done = 0;

      taken = 0;
      while (placed < problem->n_goal && total < best)
        {
          guint nearest = G_MAXUINT, nearest_goal = 0, nearest_atom = 0;

          for (j = 0; j < problem->n_goal; j++)
            {
              guint cell, kind;

              if (done & (G_GUINT64_CONSTANT (1) << j))
                continue;
              cell = anchor + problem->goal_row[j] * problem->n_cols + problem->goal_col[j];
              kind = problem->goal_kind[j];
              for (a = problem->kind_start[kind]; a < problem->kind_end[kind]; a++)
                {
                  guint moves;

                  if (taken & (G_GUINT64_CONSTANT (1) << a))
                    continue;
                  moves = estimate_moves (problem, node->cells[a], cell);
                  if (moves < nearest)
                    {
                      nearest = moves;
                      nearest_goal = j;
                      nearest_atom = a;
                    }
                }
            }

          /* more cells of a kind than atoms of it: the molecule cannot
           * be built */
          if (nearest == G_MAXUINT)
            {
              total = G_MAXUINT;
              break;
            }

          done |= G_GUINT64_CONSTANT (1) << nearest_goal;
          taken |= G_GUINT64_CONSTANT (1) << nearest_atom;
          total += nearest;
          placed++;
        }
      best = MIN (best, total);
    }

  return MIN (best, G_MAXUINT16);
}

static guint node_cost (const Node *node)
{
  return node->moves + ESTIMATE_WEIGHT * node->estimate;
}

/* a binary heap of nodes, the cheapest first */
static void heap_push (GPtrArray *heap, Node *node)
{
  guint i = heap->len;

  g_ptr_array_add (heap, node);
  while (i > 0)
    {
      guint parent = (i - 1) / 2;

      if (node_cost (heap->pdata[parent]) <= node_cost (node))
        break;
      heap->pdata[i] = heap->pdata[parent];
      i = parent;
    }
  heap->pdata[i] = node;
}

static Node *heap_pop (GPtrArray *heap)
{
  Node *top = heap->pdata[0];
  Node *last = heap->pdata[heap->len - 1];
  guint i = 0;

  g_ptr_array_set_size (heap, heap->len - 1);
  if (heap->len == 0)
    return top;

  while (TRUE)
    {
      guint child = 2 * i + 1;

      if (child >= heap->len)
        break;
      if (child + 1 < heap->len &&
          node_cost (heap->pdata[child + 1]) < node_cost (heap->pdata[child]))
        child++;
      if (node_cost (heap->pdata[child]) >= node_cost (last))
        break;
      heap->pdata[i] = heap->pdata[child];
      i = child;
    }
  heap->pdata[i] = last;

  return top;
}

/* keeps the atoms of a kind in the order of their cells, after the atom
 * at index has moved */
static void reorder (SolverProblem *problem, guint16 *cells, guint index)
{
  while (index > 0 && problem->kinds[index - 1] == problem->kinds[index] &&
         cells[index - 1] > cells[index])
    {
      guint16 swap = cells[index];

      cells[index] = cells[index - 1];
      cells[index - 1] = swap;
      index--;
    }
  while (index + 1 < problem->n_atoms && problem->kinds[index + 1] == problem->kinds[index] &&
         cells[index + 1] < cells[index])
    {
      guint16 swap = cells[index];

      cells[index] = cells[index + 1];
      cells[index + 1] = swap;
      index++;
    }
}

/* the moves that led to the position, from the first one */
static GArray *get_path (SolverProblem *problem, const Node *node)
{
  GArray *path = g_array_sized_new (FALSE, FALSE, sizeof (SolverMove), node->moves);
  guint i;

  g_array_set_size (path, node->moves);
  for (i = node->moves; node->parent != NULL; node = node->parent)
    {
      SolverMove *move = &g_array_index (path, SolverMove, --i);

      move->row = node->cell / problem->n_cols;
      move->col = node->cell % problem->n_cols;
      move->direction = node->direction;
    }

  return path;
}

/* Finds a way to build the molecule: the moves to make, in order. Returns
 * NULL when none was found, the molecule is built already, or the search
 * was cancelled. May run in any thread. */
GArray *solver_problem_find_path (SolverProblem *problem, GCancellable *cancellable)
{
  Search search = { problem, 0, NULL };
  g_autoptr (GHashTable) seen = NULL;
  g_autoptr (GPtrArray) heap = NULL;
  guint n_cells, i;
  Node *root;
  GArray *path = NULL;

  g_return_val_if_fail (problem != NULL, NULL);

  if (problem->n_goal == 0 || problem->n_anchors == 0 || problem->n_atoms == 0)
    return NULL;

  n_cells = problem->n_rows * problem->n_cols;
  /* a cell number that cannot be one marks the end of the cells */
  search.node_size = sizeof (Node) + (problem->n_atoms + 1) * sizeof (guint16);
  search.occupied = g_new (gint16, n_cells);
  for (i = 0; i < n_cells; i++)
    search.occupied[i] = -1;

  seen = g_hash_table_new_full (node_hash, node_equal, g_free, NULL);
  heap = g_ptr_array_new ();

  root = g_malloc0 (search.node_size);
  memcpy (root->cells, problem->start, problem->n_atoms * sizeof (guint16));
  root->cells[problem->n_atoms] = G_MAXUINT16;
  root->estimate = estimate (problem, root);
  g_hash_table_add (seen, root);

  if (root->estimate == 0)
    {
      g_free (search.occupied);
      return NULL;
    }

  heap_push (heap, root);

  while (heap->len > 0 && path == NULL && g_hash_table_size (seen) < MAX_POSITIONS)
    {
      Node *node = heap_pop (heap);
      guint atom, direction;

      if (g_hash_table_size (seen) % 1024 == 0 && g_cancellable_is_cancelled (cancellable))
        break;

      for (atom = 0; atom < problem->n_atoms; atom++)
        search.occupied[node->cells[atom]] = problem->kinds[atom];

      for (atom = 0; atom < problem->n_atoms && path == NULL; atom++)
        for (direction = 0; direction < 4 && path == NULL; direction++)
          {
            gint row = node->cells[atom] / problem->n_cols;
            gint col = node->cells[atom] % problem->n_cols;
            Node *next;

            /* an atom slides until something stops it */
            while (TRUE)
              {
                gint next_row = row + row_steps[direction];
                gint next_col = col + col_steps[direction];
                guint cell;

                if (next_row < 0 || next_col < 0 ||
                    next_row >= (gint) problem->n_rows || next_col >= (gint) problem->n_cols)
                  break;
                cell = next_row * problem->n_cols + next_col;
                if (problem->walls[cell] || search.occupied[cell] >= 0)
                  break;
                row = next_row;
                col = next_col;
              }

            if ((guint) (row * problem->n_cols + col) == node->cells[atom])
              continue;

            next = g_malloc (search.node_size);
            memcpy (next->cells, node->cells, (problem->n_atoms + 1) * sizeof (guint16));
            next->cells[atom] = row * problem->n_cols + col;
            reorder (problem, next->cells, atom);

            if (g_hash_table_contains (seen, next))
              {
                g_free (next);
                continue;
              }

            next->moves = node->moves + 1;
            next->parent = node;
            next->cell = node->cells[atom];
            next->direction = direction;

            next->estimate = estimate (problem, next);
            g_hash_table_add (seen, next);

            if (next->estimate == 0)
              path = get_path (problem, next);
            else
              heap_push (heap, next);
          }

      for (atom = 0; atom < problem->n_atoms; atom++)
        search.occupied[node->cells[atom]] = -1;
    }

  g_free (search.occupied);

  return path;
}
