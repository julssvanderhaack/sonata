cmake_minimum_required(VERSION 3.20)
project(sonata VERSION 1.3.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()
# Local builds are tuned for the machine they run on; release zips must run on
# any x86-64 PC from the last ~15 years (x86-64-v2: SSE4.2, POPCNT).
option(SONATA_NATIVE "Optimise for this machine's CPU" ON)
if(SONATA_NATIVE)
  set(CMAKE_CXX_FLAGS_RELEASE "-O2 -march=native")
else()
  set(CMAKE_CXX_FLAGS_RELEASE "-O2 -march=x86-64-v2 -mtune=generic")
endif()

find_package(Qt6 REQUIRED COMPONENTS Widgets Network DBus Concurrent)
find_package(PkgConfig REQUIRED)
pkg_check_modules(FFMPEG REQUIRED IMPORTED_TARGET libavformat libavcodec libavutil libswresample)
pkg_check_modules(PIPEWIRE REQUIRED IMPORTED_TARGET libpipewire-0.3)
pkg_check_modules(TAGLIB REQUIRED IMPORTED_TARGET taglib>=2.0)

add_executable(sonata
  src/main.cpp
  src/ring.h
  src/scope.h
  src/eq.h src/eq.cpp
  src/spectrum.h src/spectrum.cpp
  src/engine.h src/engine.cpp
  src/meta.h src/meta.cpp
  src/lyrics.h src/lyrics.cpp
  src/tagedit.h src/tagedit.cpp
  src/lyricsview.h src/lyricsview.cpp
  src/playlist.h src/playlist.cpp
  src/library.h src/library.cpp
  src/libraryview.h src/libraryview.cpp
  src/eqpanel.h src/eqpanel.cpp
  src/mpris.h src/mpris.cpp
  src/theme.h src/theme.cpp
  src/themes.h src/themes.cpp
  src/settings.h src/settings.cpp
  src/settingsdialog.h src/settingsdialog.cpp
  src/winbuttons.h src/winbuttons.cpp
  src/widgets.h src/widgets.cpp
  src/mainwindow.h src/mainwindow.cpp
  data/sonata.qrc
)
target_link_libraries(sonata PRIVATE Qt6::Widgets Qt6::Network Qt6::DBus Qt6::Concurrent
  PkgConfig::FFMPEG PkgConfig::PIPEWIRE PkgConfig::TAGLIB)
target_compile_definitions(sonata PRIVATE SONATA_VERSION="${PROJECT_VERSION}")
# the loops that run all the time while playing: worth vectorising
set_source_files_properties(src/spectrum.cpp src/eq.cpp PROPERTIES COMPILE_OPTIONS "-O3")
target_link_options(sonata PRIVATE -Wl,--as-needed -Wl,-O1)

option(SONATA_TESTS "Build the tests" OFF)
if(SONATA_TESTS)
  enable_testing()
  find_package(Qt6 REQUIRED COMPONENTS Test)
  add_executable(sonata-tests tests/tests.cpp src/lyrics.h src/lyrics.cpp src/library.h src/library.cpp src/meta.cpp
    src/tagedit.h src/tagedit.cpp src/settings.cpp src/theme.cpp src/themes.cpp)
  target_include_directories(sonata-tests PRIVATE src)
  target_compile_definitions(sonata-tests PRIVATE SONATA_VERSION="${PROJECT_VERSION}")
  target_link_libraries(sonata-tests PRIVATE Qt6::Widgets Qt6::Network Qt6::Concurrent Qt6::Test
    PkgConfig::FFMPEG PkgConfig::TAGLIB)
  add_test(NAME sonata-tests COMMAND sonata-tests)
  set_tests_properties(sonata-tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
endif()

install(TARGETS sonata RUNTIME DESTINATION bin)
install(FILES data/sonata.desktop DESTINATION share/applications)
install(FILES data/sonata.svg DESTINATION share/icons/hicolor/scalable/apps)
install(FILES data/sonata.svg DESTINATION share/icons/hicolor/scalable/apps)
