test_c_args = [
  '-DG_LOG_DOMAIN="sancar-tests"',
]

tests = {
  'playfield': [],
  'undo': [],
  'rules': [],
  'scores': [],
  # the themes are read from the resources, without drawing them
  'theme': [theme_resources],
  # the levels are read from the resources, as the game reads them
  'levels': [level_resources],
  # the game reads the settings of the application, from a memory backend
  'game': [level_resources],
}

# the settings schema, compiled for the tests
test_schemas = custom_target('test-schemas',
  input: meson.project_source_root() / 'data' / app_id + '.gschema.xml',
  output: 'gschemas.compiled',
  build_by_default: true,
  command: [find_program('glib-compile-schemas'), '--strict', '--targetdir', '@OUTDIR@',
            meson.project_source_root() / 'data'],
)

foreach name, extra_sources : tests
  # the core of the game is tested without GTK, as it is built
  test_exe = executable('test-' + name, ['test-' + name + '.c'] + extra_sources,
    dependencies: core_dependencies,
    link_with: atomix_lib,
    include_directories: [config_h_inc, include_directories('../src')],
    c_args: test_c_args,
    install: false,
  )
  test(name, test_exe, protocol: 'tap', args: ['--tap'],
    depends: test_schemas,
    env: [
      'G_DEBUG=fatal-warnings',
      # the tests need no virtual file systems, only local files
      'GIO_USE_VFS=local',
      'GSETTINGS_SCHEMA_DIR=' + meson.current_build_dir(),
      'GSETTINGS_BACKEND=memory',
    ],
  )
endforeach

# the board and the scores dialog need a display: their tests run on one
# of their own, without a screen, when the Broadway backend of GTK is there
broadwayd = find_program('gtk4-broadwayd', required: false)
if build_gtk and broadwayd.found()
  foreach name : ['board', 'scores-dialog']
    gtk_test = executable('test-' + name, ['test-' + name + '.c'] + app_resources,
      dependencies: app_dependencies,
      link_with: [atomix_ui_lib, atomix_lib],
      include_directories: [config_h_inc, include_directories('../src')],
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
        'GSETTINGS_SCHEMA_DIR=' + meson.current_build_dir(),
        'GSETTINGS_BACKEND=memory',
      ],
    )
  endforeach
endif
