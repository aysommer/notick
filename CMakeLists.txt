cmake_minimum_required(VERSION 3.22)

project(notick LANGUAGES CXX)

find_package(Qt6 6.8 REQUIRED COMPONENTS Quick QuickControls2)
qt_standard_project_setup(REQUIRES 6.8)

qt_add_executable(notick WIN32 src/main.cpp)
target_compile_features(notick PRIVATE cxx_std_20)
set_target_properties(notick PROPERTIES CXX_EXTENSIONS OFF)

set_source_files_properties(qml/Theme.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(notick
    URI Notick
    QML_FILES
        qml/Main.qml
        qml/Panel.qml
        qml/Theme.qml
)

target_link_libraries(notick PRIVATE Qt6::Quick Qt6::QuickControls2)
