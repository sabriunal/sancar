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

#ifndef _ATOMIX_SOLVER_H_
#define _ATOMIX_SOLVER_H_

#include <gio/gio.h>
#include "playfield.h"

G_BEGIN_DECLS

typedef enum
{
  SOLVER_UP,
  SOLVER_DOWN,
  SOLVER_LEFT,
  SOLVER_RIGHT
} SolverDirection;

/* A move: the atom at the row and column is pushed in the direction */
typedef struct
{
  guint row;
  guint col;
  SolverDirection direction;
} SolverMove;

/* A level to solve, copied from the playfields so that it can be solved
 * in another thread. */
typedef struct _SolverProblem SolverProblem;

SolverProblem *solver_problem_new (PlayField * scenario, PlayField * goal);

void solver_problem_free (SolverProblem * problem);

gboolean solver_problem_find_move (SolverProblem * problem, GCancellable * cancellable,
                                   SolverMove * move);

G_DEFINE_AUTOPTR_CLEANUP_FUNC (SolverProblem, solver_problem_free)

G_END_DECLS

#endif /* _ATOMIX_SOLVER_H_ */
