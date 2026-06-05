#include <iostream>
#include <cmath>

#include <glad/glad.h>
#include <GLFW/glfw3.h>

const char* vertexShaderSource =
"#version 330 core\n"
"layout (location = 0) in vec3 aPos;\n"
"layout (location = 1) in vec3 aColor;\n"
"uniform mat4 transform;\n"
"out vec3 color;\n"
"void main()\n"
"{\n"
"    gl_Position = transform * vec4(aPos, 1.0);\n"
"    color = aColor;\n"
"}\n";

const char* fragmentShaderSource =
"#version 330 core\n"
"in vec3 color;\n"
"out vec4 FragColor;\n"
"void main()\n"
"{\n"
"    FragColor = vec4(color, 1.0);\n"
"}\n";

int main()
{
    glfwInit();

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window =
        glfwCreateWindow(800, 800, "Camera Tetrahedron", nullptr, nullptr);

    if (!window)
    {
        std::cout << "Failed to create GLFW window\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);

    if (!gladLoadGL())
    {
        std::cout << "Failed to initialize GLAD\n";
        return -1;
    }

    glViewport(0, 0, 800, 800);

    glEnable(GL_DEPTH_TEST);

    GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertexShader, 1, &vertexShaderSource, nullptr);
    glCompileShader(vertexShader);

    GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragmentShader, 1, &fragmentShaderSource, nullptr);
    glCompileShader(fragmentShader);

    GLuint shaderProgram = glCreateProgram();
    glAttachShader(shaderProgram, vertexShader);
    glAttachShader(shaderProgram, fragmentShader);
    glLinkProgram(shaderProgram);

    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    GLfloat vertices[] =
    {
      // Top face (white)
      0.5f,  0.5f,  0.5f,  1.0f, 1.0f, 1.0f, // front top right 
      0.5f,  0.5f, -0.5f,  1.0f, 1.0f, 1.0f, // back top right
      -0.5f,  0.5f,  0.5f,  1.0f, 1.0f, 1.0f, // front top left
      -0.5f,  0.5f, -0.5f,  1.0f, 1.0f, 1.0f, // back top left
  
      // Bottom face (yellow)
      0.5f, -0.5f,  0.5f,  1.0f, 1.0f, 0.0f, // front bottom right
      0.5f, -0.5f, -0.5f,  1.0f, 1.0f, 0.0f, // back bottom right
      -0.5f, -0.5f,  0.5f,  1.0f, 1.0f, 0.0f, // front bottom left
      -0.5f, -0.5f, -0.5f,  1.0f, 1.0f, 0.0f, // back bottom left

      // back face (blue)
      0.5f,  0.5f,  0.5f,  0.0f, 0.0f, 1.0f, // top right
      0.5f, -0.5f,  0.5f,  0.0f, 0.0f, 1.0f, // bottom right
      -0.5f,  0.5f,  0.5f,  0.0f, 0.0f, 1.0f, // top left
      -0.5f, -0.5f,  0.5f,  0.0f, 0.0f, 1.0f, // bottom left

      // Front face (green)
      0.5f,  0.5f, -0.5f,  0.0f, 1.0f, 0.0f, // top right
      0.5f, -0.5f, -0.5f,  0.0f, 1.0f, 0.0f, // bottom right
      -0.5f,  0.5f, -0.5f,  0.0f, 1.0f, 0.0f, // top left
      -0.5f, -0.5f, -0.5f,  0.0f, 1.0f, 0.0f, // bottom left

      // Left face (orange)
      -0.5f,  0.5f,  0.5f,  1.0f, 0.647f, 0.0f, // front top
      -0.5f,  0.5f, -0.5f,  1.0f, 0.647f, 0.0f, // back top
      -0.5f, -0.5f,  0.5f,  1.0f, 0.647f, 0.0f, // front bottom
      -0.5f, -0.5f, -0.5f,  1.0f, 0.647f, 0.0f, // back bottom

      // Right face (red)
      0.5f,  0.5f,  0.5f,  1.0f, 0.0f, 0.0f, // front top
      0.5f,  0.5f, -0.5f,  1.0f, 0.0f, 0.0f, // back top
      0.5f, -0.5f,  0.5f,  1.0f, 0.0f, 0.0f, // front bottom
      0.5f, -0.5f, -0.5f,  1.0f, 0.0f, 0.0f, // back bottom
    };

    GLuint indices[] =
    {
      0,1,2,
      1,2,3,

      4,5,6,
      5,6,7,

      8,9,10,
      9,10,11,

      12,13,14,
      13,14,15,

      16,17,18,
      17,18,19,

      20,21,22,
      21,22,23

    };

    GLuint VAO, VBO, EBO;

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(
        GL_ARRAY_BUFFER,
        sizeof(vertices),
        vertices,
        GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(
        GL_ELEMENT_ARRAY_BUFFER,
        sizeof(indices),
        indices,
        GL_STATIC_DRAW);

    glVertexAttribPointer(
        0,
        3,
        GL_FLOAT,
        GL_FALSE,
        6 * sizeof(float),
        (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(
        1,
        3,
        GL_FLOAT,
        GL_FALSE,
        6 * sizeof(float),
        (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);

    GLuint transformLoc =
        glGetUniformLocation(shaderProgram, "transform");

    float yaw = 0.0f;
    float pitch = 0.0f;
    float speed = 1.5f;

    float lastTime = 0.0f;


    while (!glfwWindowShouldClose(window))
    {
        float currentTime = (float)glfwGetTime();
        float deltaTime = currentTime - lastTime;
        lastTime = currentTime;

        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
          yaw   -= speed * deltaTime;
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
          yaw   += speed * deltaTime;
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
          pitch += speed * deltaTime;
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
          pitch -= speed * deltaTime;

        float rotY[16] =
        {
             cosf(yaw), 0.0f, sinf(yaw), 0.0f,
             0.0f,        1.0f, 0.0f,        0.0f,
            -sinf(yaw), 0.0f, cosf(yaw), 0.0f,
             0.0f,        0.0f, 0.0f,        1.0f
        };

        float rotX[16] =
        {
          1.0f,  0.0f, 0.0f, 0.0f,
          0.0f,  cosf(pitch), -sinf(pitch), 0.0f,
          0.0f,  sinf(pitch),  cosf(pitch), 0.0f,
          0.0f,  0.0f, 0.0f, 1.0f
        };

        float transform[16] = {};
        for (int row = 0; row < 4; row++){
          for (int col = 0; col < 4; col++){
            for (int k = 0; k < 4; k++){
              transform[row * 4 + col] += rotX[row * 4 + k] * rotY[k * 4 + col];
            }
          }
        }

        glClearColor(0.07f, 0.13f, 0.17f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glUseProgram(shaderProgram);

        glUniformMatrix4fv(
            transformLoc,
            1,
            GL_TRUE,
            transform);

        glBindVertexArray(VAO);

        glDrawElements(
            GL_TRIANGLES,
            (GLsizei)(sizeof(indices) / sizeof(indices[0])),
            GL_UNSIGNED_INT,
            0);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteBuffers(1, &EBO);
    glDeleteBuffers(1, &VBO);
    glDeleteVertexArrays(1, &VAO);
    glDeleteProgram(shaderProgram);

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}
