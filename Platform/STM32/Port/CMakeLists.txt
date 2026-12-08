add_library(Platform_STM32 OBJECT)

set_target_properties(Platform_STM32 PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS ON
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS ON
)

file(GLOB_RECURSE PLATFORM_STM32_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
)

target_sources(Platform_STM32 PRIVATE
    ${PLATFORM_STM32_SOURCES}
)

target_include_directories(Platform_STM32 PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
)

target_link_libraries(Platform_STM32 PUBLIC
    stm32cubemx
    App
)
