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

#include "rules.h"

static void test_level_points (void)
{
  /* one point for each second left of the five minutes */
  g_assert_cmpuint (rules_level_points (0), ==, 300);
  g_assert_cmpuint (rules_level_points (1), ==, 299);
  g_assert_cmpuint (rules_level_points (120), ==, 180);
  g_assert_cmpuint (rules_level_points (299), ==, 1);

  /* no points when the time is up */
  g_assert_cmpuint (rules_level_points (300), ==, 0);
  g_assert_cmpuint (rules_level_points (1000), ==, 0);

  /* a time below zero is no more than the whole limit */
  g_assert_cmpuint (rules_level_points (-5), ==, 300);
}

int main (int argc, char *argv[])
{
  g_test_init (&argc, &argv, NULL);

  g_test_add_func ("/rules/level-points", test_level_points);

  return g_test_run ();
}
