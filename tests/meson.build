test_c_args = [
  '-DG_LOG_DOMAIN="sancar-tests"',
]

tests = {
  'playfield': [],
  'undo': [],
  'rules': [],
  # the levels are read from the resources, as the game reads them
  'levels': [level_resources],
}

foreach name, extra_sources : tests
  test_exe = executable('test-' + name, ['test-' + name + '.c'] + extra_sources,
    dependencies: app_dependencies,
    link_with: atomix_lib,
    include_directories: [config_h_inc, include_directories('../src')],
    c_args: test_c_args,
    install: false,
  )
  test(name, test_exe, protocol: 'tap', args: ['--tap'],
    env: ['G_DEBUG=fatal-warnings'],
  )
endforeach
