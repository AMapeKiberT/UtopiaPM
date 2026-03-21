project('upm', 'c', default_options: ['c_std=c23'])

curl    = dependency('libcurl')
archive = dependency('libarchive')
gpgme   = dependency('gpgme')
gcrypt  = dependency('libgcrypt')
yyjson  = dependency('yyjson')

common_sources = [
  'src/utils/init_dirs.c',
  'src/utils/args.c',
  'src/utils/locales.c',
  'src/utils/arena.c',
  'src/archive/decompress.c',
  'src/download/download.c',
  'src/install/install.c',
  'src/remove/remove.c',
  'src/query/query.c',
  'src/verification/verification.c',
  'src/json/parse_ubuild.c',
  'src/json/serialize.c',
  'src/config/config.c',
]

host = host_machine.system()
if host == 'linux'
  common_sources += 'src/sandbox/bubblewrap.c'
elif host == 'freebsd' or host == 'dragonfly'
  common_sources += 'src/sandbox/jail.c'
elif host == 'openbsd'
  common_sources += 'src/sandbox/pledge_unveil.c'
else
  common_sources += 'src/sandbox/generic.c'
endif

deps = [curl, archive, gpgme, gcrypt, yyjson]
posix_args = ['-D_GNU_SOURCE']

# Only compile locales if .po files exist
po_files = run_command('sh', '-c',
  'ls locale/*/LC_MESSAGES/upm.po 2>/dev/null | head -1',
  check: false)

if po_files.returncode() == 0 and po_files.stdout().strip() != ''
  custom_target(
    'compile_locales',
    output: 'locales.stamp',
    command: ['sh', meson.project_source_root() / 'compile_locales.sh'],
    build_by_default: true,
    env: {'PWD': meson.project_source_root()},
  )
endif

executable(
  'upm',
  ['src/main.c'] + common_sources,
  dependencies: deps,
  c_args: posix_args,
  install: true,
  install_dir: get_option('bindir'),
)

upm_tests = executable(
  'upm_tests',
  [
    'src/tests/test.c',
    'src/tests/dirs/test_dirs.c',
  ] + common_sources,
  dependencies: deps,
  c_args: posix_args,
)

test('upm_tests', upm_tests)

install_subdir('locale', install_dir: '/usr/share')
install_emptydir('/etc/upm')
install_data('dist/config.json', install_dir: '/etc/upm')
