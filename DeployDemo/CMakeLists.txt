cmake_minimum_required(VERSION 3.16)

project(DeployDemo VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

# Модули подобраны под задачи приложения:
# Sql – проверка базы данных, Network – проверка защищённого соединения.
find_package(Qt6 6.3 REQUIRED COMPONENTS Core Gui Widgets Sql Network)

# Включает автоматическую обработку метаобъектов и форм.
qt_standard_project_setup()

qt_add_executable(DeployDemo
    main.cpp
    mainwindow.cpp
    mainwindow.h
)

target_link_libraries(DeployDemo PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Sql
    Qt6::Network
)
