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

#include "level.h"
#include "xml-util.h"
#include "level-private.h"

static void level_finalize (GObject *object);

/*=================================================================

  Level creation, initialisation and clean up

  ---------------------------------------------------------------*/

G_DEFINE_FINAL_TYPE (Level, level, G_TYPE_OBJECT)

/*=================================================================

  Level creation, initialisation and clean up

  ---------------------------------------------------------------*/

static void level_class_init (LevelClass *klass)
{
  G_OBJECT_CLASS (klass)->finalize = level_finalize;
}

static void level_init (Level *level)
{
}

static void level_finalize (GObject *object)
{
  Level* level = LEVEL (object);

  if (level->name)
    g_free (level->name);
  if (level->formula)
    g_free (level->formula);
  if (level->goal)
    g_object_unref (level->goal);
  if (level->environment)
    g_object_unref (level->environment);
  if (level->scenario)
    g_object_unref (level->scenario);

  G_OBJECT_CLASS (level_parent_class)->finalize (object);
}

Level *level_new (void)
{
  Level *level;

  level = LEVEL (g_object_new (LEVEL_TYPE, NULL));

  return level;
}

gchar *level_get_name (Level *level)
{
  g_return_val_if_fail (IS_LEVEL (level), NULL);

  return level->name;
}

gchar *level_get_formula (Level *level)
{
  g_return_val_if_fail (IS_LEVEL (level), NULL);

  return level->formula;
}

PlayField *level_get_environment (Level *level)
{
  g_return_val_if_fail (IS_LEVEL (level), NULL);

  g_object_ref (level->environment);

  return level->environment;
}

PlayField *level_get_goal (Level *level)
{
  g_return_val_if_fail (IS_LEVEL (level), NULL);

  g_object_ref (level->goal);

  return level->goal;
}

PlayField *level_get_scenario (Level *level)
{
  g_return_val_if_fail (IS_LEVEL (level), NULL);

  g_object_ref (level->scenario);

  return level->scenario;
}

/*=================================================================

  Reading a level from its file

  ---------------------------------------------------------------*/

/* the most rows and columns of a play field: those of the floor of the
 * board, which a larger level would not fit on */
#define LEVEL_MAX_SIDE 15

/* What is read of the level so far. All of it belongs to the level or to
 * this, so that nothing is lost when the file is wrong half way. */
typedef struct
{
  Level *level;
  PlayField *playfield;         /* the play field being read, the level's */
  gboolean in_position;
  guint row;
  guint col;
  Tile *tile;                   /* the tile being read */
  TileSubType sub_type;
  gboolean in_sub;
  GString *text;                /* the text of the underlay or overlay */
} LevelParser;

static gboolean read_number (GMarkupParseContext  *context,
                             const gchar          *element_name,
                             const gchar          *attribute,
                             const gchar         **attribute_names,
                             const gchar         **attribute_values,
                             guint                 min,
                             guint                 max,
                             guint                *number,
                             GError              **error)
{
  const gchar *value = get_attribute_value (attribute, attribute_names, attribute_values);
  guint64 big;
  gint line, chr;

  g_markup_parse_context_get_position (context, &line, &chr);

  if (value == NULL)
    {
      g_set_error (error, G_MARKUP_ERROR, G_MARKUP_ERROR_MISSING_ATTRIBUTE,
                   "line %d: <%s> has no %s", line, element_name, attribute);
      return FALSE;
    }

  if (!g_ascii_string_to_unsigned (value, 10, min, max, &big, NULL))
    {
      g_set_error (error, G_MARKUP_ERROR, G_MARKUP_ERROR_INVALID_CONTENT,
                   "line %d: the %s of <%s> is “%s”, not a number from %u to %u",
                   line, attribute, element_name, value, min, max);
      return FALSE;
    }

  *number = (guint) big;
  return TRUE;
}

static void set_misplaced_error (GMarkupParseContext  *context,
                                 const gchar          *element_name,
                                 GError              **error)
{
  gint line, chr;

  g_markup_parse_context_get_position (context, &line, &chr);
  g_set_error (error, G_MARKUP_ERROR, G_MARKUP_ERROR_INVALID_CONTENT,
               "line %d: <%s> is out of place", line, element_name);
}

/* The formula is markup, which both interfaces show as such: its
 * subscripts and superscripts, and nothing else. A level may come from
 * anywhere, and other markup could have an image loaded from the network,
 * or links in it. */
typedef struct
{
  GString *markup;
  gboolean in_formula;
  gboolean in_script;
} FormulaParser;

static void formula_start_element (GMarkupParseContext  *context,
                                   const gchar          *element_name,
                                   const gchar         **attribute_names,
                                   const gchar         **attribute_values,
                                   gpointer              user_data,
                                   GError              **error)
{
  FormulaParser *parser = user_data;

  if (!parser->in_formula && g_str_equal (element_name, "formula"))
    parser->in_formula = TRUE;
  else if (parser->in_formula && !parser->in_script && attribute_names[0] == NULL &&
           (g_str_equal (element_name, "sub") || g_str_equal (element_name, "sup")))
    {
      parser->in_script = TRUE;
      g_string_append_printf (parser->markup, "<%s>", element_name);
    }
  else
    g_set_error (error, G_MARKUP_ERROR, G_MARKUP_ERROR_INVALID_CONTENT,
                 "<%s> is out of place", element_name);
}

static void formula_end_element (GMarkupParseContext  *context,
                                 const gchar          *element_name,
                                 gpointer              user_data,
                                 GError              **error)
{
  FormulaParser *parser = user_data;

  if (parser->in_script)
    {
      parser->in_script = FALSE;
      g_string_append_printf (parser->markup, "</%s>", element_name);
    }
  else
    parser->in_formula = FALSE;
}

static void formula_text (GMarkupParseContext  *context,
                          const gchar          *text,
                          gsize                 text_len,
                          gpointer              user_data,
                          GError              **error)
{
  FormulaParser *parser = user_data;
  g_autofree gchar *escaped = g_markup_escape_text (text, text_len);

  g_string_append (parser->markup, escaped);
}

/* the formula with no other markup than <sub> and <sup>; one that has
 * other markup, or that is not markup at all, is shown as it is written */
static gchar *clean_formula (const gchar *formula)
{
  static const GMarkupParser formula_parser = {
    formula_start_element, formula_end_element, formula_text, NULL, NULL
  };
  g_autoptr (GString) markup = g_string_new (NULL);
  g_autofree gchar *document = NULL;
  FormulaParser parser = { markup, FALSE, FALSE };
  GMarkupParseContext *context;
  gboolean parsed;

  if (formula == NULL)
    return g_strdup ("");

  document = g_strconcat ("<formula>", formula, "</formula>", NULL);
  context = g_markup_parse_context_new (&formula_parser, 0, &parser, NULL);
  parsed = g_markup_parse_context_parse (context, document, -1, NULL) &&
           g_markup_parse_context_end_parse (context, NULL);
  g_markup_parse_context_free (context);

  return parsed ? g_strdup (markup->str) : g_markup_escape_text (formula, -1);
}

static gboolean has_atoms (PlayField *pf)
{
  guint row, col;

  for (row = 0; row < playfield_get_n_rows (pf); row++)
    for (col = 0; col < playfield_get_n_cols (pf); col++)
      {
        g_autoptr (Tile) tile = playfield_get_tile (pf, row, col);

        if (tile != NULL && tile_get_tile_type (tile) == TILE_TYPE_ATOM)
          return TRUE;
      }

  return FALSE;
}

static PlayField **level_playfield (Level *level, const gchar *element_name)
{
  if (!g_strcmp0 (element_name, "environment"))
    return &level->environment;
  if (!g_strcmp0 (element_name, "scenario"))
    return &level->scenario;
  if (!g_strcmp0 (element_name, "goal"))
    return &level->goal;
  return NULL;
}

static void level_parser_start_element (GMarkupParseContext  *context,
                                        const gchar          *element_name,
                                        const gchar         **attribute_names,
                                        const gchar         **attribute_values,
                                        gpointer              user_data,
                                        GError              **error)
{
  LevelParser *parser = user_data;
  PlayField **field = level_playfield (parser->level, element_name);

  if (!g_strcmp0 (element_name, "level"))
    {
      const gchar *name = get_attribute_value ("_name", attribute_names, attribute_values);

      gint line, chr;

      if (parser->level->name != NULL)
        {
          set_misplaced_error (context, element_name, error);
          return;
        }
      if (name == NULL || name[0] == '\0')
        {
          g_markup_parse_context_get_position (context, &line, &chr);
          g_set_error (error, G_MARKUP_ERROR, G_MARKUP_ERROR_MISSING_ATTRIBUTE,
                       "line %d: <level> has no name", line);
          return;
        }
      parser->level->name = g_strdup (name);
      parser->level->formula = clean_formula (get_attribute_value ("formula", attribute_names,
                                                                   attribute_values));
    }
  else if (field != NULL)
    {
      guint rows, cols;

      if (parser->level->name == NULL || parser->playfield != NULL || *field != NULL)
        {
          set_misplaced_error (context, element_name, error);
          return;
        }
      if (!read_number (context, element_name, "n_rows", attribute_names, attribute_values,
                        1, LEVEL_MAX_SIDE, &rows, error) ||
          !read_number (context, element_name, "n_columns", attribute_names, attribute_values,
                        1, LEVEL_MAX_SIDE, &cols, error))
        return;

      *field = playfield_new ();
      playfield_set_matrix_size (*field, rows, cols);
      parser->playfield = *field;
    }
  else if (!g_strcmp0 (element_name, "position"))
    {
      if (parser->playfield == NULL || parser->in_position)
        {
          set_misplaced_error (context, element_name, error);
          return;
        }
      if (!read_number (context, element_name, "row", attribute_names, attribute_values,
                        0, playfield_get_n_rows (parser->playfield) - 1, &parser->row, error) ||
          !read_number (context, element_name, "col", attribute_names, attribute_values,
                        0, playfield_get_n_cols (parser->playfield) - 1, &parser->col, error))
        return;

      parser->in_position = TRUE;
    }
  else if (!g_strcmp0 (element_name, "tile"))
    {
      const gchar *base = get_attribute_value ("base", attribute_names, attribute_values);
      TileType type = tile_type_from_string (get_attribute_value ("type", attribute_names,
                                                                  attribute_values));

      if (!parser->in_position || parser->tile != NULL)
        {
          set_misplaced_error (context, element_name, error);
          return;
        }
      if (type != TILE_TYPE_ATOM && type != TILE_TYPE_WALL && type != TILE_TYPE_FLOOR)
        {
          gint line, chr;

          g_markup_parse_context_get_position (context, &line, &chr);
          g_set_error (error, G_MARKUP_ERROR, G_MARKUP_ERROR_INVALID_CONTENT,
                       "line %d: <tile> has no known type", line);
          return;
        }

      parser->tile = tile_new (type);
      if (base != NULL)
        tile_set_base_id (parser->tile, g_quark_from_string (base));
    }
  else if (!g_strcmp0 (element_name, "underlay") || !g_strcmp0 (element_name, "overlay"))
    {
      if (parser->tile == NULL || parser->in_sub)
        {
          set_misplaced_error (context, element_name, error);
          return;
        }
      parser->in_sub = TRUE;
      parser->sub_type = !g_strcmp0 (element_name, "underlay") ? TILE_SUB_UNDERLAY : TILE_SUB_OVERLAY;
      g_string_truncate (parser->text, 0);
    }
  else
    {
      g_debug ("level: unexpected starting %s", element_name);
    }
}

static void level_parser_text (GMarkupParseContext  *context,
                               const gchar          *text,
                               gsize                 text_len,
                               gpointer              user_data,
                               GError              **error)
{
  LevelParser *parser = user_data;

  if (parser->in_sub)
    g_string_append_len (parser->text, text, text_len);
}

static void level_parser_end_element (GMarkupParseContext  *context,
                                      const gchar          *element_name,
                                      gpointer              user_data,
                                      GError              **error)
{
  LevelParser *parser = user_data;

  if (level_playfield (parser->level, element_name) != NULL)
    {
      parser->playfield = NULL;
    }
  else if (!g_strcmp0 (element_name, "position"))
    {
      parser->in_position = FALSE;
    }
  else if (!g_strcmp0 (element_name, "tile"))
    {
      /* the play field keeps a reference of its own */
      playfield_set_tile (parser->playfield, parser->row, parser->col, parser->tile);
      g_clear_object (&parser->tile);
    }
  else if (!g_strcmp0 (element_name, "underlay") || !g_strcmp0 (element_name, "overlay"))
    {
      tile_add_sub_id (parser->tile, g_quark_from_string (parser->text->str), parser->sub_type);
      parser->in_sub = FALSE;
    }
}

static const GMarkupParser level_parser =
{
  level_parser_start_element,
  level_parser_end_element,
  level_parser_text,
  NULL,
  NULL
};

Level *level_new_from_data (const gchar *data, gsize length, GError **error)
{
  g_autoptr (Level) level = level_new ();
  LevelParser parser = { .level = level, .text = g_string_new (NULL) };
  GMarkupParseContext *context;
  gboolean parsed;

  g_return_val_if_fail (data != NULL, NULL);
  g_return_val_if_fail (error == NULL || *error == NULL, NULL);

  context = g_markup_parse_context_new (&level_parser, G_MARKUP_TREAT_CDATA_AS_TEXT,
                                        &parser, NULL);
  parsed = g_markup_parse_context_parse (context, data, length, error) &&
           g_markup_parse_context_end_parse (context, error);
  g_markup_parse_context_unref (context);
  g_clear_object (&parser.tile);
  g_string_free (parser.text, TRUE);

  if (!parsed)
    return NULL;

  if (level->environment == NULL || level->scenario == NULL || level->goal == NULL)
    {
      g_set_error (error, G_MARKUP_ERROR, G_MARKUP_ERROR_INVALID_CONTENT,
                   "the level needs an environment, a scenario and a goal");
      return NULL;
    }

  /* the board puts the scenario on the environment */
  if (playfield_get_n_rows (level->scenario) != playfield_get_n_rows (level->environment) ||
      playfield_get_n_cols (level->scenario) != playfield_get_n_cols (level->environment))
    {
      g_set_error (error, G_MARKUP_ERROR, G_MARKUP_ERROR_INVALID_CONTENT,
                   "the scenario is not as large as the environment");
      return NULL;
    }

  if (!has_atoms (level->goal))
    {
      g_set_error (error, G_MARKUP_ERROR, G_MARKUP_ERROR_INVALID_CONTENT,
                   "the goal has no atoms");
      return NULL;
    }

  return g_steal_pointer (&level);
}
