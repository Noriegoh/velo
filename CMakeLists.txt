cmake_minimum_required(VERSION 3.25)

project(Velo VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

include(cmake/Dependencies.cmake)

add_executable(velo
    src/main.cpp
    src/app/App.cpp
    src/doc/Compiler.cpp
    src/doc/Parser.cpp
    src/gpu/Context.cpp
    src/gpu/UiRenderer.cpp
    src/platform/Window.cpp
    src/text/Font.cpp
    src/text/GlyphAtlas.cpp
    src/text/Sdf.cpp
    src/ui/ButtonComponent.cpp
    src/ui/Node.cpp
    src/ui/RectComponent.cpp
    src/ui/Scene.cpp
    src/ui/ShaderComponent.cpp
    src/ui/TextComponent.cpp
)

target_include_directories(velo PRIVATE src)
target_link_libraries(velo PRIVATE SDL3::SDL3 slang-rhi harfbuzz freetype)
target_compile_definitions(velo PRIVATE SDL_MAIN_HANDLED)

if(WIN32)
    target_compile_definitions(velo PRIVATE NOMINMAX)
endif()

if(MSVC)
    target_compile_options(velo PRIVATE /W4 /permissive- /Zc:__cplusplus)
else()
    target_compile_options(velo PRIVATE -Wall -Wextra -Wpedantic)
endif()

set_property(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT velo)

enable_testing()

add_executable(velo_ui_tests
    tests/UiLayoutTests.cpp
    src/ui/Node.cpp
    src/ui/RectComponent.cpp
    src/ui/Scene.cpp
)
target_include_directories(velo_ui_tests PRIVATE src)

if(MSVC)
    target_compile_options(velo_ui_tests PRIVATE /W4 /permissive- /Zc:__cplusplus)
else()
    target_compile_options(velo_ui_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME velo_ui_tests COMMAND velo_ui_tests)

add_executable(velo_interaction_tests
    tests/InteractionTests.cpp
    src/ui/ButtonComponent.cpp
    src/ui/Node.cpp
    src/ui/RectComponent.cpp
    src/ui/Scene.cpp
)
target_include_directories(velo_interaction_tests PRIVATE src)

if(MSVC)
    target_compile_options(velo_interaction_tests PRIVATE /W4 /permissive- /Zc:__cplusplus)
else()
    target_compile_options(velo_interaction_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME velo_interaction_tests COMMAND velo_interaction_tests)

add_executable(velo_text_tests
    tests/TextPipelineTests.cpp
    src/text/Font.cpp
    src/text/GlyphAtlas.cpp
    src/text/Sdf.cpp
    src/ui/Node.cpp
    src/ui/Scene.cpp
    src/ui/TextComponent.cpp
)
target_include_directories(velo_text_tests PRIVATE src)
target_link_libraries(velo_text_tests PRIVATE harfbuzz freetype)
target_compile_definitions(
    velo_text_tests
    PRIVATE VELO_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets"
)

if(MSVC)
    target_compile_options(velo_text_tests PRIVATE /W4 /permissive- /Zc:__cplusplus)
else()
    target_compile_options(velo_text_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME velo_text_tests COMMAND velo_text_tests)

add_executable(velo_document_tests
    tests/DocumentTests.cpp
    src/doc/Compiler.cpp
    src/doc/Parser.cpp
    src/text/Font.cpp
    src/text/GlyphAtlas.cpp
    src/text/Sdf.cpp
    src/ui/ButtonComponent.cpp
    src/ui/Node.cpp
    src/ui/RectComponent.cpp
    src/ui/Scene.cpp
    src/ui/ShaderComponent.cpp
    src/ui/TextComponent.cpp
)
target_include_directories(velo_document_tests PRIVATE src)
target_link_libraries(velo_document_tests PRIVATE harfbuzz freetype)
target_compile_definitions(
    velo_document_tests
    PRIVATE VELO_ASSET_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets"
)

if(MSVC)
    target_compile_options(velo_document_tests PRIVATE /W4 /permissive- /Zc:__cplusplus)
else()
    target_compile_options(velo_document_tests PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_test(NAME velo_document_tests COMMAND velo_document_tests)
