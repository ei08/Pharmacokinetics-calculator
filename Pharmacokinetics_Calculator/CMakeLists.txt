cmake_minimum_required(VERSION 3.16)

project(Pharmacokinetics_Calculator VERSION 0.1 LANGUAGES CXX)

set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

set(PROJECT_SOURCES
    main.cpp
    mainwindow.cpp
    mainwindow.h
    pk_types.h
    pk_model.h      pk_model.cpp
    pk_report.h     pk_report.cpp
    pk_storage.h    pk_storage.cpp
)

if(${QT_VERSION_MAJOR} GREATER_EQUAL 6)
    qt_add_executable(Pharmacokinetics_Calculator ${PROJECT_SOURCES})
else()
    add_executable(Pharmacokinetics_Calculator ${PROJECT_SOURCES})
endif()

target_link_libraries(Pharmacokinetics_Calculator PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)

set_target_properties(Pharmacokinetics_Calculator PROPERTIES
    WIN32_EXECUTABLE TRUE
)
