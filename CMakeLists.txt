cmake_minimum_required(VERSION 3.22)

project(notick LANGUAGES CXX)

find_package(Qt6 6.8 REQUIRED COMPONENTS Concurrent Quick QuickControls2 QuickDialogs2)
qt_standard_project_setup(REQUIRES 6.8)

qt_add_executable(notick WIN32 src/main.cpp)
target_compile_features(notick PRIVATE cxx_std_20)
target_include_directories(notick PRIVATE src/workspace)
set_target_properties(notick PROPERTIES CXX_EXTENSIONS OFF)

set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(notick
    URI Notick
    SOURCES
        src/workspace/filesystem.cpp
        src/workspace/filesystem.h
        src/workspace/projecttree.cpp
        src/workspace/projecttree.h
        src/workspace/workspacecontroller.cpp
        src/workspace/workspacecontroller.h
    QML_FILES
        qml/ConfirmationDialog.qml
        qml/Main.qml
        qml/NameDialog.qml
        qml/Panel.qml
        qml/ProjectsPage.qml
        qml/ProjectTreePane.qml
        qml/Theme.qml
        qml/TreeRow.qml
        qml/WorkspaceDialogs.qml
        qml/WorkspacePage.qml
)

target_link_libraries(notick PRIVATE
    Qt6::Concurrent
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::QuickDialogs2
)
