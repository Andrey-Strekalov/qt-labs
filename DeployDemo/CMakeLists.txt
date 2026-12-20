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

set_target_properties(DeployDemo PROPERTIES
    WIN32_EXECUTABLE ON        # оконное приложение без консоли в Windows
    MACOSX_BUNDLE ON
)

install(TARGETS DeployDemo
    BUNDLE DESTINATION .
    RUNTIME DESTINATION bin
)

# Сценарий развёртывания средствами Qt: выполняется при установке дерева.
qt_generate_deploy_app_script(
    TARGET DeployDemo
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})

# Упаковка средствами CMake (необязательная часть работы).
set(CPACK_PACKAGE_NAME "DeployDemo")
set(CPACK_PACKAGE_VENDOR "University")
set(CPACK_PACKAGE_VERSION_MAJOR ${PROJECT_VERSION_MAJOR})
set(CPACK_PACKAGE_VERSION_MINOR ${PROJECT_VERSION_MINOR})
set(CPACK_PACKAGE_VERSION_PATCH ${PROJECT_VERSION_PATCH})
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY "Учебное приложение для проверки дистрибутива")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/README.md")
if(WIN32)
    set(CPACK_GENERATOR "ZIP;NSIS")
else()
    set(CPACK_GENERATOR "TGZ;DEB")
endif()
include(CPack)
