cmake_minimum_required(VERSION 4.0)

project(oshi_linux_bar C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)

find_package(PkgConfig REQUIRED)

pkg_check_modules(GTK3 REQUIRED IMPORTED_TARGET gtk+-3.0)
pkg_check_modules(GIO REQUIRED IMPORTED_TARGET gio-2.0 gio-unix-2.0)

add_executable(oshi_linux_bar
        main.c
        model/launcher_model.c
        model/launcher_model.h
        view/launcher_view.c
        view/launcher_view.h
)

target_link_libraries(oshi_linux_bar PRIVATE
        PkgConfig::GTK3
        PkgConfig::GIO
)

file(COPY
        ${CMAKE_CURRENT_SOURCE_DIR}/ui
        ${CMAKE_CURRENT_SOURCE_DIR}/assets
        ${CMAKE_CURRENT_SOURCE_DIR}/style
        DESTINATION ${CMAKE_CURRENT_BINARY_DIR}
)