add_library(Platform_WIN32 OBJECT)

set_target_properties(Platform_WIN32 PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS ON
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS ON
)

set(FREERTOS_SOURCE_DIR
    "${CMAKE_CURRENT_SOURCE_DIR}/../STM32/Middlewares/Third_Party/FreeRTOS/Source"
)

file(GLOB_RECURSE PLATFORM_WIN32_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
)

set(FREERTOS_WIN32_KERNEL_SOURCES
    "${FREERTOS_SOURCE_DIR}/croutine.c"
    "${FREERTOS_SOURCE_DIR}/event_groups.c"
    "${FREERTOS_SOURCE_DIR}/list.c"
    "${FREERTOS_SOURCE_DIR}/queue.c"
    "${FREERTOS_SOURCE_DIR}/stream_buffer.c"
    "${FREERTOS_SOURCE_DIR}/tasks.c"
    "${FREERTOS_SOURCE_DIR}/timers.c"
    "${FREERTOS_SOURCE_DIR}/portable/MemMang/heap_4.c"
)

target_sources(Platform_WIN32 PRIVATE
    ${PLATFORM_WIN32_SOURCES}
    ${FREERTOS_WIN32_KERNEL_SOURCES}
)

target_include_directories(Platform_WIN32 PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/MSVC-MingW"
    "${FREERTOS_SOURCE_DIR}/include"
)

target_link_libraries(Platform_WIN32 PUBLIC
    App
    user32
    gdi32
)
