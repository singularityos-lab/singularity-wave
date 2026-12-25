project('singularity-wave', 'c',
  version: '0.1.0',
  meson_version: '>= 0.59.0'
)

i18n = import('i18n')
add_project_arguments('-DGETTEXT_PACKAGE="singularity-wave"', language: 'c')
add_project_arguments('-w', language: 'c')
add_project_arguments('-DWAVE_SYSCONFDIR="@0@"'.format(get_option('prefix') / get_option('sysconfdir')), language: 'c')
subdir('po')

cc = meson.get_compiler('c')
math_dep = cc.find_library('m')
dl_dep = cc.find_library('dl', required: false)
thread_dep = dependency('threads')

subdir('wave/native/dsp')
subdir('wave/native/plugins')

foundation_binary = get_option('foundation_binary')

if get_option('legacy_vala')
  add_languages('vala', native: false)

  gee_dep = dependency('gee-0.8')
  gio_dep = dependency('gio-2.0')
  gio_unix_dep = dependency('gio-unix-2.0')
  json_dep = dependency('json-glib-1.0')
  xml_dep = dependency('libxml-2.0')
  zlib_dep = dependency('zlib')
  cairo_dep = dependency('cairo')
  pango_dep = dependency('pangocairo')
  gtk_dep = dependency('sit-1')
  gst_dep = dependency('gstreamer-1.0')
  gst_app_dep = dependency('gstreamer-app-1.0')
  gst_audio_dep = dependency('gstreamer-audio-1.0')
  gst_pbutils_dep = dependency('gstreamer-pbutils-1.0')
  gst_video_dep = dependency('gstreamer-video-1.0')

  libsingularity_dep = dependency('singularity-1.0',
    fallback: ['libsingularity', 'libsingularity_dep']
  )

  if not meson.is_subproject() and libsingularity_dep.type_name() == 'internal'
    libsingularity_vapi_dir = join_paths(meson.project_build_root(), 'subprojects', 'libsingularity')
    add_project_arguments(['--vapidir=' + libsingularity_vapi_dir], language: 'vala')
  endif

  vapi_args = ['--vapidir', meson.current_source_dir() / 'legacy' / 'vapi', '--pkg', 'wavedsp', '--pkg', 'zlib', '--pkg', 'posix', '--pkg', 'libxml-2.0']

  engine = files(
    'legacy/src/engine/effect.vala',
    'legacy/src/engine/source.vala',
    'legacy/src/engine/metadata.vala',
    'legacy/src/engine/riff.vala',
    'legacy/src/engine/decoder.vala',
    'legacy/src/engine/document.vala',
    'legacy/src/engine/builtin_effects.vala',
    'legacy/src/engine/rack.vala',
    'legacy/src/engine/loudness.vala',
    'legacy/src/engine/processes.vala',
    'legacy/src/engine/export.vala',
    'legacy/src/engine/session.vala',
    'legacy/src/engine/mixer.vala',
    'legacy/src/engine/zip.vala',
    'legacy/src/engine/session_file.vala',
    'legacy/src/engine/interchange.vala',
    'legacy/src/engine/player.vala',
    'legacy/src/engine/recorder.vala',
    'legacy/src/engine/workflows.vala',
    'legacy/src/engine/transcript.vala',
  )

  plugin_vala = files(
    'legacy/src/plugins/plugin_info.vala',
    'legacy/src/plugins/plugin_catalog.vala',
    'legacy/src/plugins/plugin_effect.vala',
    'legacy/src/plugins/lv2_presets.vala',
  )
  plugin_deps = [plugin_c_dep]
  plugin_args = ['--pkg', 'waveplug']

  engine_deps = [gee_dep, gio_dep, gio_unix_dep, json_dep, xml_dep, zlib_dep, math_dep, thread_dep, gst_dep, gst_app_dep, gst_audio_dep, gst_pbutils_dep, dsp_dep] + plugin_deps
  engine_sources = engine + plugin_vala

  ui = files(
    'legacy/src/ui/app.vala',
    'legacy/src/ui/agent_intents.vala',
    'legacy/src/ui/window.vala',
    'legacy/src/ui/dialogs.vala',
    'legacy/src/ui/widgets.vala',
    'legacy/src/ui/rack_panel.vala',
    'legacy/src/ui/waveform_view.vala',
    'legacy/src/ui/transport.vala',
    'legacy/src/ui/panels.vala',
    'legacy/src/ui/timeline_view.vala',
    'legacy/src/ui/mixer_view.vala',
    'legacy/src/ui/session_panels.vala',
    'legacy/src/ui/process_dialogs.vala',
    'legacy/src/ui/print_cloud.vala',
    'legacy/src/ui/test_script.vala',
    'legacy/src/ui/ribbon.vala',
  )

  gnome = import('gnome')
  resources = gnome.compile_resources(
    'singularity-wave-resources',
    'resources/dev.sinty.wave.gresource.xml',
    source_dir: meson.current_source_dir() / 'data' / 'icons',
  )

  executable('singularity-wave',
    engine_sources + ui + [resources],
    dependencies: engine_deps + [gtk_dep, cairo_dep, pango_dep, gst_video_dep, libsingularity_dep],
    vala_args: vapi_args + plugin_args,
    install: true
  )

  engine_test = executable('wave-engine-test',
    engine_sources + files('legacy/tests/engine_test.vala'),
    dependencies: engine_deps + [libsingularity_dep],
    vala_args: vapi_args + plugin_args,
  )
  test('wave-engine', engine_test, timeout: 900, is_parallel: false, env: ['WAVE_TEST_DIR=' + meson.current_build_dir() / 'engine-test', 'LC_ALL=C.UTF-8'])
elif foundation_binary == ''
  foundationc = find_program('foundationc')
  run_command('foundation', 'package', 'prepare', meson.current_source_dir() / 'singularity-wave', check: true)
  custom_target('singularity-wave',
    output: 'singularity-wave',
    command: [foundationc, 'build', meson.current_source_dir() / 'singularity-wave',
              '--backend', 'llvm', '-o', '@OUTPUT@'],
    build_always_stale: true,
    build_by_default: true,
    install: true,
    install_dir: get_option('bindir')
  )
else
  install_data(foundation_binary,
    rename: 'singularity-wave',
    install_mode: 'rwxr-xr-x',
    install_dir: get_option('bindir')
  )
endif
if not get_option('legacy_vala')
  install_subdir('data/icons/symbolic',
    install_dir: get_option('datadir') / 'singularity-wave' / 'icons' / 'hicolor' / 'scalable' / 'actions',
    strip_directory: true
  )
endif

install_data('data/dev.sinty.wave.desktop',
  install_dir: get_option('datadir') / 'applications'
)
install_data('data/dev.sinty.wave.gschema.xml',
  install_dir: get_option('datadir') / 'glib-2.0' / 'schemas'
)
install_data('data/dev.sinty.wave.json',
  install_dir: get_option('datadir') / 'singularity' / 'app-settings'
)
install_data('data/dev.sinty.wave.open.ini',
  install_dir: get_option('datadir') / 'singularity' / 'files-actions'
)
install_data('data/dev.sinty.wave.xml',
  install_dir: get_option('datadir') / 'mime' / 'packages'
)
install_data('data/dev.sinty.wave.metainfo.xml',
  install_dir: get_option('datadir') / 'metainfo'
)
install_data('data/icons/dev.sinty.wave.svg',
  install_dir: get_option('datadir') / 'icons' / 'hicolor' / 'scalable' / 'apps'
)

iride = find_program('iride', required: get_option('iride'))
if iride.found()
  custom_target('iride-icon',
    input: 'data/icons/iride/iride.json',
    output: 'dev.sinty.wave.iride',
    depend_files: files(
      'data/icons/iride/layers/000.svg',
      'data/icons/iride/layers/001.svg',
      'data/icons/iride/layers/002.svg',
      'data/icons/iride/layers/003.svg',
      'data/icons/iride/layers/004.svg',
      'data/icons/iride/layers/005.svg',
      'data/icons/iride/layers/006.svg',
      'data/icons/iride/layers/007.svg',
      'data/icons/iride/layers/008.svg',
      'data/icons/iride/layers/009.svg',
      'data/icons/iride/layers/010.svg',
      'data/icons/iride/layers/011.svg',
      'data/icons/iride/layers/012.svg',
      'data/icons/iride/layers/013.svg',
      'data/icons/iride/layers/014.svg',
      'data/icons/iride/layers/015.svg',
      'data/icons/iride/layers/016.svg',
      'data/icons/iride/layers/017.svg',
      'data/icons/iride/layers/018.svg',
      'data/icons/iride/layers/019.svg',
      'data/icons/iride/layers/020.svg',
      'data/icons/iride/layers/021.svg',
      'data/icons/iride/layers/022.svg',
      'data/icons/iride/layers/023.svg',
      'data/icons/iride/layers/024.svg',
    ),
    command: [iride, 'build', meson.current_source_dir() / 'data' / 'icons' / 'iride', '@OUTPUT@'],
    install: true,
    install_dir: get_option('datadir') / 'icons' / 'hicolor' / 'scalable' / 'apps'
  )
endif

dsp_test = executable('wave-dsp-test',
  files('wave/tests/dsp/dsp_test.c'),
  dependencies: [dsp_dep],
  c_args: ['-O2'],
)
test('wave-dsp', dsp_test, timeout: 300)

subdir('wave/tests/plugins')

install_data('data/capabilities/dev.sinty.Collab.AudioProject1.ini',
  install_dir: get_option('datadir') / 'singularity' / 'capabilities')
wave_service_conf = configuration_data()
wave_service_conf.set('bindir', get_option('prefix') / get_option('bindir'))
configure_file(
  input: 'data/dev.sinty.wave.service.in',
  output: 'dev.sinty.wave.service',
  configuration: wave_service_conf,
  install: true,
  install_dir: get_option('datadir') / 'dbus-1' / 'services'
)

install_subdir('guide/C',
  install_dir: get_option('datadir') / 'singularity' / 'help'
)
