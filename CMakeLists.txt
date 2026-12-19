cmake_minimum_required(VERSION 3.21)

project(MoonGate
    VERSION 0.1.0
    DESCRIPTION "Distribution-agnostic Linux welcome & maintenance app"
    HOMEPAGE_URL "https://github.com/ayberkcn8181/MoonGate"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# Qt 6.4 is the oldest supported version (Debian 12, Ubuntu 24.04).
find_package(Qt6 6.4 REQUIRED COMPONENTS Widgets LinguistTools)
# Qt Svg is needed at run time (SVG icons and theme assets). Linking it is optional
# but makes package managers and the AppImage tooling pull in the SVG plugins.
find_package(Qt6 QUIET COMPONENTS Svg)
qt_standard_project_setup()

include(GNUInstallDirs)

qt_add_executable(moongate
    src/main.cpp
    src/appinfo.h
    src/core/appcontext.h
    src/core/appcontext.cpp
    src/core/shell.h
    src/core/shell.cpp
    src/core/distro.h
    src/core/distro.cpp
    src/core/packagemanager.h
    src/core/packagemanager.cpp
    src/core/flatpak.h
    src/core/flatpak.cpp
    src/core/servicemanager.h
    src/core/servicemanager.cpp
    src/core/appcatalog.h
    src/core/appcatalog.cpp
    src/core/installer.h
    src/core/installer.cpp
    src/core/systeminfo.h
    src/core/systeminfo.cpp
    src/core/autostart.h
    src/core/autostart.cpp
    src/core/step.h
    src/ui/mainwindow.h
    src/ui/mainwindow.cpp
    src/ui/homepage.h
    src/ui/homepage.cpp
    src/ui/appspage.h
    src/ui/appspage.cpp
    src/ui/tweakspage.h
    src/ui/tweakspage.cpp
    src/ui/fixespage.h
    src/ui/fixespage.cpp
    src/ui/sysinfopage.h
    src/ui/sysinfopage.cpp
    src/ui/rundialog.h
    src/ui/rundialog.cpp
    src/ui/widgets.h
    src/ui/widgets.cpp
    src/ui/theme.h
    src/ui/theme.cpp
    src/ui/settingspage.h
    src/ui/settingspage.cpp
)

target_include_directories(moongate PRIVATE src)
target_compile_definitions(moongate PRIVATE
    MOONGATE_VERSION="${PROJECT_VERSION}"
    QT_NO_KEYWORDS
)
target_compile_options(moongate PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang>:-Wall -Wextra -Wpedantic>)
target_link_libraries(moongate PRIVATE Qt6::Widgets)
if(TARGET Qt6::Svg)
    target_link_libraries(moongate PRIVATE Qt6::Svg)
endif()

qt_add_resources(moongate "data"
    PREFIX "/"
    BASE resources
    FILES
        resources/apps.json
        resources/distros.json
        resources/icons/moongate.svg
        resources/icons/check.svg
        resources/icons/vista/back.svg
        resources/icons/vista/back-disabled.svg
        resources/icons/vista/forward.svg
        resources/icons/vista/forward-disabled.svg
)

qt_add_translations(moongate
    TS_FILES translations/moongate_tr.ts
    RESOURCE_PREFIX "/i18n"
)

install(TARGETS moongate RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES resources/moongate.desktop
        DESTINATION ${CMAKE_INSTALL_DATADIR}/applications)
install(FILES resources/icons/moongate.svg
        DESTINATION ${CMAKE_INSTALL_DATADIR}/icons/hicolor/scalable/apps)
install(FILES resources/io.github.ayberkcn8181.moongate.metainfo.xml
        DESTINATION ${CMAKE_INSTALL_DATADIR}/metainfo)

# ---------------------------------------------------------------- packaging --
# `cpack -G DEB` builds a Debian/Ubuntu package from an install to /usr.
set(CPACK_PACKAGE_NAME "moongate")
set(CPACK_PACKAGE_VENDOR "ayberkcn8181")
set(CPACK_PACKAGE_CONTACT "ayberkcn8181 <147531267+ayberkcn8181@users.noreply.github.com>")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Distribution-agnostic Linux welcome and maintenance app")
set(CPACK_PACKAGE_DESCRIPTION "Install popular applications (native packages or Flatpak), toggle system services, \
fix common problems and keep any Linux distribution up to date. Inspired by CachyOS Welcome.")
set(CPACK_PACKAGE_HOMEPAGE_URL "${PROJECT_HOMEPAGE_URL}")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
set(CPACK_PACKAGING_INSTALL_PREFIX "/usr")
set(CPACK_STRIP_FILES ON)
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
set(CPACK_DEBIAN_PACKAGE_SECTION "admin")
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
# The SVG plugins are a separate package since Debian 13; before that they ship in libqt6svg6.
set(CPACK_DEBIAN_PACKAGE_DEPENDS "qt6-svg-plugins | libqt6svg6, pkexec | policykit-1")
set(CPACK_DEBIAN_PACKAGE_RECOMMENDS "flatpak, qt6-wayland, network-manager")
include(CPack)
