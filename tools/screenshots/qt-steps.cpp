/* Sancar -- a puzzle game about atoms and molecules.
 * Copyright (C) 2026 Sabri Ünal
 * SPDX-License-Identifier: GPL-2.0-or-later
 *
 * Loaded with LD_PRELOAD into the Qt application, to drive its window
 * from a list of steps, for tools/screenshots.sh and to look at a change
 * without a screen. The steps are in QSTEPS, separated by ";":
 *
 *   size:WxH        resize the window
 *   set:NAME=VALUE  set a property of the game (style=dark,
 *                   highContrast=true, ...)
 *   call:METHOD     call a method of the game without arguments (newGame,
 *                   endGame, togglePause, ...)
 *   practice:N      practice the level N, counted from 0
 *   push:ATOM,DIR   push an atom, as tools/solve-level.py tells
 *   key:KEYS        press keys, as "Right" or "Ctrl+Z"
 *   type:TEXT       type a text
 *   click:X,Y       click in the window
 *   wait:MS         wait before the next step (150 ms otherwise)
 *   shot:FILE       save the content of the window, without its
 *                   decorations, as a PNG file
 *   quit            quit, as the end of the steps does
 */

#include <QCoreApplication>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QKeySequence>
#include <QMetaObject>
#include <QMouseEvent>
#include <QQmlEngine>
#include <QQuickWindow>
#include <QTimer>
#include <cstdio>

static QStringList steps;

static QQuickWindow *window ()
{
  for (QWindow *w : QGuiApplication::topLevelWindows ())
    if (auto *quick = qobject_cast<QQuickWindow *> (w))
      return quick;
  return nullptr;
}

static void send_key (QQuickWindow *win, const QString &keys)
{
  QKeyCombination combination = QKeySequence (keys)[0];
  QString text = keys.size () == 1 ? keys : QString ();
  QKeyEvent press (QEvent::KeyPress, combination.key (), combination.keyboardModifiers (), text);
  QKeyEvent release (QEvent::KeyRelease, combination.key (), combination.keyboardModifiers (), text);

  QCoreApplication::sendEvent (win, &press);
  QCoreApplication::sendEvent (win, &release);
}

static void next ()
{
  if (steps.isEmpty ())
    {
      QCoreApplication::quit ();
      return;
    }

  QString step = steps.takeFirst ();
  QString command = step.section (':', 0, 0), arg = step.section (':', 1);
  QQuickWindow *win = window ();
  int delay = 150;

  if (!win)
    {
      fprintf (stderr, "qt-steps: no window\n");
      QCoreApplication::exit (2);
      return;
    }

  QObject *game = qmlEngine (win)->singletonInstance<QObject *> ("io.github.sabriunal.Sancar", "Game");

  if (command == "size")
    win->resize (arg.section ('x', 0, 0).toInt (), arg.section ('x', 1, 1).toInt ());
  else if (command == "set")
    {
      QString value = arg.section ('=', 1);
      QVariant v = value == "true" ? QVariant (true) : value == "false" ? QVariant (false) : QVariant (value);

      game->setProperty (arg.section ('=', 0, 0).toUtf8 ().constData (), v);
    }
  else if (command == "call")
    QMetaObject::invokeMethod (game, arg.toUtf8 ().constData ());
  else if (command == "practice")
    QMetaObject::invokeMethod (game, "practiceLevel", Q_ARG (int, arg.toInt ()));
  else if (command == "push")
    {
      int result = -2;

      QMetaObject::invokeMethod (game, "push", Q_RETURN_ARG (int, result),
                                 Q_ARG (int, arg.section (',', 0, 0).toInt ()),
                                 Q_ARG (int, arg.section (',', 1, 1).toInt ()));
      if (result < 0)
        fprintf (stderr, "qt-steps: push %s refused\n", qPrintable (arg));
      delay = 600;
    }
  else if (command == "key")
    send_key (win, arg);
  else if (command == "type")
    for (QChar c : arg)
      send_key (win, QString (c));
  else if (command == "click")
    {
      QPointF p (arg.section (',', 0, 0).toDouble (), arg.section (',', 1, 1).toDouble ());
      QMouseEvent press (QEvent::MouseButtonPress, p, win->mapToGlobal (p),
                         Qt::LeftButton, Qt::LeftButton, Qt::NoModifier);
      QMouseEvent release (QEvent::MouseButtonRelease, p, win->mapToGlobal (p),
                           Qt::LeftButton, Qt::NoButton, Qt::NoModifier);

      QCoreApplication::sendEvent (win, &press);
      QCoreApplication::sendEvent (win, &release);
    }
  else if (command == "wait")
    delay = arg.toInt ();
  else if (command == "shot")
    {
      win->grabWindow ().save (arg);
      fprintf (stderr, "qt-steps: %s\n", qPrintable (arg));
    }
  else if (command == "quit")
    {
      QCoreApplication::quit ();
      return;
    }
  else
    fprintf (stderr, "qt-steps: unknown step %s\n", qPrintable (step));

  QTimer::singleShot (delay, next);
}

static void start ()
{
  steps = qEnvironmentVariable ("QSTEPS").split (';', Qt::SkipEmptyParts);
  QTimer::singleShot (1500, next);
}

Q_COREAPP_STARTUP_FUNCTION (start)
