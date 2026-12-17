# Themes, built into the application; the list of their files is
# written by tools/generate-theme.py
theme_resources = gnome.compile_resources('atomix-theme-resources',
  'themes' / 'themes.gresource.xml',
  source_dir: 'themes',
  c_name: 'atomix_themes',
)

# Settings
install_data(app_id + '.gschema.xml',
  install_dir: datadir / 'glib-2.0' / 'schemas',
)

glib_compile_schemas = find_program('glib-compile-schemas', required: false)
if glib_compile_schemas.found()
  test('validate-schema',
    glib_compile_schemas,
    args: ['--strict', '--dry-run', meson.current_source_dir()],
  )
endif

subdir('level')

# the Qt application: its icon, that of the GTK application under its own
# name, and how it is shown in the list of applications
if build_qt
  install_data('icons' / app_id + '.svg',
    rename: qt_app_id + '.svg',
    install_dir: datadir / 'icons' / 'hicolor' / 'scalable' / 'apps',
  )

  qt_desktop_file = i18n.merge_file(
          input: qt_app_id + '.desktop.in',
         output: qt_app_id + '.desktop',
           type: 'desktop',
         po_dir: podir,
        install: true,
    install_dir: datadir / 'applications'
  )

  qt_appstream_file = i18n.merge_file(
          input: qt_app_id + '.metainfo.xml.in',
         output: qt_app_id + '.metainfo.xml',
         po_dir: podir,
        install: true,
    install_dir: datadir / 'metainfo'
  )

  qt_desktop_file_validate = find_program('desktop-file-validate', required: false)
  if qt_desktop_file_validate.found()
    test('validate-qt-desktop', qt_desktop_file_validate, args: [qt_desktop_file])
  endif

  qt_appstreamcli = find_program('appstreamcli', required: false)
  if qt_appstreamcli.found()
    test('validate-qt-metainfo',
      qt_appstreamcli,
      args: ['validate', '--no-net', '--explain', qt_appstream_file],
    )
  endif
endif

# the rest is the GTK application's: its resources, its icons, how it is
# started, and how it is shown in the list of applications
if not build_gtk
  subdir_done()
endif

# Icons
install_data('icons' / app_id + '.svg',
  install_dir: datadir / 'icons' / 'hicolor' / 'scalable' / 'apps',
)
install_data('icons' / app_id + '-symbolic.svg',
  install_dir: datadir / 'icons' / 'hicolor' / 'symbolic' / 'apps',
)

# Resources
resources = gnome.compile_resources('atomix-resources',
  app_id + '.gresource.xml',
  c_name: 'atomix',
)

# D-Bus service file
service_conf = configuration_data()
service_conf.set('app_id', app_id)
service_conf.set('bindir', bindir)
service_conf.set('binary', meson.project_name())

configure_file(
          input: app_id + '.service.in',
         output: app_id + '.service',
        install: true,
    install_dir: datadir / 'dbus-1' / 'services',
  configuration: service_conf
)

# Desktop file
desktop_file = i18n.merge_file(
        input: app_id + '.desktop.in',
       output: app_id + '.desktop',
         type: 'desktop',
       po_dir: podir,
      install: true,
  install_dir: datadir / 'applications'
)

desktop_file_validate = find_program('desktop-file-validate', required: false)
if desktop_file_validate.found()
  test('validate-desktop', desktop_file_validate, args: [desktop_file])
endif

# Metainfo
appstream_file = i18n.merge_file(
          input: app_id + '.metainfo.xml.in',
         output: app_id + '.metainfo.xml',
         po_dir: podir,
        install: true,
    install_dir: datadir / 'metainfo'
)

appstreamcli = find_program('appstreamcli', required: false)
if appstreamcli.found()
  test('validate-metainfo',
    appstreamcli,
    args: ['validate', '--no-net', '--explain', appstream_file],
  )
endif

