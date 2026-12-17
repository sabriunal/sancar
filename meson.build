project('sancar', ['c'],
  version: '1.0.2',
  meson_version: '>= 1.1',
  license: 'GPL-2.0-or-later',
)

gnome = import('gnome')
i18n = import('i18n')

app_id = 'io.github.sabriunal.Sancar'
# the Qt application is an application of its own, next to the GTK one
qt_app_id = app_id + '-qt'
resource_path = '/io/github/sabriunal/Sancar'

localedir = get_option('prefix') / get_option('localedir')
datadir = get_option('prefix') / get_option('datadir')
bindir = get_option('prefix') / get_option('bindir')

podir = meson.project_source_root() / 'po'
itsdir = meson.project_source_root() / 'data'

# Dependencies

# The core of the game needs GLib only. Over it, the application is built
# with GTK and libadwaita, with Qt and Kirigami, or with both.
glib_dep = dependency('glib-2.0', version: '>= 2.80')

gtk_dep = dependency('gtk4', version: '>= 4.18', required: get_option('gtk'))
adw_dep = dependency('libadwaita-1', version: '>= 1.8', required: get_option('gtk'))
rsvg_dep = dependency('librsvg-2.0', version: '>= 2.52', required: get_option('gtk'))
build_gtk = gtk_dep.found() and adw_dep.found() and rsvg_dep.found()
build_qt = get_option('qt').allowed()

if not build_gtk and not build_qt
  error('Nothing to build: enable the gtk or the qt option')
endif
cc = meson.get_compiler('c')
libm_dep = cc.find_library('m', required: false)

conf = configuration_data()
conf.set_quoted('APP_ID', app_id)
conf.set_quoted('RESOURCE_PATH', resource_path)
conf.set_quoted('PACKAGE_URL', 'https://github.com/sabriunal/Sancar')
conf.set_quoted('VERSION', meson.project_version())
# a debug build tells the size of the window in the header bar, to tune
# the breakpoints of the layout; the Flatpak is built for release
conf.set('SANCAR_DEBUG', get_option('debug'))
configure_file(output: 'config.h', configuration: conf)

config_h_inc = include_directories('.')

# Subdirs
subdir('data')
subdir('src')
subdir('tests')
subdir('po')

# both applications install an icon and a desktop file
gnome.post_install(
  glib_compile_schemas: true,
  gtk_update_icon_cache: true,
  update_desktop_database: true,
)
