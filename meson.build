project('appwindows', ['cpp'],
        license: 'BSD 3-Clause License',
        meson_version: '>=0.56.0',
        default_options: [
            'cpp_std=c++17',
            'buildtype=release',
            'default_library=shared',
            'b_ndebug=if-release',
        ]
)

if host_machine.system() == 'darwin'
    add_languages('objcpp', required: true)
    add_project_arguments('-std=c++17', language: 'objcpp')
endif

pybind11_dep = dependency('pybind11', required: true)
python_dep = dependency('python3', required: true)

py3 = import('python').find_installation('python3', pure: false)
python_install_dir = py3.get_install_dir()

appwindows_inc = include_directories(
    'src/',
    'src/core'
)
geometry_inc = include_directories('src/core/geometry')
exceptions_inc = include_directories('src/core/exceptions')

appwindows_sources = files(
    'src/appwindows.cc',
    'src/core/bind.cc',
    'src/core/platform.cc',
    'src/core/app.h',
    'src/core/base_window.cc',
    'src/core/base_monitors.cc',
    'src/core/geometry/absolute/point.cc',
    'src/core/geometry/absolute/size.cc',
    'src/core/geometry/relative/point.cc',
    'src/core/geometry/relative/size.cc',
    'src/core/geometry/bind_geometry.cc',
    'src/core/exceptions/bind_exceptions.cc',
    'src/triggers/process.cc',
    'src/triggers/handlers.cc',
    'src/triggers/bind_triggers.cc'
)

platform_deps = []
platform_args = []
platform_link_args = []

if host_machine.system() == 'windows'
    appwindows_sources += files(
        'src/windows/window.getters.cc',
        'src/windows/window.setters.cc',
        'src/windows/desktops.cc',
        'src/windows/monitors.cc',
        'src/windows/finder.cc',
        'src/windows/app.cc'
    )
    platform_args = ['-DWINDOWS_USED=1', '-DNOMINMAX']
    cpp = meson.get_compiler('cpp')
    platform_deps += [cpp.find_library('user32'), cpp.find_library('gdi32'),
                      cpp.find_library('ole32'), cpp.find_library('uuid'),
                      cpp.find_library('advapi32'), cpp.find_library('dwmapi')]

elif host_machine.system() == 'linux'
    x11_dep = dependency('x11', required: false)
    xrandr_dep = dependency('xrandr', version: '>=1.5', required: false)
    is_x11 = x11_dep.found()
    if is_x11
        appwindows_sources += files(
            'src/x_server/window.getters.cc',
            'src/x_server/window.setters.cc',
            'src/x_server/desktops.cc',
            'src/x_server/monitors.cc',
            'src/x_server/finder.cc',
            'src/posix/app.cc'
        )
        appwindows_inc = [appwindows_inc, include_directories('src/x_server')]
        platform_deps += [x11_dep]
        if xrandr_dep.found()
            platform_deps += [xrandr_dep]
            platform_args += ['-DHAVE_XRANDR=1']
        endif
        platform_args += ['-DX_SERVER_USED=1']
    else
        error('For succsesful compile need x11 library')
    endif

elif host_machine.system() == 'darwin'
    appwindows_sources += files(
        'src/macos/window.setters.mm',
        'src/macos/window.getters.mm',
        'src/macos/desktops.mm',
        'src/macos/monitors.mm',
        'src/macos/finder.mm',
        'src/posix/app.cc'
    )
    appwindows_inc = [appwindows_inc, include_directories('src/macos')]
    platform_args += ['-DMACOS_USED=1']
    platform_link_args += [
        '-framework', 'Foundation',
        '-framework', 'AppKit',
        '-framework', 'ApplicationServices',
        '-framework', 'Accessibility',
        '-weak_framework', 'ScreenCaptureKit'
    ]

else
    error('Unsupported platform: ' + host_machine.system())
endif

appwindows_mod = py3.extension_module('appwindows',
                                      sources: appwindows_sources,
                                      dependencies: [pybind11_dep, python_dep] + platform_deps,
                                      include_directories: [appwindows_inc, exceptions_inc, geometry_inc],
                                      install: true,
                                      cpp_args: platform_args,
                                      objcpp_args: host_machine.system() == 'darwin' ? ['-DMACOS_USED=1', '-fobjc-arc'] : [],
                                      link_args: platform_link_args,
                                      subdir: 'appwindows')

install_subdir('lib',
               install_dir: python_install_dir / 'appwindows',
               strip_directory: true
)
