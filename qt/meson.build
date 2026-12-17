# Sancar with Qt and Kirigami, a prototype: the same core as the GTK
# application, shown with QML
if not build_qt
  subdir_done()
endif

add_languages('cpp', native: false, required: true)

qt = import('qt6')
qt_dep = dependency('qt6', modules: ['Core', 'Gui', 'Qml', 'Quick', 'QuickControls2', 'Svg'], version: '>= 6.8')
ki18n_dep = dependency('KF6I18n', version: '>= 6.8', method: 'cmake', modules: ['KF6::I18n', 'KF6::I18nQml'])

qt_app_id = app_id + '-qt'

qt_moc = qt.compile_moc(
  headers: ['sancar-game.h'],
  include_directories: [config_h_inc, include_directories('../src')],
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

executable('sancar-qt',
  [
    'main.cpp',
    'sancar-game.cpp',
    'sancar-game.h',
    'tile-image-provider.cpp',
    'tile-image-provider.h',
    'view-bridge.c',
    'view-bridge.h',
    qt_moc,
    qt_qml,
    theme_resources,
    level_resources,
  ],
  dependencies: core_dependencies + [qt_dep, ki18n_dep],
  link_with: atomix_lib,
  include_directories: [config_h_inc, include_directories('../src')],
  c_args: qt_c_args,
  cpp_args: qt_c_args,
  override_options: ['cpp_std=c++17'],
  install: true,
)
