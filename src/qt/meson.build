# Sancar with Qt and Kirigami, a prototype: the same core as the GTK
# application, shown with QML
if not build_qt
  subdir_done()
endif

add_languages('cpp', native: false, required: true)

qt = import('qt6')
qt_dep = dependency('qt6',
  modules: ['Core', 'Gui', 'Widgets', 'Qml', 'Quick', 'QuickControls2', 'Svg'],
  version: '>= 6.10',
)
kf_deps = [
  dependency('KF6I18n', version: '>= 6.8', method: 'cmake', modules: ['KF6::I18n', 'KF6::I18nQml']),
  dependency('KF6CoreAddons', version: '>= 6.8', method: 'cmake', modules: ['KF6::CoreAddons']),
  dependency('KF6ColorScheme', version: '>= 6.19', method: 'cmake', modules: ['KF6::ColorScheme']),
]

qt_moc = qt.compile_moc(
  headers: ['sancar-game.h'],
  include_directories: [config_h_inc, core_inc],
  dependencies: qt_dep,
)

qt_qml = qt.compile_resources(
  sources: 'sancar-qt.qrc',
)

qt_c_args = [
  '-DGETTEXT_PACKAGE="@0@"'.format(meson.project_name()),
  '-DGNOMELOCALEDIR="@0@"'.format(localedir),
  '-DQT_APP_ID="@0@"'.format(qt_app_id),
  # GIO names fields "signals" and "slots"
  '-DQT_NO_KEYWORDS',
]

qt_app_dependencies = core_dependencies + [qt_dep] + kf_deps

# the game for the QML and the setting up of the application, which its
# tests use too
sancar_qt_lib = static_library('sancar-qt',
  [
    'application.cpp',
    'application.h',
    'sancar-game.cpp',
    'sancar-game.h',
    'tile-image-provider.cpp',
    'tile-image-provider.h',
    'view-bridge.c',
    'view-bridge.h',
    qt_moc,
  ],
  dependencies: qt_app_dependencies,
  link_with: atomix_lib,
  include_directories: [config_h_inc, core_inc],
  c_args: qt_c_args,
  cpp_args: qt_c_args,
  override_options: ['cpp_std=c++17'],
  install: false,
)

# where the headers of the Qt application are, for its tests
qt_inc = include_directories('.')

# the resources register themselves when the program starts, so they are
# built into each program rather than into a library, where the linker
# would leave them out
qt_app_resources = [
  qt_qml,
  theme_resources,
  level_resources,
]

executable('sancar-qt',
  ['main.cpp'] + qt_app_resources,
  dependencies: qt_app_dependencies,
  link_with: [sancar_qt_lib, atomix_lib],
  include_directories: [config_h_inc, core_inc],
  c_args: qt_c_args,
  cpp_args: qt_c_args,
  override_options: ['cpp_std=c++17'],
  install: true,
)
