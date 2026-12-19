# the rules of the game in the browser, compared with those of the core;
# the page itself is played in Firefox by play.py, with tools/dev.sh web
gjs = find_program('gjs', required: false)

if gjs.found()
  print_rules = executable('print-rules', ['print-rules.c', level_resources, theme_resources],
    dependencies: core_dependencies,
    link_with: atomix_lib,
    include_directories: [config_h_inc, core_inc],
    c_args: test_c_args,
    install: false,
  )
  test('web-rules', find_program('python3'),
    args: [files('check-rules.py'), meson.project_source_root(), print_rules, gjs],
    env: [
      'GIO_USE_VFS=local',
      # the levels of the user are not read
      'XDG_DATA_HOME=/nonexistent',
    ],
  )
endif
