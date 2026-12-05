find_program(NOTICK_MAKENSIS NAMES makensis REQUIRED)

if(NOT CMAKE_CONFIGURATION_TYPES AND NOT CMAKE_BUILD_TYPE STREQUAL "Release")
    message(FATAL_ERROR "Configure the Windows installer with CMAKE_BUILD_TYPE=Release.")
endif()
install(CODE [[
    if(NOT CMAKE_INSTALL_CONFIG_NAME STREQUAL "Release")
        message(FATAL_ERROR "Package the Release configuration.")
    endif()
]])

set(CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS_SKIP TRUE)
include(InstallRequiredSystemLibraries)
set(runtime_names "")
foreach(runtime IN LISTS CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS)
    get_filename_component(runtime_name "${runtime}" NAME)
    list(APPEND runtime_names "${runtime_name}")
endforeach()
foreach(required IN ITEMS msvcp140.dll msvcp140_1.dll vcruntime140.dll vcruntime140_1.dll)
    if(NOT required IN_LIST runtime_names)
        message(FATAL_ERROR "Missing ${required}. Install the Visual C++ x64 redistributable files with Visual Studio Build Tools.")
    endif()
endforeach()
install(FILES ${CMAKE_INSTALL_SYSTEM_RUNTIME_LIBS} DESTINATION "${CMAKE_INSTALL_BINDIR}")

qt_generate_deploy_qml_app_script(
    TARGET notick
    OUTPUT_SCRIPT notick_qt_deploy
    NO_COMPILER_RUNTIME
)
install(SCRIPT "${notick_qt_deploy}")

install(CODE [[
    foreach(plugin IN ITEMS qwindows.dll qsqlite.dll)
        file(GLOB_RECURSE deployed_plugin LIST_DIRECTORIES FALSE
            "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/${plugin}")
        if(NOT deployed_plugin)
            message(FATAL_ERROR "Qt deployment did not include ${plugin}.")
        endif()
    endforeach()
]])

set(qt_license_dir "${CMAKE_CURRENT_BINARY_DIR}/qt-licenses")
file(MAKE_DIRECTORY "${qt_license_dir}")
set(qt_license_source "https://raw.githubusercontent.com/qt/qtbase/v6.8.3/LICENSES")
fetch_verified_file("${qt_license_source}/GPL-3.0-only.txt" "${qt_license_dir}/GPL-3.0-only.txt"
    8ceb4b9ee5adedde47b31e975c1d90c73ad27b6b165a1dcd80c7c545eb65b903)
fetch_verified_file("${qt_license_source}/LGPL-3.0-only.txt" "${qt_license_dir}/LGPL-3.0-only.txt"
    da7eabb7bafdf7d3ae5e9f223aa5bdc1eece45ac569dc21b3b037520b4464768)
file(WRITE "${qt_license_dir}/Qt-Notice.txt"
    "This installer includes dynamically linked Qt ${Qt6_VERSION} libraries.\n"
    "Qt is available under the GNU LGPL version 3. See the included license texts.\n"
    "Source for this version: https://code.qt.io/cgit/qt/qt5.git/tag/?h=v${Qt6_VERSION}\n")
install(DIRECTORY "${qt_license_dir}/" DESTINATION licenses)

set(CPACK_GENERATOR NSIS)
set(CPACK_PACKAGE_NAME notick)
set(CPACK_PACKAGE_VENDOR aysommer)
set(CPACK_PACKAGE_INSTALL_DIRECTORY notick)
set(CPACK_PACKAGE_FILE_NAME "notick-${PROJECT_VERSION}-windows-x64")
set(CPACK_PACKAGE_EXECUTABLES notick notick)
set(CPACK_NSIS_EXECUTABLES_DIRECTORY "${CMAKE_INSTALL_BINDIR}")
set(CPACK_NSIS_INSTALL_ROOT "$PROGRAMFILES64")
set(CPACK_NSIS_ENABLE_UNINSTALL_BEFORE_INSTALL ON)
set(CPACK_NSIS_URL_INFO_ABOUT "https://github.com/aysommer/notick")
include(CPack)
