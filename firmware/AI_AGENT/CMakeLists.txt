cmake_minimum_required(VERSION 3.16)

set(EXTRA_COMPONENT_DIRS "middle" "hardware" "app" "third_paty")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(vietcast_ai_agent)

# Cho phep tat ca component include "config.h" tu thu muc main/ ma khong bi vong lap REQUIRES
idf_build_set_property(COMPILE_OPTIONS "-I${CMAKE_CURRENT_SOURCE_DIR}/main" APPEND)
