project(
    'signaletic-host-tests',
    'c',
    default_options: ['c_std=c99']
)

libsignaletic_dir = '..'/'..'/'..'/'libsignaletic'
unity_dir = libsignaletic_dir/'tests'/'vendor'/'unity'/'src'
bluemchen_dir = '..'/'examples'/'bluemchen'

common_sources = [
    '..'/'src'/'signaletic-host.c',
    '..'/'src'/'signaletic-host-vocabulary.c',
    unity_dir/'unity.c',
    libsignaletic_dir/'vendor'/'tlsf'/'tlsf.c',
    libsignaletic_dir/'src'/'libsignaletic.c'
]

include_dirs = include_directories(
    '..'/'include',
    unity_dir,
    libsignaletic_dir/'include',
    libsignaletic_dir/'vendor'/'tlsf'
)

test('signaletic_host',
    executable(
        'run_tests',
        ['test-signaletic-host.c', common_sources],
        include_directories: include_dirs,
        link_args: '-lm'
    )
)

test('example_signals',
    executable(
        'run_example_signals_tests',
        [
            'test-example-signals.c',
            bluemchen_dir/'filter'/'src'/'bob-filter.c',
            bluemchen_dir/'looper'/'src'/'looper.c',
            common_sources
        ],
        include_directories: include_dirs,
        link_args: '-lm'
    )
)
