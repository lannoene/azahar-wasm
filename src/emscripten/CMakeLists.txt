add_library(emscripten STATIC
    interface.cpp
    interface.h
)

create_target_directory_groups(emscripten)

if (ENABLE_WEB_SERVICE)
    target_link_libraries(emscripten PRIVATE web_service)
endif()

target_link_libraries(emscripten PRIVATE citra_common citra_sdl)

if (CITRA_USE_PRECOMPILED_HEADERS)
    target_precompile_headers(emscripten PRIVATE precompiled_headers.h)
endif()
