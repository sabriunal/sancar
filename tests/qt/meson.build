# the tests of the Qt application: its interface has none yet, and its
# desktop file and metainfo are validated
if not build_qt
  subdir_done()
endif

if desktop_file_validate.found()
  test('validate-qt-desktop', desktop_file_validate, args: [qt_desktop_file])
endif

if appstreamcli.found()
  test('validate-qt-metainfo',
    appstreamcli,
    args: ['validate', '--no-net', '--explain', qt_appstream_file],
  )
endif
