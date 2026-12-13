cmake_minimum_required(VERSION 3.22)

# Core language standards
set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE "Debug")
endif()

set(CMAKE_PROJECT_NAME GPSTimeLogger)
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

set(TARGET_PLATFORM "STM32" CACHE STRING "Target platform (STM32 or WIN32)")
set_property(CACHE TARGET_PLATFORM PROPERTY STRINGS STM32 WIN32)

project(${CMAKE_PROJECT_NAME} LANGUAGES C CXX)
message(STATUS "Project: ${CMAKE_PROJECT_NAME} | Platform: ${TARGET_PLATFORM} | Build type: ${CMAKE_BUILD_TYPE}")

if(TARGET_PLATFORM STREQUAL "STM32")
    enable_language(ASM)
endif()

add_executable(${CMAKE_PROJECT_NAME})

# Third-party libraries
add_subdirectory(External/u8g2-2.37.1)

# Shared application code
add_subdirectory(App)

if(TARGET_PLATFORM STREQUAL "STM32")
    # CubeMX generated sources, HAL, FreeRTOS, FatFs, USB_DEVICE
    add_subdirectory(Platform/STM32/cmake/stm32cubemx)
    # STM32 platform port / HAL adapters
    add_subdirectory(Platform/STM32/Port)

    target_include_directories(App PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/Platform/STM32/Middlewares/Third_Party/FreeRTOS/Source/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/Platform/STM32/Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F"
        "${CMAKE_CURRENT_SOURCE_DIR}/Platform/STM32/Core/Inc"
    )

    target_link_options(${CMAKE_PROJECT_NAME} PRIVATE
        "-Wl,-Map=${CMAKE_PROJECT_NAME}.map"
    )

    target_link_libraries(${CMAKE_PROJECT_NAME}
        stm32cubemx
        Platform_STM32
        App
    )
elseif(TARGET_PLATFORM STREQUAL "WIN32")
    add_subdirectory(Platform/WIN32)

    target_include_directories(App PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/Platform/STM32/Middlewares/Third_Party/FreeRTOS/Source/include"
        "${CMAKE_CURRENT_SOURCE_DIR}/Platform/WIN32/MSVC-MingW"
        "${CMAKE_CURRENT_SOURCE_DIR}/Platform/WIN32"
    )

    target_link_libraries(${CMAKE_PROJECT_NAME}
        Platform_WIN32
        App
        winmm
    )

    add_custom_command(TARGET ${CMAKE_PROJECT_NAME} POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/Platform/WIN32/data"
            "$<TARGET_FILE_DIR:${CMAKE_PROJECT_NAME}>/data"
        COMMENT "Copying WIN32 GPS simulation data"
    )
else()
    message(FATAL_ERROR "Unsupported TARGET_PLATFORM='${TARGET_PLATFORM}'. Expected STM32 or WIN32.")
endif()
