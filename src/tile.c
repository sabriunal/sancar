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

#include <string.h>

#include "tile.h"

static void tile_finalize (GObject *object);

struct _Tile
{
  GObject parent_instance;

  TileType type;
  GQuark base_id;
  GSList *sub_id_list[2];
};

G_DEFINE_FINAL_TYPE (Tile, tile, G_TYPE_OBJECT)

/*=================================================================

  Tile creation, initialisation and clean up

  ---------------------------------------------------------------*/

static void tile_class_init (TileClass *klass)
{
  G_OBJECT_CLASS (klass)->finalize = tile_finalize;
}

static void tile_init (Tile *tile)
{
  tile->type = TILE_TYPE_UNKNOWN;
}

static void tile_finalize (GObject *object)
{
  Tile *tile = TILE (object);

  g_slist_free (tile->sub_id_list[TILE_SUB_OVERLAY]);
  g_slist_free (tile->sub_id_list[TILE_SUB_UNDERLAY]);

  G_OBJECT_CLASS (tile_parent_class)->finalize (object);
}

Tile *tile_new (TileType type)
{
  Tile *tile;
  tile = TILE (g_object_new (TILE_TYPE, NULL));
  tile->type = type;

  return tile;
}

/*=================================================================

  Tile functions

  ---------------------------------------------------------------*/
Tile *tile_copy (Tile *tile)
{
  GSList *sub_id;
  Tile *tile_copy;
  int id, i;

  g_return_val_if_fail (IS_TILE (tile), NULL);

  tile_copy = tile_new (tile->type);
  tile_copy->base_id = tile->base_id;

  for (i = 0; i < 2; i++)
    {
      sub_id = tile->sub_id_list[i];
      for (; sub_id != NULL; sub_id = sub_id->next)
        {
          id = GPOINTER_TO_QUARK (sub_id->data);
          tile_copy->sub_id_list[i] =
            g_slist_append (tile_copy->sub_id_list[i],
                            GQUARK_TO_POINTER (id));
        }
    }

  return tile_copy;
}

GSList *tile_get_sub_ids (Tile *tile, TileSubType sub_type)
{
  g_return_val_if_fail (IS_TILE (tile), NULL);

  return tile->sub_id_list[sub_type];
}

GQuark tile_get_base_id (Tile *tile)
{
  g_return_val_if_fail (IS_TILE (tile), 0);

  return tile->base_id;
}

TileType tile_get_tile_type (Tile *tile)
{
  g_return_val_if_fail (IS_TILE (tile), TILE_TYPE_UNKNOWN);

  return tile->type;
}

static gint list_compare_func (gconstpointer a, gconstpointer b)
{
  return GPOINTER_TO_QUARK (a) - GPOINTER_TO_QUARK (b);
}

void tile_add_sub_id (Tile *tile, guint id, TileSubType sub_type)
{
  g_return_if_fail (IS_TILE (tile));

  tile->sub_id_list[sub_type] =
    g_slist_insert_sorted (tile->sub_id_list[sub_type],
                           GQUARK_TO_POINTER (id), list_compare_func);
}

void tile_set_base_id (Tile *tile, GQuark id)
{
  g_return_if_fail (IS_TILE (tile));

  tile->base_id = id;
}

gboolean tile_is_equal (Tile *tile, Tile *comp)
{
  GSList *elem;
  GSList *comp_elem;
  gint i;

  g_return_val_if_fail (IS_TILE (tile), FALSE);
  g_return_val_if_fail (IS_TILE (comp), FALSE);

  if (tile->type != comp->type)
    return FALSE;

  if (tile->base_id != comp->base_id)
    return FALSE;

  for (i = 0; i < 2; i++)
    {
      elem = tile->sub_id_list[i];
      comp_elem = comp->sub_id_list[i];
      for (; elem != NULL && comp_elem != NULL;
           elem = elem->next, comp_elem = comp_elem->next)
        {
          if (GPOINTER_TO_QUARK (elem->data) !=
              GPOINTER_TO_QUARK (comp_elem->data))
            return FALSE;
        }

      if (elem != NULL || comp_elem != NULL)
        return FALSE;
    }

  return TRUE;
}

/*=================================================================

  Tile load/parse functions

  ---------------------------------------------------------------*/

TileType tile_type_from_string (const gchar *str)
{
  TileType tile_type = TILE_TYPE_UNKNOWN;

  /* the files name the types as TILE_TYPE_ATOM and so on */
  if (str == NULL || !g_str_has_prefix (str, "TILE_TYPE_"))
    return TILE_TYPE_UNKNOWN;

  str += strlen ("TILE_TYPE_");

  if (!g_ascii_strcasecmp (str, "FLOOR"))
    tile_type = TILE_TYPE_FLOOR;

  else if (!g_ascii_strcasecmp (str, "WALL"))
    tile_type = TILE_TYPE_WALL;

  else if (!g_ascii_strcasecmp (str, "ATOM"))
    tile_type = TILE_TYPE_ATOM;

  else
    tile_type = TILE_TYPE_UNKNOWN;

  return tile_type;
}
