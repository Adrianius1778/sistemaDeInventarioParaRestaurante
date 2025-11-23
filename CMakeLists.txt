cmake_minimum_required(VERSION 3.16)
project(InventoryEOQApp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql)

add_executable(InventoryEOQApp
    src/app_main.cpp
    src/Database.cpp
    src/Database.h
    src/LoginWindow.cpp
    src/LoginWindow.h
    src/MainWindow.cpp
    src/MainWindow.h
    src/ProductsDialog.cpp
    src/ProductsDialog.h
    src/SalesHistoryDialog.cpp
    src/SalesHistoryDialog.h
    src/PoliciesDialog.cpp
    src/PoliciesDialog.h
)

target_link_libraries(InventoryEOQApp PRIVATE Qt6::Widgets Qt6::Sql)
