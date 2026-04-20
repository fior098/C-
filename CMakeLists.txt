cmake_minimum_required(VERSION 3.16)
project(test_task)

find_package(Qt6 REQUIRED COMPONENTS Core Widgets)

qt_standard_project_setup()

qt_add_executable(test_task
    main.cpp
    mainwindow.cpp
    mainwindow.h
    fileworker.cpp
    fileworker.h
)

target_link_libraries(test_task Qt6::Core Qt6::Widgets)
