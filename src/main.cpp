// ============================================================
//  Data Center Room — OpenGL + Dear ImGui
//  + Sistem Suhu Rack Real-time
//  + Pintu Otomatis
// ============================================================
#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <LearnOpenGL/shader.h>
#include <LearnOpenGL/camera.h>
#include <LearnOpenGL/model.h>

#include "imgui/imgui.h"
#include "imgui/backends/imgui_impl_glfw.h"
#include "imgui/backends/imgui_impl_opengl3.h"

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"

#include <iostream>
#include <string>
#include <cmath>
#include <vector>
#include <algorithm>
#include <cstdlib>

// ============================================================
//  WINDOW
// ============================================================
const unsigned int SCR_WIDTH  = 800;
const unsigned int SCR_HEIGHT = 600;

// ============================================================
//  KAMERA
// ============================================================
Camera camera(glm::vec3(0.0f, 2.0f, -8.0f));
float lastX      = SCR_WIDTH  / 2.0f;
float lastY      = SCR_HEIGHT / 2.0f;
bool  firstMouse = true;
float deltaTime  = 0.0f;
float lastFrame  = 0.0f;
const float MOVE_SPEED = 5.0f;

// ============================================================
//  STATE INSPECT
// ============================================================
bool inspectRack  = false;
bool mousePressed = false;
bool canInspect   = false;
int  selectedItem = 1;   // 1=CoolingFan 2=FiberOptic 3=CableTray

float uiScale      = 1.0f;
float uiRotY       = 0.0f;
bool  explodedView = false;

// ============================================================
//  PINTU OTOMATIS
// ============================================================
float doorAngle         = 0.0f;   // 0=tutup, 90=buka
bool  doorOpen          = false;
const float DOOR_Z      = 14.05f;
const float DOOR_TRIGGER = 4.0f;  // jarak trigger buka pintu

// ============================================================
//  SISTEM SUHU
// ============================================================
struct RackUnit
{
    glm::vec3 pos;
    float     temp;
    float     baseTemp;
};

std::vector<RackUnit> rackUnits;
float nearestTemp    = 25.0f;
int   nearestRackIdx = -1;

void initRackTemperatures()
{
    rackUnits.clear();
    float xs[] = { -2.0f, 2.0f, -6.0f, 6.0f };

    for (int i = 0; i < 10; i++)
    {
        float z = -10.0f + i;
        for (float x : xs)
        {
            RackUnit ru;
            ru.pos      = glm::vec3(x, 2.5f, z);
            ru.baseTemp = 20.0f + (rand() % 20);
            ru.temp     = ru.baseTemp;
            rackUnits.push_back(ru);
        }
    }
    for (int i = 0; i < 10; i++)
    {
        float z = 3.0f + i;
        for (float x : xs)
        {
            RackUnit ru;
            ru.pos      = glm::vec3(x, 2.5f, z);
            ru.baseTemp = 20.0f + (rand() % 20);
            ru.temp     = ru.baseTemp;
            rackUnits.push_back(ru);
        }
    }
}

void updateTemperatures(const glm::vec3& camPos, float dt)
{
    nearestRackIdx = -1;
    float nearestDist = 999.0f;

    for (int i = 0; i < (int)rackUnits.size(); i++)
    {
        RackUnit& ru = rackUnits[i];
        float dist   = glm::distance(camPos, ru.pos);

        if (dist < 4.0f)
        {
            float heatRate = (1.0f - dist / 4.0f) * 8.0f;
            ru.temp += heatRate * dt;
        }
        else
        {
            ru.temp -= 3.0f * dt;
        }

        ru.temp = glm::clamp(ru.temp, ru.baseTemp, 95.0f);

        if (dist < nearestDist)
        {
            nearestDist    = dist;
            nearestRackIdx = i;
        }
    }

    if (nearestRackIdx >= 0)
        nearestTemp = rackUnits[nearestRackIdx].temp;
}

glm::vec3 tempToColor(float temp)
{
    if (temp < 50.0f)
    {
        float t = (temp - 20.0f) / 30.0f;
        return glm::mix(glm::vec3(0.0f, 0.4f, 1.0f),
                        glm::vec3(1.0f, 1.0f, 0.0f), t);
    }
    else
    {
        float t = (temp - 50.0f) / 45.0f;
        return glm::mix(glm::vec3(1.0f, 1.0f, 0.0f),
                        glm::vec3(1.0f, 0.0f, 0.0f), t);
    }
}

// ============================================================
//  INPUT
// ============================================================
void processInput(GLFWwindow* window)
{
    float vel = MOVE_SPEED * deltaTime;

    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    if (!inspectRack)
    {
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) camera.ProcessKeyboard(FORWARD,  vel);
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) camera.ProcessKeyboard(BACKWARD, vel);
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) camera.ProcessKeyboard(LEFT,     vel);
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) camera.ProcessKeyboard(RIGHT,    vel);
    }
}

void mouse_callback(GLFWwindow* window, double xpos, double ypos)
{
    if (ImGui::GetIO().WantCaptureMouse) return;
    if (firstMouse) { lastX = (float)xpos; lastY = (float)ypos; firstMouse = false; }
    float xoff = (float)xpos - lastX;
    float yoff = lastY - (float)ypos;
    lastX = (float)xpos;
    lastY = (float)ypos;
    camera.ProcessMouseMovement(xoff, yoff);
}

// ============================================================
//  TEXTURE
// ============================================================
unsigned int loadTexture(const char* path)
{
    unsigned int id;
    glGenTextures(1, &id);
    int w, h, c;
    stbi_set_flip_vertically_on_load(true);
    unsigned char* data = stbi_load(path, &w, &h, &c, 0);
    if (data)
    {
        GLenum fmt = (c == 4) ? GL_RGBA : GL_RGB;
        glBindTexture(GL_TEXTURE_2D, id);
        glTexImage2D(GL_TEXTURE_2D, 0, fmt, w, h, 0, fmt, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S,     GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T,     GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    }
    else std::cerr << "Gagal load texture: " << path << "\n";
    stbi_image_free(data);
    return id;
}

// ============================================================
//  CEK JARAK KE SEMUA RACK
// ============================================================
bool checkCanInspect(const glm::vec3& cam, float r)
{
    float xs[] = { -2.0f, 2.0f, -6.0f, 6.0f };
    for (int i = 0; i < 10; i++)
    {
        float z = -10.0f + i;
        for (float x : xs) if (glm::distance(cam, glm::vec3(x, 2.5f, z)) < r) return true;
    }
    for (int i = 0; i < 10; i++)
    {
        float z = 3.0f + i;
        for (float x : xs) if (glm::distance(cam, glm::vec3(x, 2.5f, z)) < r) return true;
    }
    return false;
}

// ============================================================
//  HELPER: GAMBAR RACK
// ============================================================
void drawRack(Shader& sh, Model& rack,
              const glm::mat4& proj, const glm::mat4& view,
              glm::vec3 pos, float yRot, float scale,
              glm::vec3 lp, glm::vec3 vp, float time,
              glm::vec3 ledColor)
{
    glm::mat4 m = glm::translate(glm::mat4(1.0f), pos);
    m = glm::rotate(m, glm::radians(yRot),  glm::vec3(0,1,0));
    m = glm::rotate(m, glm::radians(90.0f), glm::vec3(1,0,0));
    m = glm::scale(m, glm::vec3(scale));

    glBindTexture(GL_TEXTURE_2D, 0);
    sh.use();
    sh.setFloat("time",      time);
    sh.setMat4("projection", proj);
    sh.setMat4("view",       view);
    sh.setVec3("lightPos",   lp);
    sh.setVec3("viewPos",    vp);
    sh.setMat4("model",      m);
    sh.setVec3("ledColor",   ledColor);
    rack.Draw(sh);
}

// ============================================================
//  HELPER: GAMBAR OBJEK INSPECT
// ============================================================
void drawInspectObject(Shader& sh, Model& obj,
                       const glm::mat4& proj, const glm::mat4& view,
                       glm::vec3 camPos, glm::vec3 camFront,
                       float scale, float rotXDeg,
                       float autoRotTime, float manualRotY,
                       bool exploded)
{
    glm::mat4 m = glm::mat4(1.0f);
    m = glm::translate(m, camPos + camFront * 3.0f);
    if (rotXDeg != 0.0f)
        m = glm::rotate(m, glm::radians(rotXDeg), glm::vec3(1,0,0));
    m = glm::scale(m, glm::vec3(scale));
    m = glm::rotate(m, autoRotTime,              glm::vec3(0,1,0));
    m = glm::rotate(m, glm::radians(manualRotY), glm::vec3(0,1,0));

    sh.use();
    sh.setMat4("projection", proj);
    sh.setMat4("view",       view);

    if (exploded)
    {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        sh.setMat4("model", glm::scale(m, glm::vec3(1.18f)));
        obj.Draw(sh);
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    }

    sh.setMat4("model", m);
    obj.Draw(sh);
}

// ============================================================
//  ImGui UI
// ============================================================
void renderUI(float time)
{
    const float PAD     = 14.0f;
    const float PANEL_W = 230.0f;
    ImGuiIO& io = ImGui::GetIO();

    ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoMove                |
        ImGuiWindowFlags_NoResize              |
        ImGuiWindowFlags_NoCollapse            |
        ImGuiWindowFlags_NoBringToFrontOnFocus |
        ImGuiWindowFlags_NoSavedSettings;

    // =========================================================
    //  PANEL KANAN ATAS — Hardware Explorer
    // =========================================================
    ImGui::SetNextWindowPos(ImVec2(io.DisplaySize.x - PANEL_W - PAD, PAD), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(PANEL_W, 0), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.84f);

    ImGui::PushStyleColor(ImGuiCol_WindowBg,         ImVec4(0.03f, 0.06f, 0.03f, 0.90f));
    ImGui::PushStyleColor(ImGuiCol_TitleBg,          ImVec4(0.04f, 0.18f, 0.04f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_TitleBgActive,    ImVec4(0.06f, 0.30f, 0.06f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_Header,           ImVec4(0.08f, 0.35f, 0.08f, 0.65f));
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered,    ImVec4(0.12f, 0.50f, 0.12f, 0.85f));
    ImGui::PushStyleColor(ImGuiCol_HeaderActive,     ImVec4(0.18f, 0.65f, 0.18f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_FrameBg,          ImVec4(0.04f, 0.10f, 0.04f, 0.85f));
    ImGui::PushStyleColor(ImGuiCol_FrameBgHovered,   ImVec4(0.08f, 0.22f, 0.08f, 0.90f));
    ImGui::PushStyleColor(ImGuiCol_SliderGrab,       ImVec4(0.18f, 0.78f, 0.18f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, ImVec4(0.28f, 1.00f, 0.28f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_CheckMark,        ImVec4(0.22f, 1.00f, 0.22f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_Button,           ImVec4(0.06f, 0.28f, 0.06f, 0.90f));
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered,    ImVec4(0.12f, 0.50f, 0.12f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_ButtonActive,     ImVec4(0.00f, 0.68f, 0.00f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_Text,             ImVec4(0.52f, 1.00f, 0.52f, 1.00f));
    ImGui::PushStyleColor(ImGuiCol_Border,           ImVec4(0.18f, 0.55f, 0.18f, 0.55f));
    ImGui::PushStyleColor(ImGuiCol_Separator,        ImVec4(0.18f, 0.55f, 0.18f, 0.55f));

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 6.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding,  4.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,    ImVec2(8, 8));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,  ImVec2(12, 10));

    ImGui::Begin("##HWExplorer", nullptr, flags);
    ImGui::TextColored(ImVec4(0.28f, 1.00f, 0.28f, 1.0f), "DATA CENTER DEVICE INSPECTOR");
    ImGui::Separator();
    ImGui::Spacing();

    if (!inspectRack)
    {
        if (canInspect)
        {
            ImGui::TextColored(ImVec4(1.0f, 0.85f, 0.0f, 1.0f),   "  Rack terdeteksi");
            ImGui::Spacing();
            ImGui::TextColored(ImVec4(0.65f, 0.65f, 0.65f, 1.0f), "  Tekan [E] untuk inspect");
        }
        else
        {
            ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "  Dekati rack untuk inspect");
        }
    }
    else
    {
        // 3 item (no network switch)
        const char* labels[] = {
            " [1]  Cooling Fan",
            " [2]  Fiber Optic",
            " [3]  Cable Tray"
        };

        ImGui::TextColored(ImVec4(0.48f, 0.90f, 0.48f, 1.0f), "Pilih Hardware");
        ImGui::Spacing();

        for (int i = 0; i < 3; i++)
        {
            bool sel = (selectedItem == i + 1);
            if (sel) ImGui::PushStyleColor(ImGuiCol_Header, ImVec4(0.10f, 0.50f, 0.10f, 0.95f));
            if (ImGui::Selectable(labels[i], sel, 0, ImVec2(0, 22)))
                selectedItem = i + 1;
            if (sel) ImGui::PopStyleColor();
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        ImGui::TextColored(ImVec4(0.48f, 0.90f, 0.48f, 1.0f), "Deskripsi");

        const char* desc = "";
        switch (selectedItem)
        {
            case 1: desc = "Cooling Fan menjaga suhu server tetap stabil agar tidak overheat."; break;
            case 2: desc = "Fiber Optic transmisi data berkecepatan tinggi antar perangkat.";   break;
            case 3: desc = "Cable Tray menata dan melindungi jalur kabel di dalam rack.";       break;
        }

        ImGui::PushTextWrapPos(ImGui::GetCursorPosX() + 190.0f);
        ImGui::TextWrapped("%s", desc);
        ImGui::PopTextWrapPos();

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        ImGui::TextColored(ImVec4(0.48f, 0.90f, 0.48f, 1.0f), "Scale");
        ImGui::SetNextItemWidth(-1);
        ImGui::SliderFloat("##scale", &uiScale, 0.2f, 2.5f, "%.2fx");

        ImGui::Spacing();

        ImGui::TextColored(ImVec4(0.48f, 0.90f, 0.48f, 1.0f), "Rotation Y");
        ImGui::SetNextItemWidth(-1);
        ImGui::SliderFloat("##roty", &uiRotY, 0.0f, 360.0f, "%.0f deg");

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        ImGui::Checkbox("  Exploded View", &explodedView);

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        float btnW = 130.0f;
        ImGui::SetCursorPosX((PANEL_W - btnW) * 0.5f);
        if (ImGui::Button("[ Q ]  Keluar", ImVec2(btnW, 26)))
        {
            inspectRack  = false;
            uiScale      = 1.0f;
            uiRotY       = 0.0f;
            explodedView = false;
        }
        ImGui::Spacing();
    }

    ImGui::End();
    ImGui::PopStyleColor(17);
    ImGui::PopStyleVar(4);

    // =========================================================
    //  PANEL KIRI BAWAH — Sistem Suhu
    // =========================================================
    const float TEMP_W = 210.0f;

    ImGui::SetNextWindowPos(
        ImVec2(PAD, io.DisplaySize.y - PAD),
        ImGuiCond_Always,
        ImVec2(0.0f, 1.0f)
    );
    ImGui::SetNextWindowSize(ImVec2(TEMP_W, 0), ImGuiCond_Always);
    ImGui::SetNextWindowBgAlpha(0.82f);

    ImVec4 panelColor, tempTextColor;
    if (nearestTemp < 50.0f)
    {
        panelColor    = ImVec4(0.03f, 0.06f, 0.03f, 0.90f);
        tempTextColor = ImVec4(0.30f, 1.00f, 0.30f, 1.0f);
    }
    else if (nearestTemp < 75.0f)
    {
        panelColor    = ImVec4(0.08f, 0.07f, 0.01f, 0.90f);
        tempTextColor = ImVec4(1.00f, 0.85f, 0.00f, 1.0f);
    }
    else
    {
        float blink   = (sinf(time * 6.0f) + 1.0f) * 0.5f;
        panelColor    = ImVec4(0.10f + blink * 0.05f, 0.01f, 0.01f, 0.92f);
        tempTextColor = ImVec4(1.00f, 0.20f + blink * 0.3f, 0.10f, 1.0f);
    }

    ImGui::PushStyleColor(ImGuiCol_WindowBg,      panelColor);
    ImGui::PushStyleColor(ImGuiCol_Border,        ImVec4(0.18f, 0.55f, 0.18f, 0.40f));
    ImGui::PushStyleColor(ImGuiCol_Separator,     ImVec4(0.18f, 0.55f, 0.18f, 0.40f));
    ImGui::PushStyleColor(ImGuiCol_Text,          tempTextColor);
    ImGui::PushStyleColor(ImGuiCol_PlotHistogram, tempTextColor);

    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 6.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,  ImVec2(12, 10));
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing,    ImVec2(8, 6));

    ImGui::Begin("##TempPanel", nullptr, flags);
    ImGui::TextColored(tempTextColor, "RACK TEMPERATURE MONITOR");
    ImGui::Separator();
    ImGui::Spacing();

    if (nearestRackIdx >= 0)
    {
        float t = nearestTemp;

        ImGui::TextColored(tempTextColor, "Nearest Rack");
        ImGui::SetWindowFontScale(1.3f);
        ImGui::TextColored(tempTextColor, "  %.1f C", t);
        ImGui::SetWindowFontScale(1.0f);

        ImGui::Spacing();

        float fraction = glm::clamp((t - 20.0f) / 75.0f, 0.0f, 1.0f);
        ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "Load");
        ImGui::ProgressBar(fraction, ImVec2(-1, 10), "");

        ImGui::Spacing();

        const char* status     = "NORMAL";
        ImVec4      statusColor = ImVec4(0.3f, 1.0f, 0.3f, 1.0f);
        if      (t >= 75.0f) { status = "!!! CRITICAL !!!"; statusColor = ImVec4(1.0f, 0.1f, 0.1f, 1.0f); }
        else if (t >= 50.0f) { status = "WARNING";          statusColor = ImVec4(1.0f, 0.8f, 0.0f, 1.0f); }

        ImGui::TextColored(statusColor, "Status: %s", status);

        if (t >= 75.0f)
        {
            ImGui::Spacing();
            float blink = (sinf(time * 5.0f) + 1.0f) * 0.5f;
            ImGui::TextColored(ImVec4(1.0f, blink * 0.5f, 0.0f, 1.0f), "  >> COOLING FAILURE RISK <<");
            ImGui::TextColored(ImVec4(0.8f, 0.8f, 0.8f, 1.0f),          "  Move away from rack!");
        }
        else if (t >= 50.0f)
        {
            ImGui::Spacing();
            ImGui::TextColored(ImVec4(1.0f, 0.85f, 0.0f, 1.0f), "  Temperature rising...");
        }
    }
    else
    {
        ImGui::TextColored(ImVec4(0.5f, 0.5f, 0.5f, 1.0f), "No rack nearby");
    }

    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();

    ImGui::TextColored(ImVec4(0.48f, 0.90f, 0.48f, 1.0f), "Top 5 Hottest Racks:");
    ImGui::Spacing();

    std::vector<RackUnit> sorted = rackUnits;
    std::sort(sorted.begin(), sorted.end(),
        [](const RackUnit& a, const RackUnit& b){ return a.temp > b.temp; });

    for (int i = 0; i < 5 && i < (int)sorted.size(); i++)
    {
        float t = sorted[i].temp;
        ImVec4 c = ImVec4(0.3f, 1.0f, 0.3f, 1.0f);
        if      (t >= 75.0f) c = ImVec4(1.0f, 0.2f, 0.2f, 1.0f);
        else if (t >= 50.0f) c = ImVec4(1.0f, 0.85f, 0.0f, 1.0f);
        ImGui::TextColored(c, "  #%d  %.1f C  [%.0f,%.0f]",
            i+1, t, sorted[i].pos.x, sorted[i].pos.z);
    }

    // status pintu
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::Spacing();
    ImVec4 doorColor = doorOpen
        ? ImVec4(0.3f, 1.0f, 0.3f, 1.0f)
        : ImVec4(0.6f, 0.6f, 0.6f, 1.0f);
    ImGui::TextColored(doorColor, "  Door: %s (%.0f deg)",
        doorOpen ? "OPEN" : "CLOSED", doorAngle);

    ImGui::Spacing();
    ImGui::End();
    ImGui::PopStyleColor(5);
    ImGui::PopStyleVar(3);
}

// ============================================================
//  MAIN
// ============================================================
int main()
{
    srand((unsigned)time(NULL));

    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT,
                                          "Data Center Room", NULL, NULL);
    if (!window) { glfwTerminate(); return -1; }

    glfwMakeContextCurrent(window);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) return -1;

    glEnable(GL_DEPTH_TEST);

    // ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    initRackTemperatures();

    // Shader
    Shader shader(     "assets/shaders/basic.vs",  "assets/shaders/basic.fs");
    Shader rackShader( "assets/shaders/rack.vs",   "assets/shaders/rack.fs");
    Shader lightShader("assets/shaders/basic.vs",  "assets/shaders/lightpanel.fs");

    // Model — TANPA networkswitch
    Model rack      ("assets/object/data_center_rack/scene.gltf");
    Model door      ("assets/object/door/scene.gltf");
    Model coolingfan("assets/object/coolingfan/scene.gltf");
    Model cabletray ("assets/object/cabletray/scene.gltf");
    Model fiberoptik("assets/object/fiberoptik/scene.gltf");

    // Geometry
    float plane[] = {
        -1,0,-1, 0,1,0, 0,0,
         1,0,-1, 0,1,0, 5,0,
         1,0, 1, 0,1,0, 5,5,
        -1,0,-1, 0,1,0, 0,0,
         1,0, 1, 0,1,0, 5,5,
        -1,0, 1, 0,1,0, 0,5
    };
    float wallV[] = {
        -1,0,0, 0,0,1, 0,0,
         1,0,0, 0,0,1, 5,0,
         1,2,0, 0,0,1, 5,5,
        -1,0,0, 0,0,1, 0,0,
         1,2,0, 0,0,1, 5,5,
        -1,2,0, 0,0,1, 0,5
    };

    auto makeVAO = [](float* data, size_t sz) -> unsigned int
    {
        unsigned int vao, vbo;
        glGenVertexArrays(1, &vao); glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, sz, data, GL_STATIC_DRAW);
        glVertexAttribPointer(0,3,GL_FLOAT,GL_FALSE,8*4,(void*)0);     glEnableVertexAttribArray(0);
        glVertexAttribPointer(1,3,GL_FLOAT,GL_FALSE,8*4,(void*)(3*4)); glEnableVertexAttribArray(1);
        glVertexAttribPointer(2,2,GL_FLOAT,GL_FALSE,8*4,(void*)(6*4)); glEnableVertexAttribArray(2);
        return vao;
    };

    unsigned int floorVAO = makeVAO(plane, sizeof(plane));
    unsigned int wallVAO  = makeVAO(wallV, sizeof(wallV));

    unsigned int floorTex   = loadTexture("assets/textures/whitefloor.jpg");
    unsigned int wallTex    = loadTexture("assets/textures/whitewall.jpg");
    unsigned int ceilingTex = loadTexture("assets/textures/plafon.jpg");
    unsigned int lightTex   = loadTexture("assets/textures/lightpanel.jpg");

    float rackXs[]  = { -2.0f,  2.0f, -6.0f,  6.0f };
    float rackRots[] = {  0.0f, -180.0f,  0.0f, -180.0f };
    const float RS   = 0.005f;

    auto getRackTemp = [&](int row, int i, int j) -> float
    {
        int idx = (row == 0) ? (i*4+j) : (40+i*4+j);
        if (idx < (int)rackUnits.size()) return rackUnits[idx].temp;
        return 25.0f;
    };

    static bool eWasPressed = false;

    // ============================================================
    //  RENDER LOOP
    // ============================================================
    while (!glfwWindowShouldClose(window))
    {
        float time = (float)glfwGetTime();
        deltaTime  = time - lastFrame;
        lastFrame  = time;

        processInput(window);

        // update suhu
        updateTemperatures(camera.Position, deltaTime);

        // ---- PINTU OTOMATIS ----
        float distToDoor = glm::distance(
            camera.Position,
            glm::vec3(0.0f, 2.35f, DOOR_Z)
        );
        doorOpen = (distToDoor < DOOR_TRIGGER);
        float targetAngle = doorOpen ? 90.0f : 0.0f;
        doorAngle += (targetAngle - doorAngle) * deltaTime * 5.0f;

        // inspect
        canInspect = checkCanInspect(camera.Position, 5.0f);

        bool eNow = (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS);
        if (eNow && !eWasPressed && canInspect) inspectRack = true;
        eWasPressed = eNow;

        if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS)
        {
            inspectRack = false;
            uiScale     = 1.0f;
            uiRotY      = 0.0f;
            explodedView = false;
        }

        if (inspectRack)
        {
            if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS) selectedItem = 1;
            if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS) selectedItem = 2;
            if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS) selectedItem = 3;
        }

        if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS)
        {
            if (!mousePressed && canInspect) { inspectRack = true; mousePressed = true; }
        }
        else mousePressed = false;

        if      (inspectRack) glfwSetWindowTitle(window, "Data Center Room | HARDWARE EXPLORER");
        else if (canInspect)  glfwSetWindowTitle(window, "Data Center Room | [E] Inspect Rack");
        else                  glfwSetWindowTitle(window, "Data Center Room");

        // ImGui frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        renderUI(time);

        // efek shake saat suhu kritis
        float shakeX = 0.0f, shakeY = 0.0f;
        if (nearestTemp >= 80.0f)
        {
            float intensity = (nearestTemp - 80.0f) / 15.0f * 0.003f;
            shakeX = ((float)(rand() % 100) / 100.0f - 0.5f) * intensity;
            shakeY = ((float)(rand() % 100) / 100.0f - 0.5f) * intensity;
        }

        glClearColor(0.1f, 0.1f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glm::mat4 projection = glm::perspective(
            glm::radians(45.0f),
            (float)SCR_WIDTH / (float)SCR_HEIGHT,
            0.1f, 100.0f
        );

        glm::mat4 view = camera.GetViewMatrix();
        if (nearestTemp >= 80.0f)
            view = glm::translate(view, glm::vec3(shakeX, shakeY, 0.0f));

        // FLOOR
        shader.use();
        shader.setMat4("projection", projection);
        shader.setMat4("view",       view);
        glBindVertexArray(floorVAO);
        glBindTexture(GL_TEXTURE_2D, floorTex);
        shader.setMat4("model", glm::scale(glm::mat4(1.0f), glm::vec3(8,1,14)));
        glDrawArrays(GL_TRIANGLES, 0, 6);

        // WALLS
        glBindVertexArray(wallVAO);
        glBindTexture(GL_TEXTURE_2D, wallTex);
        auto drawWall = [&](glm::vec3 pos, float yr, glm::vec3 sc)
        {
            glm::mat4 m = glm::translate(glm::mat4(1.0f), pos);
            if (yr != 0.0f) m = glm::rotate(m, glm::radians(yr), glm::vec3(0,1,0));
            m = glm::scale(m, sc);
            shader.setMat4("model", m);
            glDrawArrays(GL_TRIANGLES, 0, 6);
        };
        drawWall({  0,0,-14},    0.0f, {8,2,1});
        drawWall({  0,0, 14},  180.0f, {8,2,1});
        drawWall({ -8,0,  0},   90.0f, {14,2,1});
        drawWall({  8,0,  0},  -90.0f, {14,2,1});

        // CEILING
        glBindVertexArray(floorVAO);
        glBindTexture(GL_TEXTURE_2D, ceilingTex);
        {
            glm::mat4 c = glm::translate(glm::mat4(1.0f), glm::vec3(0,4,0));
            c = glm::rotate(c, glm::radians(180.0f), glm::vec3(1,0,0));
            c = glm::scale(c, glm::vec3(8,1,14));
            shader.setMat4("model", c);
            glDrawArrays(GL_TRIANGLES, 0, 6);
        }

        // LED PANEL
        lightShader.use();
        lightShader.setMat4("projection", projection);
        lightShader.setMat4("view",       view);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, lightTex);
        float lzArr[] = { -10.0f, -5.0f, 0.0f, 5.0f, 10.0f };
        for (int i = 0; i < 5; i++)
        {
            glm::mat4 led = glm::translate(glm::mat4(1.0f), glm::vec3(0, 3.95f, lzArr[i]));
            led = glm::rotate(led, glm::radians(180.0f), glm::vec3(1,0,0));
            led = glm::scale(led, glm::vec3(2.0f, 1.0f, 0.7f));
            lightShader.setMat4("model", led);
            glDrawArrays(GL_TRIANGLES, 0, 6);
        }

        // RACK baris 1
        for (int i = 0; i < 10; i++)
        {
            float z = -10.0f + i;
            glm::vec3 lp(0, 3.95f, z);
            for (int j = 0; j < 4; j++)
            {
                float     t   = getRackTemp(0, i, j);
                glm::vec3 col = tempToColor(t);
                drawRack(rackShader, rack, projection, view,
                         {rackXs[j], 2.5f, z}, rackRots[j], RS,
                         lp, camera.Position, time, col);
            }
        }
        // RACK baris 2
        for (int i = 0; i < 10; i++)
        {
            float z = 3.0f + i;
            glm::vec3 lp(0, 3.95f, z);
            for (int j = 0; j < 4; j++)
            {
                float     t   = getRackTemp(1, i, j);
                glm::vec3 col = tempToColor(t);
                drawRack(rackShader, rack, projection, view,
                         {rackXs[j], 2.5f, z}, rackRots[j], RS,
                         lp, camera.Position, time, col);
            }
        }

        // ---- DOOR OTOMATIS ----
        {
            glm::mat4 d = glm::mat4(1.0f);

            // geser ke titik engsel (pojok kiri pintu)
            d = glm::translate(d, glm::vec3(-1.0f, 2.35f, DOOR_Z));

            // rotasi Y berdasarkan doorAngle
            d = glm::rotate(d, glm::radians(doorAngle), glm::vec3(0,1,0));

            // geser kembali ke posisi model
            d = glm::translate(d, glm::vec3(1.0f, 0.0f, 0.0f));

            // orientasi model
            d = glm::rotate(d, glm::radians(-90.0f), glm::vec3(1,0,0));
            d = glm::rotate(d, glm::radians(180.0f), glm::vec3(0,1,0));

            d = glm::scale(d, glm::vec3(0.01f));

            rackShader.use();
            rackShader.setFloat("time",      time);
            rackShader.setMat4("projection", projection);
            rackShader.setMat4("view",       view);
            rackShader.setVec3("lightPos",   glm::vec3(0, 3.5f, 12.0f));
            rackShader.setVec3("viewPos",    camera.Position);
            rackShader.setVec3("ledColor",   glm::vec3(0.2f, 0.8f, 0.2f));
            rackShader.setMat4("model",      d);
            door.Draw(rackShader);
        }

        // INSPECT OBJECT
        if (inspectRack)
        {
            shader.use();
            shader.setMat4("projection", projection);
            shader.setMat4("view",       view);

            Model* target       = nullptr;
            float  rotXDeg      = 0.0f;
            float  inspectScale = 0.5f;

            switch (selectedItem)
            {
                case 1: target = &coolingfan; rotXDeg = -90.0f; inspectScale = 0.03f; break;
                case 2: target = &fiberoptik; rotXDeg =   0.0f; inspectScale = 0.4f;  break;
                case 3: target = &cabletray;  rotXDeg =   0.0f; inspectScale = 0.03f; break;
            }

            if (target)
            {
                drawInspectObject(
                    shader, *target,
                    projection, view,
                    camera.Position, camera.Front,
                    inspectScale * uiScale,
                    rotXDeg, time, uiRotY, explodedView
                );
            }
        }

        // Render ImGui
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glDeleteVertexArrays(1, &floorVAO);
    glDeleteVertexArrays(1, &wallVAO);
    glfwTerminate();
    return 0;
}