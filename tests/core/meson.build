# the tests of the core of the game, built without GTK, as it is
core_tests = {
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

foreach name, extra_sources : core_tests
  test_exe = executable('test-' + name, ['test-' + name + '.c'] + extra_sources,
    dependencies: core_dependencies,
    link_with: atomix_lib,
    include_directories: [config_h_inc, core_inc],
    c_args: test_c_args,
    install: false,
  )
  test(name, test_exe, protocol: 'tap', args: ['--tap'],
    depends: test_schemas,
    env: [
      'G_DEBUG=fatal-warnings',
      # the tests need no virtual file systems, only local files
      'GIO_USE_VFS=local',
      'GSETTINGS_SCHEMA_DIR=' + test_schemas_dir,
      'GSETTINGS_BACKEND=memory',
    ],
  )
endforeach

# the settings schema, which both applications read
glib_compile_schemas = find_program('glib-compile-schemas', required: false)
if glib_compile_schemas.found()
  test('validate-schema',
    glib_compile_schemas,
    args: ['--strict', '--dry-run', meson.project_source_root() / 'data'],
  )
endif
