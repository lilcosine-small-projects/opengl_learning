#include <iostream>
#include <cmath>
#include <glad/glad.h>
#include <GLFW/glfw3.h>

const char* vertexShaderSource =
"#version 330 core\n"
"layout (location = 0) in vec3 aPos;\n"
"layout (location = 1) in vec3 aColor;\n"
"uniform mat4 model;\n"
"out vec3 color;\n"
"void main()\n"
"{\n"
"    gl_Position = model * vec4(aPos, 1.0);\n"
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

void matMul(const float A[16], const float B[16], float out[16])
{
    for (int i = 0; i < 16; i++) out[i] = 0.0f;
    for (int col = 0; col < 4; col++)
        for (int row = 0; row < 4; row++)
            for (int k = 0; k < 4; k++)
                out[col*4 + row] += A[k*4 + row] * B[col*4 + k];
}

void makeTranslation(float tx, float ty, float tz, float out[16])
{
    float m[16] = {
        1,0,0,0,
        0,1,0,0,
        0,0,1,0,
        tx,ty,tz,1
    };
    for (int i = 0; i < 16; i++) out[i] = m[i];
}

void makeRotation(float angle, float ax, float ay, float az, float out[16])
{
    float c = cosf(angle), s = sinf(angle), t = 1.0f - c;
    out[0]  = t*ax*ax + c;     out[1]  = t*ax*ay + s*az; out[2]  = t*ax*az - s*ay; out[3]  = 0;
    out[4]  = t*ax*ay - s*az;  out[5]  = t*ay*ay + c;    out[6]  = t*ay*az + s*ax; out[7]  = 0;
    out[8]  = t*ax*az + s*ay;  out[9]  = t*ay*az - s*ax; out[10] = t*az*az + c;    out[11] = 0;
    out[12] = 0;               out[13] = 0;               out[14] = 0;              out[15] = 1;
}

void rotateCubeAroundPivot(
    float cubeModel[16],
    float angle,
    float ax, float ay, float az,
    float px, float py, float pz)
{
    float toOrigin[16], back[16], rot[16], tmp1[16], tmp2[16];
    makeTranslation(-px, -py, -pz, toOrigin);
    makeTranslation( px,  py,  pz, back);
    makeRotation(angle, ax, ay, az, rot);

    matMul(toOrigin, cubeModel, tmp1);
    matMul(rot,      tmp1,      tmp2);
    matMul(back,     tmp2,      tmp1);
    for (int i = 0; i < 16; i++) cubeModel[i] = tmp1[i];
}

const float PI            = 3.14159265f;
const float MOVE_DURATION = 0.3f;

struct Move
{
    bool  active     = false;
    int   targets[4] = {};
    int   numTargets = 0;
    float axis[3]    = {};
    float pivot[3]   = {};
    float totalAngle = PI;
    float angleDone  = 0.0f;
};

Move currentMove;

char moveQueue[8];
int  queueHead = 0;
int  queueTail = 0;

bool queueFull()  { return (queueTail + 1) % 8 == queueHead; }
bool queueEmpty() { return queueHead == queueTail; }

void enqueueMove(char face)
{
    if (!queueFull())
    {
        moveQueue[queueTail] = face;
        queueTail = (queueTail + 1) % 8;
    }
}

char dequeueMove()
{
    char c = moveQueue[queueHead];
    queueHead = (queueHead + 1) % 8;
    return c;
}

Move buildMove(char face, float cubeX[4], float cubeY[4])
{
    Move m;
    m.active     = true;
    m.totalAngle = PI;
    m.angleDone  = 0.0f;

    auto isTop    = [&](int i){ return cubeY[i] >  0.0f; };
    auto isBottom = [&](int i){ return cubeY[i] <  0.0f; };
    auto isLeft   = [&](int i){ return cubeX[i] <  0.0f; };
    auto isRight  = [&](int i){ return cubeX[i] >  0.0f; };

    switch (face)
    {
        case 'U':
            m.numTargets = 0;
            for (int i = 0; i < 4; i++) if (isTop(i))    m.targets[m.numTargets++] = i;
            m.axis[0]=0; m.axis[1]=1; m.axis[2]=0;
            m.pivot[0]=0; m.pivot[1]=0.55f; m.pivot[2]=0;
            break;
        case 'D':
            m.numTargets = 0;
            for (int i = 0; i < 4; i++) if (isBottom(i)) m.targets[m.numTargets++] = i;
            m.axis[0]=0; m.axis[1]=1; m.axis[2]=0;
            m.pivot[0]=0; m.pivot[1]=-0.55f; m.pivot[2]=0;
            break;
        case 'L':
            m.numTargets = 0;
            for (int i = 0; i < 4; i++) if (isLeft(i))   m.targets[m.numTargets++] = i;
            m.axis[0]=1; m.axis[1]=0; m.axis[2]=0;
            m.pivot[0]=-0.55f; m.pivot[1]=0; m.pivot[2]=0;
            break;
        case 'R':
            m.numTargets = 0;
            for (int i = 0; i < 4; i++) if (isRight(i))  m.targets[m.numTargets++] = i;
            m.axis[0]=1; m.axis[1]=0; m.axis[2]=0;
            m.pivot[0]=0.55f; m.pivot[1]=0; m.pivot[2]=0;
            break;
        case 'F':
        case 'B':
            m.numTargets = 4;
            for (int i = 0; i < 4; i++) m.targets[i] = i;
            m.axis[0]=0; m.axis[1]=0; m.axis[2]=1;
            m.pivot[0]=0; m.pivot[1]=0; m.pivot[2]=0;
            break;
    }
    return m;
}

void finalizeMovePositions(const Move& m, float cubeX[4], float cubeY[4])
{
    for (int n = 0; n < m.numTargets; n++)
    {
        int i = m.targets[n];
        if (m.axis[2] != 0.0f)
        {
            cubeX[i] = -cubeX[i];
            cubeY[i] = -cubeY[i];
        }
        else if (m.axis[1] != 0.0f)
        {
            cubeX[i] = -cubeX[i];
        }
        else if (m.axis[0] != 0.0f)
        {
            cubeY[i] = -cubeY[i];
        }
    }
}

int main()
{
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(800, 800, "Rubik 2x2 - U/D/L/R/F/B", nullptr, nullptr);
    if (!window) { glfwTerminate(); return -1; }
    glfwMakeContextCurrent(window);

    if (!gladLoadGL()) { std::cout << "GLAD failed\n"; return -1; }
    glViewport(0, 0, 800, 800);
    glEnable(GL_DEPTH_TEST);

    GLuint vs = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vs, 1, &vertexShaderSource, nullptr);
    glCompileShader(vs);
    GLuint fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fs, 1, &fragmentShaderSource, nullptr);
    glCompileShader(fs);
    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    glDeleteShader(vs);
    glDeleteShader(fs);

    GLuint modelLoc = glGetUniformLocation(prog, "model");

    GLfloat vertices[] =
    {
        // Top face (white)
         0.25f,  0.25f,  0.25f,  1.0f, 1.0f, 1.0f,
         0.25f,  0.25f, -0.25f,  1.0f, 1.0f, 1.0f,
        -0.25f,  0.25f,  0.25f,  1.0f, 1.0f, 1.0f,
        -0.25f,  0.25f, -0.25f,  1.0f, 1.0f, 1.0f,
        // Bottom face (yellow)
         0.25f, -0.25f,  0.25f,  1.0f, 1.0f, 0.0f,
         0.25f, -0.25f, -0.25f,  1.0f, 1.0f, 0.0f,
        -0.25f, -0.25f,  0.25f,  1.0f, 1.0f, 0.0f,
        -0.25f, -0.25f, -0.25f,  1.0f, 1.0f, 0.0f,
        // Back face (blue)
         0.25f,  0.25f,  0.25f,  0.0f, 0.0f, 1.0f,
         0.25f, -0.25f,  0.25f,  0.0f, 0.0f, 1.0f,
        -0.25f,  0.25f,  0.25f,  0.0f, 0.0f, 1.0f,
        -0.25f, -0.25f,  0.25f,  0.0f, 0.0f, 1.0f,
        // Front face (green)
         0.25f,  0.25f, -0.25f,  0.0f, 1.0f, 0.0f,
         0.25f, -0.25f, -0.25f,  0.0f, 1.0f, 0.0f,
        -0.25f,  0.25f, -0.25f,  0.0f, 1.0f, 0.0f,
        -0.25f, -0.25f, -0.25f,  0.0f, 1.0f, 0.0f,
        // Left face (orange)
        -0.25f,  0.25f,  0.25f,  1.0f, 0.647f, 0.0f,
        -0.25f,  0.25f, -0.25f,  1.0f, 0.647f, 0.0f,
        -0.25f, -0.25f,  0.25f,  1.0f, 0.647f, 0.0f,
        -0.25f, -0.25f, -0.25f,  1.0f, 0.647f, 0.0f,
        // Right face (red)
         0.25f,  0.25f,  0.25f,  1.0f, 0.0f, 0.0f,
         0.25f,  0.25f, -0.25f,  1.0f, 0.0f, 0.0f,
         0.25f, -0.25f,  0.25f,  1.0f, 0.0f, 0.0f,
         0.25f, -0.25f, -0.25f,  1.0f, 0.0f, 0.0f,
    };

    GLuint indices[] =
    {
        0,1,2,    1,2,3,
        4,5,6,    5,6,7,
        8,9,10,   9,10,11,
        12,13,14, 13,14,15,
        16,17,18, 17,18,19,
        20,21,22, 21,22,23,
    };

    GLuint VAO, VBO, EBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6*sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6*sizeof(float), (void*)(3*sizeof(float)));
    glEnableVertexAttribArray(1);
    glBindVertexArray(0);

    float cubeX[4] = { -0.55f,  0.55f, -0.55f,  0.55f };
    float cubeY[4] = {  0.55f,  0.55f, -0.55f, -0.55f };

    float cubeModel[4][16];
    for (int i = 0; i < 4; i++)
        makeTranslation(cubeX[i], cubeY[i], 0.0f, cubeModel[i]);

    bool uWasUp = true, dWasUp = true, lWasUp = true;
    bool rWasUp = true, fWasUp = true, bWasUp = true;

    float lastTime   = 0.0f;
    int   indexCount = (int)(sizeof(indices) / sizeof(indices[0]));

    while (!glfwWindowShouldClose(window))
    {
        float currentTime = (float)glfwGetTime();
        float deltaTime   = currentTime - lastTime;
        lastTime = currentTime;

        auto oneShot = [&](int key, bool& wasUp, char face)
        {
            bool pressed = glfwGetKey(window, key) == GLFW_PRESS;
            if (pressed && wasUp)
                enqueueMove(face);
            wasUp = !pressed;
        };
        oneShot(GLFW_KEY_U, uWasUp, 'U');
        oneShot(GLFW_KEY_D, dWasUp, 'D');
        oneShot(GLFW_KEY_L, lWasUp, 'L');
        oneShot(GLFW_KEY_R, rWasUp, 'R');
        oneShot(GLFW_KEY_F, fWasUp, 'F');
        oneShot(GLFW_KEY_B, bWasUp, 'B');

        if (!currentMove.active && !queueEmpty())
            currentMove = buildMove(dequeueMove(), cubeX, cubeY);

        if (currentMove.active)
        {
            float step      = (PI / MOVE_DURATION) * deltaTime;
            float remaining = currentMove.totalAngle - currentMove.angleDone;
            if (step >= remaining)
            {
                step = remaining;
                currentMove.active = false;
            }
            currentMove.angleDone += step;

            for (int n = 0; n < currentMove.numTargets; n++)
            {
                int i = currentMove.targets[n];
                rotateCubeAroundPivot(
                    cubeModel[i], step,
                    currentMove.axis[0],  currentMove.axis[1],  currentMove.axis[2],
                    currentMove.pivot[0], currentMove.pivot[1], currentMove.pivot[2]);
            }

            if (!currentMove.active)
                finalizeMovePositions(currentMove, cubeX, cubeY);
        }

        glClearColor(0.07f, 0.13f, 0.17f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUseProgram(prog);

        glBindVertexArray(VAO);
        for (int i = 0; i < 4; i++)
        {
            glUniformMatrix4fv(modelLoc, 1, GL_FALSE, cubeModel[i]);
            glDrawElements(GL_TRIANGLES, indexCount, GL_UNSIGNED_INT, 0);
        }

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteBuffers(1, &EBO);
    glDeleteBuffers(1, &VBO);
    glDeleteVertexArrays(1, &VAO);
    glDeleteProgram(prog);
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
