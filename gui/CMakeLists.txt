cmake_minimum_required(VERSION 3.16)
project(ByteSmithGUI LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Works with either Qt6 or Qt5, whichever is found first.
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

add_executable(ByteSmithGUI
    main.cpp
    MainWindow.h
    MainWindow.cpp
    SyntaxTreeView.h
    SyntaxTreeView.cpp
    TreeLayout.h
)

# The parser/scanner headers (ParserEngine.h, SyntaxTree.h, Parser.h, ...)
# live one directory up, at the repository root.
target_include_directories(ByteSmithGUI PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)

target_link_libraries(ByteSmithGUI PRIVATE Qt${QT_VERSION_MAJOR}::Widgets)

if(WIN32)
    # Build a windowed .exe (no console window) for the final deliverable.
    set_target_properties(ByteSmithGUI PROPERTIES WIN32_EXECUTABLE TRUE)
endif()
