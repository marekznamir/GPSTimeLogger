add_library(App STATIC)

set_target_properties(App PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED ON
    C_EXTENSIONS ON
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    CXX_EXTENSIONS ON
)

file(GLOB_RECURSE APP_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp"
)

target_sources(App PRIVATE
    ${APP_SOURCES}
)

target_include_directories(App PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
)

target_link_libraries(App PUBLIC
    u8g2
)

target_compile_options(App PRIVATE
    -Wall
    -Wextra
    $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti -fno-exceptions -fno-threadsafe-statics>
)
