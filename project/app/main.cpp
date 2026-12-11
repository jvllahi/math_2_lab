#include "WireRenderer.hpp"

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_opengl.h>
#include "imgui.h"
#include "imgui_impl_opengl3.h"
#include "imgui_impl_sdl3.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>

namespace {
using namespace cube_project;

struct VideoSession {
    VideoSession() {
        if (!SDL_Init(SDL_INIT_VIDEO)) {
            throw std::runtime_error(SDL_GetError());
        }
    }
    ~VideoSession() { SDL_Quit(); }
};

struct GuiSession {
    bool platformReady = false;
    bool rendererReady = false;

    GuiSession() { ImGui::CreateContext(); }
    ~GuiSession() {
        if (rendererReady) ImGui_ImplOpenGL3_Shutdown();
        if (platformReady) ImGui_ImplSDL3_Shutdown();
        ImGui::DestroyContext();
    }

    void init(SDL_Window* window, SDL_GLContext context) {
        ImGui::GetIO().IniFilename = nullptr;
        ImGui::StyleColorsDark();
        platformReady = ImGui_ImplSDL3_InitForOpenGL(window, context);
        rendererReady = platformReady && ImGui_ImplOpenGL3_Init("#version 330 core");
        if (!rendererReady) {
            throw std::runtime_error("Could not initialize the viewer controls.");
        }
    }
};

void showVec4(const char* label, const Vec4& value) {
    ImGui::TextUnformatted(label);
    ImGui::Text("(%.3f, %.3f, %.3f, %.3f)", value[0], value[1], value[2], value[3]);
}

void showVertex(const VertexStages& vertex) {
    showVec4("Local", vertex.local);
    showVec4("World", vertex.world);
    showVec4("View", vertex.view);
    showVec4("Clip", vertex.clip);
    ImGui::TextUnformatted("Normalized device coordinates");
    if (vertex.ndc) {
        const auto& ndc = *vertex.ndc;
        ImGui::Text("(%.3f, %.3f, %.3f)", ndc[0], ndc[1], ndc[2]);
    } else {
        ImGui::TextUnformatted("Undefined");
    }
}

bool editOrbitSettings(OrbitSettings& settings, int& spinAxisIndex) {
    if (!ImGui::CollapsingHeader("Orbit settings")) {
        return false;
    }

    constexpr double minRadius = 0.0, maxRadius = 4.0;
    constexpr double minPeriod = 0.5, maxPeriod = 20.0;
    constexpr auto clampInput = ImGuiSliderFlags_AlwaysClamp;
    bool changed = ImGui::SliderScalar("Radius", ImGuiDataType_Double, &settings.radius,
                                      &minRadius, &maxRadius, "%.2f", clampInput);
    changed |= ImGui::SliderScalar("Orbit period", ImGuiDataType_Double, &settings.orbitPeriod,
                                   &minPeriod, &maxPeriod, "%.2f s", clampInput);
    changed |= ImGui::SliderScalar("Spin period", ImGuiDataType_Double, &settings.spinPeriod,
                                   &minPeriod, &maxPeriod, "%.2f s", clampInput);

    const char* axisLabels[] = {"Default (1, 2, 1)", "X axis", "Y axis", "Z axis"};
    if (ImGui::Combo("Spin axis", &spinAxisIndex, axisLabels, IM_ARRAYSIZE(axisLabels))) {
        settings.spinAxis = OrbitSettings{}.spinAxis;
        if (spinAxisIndex > 0) {
            settings.spinAxis = Vec3{};
            settings.spinAxis[static_cast<std::size_t>(spinAxisIndex - 1)] = 1;
        }
        changed = true;
    }

    if (ImGui::Button("Reset orbit settings")) {
        settings = OrbitSettings{};
        spinAxisIndex = 0;
        return true;
    }
    return changed;
}

void runViewer(SDL_Window* window, SDL_GLContext context) {
    GuiSession gui;
    gui.init(window, context);
    WireRenderer renderer;

    const WireMesh mesh = makeCube();
    OrbitSettings orbitSettings;
    int spinAxisIndex = 0;
    const auto makeMotion = makeOrbitMotion;
    Motion motion = makeMotion(orbitSettings);
    Camera camera;
    float fovDegrees = static_cast<float>(camera.verticalFovRadians * 180 / Pi);
    int selectedVertex = 0;
    bool playing = true;
    double seconds = 0;
    auto last = std::chrono::steady_clock::now();
    const SDL_WindowID windowId = SDL_GetWindowID(window);

    for (;;) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL3_ProcessEvent(&event);
            if (event.type == SDL_EVENT_QUIT || (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED
                && event.window.windowID == windowId)) {
                return;
            }
        }

        const auto now = std::chrono::steady_clock::now();
        if (playing) {
            seconds += std::chrono::duration<double>(now - last).count();
        }
        last = now;

        int width = 0, height = 0;
        if (!SDL_GetWindowSizeInPixels(window, &width, &height) || width < 2 || height < 1 ||
            (SDL_GetWindowFlags(window) & SDL_WINDOW_MINIMIZED)) {
            SDL_Delay(16);
            continue;
        }

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();
        const ImVec2 display = ImGui::GetIO().DisplaySize;
        const float panelWidth = std::min(300.0f, display.x * 0.48f);
        const int viewWidth = std::clamp(
            static_cast<int>(width - panelWidth * ImGui::GetIO().DisplayFramebufferScale.x),
            1, width);
        const double aspect = static_cast<double>(height) / viewWidth;
        ImGui::SetNextWindowPos({display.x - panelWidth, 0});
        ImGui::SetNextWindowSize({panelWidth, display.y});
        ImGui::Begin("Cube pipeline", nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoResize |
                     ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings);

        if (ImGui::Button(playing ? "Pause" : "Play")) playing = !playing;
        ImGui::SameLine();
        if (ImGui::Button("Reset time")) seconds = 0;
        ImGui::Text("Time: %.2f s", seconds);
        ImGui::Text("Viewport: %d x %d pixels", viewWidth, height);
        ImGui::Text("Aspect (H/W): %.3f", aspect);
        ImGui::SliderFloat("Vertical FOV", &fovDegrees, 30, 75, "%.0f deg");
        camera.verticalFovRadians = fovDegrees * Pi / 180;
        if (editOrbitSettings(orbitSettings, spinAxisIndex)) {
            motion = makeMotion(orbitSettings);
        }

        std::vector<VertexStages> frame;
        std::string error;
        try {
            frame = buildFrame(mesh, motion, camera, seconds, aspect);
        } catch (const std::exception& exception) {
            error = exception.what();
        }

        ImGui::SeparatorText("Vertex inspector");
        if (!error.empty()) {
            ImGui::TextWrapped("%s", error.c_str());
        } else if (frame.empty()) {
            ImGui::TextUnformatted("The mesh has no vertices.");
        } else if (playing) {
            ImGui::TextUnformatted("Pause to inspect a vertex.");
        } else {
            ImGui::SliderInt("Vertex", &selectedVertex, 0, static_cast<int>(frame.size()) - 1);
            showVertex(frame.at(static_cast<std::size_t>(selectedVertex)));
        }

        ImGui::End();
        ImGui::Render();

        glDisable(GL_SCISSOR_TEST);
        glDisable(GL_DEPTH_TEST);
        glClearColor(0.06f, 0.08f, 0.11f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        glViewport(0, 0, viewWidth, height);
        if (!frame.empty()) renderer.draw(mesh, frame);
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        if (!SDL_GL_SwapWindow(window)) {
            throw std::runtime_error(SDL_GetError());
        }
    }
}

} // namespace

int main(int, char**) {
    try {
        VideoSession video;
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

        std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window{
            SDL_CreateWindow("Mathematics II - Orbiting Cube", 1040, 640,
                             SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY),
            SDL_DestroyWindow
        };
        if (!window) throw std::runtime_error(SDL_GetError());
        SDL_SetWindowMinimumSize(window.get(), 680, 440);
        using Context = std::remove_pointer_t<SDL_GLContext>;
        std::unique_ptr<Context, decltype(&SDL_GL_DestroyContext)> context{
            SDL_GL_CreateContext(window.get()), SDL_GL_DestroyContext
        };
        if (!context || !SDL_GL_MakeCurrent(window.get(), context.get())) {
            throw std::runtime_error(SDL_GetError());
        }
        SDL_GL_SetSwapInterval(1);
        runViewer(window.get(), context.get());
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "Cube viewer: %s\n", error.what());
        return 1;
    }
}
