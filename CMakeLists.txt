cmake_minimum_required(VERSION 3.23)

project(inputactions VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Choose Release or Debug" FORCE)
endif()
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -O2 -DQT_NO_DEBUG_OUTPUT")
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -Bsymbolic-functions -Wall -Wextra -Wpedantic -Wno-unused-parameter -Wno-missing-field-initializers -Wno-switch -Wl,--no-undefined")

find_package(ECM REQUIRED NO_MODULE)
set(CMAKE_MODULE_PATH ${CMAKE_MODULE_PATH} ${ECM_MODULE_PATH} ${ECM_KDE_MODULE_DIR})

include(KDEInstallDirs)
include(KDECMakeSettings)

find_package(Qt6 REQUIRED CONFIG COMPONENTS
    Widgets # for KWin
)
if(NOT TARGET InputActions::InputActions)
    find_package(InputActions CONFIG REQUIRED)
endif()
find_package(KWin REQUIRED COMPONENTS
    kwineffects
)

add_library(InputActionsKWinHost
    MODULE
        src/input/KWinInput.cpp
        src/input/KWinInputDevice.cpp
        src/Effect.cpp
        src/main.cpp
)
target_include_directories(InputActionsKWinHost
    PRIVATE
        src
)
target_link_libraries(InputActionsKWinHost
    PRIVATE
        InputActions::InputActions
        KWin::kwin
)

install(
    TARGETS InputActionsKWinHost
    DESTINATION ${KDE_INSTALL_PLUGINDIR}/kwin/effects/plugins
    COMPONENT kwin
)
