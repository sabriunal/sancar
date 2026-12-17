# the tests of the GTK application
if not build_gtk
  subdir_done()
endif

# the board, the scores dialog and the window need a display: their tests
# run on one of their own, without a screen, when the Broadway backend of
# GTK is there
broadwayd = find_program('gtk4-broadwayd', required: false)
if broadwayd.found()
  foreach name : ['board', 'scores-dialog', 'window']
    gtk_test = executable('test-' + name, ['test-' + name + '.c'] + app_resources,
      dependencies: app_dependencies,
      link_with: [atomix_ui_lib, atomix_lib],
      include_directories: [config_h_inc, core_inc, gtk_inc],
      c_args: test_c_args,
      install: false,
    )
    test(name, find_program('broadway-run.sh'),
      args: [gtk_test, '--tap'],
      protocol: 'tap',
      depends: test_schemas,
      env: [
        'G_DEBUG=fatal-warnings',
        # with the sanitizers, the leaks of the libraries are not Sancar's
        'LSAN_OPTIONS=suppressions=' + meson.current_source_dir() / 'lsan.supp',
        'GIO_USE_VFS=local',
        'GSETTINGS_SCHEMA_DIR=' + test_schemas_dir,
        'GSETTINGS_BACKEND=memory',
        # Text is typed with the input method of GTK itself, not with
        # that of the desktop: IBus reads the ID of the machine, which a
        # container may not have, and warns, which fails the test.
        'GTK_IM_MODULE=gtk-im-context-simple',
      ],
    )
  endforeach
endif

# its desktop file and metainfo
if desktop_file_validate.found()
  test('validate-desktop', desktop_file_validate, args: [desktop_file])
endif

if appstreamcli.found()
  test('validate-metainfo',
    appstreamcli,
    args: ['validate', '--no-net', '--explain', appstream_file],
  )
endif
