cmake_minimum_required(VERSION 3.5)

set(EXTRA_COMPONENT_DIRS $ENV{IDF_PATH}/components)
set(PROJECT_VER $ENV{BUILD_VERSION})

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(v-monitor)
