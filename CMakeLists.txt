cmake_minimum_required(VERSION 4.3)
project(tap_tempo C)

set(CMAKE_C_STANDARD 11)

add_executable(tap_tempo src/main.c
)

target_sources(tap_tempo
        PRIVATE
        drivers/src/button.c
        drivers/src/ssd1306.c
        utils/src/timer.c
        utils/src/cqueue.c
        utils/src/text_renderer.c
        src/tap_tempo.c
        src/tap_tempo_indicator.c
        src/tap_tempo_display.c
        src/tap_tempo_input.c
)

include(FetchContent)

FetchContent_Declare(
        f401_re_hal
        GIT_REPOSITORY https://github.com/tom-lyden/f401_re_hal.git
        GIT_TAG v0.1.3
)

FetchContent_MakeAvailable(f401_re_hal)

target_link_libraries(tap_tempo
        f401_re_hal
)

target_include_directories(tap_tempo
        PRIVATE
        drivers/include
        utils/include
        include
)
