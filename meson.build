project('sancar', ['c'],
  version: '1.0.0',
  meson_version: '>= 1.1',
  license: 'GPL-2.0-or-later',
)

gnome = import('gnome')
i18n = import('i18n')

app_id = 'io.github.sabriunal.Sancar'
resource_path = '/io/github/sabriunal/Sancar'

localedir = get_option('prefix') / get_option('localedir')
datadir = get_option('prefix') / get_option('datadir')
bindir = get_option('prefix') / get_option('bindir')

podir = meson.project_source_root() / 'po'
itsdir = meson.project_source_root() / 'data'

# Dependencies

gtk_dep = dependency('gtk4', version: '>= 4.18')
adw_dep = dependency('libadwaita-1', version: '>= 1.8')
rsvg_dep = dependency('librsvg-2.0', version: '>= 2.52')
glib_dep = dependency('glib-2.0', version: '>= 2.80')
# Sancar does not use libgee, but the header of libgnome-games-support
# includes it, and its dependency does not carry it
gee_dep = dependency('gee-0.8', version: '>= 0.14.0')

libgnome_games_support = subproject('libgnome-games-support',
  default_options: [
    'superproject_name=' + meson.project_name(),
  ],
)
libgnome_games_support_dep = libgnome_games_support.get_variable('lggs_dependency')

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

gnome.post_install(
  glib_compile_schemas: true,
  gtk_update_icon_cache: true,
  update_desktop_database: true,
)
