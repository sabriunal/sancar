test_c_args = [
  '-DG_LOG_DOMAIN="sancar-tests"',
]

tests = {
  'playfield': [],
  'undo': [],
  'rules': [],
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
  test_exe = executable('test-' + name, ['test-' + name + '.c'] + extra_sources,
    dependencies: app_dependencies,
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
