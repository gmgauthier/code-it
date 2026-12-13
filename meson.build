project(
  'code-it',
  'cpp',
  version: '0.1.0',
  license: 'Unlicense',
  meson_version: '>=0.56',
  default_options: [
    'cpp_std=c++17',
    'warning_level=2',
    'prefix=/usr',
  ],
)

gtkmm = dependency('gtkmm-3.0')
glibmm = dependency('glibmm-2.4')

conf = configuration_data()
conf.set_quoted('VERSION', meson.project_version())
conf.set_quoted('APP_ID', 'org.gmgauthier.CodeIt')

configure_file(
  output: 'config.hpp',
  configuration: conf,
)

inc = include_directories('.', 'src')

executable(
  'code-it',
  'src/main.cpp',
  'src/application.cpp',
  'src/main_window.cpp',
  'src/about_dialog.cpp',
  'src/settings.cpp',
  include_directories: inc,
  dependencies: [gtkmm],
  install: true,
  install_dir: get_option('bindir'),
)

m0_settings = executable(
  'code-it-m0-settings',
  'tests/test_settings.cpp',
  'src/settings.cpp',
  include_directories: include_directories('src', 'tests'),
  dependencies: [glibmm],
)
test('m0-settings', m0_settings)
