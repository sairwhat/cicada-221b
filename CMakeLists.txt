cmake_minimum_required(VERSION 3.24)
project(cicada_221b LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(IMGUI_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/imgui")

add_executable(cicada_221b WIN32
        main.cpp

        src/app.cpp
        src/login_page.cpp
        src/register_page.cpp
        src/main_page.cpp
        src/post_page.cpp
        src/search_page.cpp
        src/section_pages.cpp
        src/case_search.cpp
        src/auth.cpp
        src/posts.cpp
        src/assets.cpp
        src/theme.cpp
        src/widgets.cpp
        src/globe.cpp

        ${IMGUI_DIR}/imgui.cpp
        ${IMGUI_DIR}/imgui_draw.cpp
        ${IMGUI_DIR}/imgui_tables.cpp
        ${IMGUI_DIR}/imgui_widgets.cpp
        ${IMGUI_DIR}/misc/cpp/imgui_stdlib.cpp
        ${IMGUI_DIR}/backends/imgui_impl_win32.cpp
        ${IMGUI_DIR}/backends/imgui_impl_dx11.cpp
)

target_include_directories(cicada_221b PRIVATE
        src
        ${IMGUI_DIR}
        ${IMGUI_DIR}/backends
        ${IMGUI_DIR}/misc/cpp
        third_party/json
        third_party/stb
)

target_compile_definitions(cicada_221b PRIVATE
        CICADA_PROJECT_ROOT="${CMAKE_CURRENT_SOURCE_DIR}"
        IMGUI_DEFINE_MATH_OPERATORS
        UNICODE
        _UNICODE
        NOMINMAX
        WIN32_LEAN_AND_MEAN
)

target_link_libraries(cicada_221b PRIVATE
        d3d11
        dxgi
        d3dcompiler
        dwmapi
        comdlg32
        shell32
)

if (MINGW)
    # Make the executable runnable outside of CLion's MinGW environment.
    get_filename_component(MINGW_BIN "${CMAKE_CXX_COMPILER}" DIRECTORY)
    add_custom_command(TARGET cicada_221b POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "${MINGW_BIN}/libstdc++-6.dll"
                    "${MINGW_BIN}/libgcc_s_seh-1.dll"
                    "${MINGW_BIN}/libwinpthread-1.dll"
                    "$<TARGET_FILE_DIR:cicada_221b>"
            COMMENT "Copying MinGW runtime DLLs")
endif()

include(CTest)
if (BUILD_TESTING)
    add_executable(case_search_tests tests/case_search_tests.cpp src/case_search.cpp)
    target_include_directories(case_search_tests PRIVATE src)
    add_test(NAME case_search COMMAND case_search_tests)
    if (MINGW)
        add_custom_command(TARGET case_search_tests POST_BUILD
                COMMAND ${CMAKE_COMMAND} -E copy_if_different
                        "${MINGW_BIN}/libstdc++-6.dll"
                        "${MINGW_BIN}/libgcc_s_seh-1.dll"
                        "${MINGW_BIN}/libwinpthread-1.dll"
                        "$<TARGET_FILE_DIR:case_search_tests>")
    endif()
endif()

if (MSVC)
    target_compile_options(cicada_221b PRIVATE /W4 /permissive-)
else()
    target_compile_options(cicada_221b PRIVATE -Wall -Wextra -Wno-unused-parameter)
endif()
