# the tests of the Qt application: its board, played with the keys, its
# best scores, and its window with its shortcuts, without a screen, and
# the validation of its desktop file and metainfo
if not build_qt
  subdir_done()
endif

qt_test_dep = dependency('qt6', modules: ['Test'])

foreach name : ['board', 'scores-dialog', 'window']
  qt_test_moc = qt.compile_moc(
    sources: 'test-' + name + '.cpp',
    include_directories: [config_h_inc, core_inc, qt_inc],
    dependencies: qt_dep,
  )
  qt_test = executable('test-qt-' + name,
    ['test-' + name + '.cpp', 'sancar-test.h', qt_test_moc] + qt_app_resources,
    dependencies: qt_app_dependencies + [qt_test_dep],
    link_with: [sancar_qt_lib, atomix_lib],
    include_directories: [config_h_inc, core_inc, qt_inc],
    c_args: qt_c_args,
    cpp_args: qt_c_args,
    override_options: ['cpp_std=c++17'],
    install: false,
  )
  test('qt-' + name, qt_test,
    args: ['-o', '-,tap'],
    protocol: 'tap',
    depends: test_schemas,
    timeout: 120,
    env: [
      'G_DEBUG=fatal-warnings',
      'GIO_USE_VFS=local',
      'GSETTINGS_SCHEMA_DIR=' + test_schemas_dir,
      'GSETTINGS_BACKEND=memory',
      'QT_QPA_PLATFORM=offscreen',
      'LANGUAGE=C',
    ],
  )
endforeach

if desktop_file_validate.found()
  test('validate-qt-desktop', desktop_file_validate, args: [qt_desktop_file])
endif

if appstreamcli.found()
  test('validate-qt-metainfo',
    appstreamcli,
    args: ['validate', '--no-net', '--explain', qt_appstream_file],
  )
endif
