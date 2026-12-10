cmake_minimum_required(VERSION 3.13)

project(u8g2 LANGUAGES C)

file(GLOB U8G2_SRCS CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_LIST_DIR}/csrc/*.c"
)

add_library(u8g2 STATIC ${U8G2_SRCS})

target_include_directories(u8g2 PUBLIC
    "${CMAKE_CURRENT_LIST_DIR}/csrc"
)
