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

/* What the application and its tests set up alike: the translations of
 * the QML, the style of the controls, and the game and the images of the
 * theme for the QML engine. */

#pragma once

class QQmlApplicationEngine;
class SancarGame;

/* after the QApplication is made, before the QML engine */
void sancarSetUpApplication ();

/* before the QML is loaded */
void sancarSetUpEngine (QQmlApplicationEngine *engine, SancarGame *game);
