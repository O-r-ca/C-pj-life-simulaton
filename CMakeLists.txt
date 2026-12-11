cmake_minimum_required(VERSION 3.20)
project(LifeSim LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/utf-8)  # 소스에 한글이 있다
endif()

# 의존 라이브러리는 zip으로 받는다. exFAT 드라이브에서는 git clone(소유자 검사)과
# 압축 해제 시 파일 시간 복원이 실패하기 때문이다.
include(FetchContent)

set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

FetchContent_Declare(glfw
    URL https://github.com/glfw/glfw/archive/refs/tags/3.4.zip
    DOWNLOAD_EXTRACT_TIMESTAMP FALSE)
FetchContent_Declare(imgui
    URL https://github.com/ocornut/imgui/archive/refs/tags/v1.91.5.zip
    DOWNLOAD_EXTRACT_TIMESTAMP FALSE)
FetchContent_Declare(implot
    URL https://github.com/epezent/implot/archive/refs/tags/v0.16.zip
    DOWNLOAD_EXTRACT_TIMESTAMP FALSE)
FetchContent_Declare(json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/json.tar.xz
    DOWNLOAD_EXTRACT_TIMESTAMP FALSE)
FetchContent_MakeAvailable(glfw imgui implot json)

find_package(OpenGL REQUIRED)

add_library(imgui STATIC
    ${imgui_SOURCE_DIR}/imgui.cpp
    ${imgui_SOURCE_DIR}/imgui_draw.cpp
    ${imgui_SOURCE_DIR}/imgui_tables.cpp
    ${imgui_SOURCE_DIR}/imgui_widgets.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_glfw.cpp
    ${imgui_SOURCE_DIR}/backends/imgui_impl_opengl3.cpp)
target_include_directories(imgui PUBLIC ${imgui_SOURCE_DIR} ${imgui_SOURCE_DIR}/backends)
target_link_libraries(imgui PUBLIC glfw OpenGL::GL)

add_library(implot STATIC
    ${implot_SOURCE_DIR}/implot.cpp
    ${implot_SOURCE_DIR}/implot_items.cpp)
target_include_directories(implot PUBLIC ${implot_SOURCE_DIR})
target_link_libraries(implot PUBLIC imgui)

# 엔진: 화면 의존 없음
add_library(engine STATIC
    engine/Expr.cpp
    engine/SimEngine.cpp
    engine/Worlds.cpp)
target_include_directories(engine PUBLIC engine)
target_link_libraries(engine PRIVATE nlohmann_json::nlohmann_json)
# JSON은 실행할 때 프로젝트 폴더에서 바로 읽는다. 고치면 재빌드 없이 반영된다.
target_compile_definitions(engine PUBLIC LIFESIM_DATA_DIR="${CMAKE_SOURCE_DIR}")

add_executable(lifesim
    ui/imgui/main.cpp
    ui/imgui/App.cpp
    ui/imgui/StartScreen.cpp
    ui/imgui/TopBar.cpp
    ui/imgui/LifeScreen.cpp
    ui/imgui/CompareScreen.cpp
    ui/imgui/DevTools.cpp
    ui/imgui/Theme.cpp
    ui/imgui/Widgets.cpp)
target_link_libraries(lifesim PRIVATE engine imgui implot)

enable_testing()
add_executable(sim_engine_test tests/sim_engine_test.cpp)
target_link_libraries(sim_engine_test PRIVATE engine)
add_test(NAME sim_engine_test COMMAND sim_engine_test)

# 수치 조율용 도구 (테스트 아님)
add_executable(balance_report tests/balance_report.cpp)
target_link_libraries(balance_report PRIVATE engine)
