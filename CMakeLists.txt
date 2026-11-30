cmake_minimum_required(VERSION 3.19)
project(city LANGUAGES CXX)

find_package(Qt6 6.5 REQUIRED COMPONENTS Core Widgets)

qt_standard_project_setup()

qt_add_executable(city
    WIN32 MACOSX_BUNDLE
    main.cpp
    mainwindow.cpp
    mainwindow.h
    mainwindow.ui
    batiment.h batiment.cpp
    maison.h maison.cpp
    usine.h usine.cpp
    parc.h parc.cpp
    ville.h ville.cpp
    simulation.h simulation.cpp
    carteville.h carteville.cpp
    fichebatiment.h fichebatiment.cpp
)

# ui_mainwindow.h (généré dans le dossier build) doit trouver carteville.h
target_include_directories(city PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

target_link_libraries(city
    PRIVATE
        Qt::Core
        Qt::Widgets
)

install(TARGETS city
    BUNDLE DESTINATION .
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

qt_generate_deploy_app_script(
    TARGET city
    OUTPUT_SCRIPT deploy_script
    NO_UNSUPPORTED_PLATFORM_ERROR
)
install(SCRIPT ${deploy_script})
