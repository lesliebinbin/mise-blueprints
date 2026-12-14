#include <GLFW/glfw3.h>
#include <cstdio>
#include <string_view>

int main(int argc, char** argv) {
    const bool single_frame = argc == 2 && std::string_view(argv[1]) == "--once";
    glfwSetErrorCallback([](int, const char* message) {
        std::fprintf(stderr, "GLFW: %s\n", message);
    });
    if (!glfwInit()) {
        return 1;
    }

    GLFWwindow* window = glfwCreateWindow(960, 640, "Hello World", nullptr, nullptr);
    if (!window) {
        glfwTerminate();
        return 1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    glClearColor(49.0f / 255, 77.0f / 255, 121.0f / 255, 1.0f);
    while (!glfwWindowShouldClose(window)) {
        glClear(GL_COLOR_BUFFER_BIT);
        glfwSwapBuffers(window);
        if (single_frame) {
            break;
        }
        glfwPollEvents();
    }

    glfwDestroyWindow(window);
    glfwTerminate();
}
