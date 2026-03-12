#include <iostream>

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include "include/glad/glad.h"
#include "include/GLFW/glfw3.h"


#define SCREEN_WIDTH  800
#define SCREEN_HEIGHT 600


// Shader code
const char* vertexShaderSrc = R"(
#version 330 core

layout (location = 0) in vec2 aPos;

out vec2 uv;

void main() {
    uv = aPos * 0.5 + 0.5;
    gl_Position = vec4(aPos, 0.0, 1.0);
}
)";

const char* fragmentShaderSrc = R"(
#version 330 core

in vec2 uv;

uniform float uReal;
uniform float uImag;
uniform float uZoom;
uniform float uOffsetX;
uniform float uOffsetY;
uniform int   uMaxIter;

out vec4 FragColor;

void main() {
    // Map UV to fractal coordinates
    float x = (uv.x - 0.5) * 3.0 * uZoom + uOffsetX;
    float y = (uv.y - 0.5) * 2.0 * uZoom + uOffsetY;

    float real = x;
    float imag = y;

    float cReal = uReal;
    float cImag = uImag;

    int i;
    for (i = 0; i < uMaxIter; ++i) {
        float r2 = real * real;
        float i2 = imag * imag;
        if (r2 + i2 > 4.0) break;

        imag = 2.0 * real * imag + cImag;
        real = r2 - i2 + cReal;
    }

    // Grayscale palette
    float t   = float(i) / float(uMaxIter);
    FragColor = vec4(vec3(t), 1.0);
}
)";


GLuint CompileShader(GLenum type, const char* src) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);

    // Error check
    int success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char log[512];
        glGetShaderInfoLog(shader, 512, nullptr, log);
        std::cerr << "Shader compilation error:\n" << log << "\n";
    }
    return shader;
}


GLuint CreateShaderProgram() {
    GLuint vert = CompileShader(GL_VERTEX_SHADER, vertexShaderSrc);
    GLuint frag = CompileShader(GL_FRAGMENT_SHADER, fragmentShaderSrc);

    GLuint program = glCreateProgram();
    glAttachShader(program, vert);
    glAttachShader(program, frag);
    glLinkProgram(program);

    int success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        char log[512];
        glGetProgramInfoLog(program, 512, nullptr, log);
        std::cerr << "Shader link error:\n" << log << "\n";
    }

    glDeleteShader(vert);
    glDeleteShader(frag);

    return program;
}


int main() {
    glfwInit();

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(SCREEN_WIDTH, SCREEN_HEIGHT, "Julia Set", NULL, NULL);

    glfwMakeContextCurrent(window);
    gladLoadGL();

    // Setup ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    ImGui::StyleColorsDark();

    // Setup fullscreen quad
    float quadVertices[] = {
        -1.f, -1.f,
         1.f, -1.f,
         1.f,  1.f,
        -1.f,  1.f
    };

    unsigned int indices[] = {
        0, 1, 2,
        2, 3, 0
    };

    GLuint vao, vbo, ebo;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);

    glBindVertexArray(vao);

    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), quadVertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2*sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    GLuint shader = CreateShaderProgram();

    // Julia parameters
    float real    = -0.7f;
    float imag    = 0.27015f;
    int   maxIter = 256;
    float zoom    = 1.0f;
    float offsetX = 0.0f;
    float offsetY = 0.0f;

    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImGui::Begin("Julia Controls");

        ImGui::SliderFloat("Real", &real, -1.5f, 1.5f, "%0.6f");
        ImGui::SliderFloat("Imag", &imag, -1.5f, 1.5f, "%0.6f");
        ImGui::SliderInt("Iterations", &maxIter, 10, 2000);
        ImGui::SliderFloat("Zoom", &zoom, 0.1f, 4.0f);
        ImGui::SliderFloat("Offset X", &offsetX, -2.0f, 2.0f);
        ImGui::SliderFloat("Offset Y", &offsetY, -2.0f, 2.0f);

        ImGui::Text("GPU shader render: Real-time");

        ImGui::End();

        // OpenGL Render
        glViewport(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(shader);
        glUniform1f(glGetUniformLocation(shader, "uReal"), real);
        glUniform1f(glGetUniformLocation(shader, "uImag"), imag);
        glUniform1f(glGetUniformLocation(shader, "uZoom"), zoom);
        glUniform1f(glGetUniformLocation(shader, "uOffsetX"), offsetX);
        glUniform1f(glGetUniformLocation(shader, "uOffsetY"), offsetY);
        glUniform1i(glGetUniformLocation(shader, "uMaxIter"), maxIter);

        glBindVertexArray(vao);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
    }
    return 0;
}
