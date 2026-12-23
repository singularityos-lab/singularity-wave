plugin_abi_inc = include_directories('../../native/plugins')

subdir('wavetestgain.lv2')

ladspa_gain = shared_module('wavetest_ladspa', 'ladspa_gain.c',
  name_prefix: '',
  include_directories: plugin_abi_inc,
)
ladspa_crash = shared_module('wavetest_crash', 'ladspa_crash.c',
  name_prefix: '',
  include_directories: plugin_abi_inc,
)
ladspa_scancrash = shared_module('wavetest_scancrash', 'ladspa_scancrash.c',
  name_prefix: '',
  include_directories: plugin_abi_inc,
)
clap_gain = shared_module('wavetest_gain', 'clap_gain.c',
  name_prefix: '',
  name_suffix: 'clap',
  include_directories: plugin_abi_inc,
)

plugin_env = [
  'SINGULARITY_WAVE_PLUGIN_PATH=' + meson.current_build_dir(),
  'SINGULARITY_WAVE_PLUGIN_HOST=' + plugin_host.full_path(),
  'WAVE_TEST_DIR=' + meson.current_build_dir() / 'engine-test',
  'LV2_PATH=',
  'LADSPA_PATH=',
  'CLAP_PATH=',
  'HOME=' + meson.current_build_dir() / 'home',
  'LC_ALL=C.UTF-8',
]
plugin_modules = [lv2_gain, lv2_gain_ui, ladspa_gain, ladspa_crash, ladspa_scancrash, clap_gain, plugin_host]

if get_option('legacy_vala')
  legacy_source = meson.project_source_root() / 'legacy'
  plugin_test_effect = configure_file(input: legacy_source / 'src/engine/effect.vala', output: 'effect.vala', copy: true)

  plugin_test = executable('wave-plugins-test',
    [legacy_source / 'tests/plugins/plugin_test.vala', plugin_test_effect] + plugin_vala,
    dependencies: [gee_dep, gio_dep, json_dep, math_dep] + plugin_deps,
    vala_args: ['--vapidir', legacy_source / 'vapi', '--pkg=posix'] + plugin_args,
  )
  test('wave-plugins', plugin_test, env: plugin_env, depends: plugin_modules, timeout: 120, is_parallel: false)
elif foundation_binary == ''
  test('wave-engine', foundationc, args: ['test', meson.project_source_root() / 'wave'],
    env: plugin_env, depends: plugin_modules, timeout: 900, is_parallel: false)
endif

ttl_test = executable('wave-ttl-test', 'ttl_test.c',
  dependencies: [plugin_c_dep],
)
test('wave-ttl', ttl_test)
