// lab_exercise.cpp
// C++17 – OpenGL 3.3 Core Profile
// Implements all 5 exercises: window, texture loading, sphere mesh, shaders, rotation

#include <iostream>
#include <vector>
#include <cmath>

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <SOIL/SOIL.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

// ======================================================
// Vertex structure (Exercise 3)
// ======================================================
struct Vertex {
    float px, py, pz;   // Position
    float nx, ny, nz;   // Normal
    float u, v;         // Texture coordinates
};

// ======================================================
// Texture Loading Function (Exercise 2)
// ======================================================
GLuint loadTexture(const char* path)
{
    // Load image using SOIL
    int width, height, channels;
    unsigned char* image = SOIL_load_image(path, &width, &height, &channels, SOIL_LOAD_RGB);

    if (!image) {
        std::cerr << "Failed to load texture: " << path << std::endl;
        return 0;
    }

    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    // Upload image to GPU
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, width, height, 0,
                 GL_RGB, GL_UNSIGNED_BYTE, image);

    // Generate mipmaps
    glGenerateMipmap(GL_TEXTURE_2D);

    // Texture parameters
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    SOIL_free_image_data(image);
    glBindTexture(GL_TEXTURE_2D, 0);

    return texture;
}

// ======================================================
// Sphere Generation (Exercise 3)
// ======================================================
void generateSphere(float radius, int stacks, int slices,
                    std::vector<Vertex>& vertices,
                    std::vector<unsigned int>& indices)
{
    const float PI = 3.14159265359f;

    for (int i = 0; i <= stacks; ++i)
    {
        float v = (float)i / stacks;
        float phi = v * PI;

        for (int j = 0; j <= slices; ++j)
        {
            float u = (float)j / slices;
            float theta = u * 2.0f * PI;

            float x = sin(phi) * cos(theta);
            float y = cos(phi);
            float z = sin(phi) * sin(theta);

            Vertex vert;
            vert.px = radius * x;
            vert.py = radius * y;
            vert.pz = radius * z;

            vert.nx = x;
            vert.ny = y;
            vert.nz = z;

            // Flip U to correct east-west orientation
            vert.u = 1.0f - u;
            vert.v = v;

            vertices.push_back(vert);
        }
    }

    // Build indices
    for (int i = 0; i < stacks; ++i)
    {
        for (int j = 0; j < slices; ++j)
        {
            int i0 = i * (slices + 1) + j;
            int i1 = i0 + 1;
            int i2 = i0 + slices + 1;
            int i3 = i2 + 1;

            indices.push_back(i0);
            indices.push_back(i2);
            indices.push_back(i1);

            indices.push_back(i1);
            indices.push_back(i2);
            indices.push_back(i3);
        }
    }
}

// ======================================================
// Shader Compilation Helpers
// ======================================================
GLuint compileShader(GLenum type, const char* source)
{
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);

    int success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success)
    {
        char infoLog[512];
        glGetShaderInfoLog(shader, 512, nullptr, infoLog);
        std::cerr << "Shader compile error:\n" << infoLog << std::endl;
    }

    return shader;
}

GLuint createProgram(const char* vsSource, const char* fsSource)
{
    GLuint vs = compileShader(GL_VERTEX_SHADER, vsSource);
    GLuint fs = compileShader(GL_FRAGMENT_SHADER, fsSource);

    GLuint program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);

    int success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success)
    {
        char infoLog[512];
        glGetProgramInfoLog(program, 512, nullptr, infoLog);
        std::cerr << "Program link error:\n" << infoLog << std::endl;
    }

    glDeleteShader(vs);
    glDeleteShader(fs);

    return program;
}

// ======================================================
// GLSL Shader Sources (Exercise 4)
// ======================================================
const char* vertexShaderSource = R"(#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTex;

uniform mat4 model;
uniform mat4 view;
uniform mat4 proj;

out vec3 vNormal;
out vec2 vTex;

void main()
{
    vNormal = mat3(transpose(inverse(model))) * aNormal;
    vTex = aTex;
    gl_Position = proj * view * model * vec4(aPos, 1.0);
}
)";

const char* fragmentShaderSource = R"(#version 330 core
in vec3 vNormal;
in vec2 vTex;

out vec4 fragColor;

uniform sampler2D earthTex;

void main()
{
    vec3 lightDir = normalize(vec3(1.0, 1.0, 1.0));
    float diff = max(dot(normalize(vNormal), lightDir), 0.2);

    vec4 texColor = texture(earthTex, vTex);
    fragColor = texColor * diff;
}
)";

// ======================================================
// Main (Exercises 1–5)
// ======================================================
int main()
{
    // ----------------------------
    // Exercise 1 – Window & Context
    // ----------------------------
    if (!glfwInit()) {
        std::cerr << "Failed to init GLFW\n";
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(800, 600, "Textured Earth Lab", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create window\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // Enable vsync

    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) {
        std::cerr << "Failed to init GLEW\n";
        return -1;
    }

    glEnable(GL_DEPTH_TEST);

    // ----------------------------
    // Exercise 2 – Load Texture
    // ----------------------------
    GLuint earthTexture = loadTexture("earth.jpg");

    // ----------------------------
    // Exercise 3 – Sphere Mesh
    // ----------------------------
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;

    generateSphere(1.0f, 50, 50, vertices, indices);

    GLuint VAO, VBO, EBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex),
                 vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int),
                 indices.data(), GL_STATIC_DRAW);

    // Position
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
    glEnableVertexAttribArray(0);

    // Normal
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    // Texcoords
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(6 * sizeof(float)));
    glEnableVertexAttribArray(2);

    glBindVertexArray(0);

    // ----------------------------
    // Exercise 4 – Shaders
    // ----------------------------
    GLuint shaderProgram = createProgram(vertexShaderSource, fragmentShaderSource);

    // ----------------------------
    // Render Loop
    // ----------------------------
    while (!glfwWindowShouldClose(window))
    {
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        glViewport(0, 0, width, height);

        glClearColor(0.02f, 0.02f, 0.08f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(shaderProgram);

        // Bind texture
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, earthTexture);
        glUniform1i(glGetUniformLocation(shaderProgram, "earthTex"), 0);

        // Matrices
        float t = glfwGetTime();

        glm::mat4 model = glm::rotate(glm::mat4(1.0f),
                                      t * 0.3f,
                                      glm::vec3(0, 1, 0));

        glm::mat4 view = glm::lookAt(glm::vec3(0, 0, 3),
                                     glm::vec3(0, 0, 0),
                                     glm::vec3(0, 1, 0));

        glm::mat4 proj = glm::perspective(glm::radians(45.0f),
                                          (float)width / height,
                                          0.1f,
                                          100.0f);

        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "model"),
                           1, GL_FALSE, glm::value_ptr(model));
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "view"),
                           1, GL_FALSE, glm::value_ptr(view));
        glUniformMatrix4fv(glGetUniformLocation(shaderProgram, "proj"),
                           1, GL_FALSE, glm::value_ptr(proj));

        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, indices.size(), GL_UNSIGNED_INT, nullptr);
        glBindVertexArray(0);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();
    return 0;
}