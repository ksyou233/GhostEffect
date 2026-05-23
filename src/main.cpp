#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#ifdef _WIN32
#include <windows.h>
#endif
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "shader.h"
#include "model.h"
#include <filesystem>
#include <vector>

// ImGui
#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"

#ifdef _WIN32
// Helper: print UTF-8 string to Windows console using wide APIs
static void printUtf8(const std::string &s, bool err=false) {
    HANDLE h = GetStdHandle(err ? STD_ERROR_HANDLE : STD_OUTPUT_HANDLE);
    if (h && h != INVALID_HANDLE_VALUE) {
        int wlen = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, NULL, 0);
        if (wlen > 0) {
            std::wstring w;
            w.resize(wlen);
            MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, &w[0], wlen);
            DWORD written = 0;
            // write without the terminating null
            WriteConsoleW(h, w.c_str(), (DWORD)wlen - 1, &written, NULL);
            // ensure newline if original string didn't include one
            if (!s.empty() && s.back() != '\n') {
                WriteConsoleW(h, L"\r\n", 2, &written, NULL);
            }
            return;
        }
    }
    if (err) std::cerr << s << std::endl; else std::cout << s << std::endl;
}
#endif

static void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

int main() {
    // 在 Windows 控制台启用 UTF-8 输出，以便中文不会乱码
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    if (!glfwInit()) return -1;
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1280, 720, "GhostEffect", NULL, NULL);
    if (!window) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    Shader ghost("shaders/ghost.vert", "shaders/ghost.frag");
    Shader standard("shaders/standard.vert", "shaders/standard.frag");

    // locate model file in several common locations
    auto findModelPath = []() -> std::string {
        namespace fs = std::filesystem;
        std::vector<fs::path> candidates = {
            fs::path("assets/33.glb"),
            fs::path("build/assets/33.glb"),
            fs::path("build/Release/assets/33.glb"),
        };
        // also check executable directory
        try {
            fs::path exe = fs::current_path();
            candidates.push_back(exe / "assets" / "33.glb");
        } catch(...) {}

        for (auto &p : candidates) {
            if (fs::exists(p)) return p.string();
        }
        return std::string();
    };

    Model model;
    std::string modelPath = findModelPath();
    if (!modelPath.empty()) {
#ifdef _WIN32
        printUtf8(std::string("正在加载模型：") + modelPath);
#else
        std::cout << "正在加载模型：" << modelPath << std::endl;
#endif
        if (!model.loadFromGLB(modelPath)) {
#ifdef _WIN32
            printUtf8(std::string("加载模型失败：") + modelPath, true);
#else
            std::cerr << "加载模型失败：" << modelPath << std::endl;
#endif
        }
    } else {
#ifdef _WIN32
        printUtf8("未在候选位置找到模型。", true);
        printUtf8("已搜索位置：assets/, build/assets/, build/Release/assets/, 可执行文件所在的 assets/。", true);
#else
        std::cerr << "未在候选位置找到模型。\n";
        std::cerr << "已搜索位置：assets/, build/assets/, build/Release/assets/, 可执行文件所在的 assets/。\n";
#endif
    }

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // ImGui setup
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO(); (void)io;
    // 优先尝试加载项目内的中文字体（assets/fonts/），枚举目录下的 ttf/otf/ttc 文件并加载第一个成功的
    bool fontLoaded = false;
    try {
        std::filesystem::path fontsDir = std::filesystem::path("assets") / "fonts";
        if (std::filesystem::exists(fontsDir) && std::filesystem::is_directory(fontsDir)) {
            for (auto &entry : std::filesystem::directory_iterator(fontsDir)) {
                if (!entry.is_regular_file()) continue;
                auto ext = entry.path().extension().string();
                for (auto &c : ext) c = (char)tolower(c);
                if (ext == ".ttf" || ext == ".otf" || ext == ".ttc") {
                    std::string fpath = entry.path().string();
                    try {
                        ImFont* font = io.Fonts->AddFontFromFileTTF(fpath.c_str(), 16.0f, NULL, io.Fonts->GetGlyphRangesChineseFull());
                        if (font) {
                            fontLoaded = true;
#ifdef _WIN32
                            printUtf8(std::string("已加载 ImGui 字体：") + fpath);
#else
                            std::cout << "Loaded ImGui font: " << fpath << std::endl;
#endif
                            break;
                        }
                    } catch(...) {
                        // ignore and try next
                    }
                }
            }
        }
    } catch(...) {}

    // 若未在 assets/fonts 找到可用字体，则回退到系统字体候选
    if (!fontLoaded) {
        std::vector<std::string> systemCandidates = {
            "C:/Windows/Fonts/msyh.ttc",
            "C:/Windows/Fonts/msyh.ttf",
            "C:/Windows/Fonts/SimHei.ttf",
            "C:/Windows/Fonts/msyhbd.ttf",
            "C:/Windows/Fonts/arialuni.ttf"
        };
        for (auto &fpath : systemCandidates) {
            try {
                if (std::filesystem::exists(fpath)) {
                    ImFont* font = io.Fonts->AddFontFromFileTTF(fpath.c_str(), 16.0f, NULL, io.Fonts->GetGlyphRangesChineseFull());
                    if (font) {
                        fontLoaded = true;
#ifdef _WIN32
                        printUtf8(std::string("已加载 ImGui 字体：") + fpath);
#else
                        std::cout << "Loaded ImGui font: " << fpath << std::endl;
#endif
                        break;
                    }
                }
            } catch(...) {}
        }
    }
    if (!fontLoaded) {
#ifdef _WIN32
        printUtf8("未找到项目内或系统中文字体，ImGui 可能显示为问号。请将支持中文的 TTF 放入 assets/fonts/ 并重启程序。", true);
#else
        std::cerr << "No Chinese font found; ImGui may show ???. Put a TTF into assets/fonts/." << std::endl;
#endif
    }
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330 core");

    

    float alpha = 0.6f;
    float rimPower = 2.0f;
    glm::vec3 rimColor(0.3f, 0.8f, 1.0f);
    float pulseSpeed = 1.0f;
    float amplitude = 0.0f; // disable vertex bobbing by default

    // manual rotation around model center
    float rotYaw = 0.0f;
    float rotPitch = 90.0f;
    float rotRoll = 0.0f;
    bool autoRotate = false;
    float separation = 1.2f; // horizontal separation between the two instances

    while (!glfwWindowShouldClose(window)) {
        float time = (float)glfwGetTime();
        glClearColor(0.05f, 0.05f, 0.08f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        ghost.use();
        // camera matrices
        glm::mat4 proj = glm::perspective(glm::radians(45.0f), 1280.0f/720.0f, 0.1f, 100.0f);
        glm::mat4 view = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -0.2f, -2.5f));
        // model transform: rotate around model center (if loaded)
        glm::mat4 modelMat = glm::mat4(1.0f);
        glm::mat4 modelLocal = glm::mat4(1.0f);
        if (model.loaded) {
            glm::vec3 c = model.center;
            // modelLocal = T(c) * R * T(-c)  (rotate around center)
            modelLocal = glm::translate(glm::mat4(1.0f), c);
            // optional auto-rotate
            if (autoRotate) {
                float t = time * 0.2f;
                modelLocal = modelLocal * glm::rotate(glm::mat4(1.0f), t, glm::vec3(0,1,0));
            }
            modelLocal = modelLocal * glm::rotate(glm::mat4(1.0f), glm::radians(rotRoll), glm::vec3(0,0,1));
            modelLocal = modelLocal * glm::rotate(glm::mat4(1.0f), glm::radians(rotPitch), glm::vec3(1,0,0));
            modelLocal = modelLocal * glm::rotate(glm::mat4(1.0f), glm::radians(rotYaw), glm::vec3(0,1,0));
            modelLocal = modelLocal * glm::translate(glm::mat4(1.0f), -c);
        }

        // create left/right instances: compute left then place right relative to left
        glm::mat4 leftMat = glm::translate(glm::mat4(1.0f), glm::vec3(-separation, 0.0f, 0.0f)) * modelLocal;
        // ensure the ghost (right) uses exactly the same rotation/pose as the left instance
        glm::mat4 rightMat = glm::translate(glm::mat4(1.0f), glm::vec3(separation * 2.0f, 0.0f, 0.0f)) * leftMat;
        ghost.setMat4("uProjection", proj);
        ghost.setMat4("uView", view);
        // camera position (inverse of view)
        glm::mat4 invView = glm::inverse(view);
        glm::vec3 camPos = glm::vec3(invView[3]);

        // Draw standard (left) as original opaque
        standard.use();
        standard.setMat4("uProjection", proj);
        standard.setMat4("uView", view);
        standard.setMat4("uModel", leftMat);
        standard.setVec3("uCameraPos", camPos);
        // bind base color texture from glb if available
        if (model.hasTexture) {
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, model.textureID);
            standard.setInt("uTexture", 0);
            standard.setBool("uHasTexture", true);
        } else {
            standard.setBool("uHasTexture", false);
        }
        // ensure opaque (depth writes enabled)
        glDisable(GL_BLEND);
        glDepthMask(GL_TRUE);
        model.draw();
        if (model.hasTexture) {
            glBindTexture(GL_TEXTURE_2D, 0);
        }

        // Draw ghost (right) as transparent instance
        ghost.use();
        ghost.setMat4("uProjection", proj);
        ghost.setMat4("uView", view);
        ghost.setMat4("uModel", rightMat);
        ghost.setFloat("uTime", time);
        ghost.setFloat("uAlpha", alpha);
        ghost.setFloat("uRimPower", rimPower);
        ghost.setVec3("uRimColor", rimColor);
        ghost.setFloat("uPulseSpeed", pulseSpeed);
        ghost.setFloat("uAmplitude", amplitude);
        ghost.setVec3("uCameraPos", camPos);
        // bind base color texture for ghost if available (use texture RGB but ignore texture alpha)
        if (model.hasTexture) {
            glActiveTexture(GL_TEXTURE0);
            glBindTexture(GL_TEXTURE_2D, model.textureID);
            ghost.setInt("uTexture", 0);
            ghost.setBool("uHasTexture", true);
        } else {
            ghost.setBool("uHasTexture", false);
        }
        // render transparent with depth test but no depth writes
        glEnable(GL_BLEND);
        glDepthMask(GL_FALSE);
        model.draw();
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        if (model.hasTexture) glBindTexture(GL_TEXTURE_2D, 0);

        // ImGui 界面
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        ImGui::Begin("幽灵控制");
        ImGui::SliderFloat("透明度", &alpha, 0.0f, 1.0f);
        ImGui::SliderFloat("边缘强度", &rimPower, 0.1f, 8.0f);
        ImGui::ColorEdit3("边缘颜色", (float*)&rimColor);
        ImGui::SliderFloat("脉动速度", &pulseSpeed, 0.0f, 5.0f);
        ImGui::SliderFloat("顶点振幅", &amplitude, 0.0f, 0.2f);
        ImGui::Separator();
        ImGui::Checkbox("自动旋转", &autoRotate);
        ImGui::End();
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
