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

subdir('level')

# The screenshots of the metainfo are those of the release: they are
# linked to on GitHub at the tag of its version, so that a release keeps
# showing its own, whatever is changed after it
metainfo_conf = configuration_data()
metainfo_conf.set('VERSION', meson.project_version())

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
          input: configure_file(
                   input: qt_app_id + '.metainfo.xml.in',
                  output: qt_app_id + '.metainfo.xml.in',
           configuration: metainfo_conf,
                 ),
         output: qt_app_id + '.metainfo.xml',
         po_dir: podir,
        install: true,
    install_dir: datadir / 'metainfo'
  )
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

# Metainfo
appstream_file = i18n.merge_file(
          input: configure_file(
                   input: app_id + '.metainfo.xml.in',
                  output: app_id + '.metainfo.xml.in',
           configuration: metainfo_conf,
                 ),
         output: app_id + '.metainfo.xml',
         po_dir: podir,
        install: true,
    install_dir: datadir / 'metainfo'
)

