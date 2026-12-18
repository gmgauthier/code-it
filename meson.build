project(
  'code-it',
  'cpp',
  'c',
  version: '11.0.0',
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
gtk = dependency('gtk+-3.0')
gmodule = dependency('gmodule-2.0')

# Scintilla 5.7 is C++20. The application stays C++17 and uses the C API.
sci_inc = include_directories(
  'third_party/scintilla/include',
  'third_party/scintilla/src',
  'third_party/scintilla/gtk',
)
sci_args = ['-DGTK', '-DNDEBUG', '-w']
scintilla = static_library(
  'scintilla',
  'third_party/scintilla/src/AutoComplete.cxx',
  'third_party/scintilla/src/CallTip.cxx',
  'third_party/scintilla/src/CaseConvert.cxx',
  'third_party/scintilla/src/CaseFolder.cxx',
  'third_party/scintilla/src/CellBuffer.cxx',
  'third_party/scintilla/src/ChangeHistory.cxx',
  'third_party/scintilla/src/CharacterCategoryMap.cxx',
  'third_party/scintilla/src/CharacterType.cxx',
  'third_party/scintilla/src/CharClassify.cxx',
  'third_party/scintilla/src/ContractionState.cxx',
  'third_party/scintilla/src/DBCS.cxx',
  'third_party/scintilla/src/Decoration.cxx',
  'third_party/scintilla/src/Document.cxx',
  'third_party/scintilla/src/EditModel.cxx',
  'third_party/scintilla/src/Editor.cxx',
  'third_party/scintilla/src/EditView.cxx',
  'third_party/scintilla/src/Geometry.cxx',
  'third_party/scintilla/src/Indicator.cxx',
  'third_party/scintilla/src/KeyMap.cxx',
  'third_party/scintilla/src/LineMarker.cxx',
  'third_party/scintilla/src/MarginView.cxx',
  'third_party/scintilla/src/PerLine.cxx',
  'third_party/scintilla/src/PositionCache.cxx',
  'third_party/scintilla/src/RESearch.cxx',
  'third_party/scintilla/src/RunStyles.cxx',
  'third_party/scintilla/src/ScintillaBase.cxx',
  'third_party/scintilla/src/Selection.cxx',
  'third_party/scintilla/src/Style.cxx',
  'third_party/scintilla/src/UndoHistory.cxx',
  'third_party/scintilla/src/UniConversion.cxx',
  'third_party/scintilla/src/UniqueString.cxx',
  'third_party/scintilla/src/ViewStyle.cxx',
  'third_party/scintilla/src/XPM.cxx',
  'third_party/scintilla/gtk/PlatGTK.cxx',
  'third_party/scintilla/gtk/ScintillaGTK.cxx',
  'third_party/scintilla/gtk/ScintillaGTKAccessible.cxx',
  'third_party/scintilla/gtk/scintilla-marshal.c',
  include_directories: sci_inc,
  dependencies: [gtk, gmodule],
  cpp_args: sci_args,
  c_args: sci_args,
  override_options: ['cpp_std=c++20', 'warning_level=0'],
)
scintilla_dep = declare_dependency(
  link_with: scintilla,
  include_directories: sci_inc,
  dependencies: [gtk, gmodule],
)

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
  'src/text_file.cpp',
  'src/tokens.cpp',
  'src/editor.cpp',
  'src/find_files.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  'src/atari_basic.cpp',
  'src/basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/symbols.cpp',
  'src/clips.cpp',
  'src/project.cpp',
  include_directories: inc,
  dependencies: [gtkmm, scintilla_dep],
  install: true,
  install_dir: get_option('bindir'),
)

install_data(
  'data/org.gmgauthier.CodeIt.desktop',
  install_dir: get_option('datadir') / 'applications',
)

install_data(
  'brand/icon.svg',
  rename: 'code-it.svg',
  install_dir: get_option('datadir') / 'icons' / 'hicolor' / 'scalable' / 'apps',
)

m0_settings = executable(
  'code-it-m0-settings',
  'tests/test_settings.cpp',
  'src/settings.cpp',
  include_directories: include_directories('src', 'tests'),
  dependencies: [glibmm],
)
test('m0-settings', m0_settings)

m1_text = executable(
  'code-it-m1-text-file',
  'tests/test_text_file.cpp',
  'src/text_file.cpp',
  include_directories: include_directories('src', 'tests'),
)
test('m1-text-file', m1_text)

m60_text = executable(
  'code-it-m60-text',
  'tests/test_m60_text.cpp',
  'src/text_file.cpp',
  include_directories: include_directories('src', 'tests'),
)
test('m60-text', m60_text)

m2_find = executable(
  'code-it-m2-find-files',
  'tests/test_find_files.cpp',
  'src/find_files.cpp',
  include_directories: include_directories('src', 'tests'),
)
test('m2-find-files', m2_find)

m2_window = executable(
  'code-it-m2-window',
  'tests/test_m2_window.cpp',
  'src/main_window.cpp',
  'src/about_dialog.cpp',
  'src/settings.cpp',
  'src/text_file.cpp',
  'src/tokens.cpp',
  'src/editor.cpp',
  'src/find_files.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  'src/atari_basic.cpp',
  'src/basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/symbols.cpp',
  'src/clips.cpp',
  'src/project.cpp',
  include_directories: inc,
  dependencies: [gtkmm, glibmm, scintilla_dep],
)
xvfb = find_program('xvfb-run')
test(
  'm2-window',
  xvfb,
  args: ['-a', m2_window.full_path()],
  depends: m2_window,
  timeout: 60,
)

m3_language = executable(
  'code-it-m3-language',
  'tests/test_m3_language.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  'src/atari_basic.cpp',
  'src/basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/symbols.cpp',
  'src/clips.cpp',
  include_directories: include_directories('src', 'tests'),
)
test('m3-language', m3_language)

m3_window = executable(
  'code-it-m3-window',
  'tests/test_m3_window.cpp',
  'src/main_window.cpp',
  'src/about_dialog.cpp',
  'src/settings.cpp',
  'src/text_file.cpp',
  'src/tokens.cpp',
  'src/editor.cpp',
  'src/find_files.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  'src/atari_basic.cpp',
  'src/basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/symbols.cpp',
  'src/clips.cpp',
  'src/project.cpp',
  include_directories: inc,
  dependencies: [gtkmm, glibmm, scintilla_dep],
)
test(
  'm3-window',
  xvfb,
  args: ['-a', m3_window.full_path()],
  depends: m3_window,
  timeout: 60,
)

m4_project = executable(
  'code-it-m4-project',
  'tests/test_m4_project.cpp',
  'src/project.cpp',
  include_directories: include_directories('src', 'tests'),
  dependencies: [glibmm],
)
test('m4-project', m4_project)

m4_window = executable(
  'code-it-m4-window',
  'tests/test_m4_window.cpp',
  'src/main_window.cpp',
  'src/about_dialog.cpp',
  'src/settings.cpp',
  'src/text_file.cpp',
  'src/tokens.cpp',
  'src/editor.cpp',
  'src/find_files.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  'src/atari_basic.cpp',
  'src/basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/symbols.cpp',
  'src/clips.cpp',
  'src/project.cpp',
  include_directories: inc,
  dependencies: [gtkmm, glibmm, scintilla_dep],
)
test(
  'm4-window',
  xvfb,
  args: ['-a', m4_window.full_path()],
  depends: m4_window,
  timeout: 60,
)

m20_mode = executable(
  'code-it-m20-mode',
  'tests/test_m20_mode.cpp',
  'src/text_file.cpp',
  include_directories: include_directories('src', 'tests'),
)
test('m20-mode', m20_mode)

m20_window = executable(
  'code-it-m20-window',
  'tests/test_m20_window.cpp',
  'src/main_window.cpp',
  'src/about_dialog.cpp',
  'src/settings.cpp',
  'src/text_file.cpp',
  'src/tokens.cpp',
  'src/editor.cpp',
  'src/find_files.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  'src/atari_basic.cpp',
  'src/basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/symbols.cpp',
  'src/clips.cpp',
  'src/project.cpp',
  include_directories: inc,
  dependencies: [gtkmm, glibmm, scintilla_dep],
)
test(
  'm20-window',
  xvfb,
  args: ['-a', m20_window.full_path()],
  depends: m20_window,
  timeout: 60,
)

m21_basic = executable(
  'code-it-m21-basic',
  'tests/test_m21_basic.cpp',
  'src/atari_basic.cpp',
  'src/basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  include_directories: include_directories('src', 'tests'),
)
test('m21-basic', m21_basic)

m21_window = executable(
  'code-it-m21-window',
  'tests/test_m21_window.cpp',
  'src/main_window.cpp',
  'src/about_dialog.cpp',
  'src/settings.cpp',
  'src/text_file.cpp',
  'src/tokens.cpp',
  'src/editor.cpp',
  'src/find_files.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  'src/atari_basic.cpp',
  'src/basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/symbols.cpp',
  'src/clips.cpp',
  'src/project.cpp',
  include_directories: inc,
  dependencies: [gtkmm, glibmm, scintilla_dep],
)
test(
  'm21-window',
  xvfb,
  args: ['-a', m21_window.full_path()],
  depends: m21_window,
  timeout: 60,
)

m22_cpu = executable(
  'code-it-m22-6502',
  'tests/test_m22_6502.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/atari_basic.cpp',
  'src/basic.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  include_directories: include_directories('src', 'tests'),
)
test('m22-6502', m22_cpu)

m22_window = executable(
  'code-it-m22-window',
  'tests/test_m22_window.cpp',
  'src/main_window.cpp',
  'src/about_dialog.cpp',
  'src/settings.cpp',
  'src/text_file.cpp',
  'src/tokens.cpp',
  'src/editor.cpp',
  'src/find_files.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  'src/atari_basic.cpp',
  'src/basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/symbols.cpp',
  'src/clips.cpp',
  'src/project.cpp',
  include_directories: inc,
  dependencies: [gtkmm, glibmm, scintilla_dep],
)
test(
  'm22-window',
  xvfb,
  args: ['-a', m22_window.full_path()],
  depends: m22_window,
  timeout: 60,
)

m23_action = executable(
  'code-it-m23-action',
  'tests/test_m23_action.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/mos6502.cpp',
  'src/atari_basic.cpp',
  'src/basic.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  include_directories: include_directories('src', 'tests'),
)
test('m23-action', m23_action)

m23_window = executable(
  'code-it-m23-window',
  'tests/test_m23_window.cpp',
  'src/main_window.cpp',
  'src/about_dialog.cpp',
  'src/settings.cpp',
  'src/text_file.cpp',
  'src/tokens.cpp',
  'src/editor.cpp',
  'src/find_files.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  'src/atari_basic.cpp',
  'src/basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/symbols.cpp',
  'src/clips.cpp',
  'src/project.cpp',
  include_directories: inc,
  dependencies: [gtkmm, glibmm, scintilla_dep],
)
test(
  'm23-window',
  xvfb,
  args: ['-a', m23_window.full_path()],
  depends: m23_window,
  timeout: 60,
)

m30_window = executable(
  'code-it-m30-window',
  'tests/test_m30_window.cpp',
  'src/main_window.cpp',
  'src/about_dialog.cpp',
  'src/settings.cpp',
  'src/text_file.cpp',
  'src/tokens.cpp',
  'src/editor.cpp',
  'src/find_files.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  'src/atari_basic.cpp',
  'src/basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/symbols.cpp',
  'src/clips.cpp',
  'src/project.cpp',
  include_directories: inc,
  dependencies: [gtkmm, glibmm, scintilla_dep],
)
test(
  'm30-window',
  xvfb,
  args: ['-a', m30_window.full_path()],
  depends: m30_window,
  timeout: 60,
)

m31_cpu = executable(
  'code-it-m31-68000',
  'tests/test_m31_68000.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/action.cpp',
  'src/mos6502.cpp',
  'src/atari_basic.cpp',
  'src/basic.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  include_directories: include_directories('src', 'tests'),
)
test('m31-68000', m31_cpu)

m31_window = executable(
  'code-it-m31-window',
  'tests/test_m31_window.cpp',
  'src/main_window.cpp',
  'src/about_dialog.cpp',
  'src/settings.cpp',
  'src/text_file.cpp',
  'src/tokens.cpp',
  'src/editor.cpp',
  'src/find_files.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  'src/atari_basic.cpp',
  'src/basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/symbols.cpp',
  'src/clips.cpp',
  'src/project.cpp',
  include_directories: inc,
  dependencies: [gtkmm, glibmm, scintilla_dep],
)
test(
  'm31-window',
  xvfb,
  args: ['-a', m31_window.full_path()],
  depends: m31_window,
  timeout: 60,
)

examples_dir = meson.current_source_dir() / 'examples'

examples_check = executable(
  'code-it-examples',
  'tests/test_examples.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/action.cpp',
  'src/mos6502.cpp',
  'src/atari_basic.cpp',
  'src/basic.cpp',
  'src/tokens.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  include_directories: include_directories('src', 'tests'),
)
test('examples', examples_check, args: [examples_dir])

examples_window = executable(
  'code-it-examples-window',
  'tests/test_examples_window.cpp',
  'src/main_window.cpp',
  'src/about_dialog.cpp',
  'src/settings.cpp',
  'src/text_file.cpp',
  'src/tokens.cpp',
  'src/editor.cpp',
  'src/find_files.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  'src/atari_basic.cpp',
  'src/basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/symbols.cpp',
  'src/clips.cpp',
  'src/project.cpp',
  include_directories: inc,
  dependencies: [gtkmm, glibmm, scintilla_dep],
)
test(
  'examples-window',
  xvfb,
  args: ['-a', examples_window.full_path(), examples_dir],
  depends: examples_window,
  timeout: 60,
)

m32_asm = executable(
  'code-it-m32-assemble',
  'tests/test_m32_assemble.cpp',
  'src/assemble.cpp',
  include_directories: include_directories('src', 'tests'),
)
test('m32-assemble', m32_asm)

m32_window = executable(
  'code-it-m32-window',
  'tests/test_m32_window.cpp',
  'src/main_window.cpp',
  'src/about_dialog.cpp',
  'src/settings.cpp',
  'src/text_file.cpp',
  'src/tokens.cpp',
  'src/editor.cpp',
  'src/find_files.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  'src/atari_basic.cpp',
  'src/basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/symbols.cpp',
  'src/clips.cpp',
  'src/project.cpp',
  include_directories: inc,
  dependencies: [gtkmm, glibmm, scintilla_dep],
)
test(
  'm32-window',
  xvfb,
  args: ['-a', m32_window.full_path()],
  depends: m32_window,
  timeout: 60,
)

m40_c89 = executable(
  'code-it-m40-c89',
  'tests/test_m40_c89.cpp',
  'src/c89.cpp',
  include_directories: include_directories('src', 'tests'),
)
test('m40-c89', m40_c89)

m40_window = executable(
  'code-it-m40-window',
  'tests/test_m40_window.cpp',
  'src/main_window.cpp',
  'src/about_dialog.cpp',
  'src/settings.cpp',
  'src/text_file.cpp',
  'src/tokens.cpp',
  'src/editor.cpp',
  'src/find_files.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  'src/atari_basic.cpp',
  'src/basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/symbols.cpp',
  'src/clips.cpp',
  'src/project.cpp',
  include_directories: inc,
  dependencies: [gtkmm, glibmm, scintilla_dep],
)
test(
  'm40-window',
  xvfb,
  args: ['-a', m40_window.full_path()],
  depends: m40_window,
  timeout: 60,
)

m50_mac = executable(
  'code-it-m50-mac',
  'tests/test_m50_mac.cpp',
  'src/m68000.cpp',
  include_directories: include_directories('src', 'tests'),
)
test('m50-mac', m50_mac)

m50_window = executable(
  'code-it-m50-window',
  'tests/test_m50_window.cpp',
  'src/main_window.cpp',
  'src/about_dialog.cpp',
  'src/settings.cpp',
  'src/text_file.cpp',
  'src/tokens.cpp',
  'src/editor.cpp',
  'src/find_files.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  'src/atari_basic.cpp',
  'src/basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/symbols.cpp',
  'src/clips.cpp',
  'src/project.cpp',
  include_directories: inc,
  dependencies: [gtkmm, glibmm, scintilla_dep],
)
test(
  'm50-window',
  xvfb,
  args: ['-a', m50_window.full_path()],
  depends: m50_window,
  timeout: 60,
)

m52_window = executable(
  'code-it-m52-window',
  'tests/test_m52_window.cpp',
  'src/main_window.cpp',
  'src/about_dialog.cpp',
  'src/settings.cpp',
  'src/text_file.cpp',
  'src/tokens.cpp',
  'src/editor.cpp',
  'src/find_files.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  'src/atari_basic.cpp',
  'src/basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/symbols.cpp',
  'src/clips.cpp',
  'src/project.cpp',
  include_directories: inc,
  dependencies: [gtkmm, glibmm, scintilla_dep],
)
test(
  'm52-window',
  xvfb,
  args: ['-a', m52_window.full_path()],
  depends: m52_window,
  timeout: 60,
)

m60_window = executable(
  'code-it-m60-window',
  'tests/test_m60_window.cpp',
  'src/main_window.cpp',
  'src/about_dialog.cpp',
  'src/settings.cpp',
  'src/text_file.cpp',
  'src/tokens.cpp',
  'src/editor.cpp',
  'src/find_files.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  'src/atari_basic.cpp',
  'src/basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/symbols.cpp',
  'src/clips.cpp',
  'src/project.cpp',
  include_directories: inc,
  dependencies: [gtkmm, glibmm, scintilla_dep],
)
test(
  'm60-window',
  xvfb,
  args: ['-a', m60_window.full_path()],
  depends: m60_window,
  timeout: 60,
)

m61_basic = executable(
  'code-it-m61-basic',
  'tests/test_m61_basic.cpp',
  'src/basic.cpp',
  'src/atari_basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  include_directories: include_directories('src', 'tests'),
)
test('m61-basic', m61_basic)

m61_window = executable(
  'code-it-m61-window',
  'tests/test_m61_window.cpp',
  'src/main_window.cpp',
  'src/about_dialog.cpp',
  'src/settings.cpp',
  'src/text_file.cpp',
  'src/tokens.cpp',
  'src/editor.cpp',
  'src/find_files.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  'src/atari_basic.cpp',
  'src/basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/symbols.cpp',
  'src/clips.cpp',
  'src/project.cpp',
  include_directories: inc,
  dependencies: [gtkmm, glibmm, scintilla_dep],
)
test(
  'm61-window',
  xvfb,
  args: ['-a', m61_window.full_path()],
  depends: m61_window,
  timeout: 60,
)

m62_basic = executable(
  'code-it-m62-basic',
  'tests/test_m62_basic.cpp',
  'src/basic.cpp',
  'src/atari_basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  include_directories: include_directories('src', 'tests'),
)
test('m62-basic', m62_basic)

m62_window = executable(
  'code-it-m62-window',
  'tests/test_m62_window.cpp',
  'src/main_window.cpp',
  'src/about_dialog.cpp',
  'src/settings.cpp',
  'src/text_file.cpp',
  'src/tokens.cpp',
  'src/editor.cpp',
  'src/find_files.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  'src/atari_basic.cpp',
  'src/basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/symbols.cpp',
  'src/clips.cpp',
  'src/project.cpp',
  include_directories: inc,
  dependencies: [gtkmm, glibmm, scintilla_dep],
)
test(
  'm62-window',
  xvfb,
  args: ['-a', m62_window.full_path()],
  depends: m62_window,
  timeout: 60,
)

m63_basic = executable(
  'code-it-m63-basic',
  'tests/test_m63_basic.cpp',
  'src/basic.cpp',
  'src/atari_basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  include_directories: include_directories('src', 'tests'),
)
test('m63-basic', m63_basic)

m63_window = executable(
  'code-it-m63-window',
  'tests/test_m63_window.cpp',
  'src/main_window.cpp',
  'src/about_dialog.cpp',
  'src/settings.cpp',
  'src/text_file.cpp',
  'src/tokens.cpp',
  'src/editor.cpp',
  'src/find_files.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  'src/atari_basic.cpp',
  'src/basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/symbols.cpp',
  'src/clips.cpp',
  'src/project.cpp',
  include_directories: inc,
  dependencies: [gtkmm, glibmm, scintilla_dep],
)
test(
  'm63-window',
  xvfb,
  args: ['-a', m63_window.full_path()],
  depends: m63_window,
  timeout: 60,
)

m64_basic = executable(
  'code-it-m64-basic',
  'tests/test_m64_basic.cpp',
  'src/basic.cpp',
  'src/atari_basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  include_directories: include_directories('src', 'tests'),
)
test('m64-basic', m64_basic)

m64_window = executable(
  'code-it-m64-window',
  'tests/test_m64_window.cpp',
  'src/main_window.cpp',
  'src/about_dialog.cpp',
  'src/settings.cpp',
  'src/text_file.cpp',
  'src/tokens.cpp',
  'src/editor.cpp',
  'src/find_files.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  'src/atari_basic.cpp',
  'src/basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/symbols.cpp',
  'src/clips.cpp',
  'src/project.cpp',
  include_directories: inc,
  dependencies: [gtkmm, glibmm, scintilla_dep],
)
test(
  'm64-window',
  xvfb,
  args: ['-a', m64_window.full_path()],
  depends: m64_window,
  timeout: 60,
)

m65_basic = executable(
  'code-it-m65-basic',
  'tests/test_m65_basic.cpp',
  'src/basic.cpp',
  'src/atari_basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  include_directories: include_directories('src', 'tests'),
)
test('m65-basic', m65_basic)

m65_window = executable(
  'code-it-m65-window',
  'tests/test_m65_window.cpp',
  'src/main_window.cpp',
  'src/about_dialog.cpp',
  'src/settings.cpp',
  'src/text_file.cpp',
  'src/tokens.cpp',
  'src/editor.cpp',
  'src/find_files.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  'src/atari_basic.cpp',
  'src/basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/symbols.cpp',
  'src/clips.cpp',
  'src/project.cpp',
  include_directories: inc,
  dependencies: [gtkmm, glibmm, scintilla_dep],
)
test(
  'm65-window',
  xvfb,
  args: ['-a', m65_window.full_path()],
  depends: m65_window,
  timeout: 60,
)

m70_basic = executable(
  'code-it-m70-basic',
  'tests/test_m70_basic.cpp',
  'src/basic.cpp',
  'src/tokens.cpp',
  'src/atari_basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  include_directories: include_directories('src', 'tests'),
)
test('m70-basic', m70_basic)

m70_window = executable(
  'code-it-m70-window',
  'tests/test_m70_window.cpp',
  'src/main_window.cpp',
  'src/about_dialog.cpp',
  'src/settings.cpp',
  'src/text_file.cpp',
  'src/tokens.cpp',
  'src/editor.cpp',
  'src/find_files.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  'src/atari_basic.cpp',
  'src/basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/symbols.cpp',
  'src/clips.cpp',
  'src/project.cpp',
  include_directories: inc,
  dependencies: [gtkmm, glibmm, scintilla_dep],
)
test(
  'm70-window',
  xvfb,
  args: ['-a', m70_window.full_path()],
  depends: m70_window,
  timeout: 60,
)

m71_basic = executable(
  'code-it-m71-basic',
  'tests/test_m71_basic.cpp',
  'src/basic.cpp',
  'src/tokens.cpp',
  'src/atari_basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  include_directories: include_directories('src', 'tests'),
)
test('m71-basic', m71_basic)

m71_window = executable(
  'code-it-m71-window',
  'tests/test_m71_window.cpp',
  'src/main_window.cpp',
  'src/about_dialog.cpp',
  'src/settings.cpp',
  'src/text_file.cpp',
  'src/tokens.cpp',
  'src/editor.cpp',
  'src/find_files.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  'src/atari_basic.cpp',
  'src/basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/symbols.cpp',
  'src/clips.cpp',
  'src/project.cpp',
  include_directories: inc,
  dependencies: [gtkmm, glibmm, scintilla_dep],
)
test(
  'm71-window',
  xvfb,
  args: ['-a', m71_window.full_path()],
  depends: m71_window,
  timeout: 60,
)

m72_basic = executable(
  'code-it-m72-basic',
  'tests/test_m72_basic.cpp',
  'src/basic.cpp',
  'src/tokens.cpp',
  'src/atari_basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  include_directories: include_directories('src', 'tests'),
)
test('m72-basic', m72_basic)

m72_window = executable(
  'code-it-m72-window',
  'tests/test_m72_window.cpp',
  'src/main_window.cpp',
  'src/about_dialog.cpp',
  'src/settings.cpp',
  'src/text_file.cpp',
  'src/tokens.cpp',
  'src/editor.cpp',
  'src/find_files.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  'src/atari_basic.cpp',
  'src/basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/symbols.cpp',
  'src/clips.cpp',
  'src/project.cpp',
  include_directories: inc,
  dependencies: [gtkmm, glibmm, scintilla_dep],
)
test(
  'm72-window',
  xvfb,
  args: ['-a', m72_window.full_path()],
  depends: m72_window,
  timeout: 60,
)

m80_asm = executable(
  'code-it-m80-assemble',
  'tests/test_m80_assemble.cpp',
  'src/assemble.cpp',
  include_directories: include_directories('src', 'tests'),
)
test('m80-assemble', m80_asm)

m80_window = executable(
  'code-it-m80-window',
  'tests/test_m80_window.cpp',
  'src/main_window.cpp',
  'src/about_dialog.cpp',
  'src/settings.cpp',
  'src/text_file.cpp',
  'src/tokens.cpp',
  'src/editor.cpp',
  'src/find_files.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  'src/atari_basic.cpp',
  'src/basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/symbols.cpp',
  'src/clips.cpp',
  'src/project.cpp',
  include_directories: inc,
  dependencies: [gtkmm, glibmm, scintilla_dep],
)
test(
  'm80-window',
  xvfb,
  args: ['-a', m80_window.full_path()],
  depends: m80_window,
  timeout: 60,
)

m90_c89 = executable(
  'code-it-m90-c89',
  'tests/test_m90_c89.cpp',
  'src/c89.cpp',
  include_directories: include_directories('src', 'tests'),
)
test('m90-c89', m90_c89)

m90_window = executable(
  'code-it-m90-window',
  'tests/test_m90_window.cpp',
  'src/main_window.cpp',
  'src/about_dialog.cpp',
  'src/settings.cpp',
  'src/text_file.cpp',
  'src/tokens.cpp',
  'src/editor.cpp',
  'src/find_files.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  'src/atari_basic.cpp',
  'src/basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/symbols.cpp',
  'src/clips.cpp',
  'src/project.cpp',
  include_directories: inc,
  dependencies: [gtkmm, glibmm, scintilla_dep],
)
test(
  'm90-window',
  xvfb,
  args: ['-a', m90_window.full_path()],
  depends: m90_window,
  timeout: 60,
)

m100_cpu = executable(
  'code-it-m100-cpu',
  'tests/test_m100_cpu.cpp',
  'src/m68000.cpp',
  include_directories: include_directories('src', 'tests'),
)
test('m100-cpu', m100_cpu)

m100_window = executable(
  'code-it-m100-window',
  'tests/test_m100_window.cpp',
  'src/main_window.cpp',
  'src/about_dialog.cpp',
  'src/settings.cpp',
  'src/text_file.cpp',
  'src/tokens.cpp',
  'src/editor.cpp',
  'src/find_files.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  'src/atari_basic.cpp',
  'src/basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/symbols.cpp',
  'src/clips.cpp',
  'src/project.cpp',
  include_directories: inc,
  dependencies: [gtkmm, glibmm, scintilla_dep],
)
test(
  'm100-window',
  xvfb,
  args: ['-a', m100_window.full_path()],
  depends: m100_window,
  timeout: 60,
)

m110_linea = executable(
  'code-it-m110-linea',
  'tests/test_m110_linea.cpp',
  'src/m68000.cpp',
  include_directories: include_directories('src', 'tests'),
)
test('m110-linea', m110_linea)

m110_window = executable(
  'code-it-m110-window',
  'tests/test_m110_window.cpp',
  'src/main_window.cpp',
  'src/about_dialog.cpp',
  'src/settings.cpp',
  'src/text_file.cpp',
  'src/tokens.cpp',
  'src/editor.cpp',
  'src/find_files.cpp',
  'src/language.cpp',
  'src/highlight.cpp',
  'src/source_highlight.cpp',
  'src/atari_basic.cpp',
  'src/basic.cpp',
  'src/mos6502.cpp',
  'src/action.cpp',
  'src/m68000.cpp',
  'src/c89.cpp',
  'src/assemble.cpp',
  'src/symbols.cpp',
  'src/clips.cpp',
  'src/project.cpp',
  include_directories: inc,
  dependencies: [gtkmm, glibmm, scintilla_dep],
)
test(
  'm110-window',
  xvfb,
  args: ['-a', m110_window.full_path()],
  depends: m110_window,
  timeout: 60,
)
