# the core of the game: the play field, the rules, the levels, the themes,
# the scores and the game itself
library_sources = [
    'tile.c',
    'tile.h',
    'file-util.c',
    'file-util.h',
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

# where the headers of the core are, for the applications and the tests
core_inc = include_directories('.')

atomix_lib = static_library('atomix', library_sources,
    install: false,
    dependencies: core_dependencies,
    include_directories: config_h_inc,
    c_args: app_c_flags,
)
