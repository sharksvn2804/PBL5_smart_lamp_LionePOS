cmake_minimum_required(VERSION 3.16)

set(IDF_TARGET esp32c3)

set(RMAKER_ROOT
    "D:/semester_9/PBL5_materials/PBL5/esp-rainmaker"
)

if(NOT EXISTS "${RMAKER_ROOT}/components/esp_rainmaker/CMakeLists.txt")
    message(FATAL_ERROR
        "Khong tim thay ESP RainMaker tai: ${RMAKER_ROOT}"
    )
endif()

set(EXTRA_COMPONENT_DIRS
    "${RMAKER_ROOT}/components/esp_rainmaker"
)

set(PROJECT_VER "1.0.0")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)

project(pbl5_night_light)