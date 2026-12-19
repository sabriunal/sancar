# The tests are in four parts, as the sources are: those of the core of
# the game, in core/, those of the GTK and of the Qt application, in gtk/
# and qt/, and those of the game in the browser, in web/

test_c_args = [
  '-DG_LOG_DOMAIN="sancar-tests"',
]

# the settings schema, compiled for the tests of the core and of the GTK
# application, which read the settings from a memory backend
test_schemas = custom_target('test-schemas',
  input: meson.project_source_root() / 'data' / app_id + '.gschema.xml',
  output: 'gschemas.compiled',
  build_by_default: true,
  command: [find_program('glib-compile-schemas'), '--strict', '--targetdir', '@OUTDIR@',
            meson.project_source_root() / 'data'],
)
test_schemas_dir = meson.current_build_dir()

# the programs that validate the desktop files and the metainfo
desktop_file_validate = find_program('desktop-file-validate', required: false)
appstreamcli = find_program('appstreamcli', required: false)

# what a release changes agrees: the version, NEWS, the metainfo of both
# applications and the Turkish translation
test('check-release', find_program('python3'),
  args: [files('check-release.py'), meson.project_source_root(), meson.project_version()],
)

subdir('core')
subdir('gtk')
subdir('qt')
subdir('web')
