# sensorfw built with Meson. Run from examples/meson:  meson setup build  and  meson compile -C build
project('sensorfw', 'c', version : '0.1.0',
        default_options : ['c_std=gnu17', 'warning_level=2', 'buildtype=debugoptimized'])

root = '../..'
warn = ['-Wshadow', '-Wconversion']
add_project_arguments(warn, language : 'c')

version_c = configure_file(
    input : root / 'lib/src/version.c.in',
    output : 'version.c',
    configuration : {'PROJECT_VERSION' : meson.project_version(), 'GIT_DESCRIBE' : 'no-git'})

sensor_inc = include_directories(root / 'lib/include')
filters_inc = include_directories(root / 'lib/filters/include')
platform_inc = include_directories(root / 'platform/include')
capacity = '-DRINGBUF_CAPACITY=16u'

sensor = static_library('sensor',
    [root / 'lib/src/ringbuf.c', root / 'lib/src/stats.c', version_c],
    include_directories : [sensor_inc], c_args : capacity)
filters = static_library('filters', root / 'lib/filters/src/median.c',
    include_directories : [sensor_inc, filters_inc], c_args : capacity)

extra = []
link = []
if meson.is_cross_build()
    platform_src = root / 'platform/arm-m4/platform_semihost.c'
    # The startup code is an object file of its own, because its vector table is not referenced by any
    # other object and an archive would not pull it in.
    startup = static_library('startup', root / 'platform/arm-m4/startup.c',
        c_args : '-fno-tree-loop-distribute-patterns')
    extra = [startup.extract_all_objects(recursive : false)]
    link = ['-T' + meson.current_source_dir() / root / 'platform/arm-m4/link.ld']
else
    platform_src = root / 'platform/host/platform_host.c'
endif
platform = static_library('platform', platform_src, include_directories : [platform_inc])

deps = {'include_directories' : [sensor_inc, filters_inc, platform_inc],
        'c_args' : capacity, 'link_args' : link,
        'link_with' : [filters, sensor, platform]}
demo = executable('sensor_demo', root / 'app/main.c', objects : extra, kwargs : deps)
unit = executable('test_sensor', root / 'test/test_sensor.c', objects : extra, kwargs : deps)
test('sensor_unit', unit)
test('sensor_demo_runs', demo, should_fail : false)
