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

/* The core of the game, written in C, for the C++ of the Qt application.
 * GLib comes first: its headers know C++ themselves. The Qt application
 * is built with QT_NO_KEYWORDS, as GIO names fields "signals". */

#pragma once

#include <gio/gio.h>
#include <glib/gi18n.h>

extern "C" {
#include "game.h"
#include "level-manager.h"
#include "scores.h"
#include "theme-manager.h"
#include "undo.h"
#include "view-bridge.h"
}
