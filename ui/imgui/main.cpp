#include <GLFW/glfw3.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include <implot.h>

#include <fstream>
#include <iterator>
#include <string>

#include "App.h"
#include "DevTools.h"
#include "Screens.h"
#include "Theme.h"

namespace {

std::string readFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

void applyDevArgs(App& app, const DevArgs& dev) {
    for (int i = 0; i < static_cast<int>(app.worldList.size()); ++i) {
        if (app.worldList[i].key == dev.worldA) app.startChoice[0] = i;
        if (app.worldList[i].key == dev.worldB) app.startChoice[1] = i;
    }
    if (!dev.any || dev.screen == "start") return;
    app.start(dev.name, dev.seed);
    for (int p : dev.picks) app.choose(p);
    if (dev.screen == "compare") app.screen = Screen::Compare;
}

void drawFrame(App& app) {
    const ImGuiViewport* vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(vp->WorkPos);
    ImGui::SetNextWindowSize(vp->WorkSize);
    ImGui::Begin("root", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                     ImGuiWindowFlags_NoBringToFrontOnFocus);
    if (app.screen == Screen::Start) {
        drawStartScreen(app);
    } else {
        drawTopBar(app);
        if (app.screen == Screen::Life)
            drawLifeScreen(app);
        else
            drawCompareScreen(app);
    }
    ImGui::End();
}

}  // namespace

int main(int argc, char** argv) {
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
    GLFWwindow* window = glfwCreateWindow(1280, 820, "N년 후 한국: 인생 시뮬레이션", nullptr, nullptr);
    if (!window) {
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImPlot::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    theme::loadFonts(io, readFile(storyPath()) + readFile(scenarioPath()));  // 스토리에 나오는 글자도 폰트에 넣는다
    theme::apply();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 130");

    App app;
    const DevArgs dev = parseDevArgs(argc, argv);
    applyDevArgs(app, dev);

    int frame = 0;
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        drawFrame(app);
        ImGui::Render();

        int w, h;
        glfwGetFramebufferSize(window, &w, &h);
        glViewport(0, 0, w, h);
        const ImVec4 bg = ImGui::ColorConvertU32ToFloat4(theme::Bg);
        glClearColor(bg.x, bg.y, bg.z, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        // 레이아웃과 자동 스크롤이 자리 잡을 때까지 몇 프레임 기다렸다가 찍는다
        if (!dev.shot.empty() && ++frame == 5) {
            saveFramebufferBmp(dev.shot, w, h);
            glfwSetWindowShouldClose(window, 1);
        }
        glfwSwapBuffers(window);
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImPlot::DestroyContext();
    ImGui::DestroyContext();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
