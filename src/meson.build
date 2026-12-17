# The sources are in three parts: the core of the game, in core/, which
# needs no user interface, the GTK application, in gtk/, and the Qt
# application, in qt/

app_c_flags = [
  '-DGNOMELOCALEDIR="@0@"'.format(localedir),
  '-DGETTEXT_PACKAGE="@0@"'.format(meson.project_name()),
]

subdir('core')
subdir('gtk')
subdir('qt')
