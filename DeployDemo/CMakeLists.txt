cmake_minimum_required(VERSION 3.16)

project(DeployDemo VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

# Модули подобраны под задачи приложения:
# Sql – проверка базы данных, Network – проверка защищённого соединения,
# Svg – значок в формате векторной графики.
find_package(Qt6 6.3 REQUIRED COMPONENTS Core Gui Widgets Sql Network Svg)

# Включает автоматическую обработку метаобъектов и форм.
qt_standard_project_setup()

qt_add_executable(DeployDemo
    main.cpp
    mainwindow.cpp
    mainwindow.h
    aboutdialog.ui
)

target_link_libraries(DeployDemo PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Sql
    Qt6::Network
    Qt6::Svg
)

# Ресурсы подключаются ЯВНОЙ командой: обработчик вызывается напрямую
# и файлы гарантированно попадают в исполняемый файл.
# Файл описания ресурсов в источники цели не добавляется, чтобы не
# получить двойную регистрацию одних и тех же путей.
qt_add_resources(DeployDemo "app_files"
    PREFIX "/"
    FILES
        icons/app.svg
        text/about.txt
)
