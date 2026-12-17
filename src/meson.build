# The sources are in two parts: the core of the game, in core/, which
# needs no user interface, and the GTK application, in gtk/

app_c_flags = [
  '-DGNOMELOCALEDIR="@0@"'.format(localedir),
  '-DGETTEXT_PACKAGE="@0@"'.format(meson.project_name()),
]

subdir('core')
subdir('gtk')
