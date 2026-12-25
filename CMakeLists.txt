cmake_minimum_required(VERSION 3.16)
project(FactoryTree LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)

add_compile_options(-Wall -Wextra -Wpedantic)
find_package(Qt6 REQUIRED COMPONENTS Widgets Sql)
find_package(Threads REQUIRED)

set(HEADERS
    Exceptions.h
    Equipement.h
    Composites.h
    Feuilles.h
    Iterateurs.h
    Recherche.h
    Registre.h
    Journal.h
    Simulation.h
    BaseDeDonnee.h
    MainWindow.h
)

set(SOURCES
    Journal.cpp
    Simulation.cpp
    BaseDeDonnee.cpp
    MainWindow.cpp
    main.cpp
)

add_executable(factorytree ${SOURCES} ${HEADERS})
target_include_directories(factorytree PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(factorytree PRIVATE
    Qt6::Widgets
    Qt6::Sql
    Threads::Threads
)