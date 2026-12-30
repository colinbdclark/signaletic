project(
    'historical-reverbs-tests',
    'c',
    default_options: ['c_std=c99']
)

libsignaletic_dir = '..'/'..'/'..'/'..'/'..'/'..'/'libsignaletic'
unity_dir = libsignaletic_dir/'tests'/'vendor'/'unity'/'src'

test('historical_reverbs',
    executable(
        'run_tests',
        [
            'test-historical-reverbs.c',
            unity_dir/'unity.c',
            libsignaletic_dir/'vendor'/'tlsf'/'tlsf.c',
            libsignaletic_dir/'src'/'libsignaletic.c'
        ],
        include_directories: include_directories(
            '..'/'include',
            unity_dir,
            libsignaletic_dir/'include',
            libsignaletic_dir/'vendor'/'tlsf'
        ),
        link_args: '-lm'
    )
)
