# the application: its window, dialogs, board and widgets
ui_sources = [
    'atomix-application.c',
    'atomix-application.h',
    'about.c',
    'about.h',
    'atomix-window.c',
    'atomix-window.h',
    'level-dialog.c',
    'level-dialog.h',
    'play-area.c',
    'play-area.h',
    'board-gtk.c',
    'board-gtk.h',
    'board-private.h',
    'board-animation.c',
    'board-selector.c',
    'goal-view.c',
    'goal-view.h',
    'clock.c',
    'clock.h',
    'scale-bin.c',
    'scale-bin.h',
    'scaled-paintable.c',
    'scaled-paintable.h',
    'scores-dialog.c',
    'scores-dialog.h',
    'theme-gtk.c',
    'theme-gtk.h',
    'tile-picture.c',
    'tile-picture.h',
]

app_c_flags = [
  '-DGNOMELOCALEDIR="@0@"'.format(localedir),
  '-DGETTEXT_PACKAGE="@0@"'.format(meson.project_name()),
]

library_sources = [
    'tile.c',
    'tile.h',
    'xml-util.c',
    'xml-util.h',
    'theme.c',
    'theme.h',
    'theme-private.h',
    'theme-manager.c',
    'theme-manager.h',
    'level.c',
    'level.h',
    'level-private.h',
    'level-manager.c',
    'level-manager.h',
    'playfield.c',
    'playfield.h',
    'scores.c',
    'scores.h',
    'rules.h',
    'game.c',
    'game.h',
    'game-view.c',
    'game-view.h',
    'goal.c',
    'goal.h',
    'undo.c',
    'undo.h',
]

# the core of the game needs no user interface: it is built without GTK,
# so that it can be used by another one
core_dependencies = [
    glib_dep,
    dependency('gobject-2.0'),
    dependency('gio-2.0'),
    libm_dep,
]

atomix_lib = static_library('atomix', library_sources,
    install: false,
    dependencies: core_dependencies,
    include_directories: config_h_inc,
    c_args: app_c_flags,
)

# the GTK application
if not build_gtk
  subdir_done()
endif

# the resources register themselves when the program starts, so they are
# built into each program rather than into a library, where the linker
# would leave them out
app_resources = [
    resources,
    theme_resources,
    level_resources,
]

app_dependencies = [
    gtk_dep,
    adw_dep,
    glib_dep,
    rsvg_dep,
    libm_dep,
]

atomix_ui_lib = static_library('atomix-ui', ui_sources,
    install: false,
    dependencies: app_dependencies,
    link_with: atomix_lib,
    include_directories: config_h_inc,
    c_args: app_c_flags,
)

executable(meson.project_name(), ['main.c'] + app_resources,
    dependencies: app_dependencies,
    link_with: [atomix_ui_lib, atomix_lib],
    include_directories: config_h_inc,
    c_args: app_c_flags,
    install: true,
)
