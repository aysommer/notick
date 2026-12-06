cmake_minimum_required(VERSION 3.22)

project(notick LANGUAGES C CXX)

find_package(Qt6 6.8 REQUIRED COMPONENTS Concurrent LinguistTools Quick QuickControls2 QuickDialogs2 Sql)
qt_standard_project_setup(REQUIRES 6.8)

include(FetchContent)

function(add_markdown_parser)
    if(POLICY CMP0135)
        cmake_policy(SET CMP0135 NEW)
    endif()
    set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
    set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
    set(CMAKE_AUTOMOC OFF)
    set(CMAKE_AUTOUIC OFF)
    set(CMARK_TESTS OFF)
    set(CMARK_SHARED OFF)
    set(CMARK_STATIC ON)
    FetchContent_Declare(cmark_gfm
        URL https://codeload.github.com/github/cmark-gfm/tar.gz/587a12bb54d95ac37241377e6ddc93ea0e45439b
        URL_HASH SHA256=9214b42f13a471fc2984e9806c37bf0f42a13027854ab19103bd6d8085eb3416
    )
    FetchContent_MakeAvailable(cmark_gfm)
    set_target_properties(cmark-gfm PROPERTIES EXCLUDE_FROM_ALL TRUE)

    add_library(notick_markdown_parser INTERFACE)
    target_include_directories(notick_markdown_parser SYSTEM INTERFACE
        ${cmark_gfm_SOURCE_DIR}/src
        ${cmark_gfm_SOURCE_DIR}/extensions
        ${cmark_gfm_BINARY_DIR}/src
    )
    target_compile_definitions(notick_markdown_parser INTERFACE
        CMARK_GFM_STATIC_DEFINE
        CMARK_GFM_EXTENSIONS_STATIC_DEFINE
    )
    target_link_libraries(notick_markdown_parser INTERFACE
        libcmark-gfm-extensions_static
        libcmark-gfm_static
    )
endfunction()
add_markdown_parser()

qt_add_executable(notick WIN32 src/main.cpp src/app/appsettings.cpp src/app/appsettings.h)
target_compile_features(notick PRIVATE cxx_std_20)
target_include_directories(notick PRIVATE src/app src/workspace src/editor src/search)
set_target_properties(notick PROPERTIES CXX_EXTENSIONS OFF)

set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(notick
    URI Notick
    SOURCES
        src/editor/motionsettings.cpp
        src/editor/motionsettings.h
        src/search/embedding.cpp
        src/search/embedding.h
        src/search/searchworker.cpp
        src/search/searchworker.h
        src/search/searchcontroller.cpp
        src/search/searchcontroller.h
        src/editor/documentfile.cpp
        src/editor/documentfile.h
        src/editor/markdown.cpp
        src/editor/markdown.h
        src/editor/markdownpreview.cpp
        src/editor/markdownpreview.h
        src/editor/markdownsyntax.h
        src/editor/visualmarkdown.cpp
        src/editor/visualmarkdown.h
        src/editor/sourcehighlighter.cpp
        src/editor/sourcehighlighter.h
        src/workspace/workspaceeditor.cpp
        src/workspace/filesystem.cpp
        src/workspace/filesystem.h
        src/workspace/projecttree.cpp
        src/workspace/projecttree.h
        src/workspace/workspacecontroller.cpp
        src/workspace/workspacecontroller.h
    QML_FILES
        qml/ActionButton.qml
        qml/ActionMenu.qml
        qml/InputField.qml
        qml/ConfirmationDialog.qml
        qml/DialogSurface.qml
        qml/GlassSurface.qml
        qml/DocumentDialogs.qml
        qml/Main.qml
        qml/NameDialog.qml
        qml/Panel.qml
        qml/ProjectsPage.qml
        qml/ProjectTreePane.qml
        qml/ReadEditor.qml
        qml/SearchDialog.qml
        qml/SettingsDialog.qml
        qml/SourceEditor.qml
        qml/Theme.qml
        qml/ToolbarIcon.qml
        qml/TreeRow.qml
        qml/VisualBlockDialog.qml
        qml/VisualBlockMenu.qml
        qml/VisualEditor.qml
        qml/VisualLinkDialog.qml
        qml/VisualTextInput.qml
        qml/WorkspaceDialogs.qml
        qml/WorkspacePage.qml
        qml/WorkspaceToolbar.qml
)

target_link_libraries(notick PRIVATE
    notick_markdown_parser
    Qt6::Concurrent
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::QuickDialogs2
)

qt_add_translations(notick TS_FILES translations/notick_ru_RU.ts QM_FILES_OUTPUT_VARIABLE notick_qm_files)
qt_add_resources(notick "translations" FILES ${notick_qm_files} PREFIX "/i18n" BASE "${CMAKE_CURRENT_SOURCE_DIR}/translations")

include(cmake/SearchDependencies.cmake)
add_search_dependencies()
