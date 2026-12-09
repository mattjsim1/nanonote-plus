cmake_minimum_required(VERSION 3.17)
project(nanonote-plus
    VERSION 1.5.0
    DESCRIPTION "Minimalist note taking application, with tabs"
    HOMEPAGE_URL "https://github.com/mattjsim1/nanonote-plus"
)
include(CTest)

# Nanonote+ is a fork of Nanonote by Aurélien Gâteau (https://github.com/agateau/nanonote)
set(AUTHOR_NAME "mattjsim1")
set(AUTHOR_EMAIL "")
set(ORGANIZATION_NAME "mattjsim1")
set(INVERSE_ORGANIZATION_NAME "io.github.mattjsim1")

set(APP_HUMAN_NAME "Nanonote+")

set(APP_NAME ${PROJECT_NAME})
# Identifies the app to the desktop: menu entry, icon, window matching, app stores
set(APP_ID "${INVERSE_ORGANIZATION_NAME}.nanonote_plus")
set(APPLIB_NAME ${PROJECT_NAME}lib)

list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cmake)

# Dependencies
find_package(Qt6 6.2 CONFIG REQUIRED Core Widgets Test LinguistTools)
find_package(ECM REQUIRED NO_MODULE)
list(APPEND CMAKE_MODULE_PATH ${ECM_MODULE_PATH})

# Installation directories
include(GNUInstallDirs)
set(DATA_INSTALL_DIR "${CMAKE_INSTALL_DATADIR}/${APP_NAME}")
set(BIN_INSTALL_DIR "bin")
set(BIN_TO_DATA_DIR "../${DATA_INSTALL_DIR}")

# Build flags
if (CMAKE_COMPILER_IS_GNUCXX OR CMAKE_COMPILER_IS_CLANGXX)
    add_compile_options(-Wall -Woverloaded-virtual)
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_INSTALL_RPATH_USE_LINK_PATH ON)

# Source dirs
add_subdirectory(third-party)
add_subdirectory(src)
if (BUILD_TESTING)
    enable_testing() # must come *before* adding tests directory
    add_subdirectory(tests)
endif()
add_subdirectory(packaging)
