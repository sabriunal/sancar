# the GTK application: its window, dialogs, board and widgets
if not build_gtk
  subdir_done()
endif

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

# where the headers of the GTK application are, for its tests
gtk_inc = include_directories('.')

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
    include_directories: [config_h_inc, core_inc],
    c_args: app_c_flags,
)

executable(meson.project_name(), ['main.c'] + app_resources,
    dependencies: app_dependencies,
    link_with: [atomix_ui_lib, atomix_lib],
    include_directories: [config_h_inc, core_inc],
    c_args: app_c_flags,
    install: true,
)
