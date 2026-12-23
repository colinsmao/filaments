#include "point_renderer.h"
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>

int main() {
    if (!glfwInit()) return 1;
    glfwWindowHint(GLFW_VISIBLE, GLFW_FALSE);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    GLFWwindow* window = glfwCreateWindow(320, 240, "Perspective test", nullptr, nullptr);
    if (!window) { glfwTerminate(); return 1; }
    glfwMakeContextCurrent(window);
    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        glfwDestroyWindow(window); glfwTerminate(); return 1;
    }
    int result = 0;
    try {
        PointRenderer points;
        // Startup can render frames before the Python worker uploads any stars.
        points.drawCubes(glm::mat4(1), 1);
        points.drawLuminousBoxes(glm::mat4(1), glm::vec3(0));
        points.draw(glm::mat4(1), 1, 120);
        glFinish();
        if (glGetError() != GL_NO_ERROR) throw std::runtime_error("Empty startup draw caused an OpenGL error");
        points.setPoints({{{-0.8f, 0, -4}, {1, 0, 0}, 0.2f}, {{1.6f, 0, -8}, {0, 1, 0}, 0.2f}});
        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        glViewport(0, 0, width, height);
        glEnable(GL_PROGRAM_POINT_SIZE);
        glEnable(GL_DEPTH_TEST);
        glClearColor(0, 0, 0, 1);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        const auto projection = glm::perspective(glm::radians(45.0f), float(width) / height, 0.01f, 100.0f);
        points.draw(projection, 1.0f, height * 0.5f * projection[1][1], false);
        std::vector<unsigned char> pixels(static_cast<size_t>(width) * height * 3);
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
        size_t nearPixels = 0, farPixels = 0;
        for (size_t i = 0; i < pixels.size(); i += 3) {
            if (pixels[i] > 200 && pixels[i + 1] < 20) ++nearPixels;
            if (pixels[i + 1] > 200 && pixels[i] < 20) ++farPixels;
        }
        // Twice the depth means half the diameter and roughly one quarter area.
        if (farPixels < 16 || nearPixels < 3 * farPixels || nearPixels > 5 * farPixels)
            throw std::runtime_error("Near/far point footprints do not follow perspective");
        if (glGetError() != GL_NO_ERROR) throw std::runtime_error("OpenGL error in perspective test");
        std::cout << "Perspective verified: near " << nearPixels << " pixels, far " << farPixels << " pixels\n";
        const auto read = [&]() {
            glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels.data());
        };
        const auto checkSizeRatio = [&]() {
            read();
            size_t red = 0, green = 0;
            for (size_t i = 0; i < pixels.size(); i += 3) {
                if (pixels[i] > 40 && pixels[i + 1] == 0) ++red;
                if (pixels[i + 1] > 40 && pixels[i] == 0) ++green;
            }
            if (green < 16 || red < 3 * green || red > 5 * green)
                throw std::runtime_error("Individual star sizes did not control their visible footprints");
        };
        points.setPoints({{{-0.8f, 0, -4}, {1, 0, 0}, 0.4f}, {{0.8f, 0, -4}, {0, 1, 0}, 0.2f}});
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        points.draw(projection, 1, height * 0.5f * projection[1][1], false);
        checkSizeRatio();
        // Same buffer, different VAO/program: tests per-instance offsets and sizes.
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        points.drawCubes(projection, 1);
        checkSizeRatio();

        // A rod must change its visible footprint when switching X/Y/Z axes.
        for (int axis = 0; axis < 3; ++axis) {
            glm::vec3 shape(.125f);
            shape[axis] = 1;
            points.setPoints({{{0, 0, -4}, {1, 1, 1}, 1, shape}});
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            points.drawCubes(projection, 1);
            read();
            int minX = width, maxX = -1, minY = height, maxY = -1;
            for (int y = 0; y < height; ++y) for (int x = 0; x < width; ++x) {
                if (pixels[(y * width + x) * 3] > 100) {
                    minX = std::min(minX, x); maxX = std::max(maxX, x);
                    minY = std::min(minY, y); maxY = std::max(maxY, y);
                }
            }
            const int w = maxX-minX+1, h = maxY-minY+1;
            if (w < 4 || h < 4 || (axis == 0 && w < 6*h) || (axis == 1 && h < 6*w) ||
                (axis == 2 && (w != h || w > 16)))
                throw std::runtime_error("Rod XYZ dimension multipliers did not control the rendered cuboid");
        }

        points.setPoints({{{0, 0, 0}, {1, 1, 1}, 1}});
        // Turning to the opposite horizontal faces must keep the same block tones.
        for (float side : {1.0f, -1.0f}) {
            const auto view = glm::lookAt(glm::vec3(3 * side, 2, 4 * side), glm::vec3(0), glm::vec3(0, 1, 0));
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            points.drawCubes(projection * view, 1);
            read();
            size_t dark = 0, medium = 0, bright = 0;
            for (size_t i = 0; i < pixels.size(); i += 3) {
                const int light = pixels[i];
                if (light >= 207 && light <= 211) ++dark;
                if (light >= 233 && light <= 237) ++medium;
                if (light >= 253) ++bright;
            }
            if (dark < 100 || medium < 100 || bright < 100)
                throw std::runtime_error("Cube faces are missing or do not have distinct lighting");
        }
        // Drawing the farther star last must still leave the near star in front.
        points.setPoints({{{0, 0, -4}, {1, 0, 0}, 0.8f}, {{0, 0, -6}, {0, 1, 0}, 0.8f}});
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        points.drawCubes(projection, 1);
        read();
        const auto center = (static_cast<size_t>(height / 2) * width + width / 2) * 3;
        if (pixels[center] < 150 || pixels[center + 1] != 0)
            throw std::runtime_error("Overlapping cubes did not respect depth");
        if (glGetError() != GL_NO_ERROR) throw std::runtime_error("OpenGL error in cube test");
        std::cout << "Per-star point/cube sizes, shaded faces, instancing and overlap depth verified\n";

        const auto opaqueBaseline = pixels;
        // An odd viewport puts its middle sample exactly on the optical axis.
        glViewport(0, 0, width - (width % 2 == 0), height - (height % 2 == 0));
        using RGB = std::array<GLubyte, 3>;
        const auto pixelAt = [](int x, int y) {
            RGB rgb{};
            glReadPixels(x, y, 1, 1, GL_RGB, GL_UNSIGNED_BYTE, rgb.data());
            return rgb;
        };
        const auto luminous = [&](const std::vector<Point>& boxes, const glm::mat4& matrix,
                                  const glm::vec3& eye) {
            points.setPoints(boxes);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
            points.drawLuminousBoxes(matrix, eye);
            return pixelAt((width - 1) / 2, (height - 1) / 2);
        };
        const auto expectRGB = [](RGB actual, RGB expected, const char* message) {
            for (size_t i = 0; i < actual.size(); ++i)
                if (std::abs(int(actual[i]) - int(expected[i])) > 2)
                    throw std::runtime_error(message);
        };
        const glm::vec3 origin(0);
        const Point unit{{0, 0, -4.5f}, {.16f, 0, 0}, 2, {1, .5f, .5f}};
        Point adjacent = unit, twice = unit;
        adjacent.position.z = -5.5f; // Shares the far plane of the first box.
        twice.position.z = -5;
        twice.shape.z = 1;
        expectRGB(luminous({unit}, projection, origin), {41, 0, 0}, "Incorrect unit-box emission");
        const RGB doubled = luminous({twice}, projection, origin);
        expectRGB(doubled, {82, 0, 0}, "Doubling box length did not double emission");
        expectRGB(luminous({unit, adjacent}, projection, origin), doubled,
                  "Adjacent luminous boxes do not match one double-length box");
        expectRGB(pixelAt(0, 0), {0, 0, 0}, "Luminous box lit pixels outside its silhouette");

        const Point overlap{{0, 0, -4.75f}, {.08f, .2f, .04f}, 2, {1, .5f, .5f}};
        const RGB accumulated = luminous({unit, overlap}, projection, origin);
        expectRGB(accumulated, {61, 51, 10}, "Overlapping luminous boxes did not add");
        expectRGB(luminous({overlap, unit}, projection, origin), accumulated,
                  "Overlapping luminous boxes depend on submission order");

        const glm::vec3 aim(3, 0, -4);
        const auto oblique = projection * glm::lookAt(origin, aim, glm::vec3(0, 1, 0));
        // The central ray's Z component is -0.8, so a one-unit Z slab is 1.25 units long.
        expectRGB(luminous({{aim, {.2f, .1f, .05f}, 2, {1, 1, .5f}}}, oblique, origin),
                  {64, 32, 16}, "Oblique luminous ray did not use physical path length");
        expectRGB(luminous({{{3.5f, 0, -3.5f}, {1, 1, 1}, 1}}, oblique, origin),
                  {0, 0, 0}, "A ray grazing a box edge contributed emission");

        const glm::vec3 insideEye(1, 2, 3);
        const auto inside = projection * glm::lookAt(insideEye, glm::vec3(1, 2, 2), glm::vec3(0, 1, 0));
        const Point surround{{1, 2, 3.25f}, {.4f, .2f, 0}, 2, {1, 1, .5f}};
        expectRGB(luminous({surround}, inside, insideEye), {26, 13, 0},
                  "Inside-camera ray was not limited to the eye-to-exit segment");

        // Use non-default culling and blending to catch accidental state inheritance/leaks.
        glEnable(GL_CULL_FACE);
        glFrontFace(GL_CW);
        glCullFace(GL_FRONT_AND_BACK);
        glBlendEquationSeparate(GL_FUNC_REVERSE_SUBTRACT, GL_FUNC_SUBTRACT);
        glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_DST_ALPHA, GL_ZERO);
        const auto getInt = [](GLenum name) {
            GLint value = 0;
            glGetIntegerv(name, &value);
            return value;
        };
        const GLint programBefore = getInt(GL_CURRENT_PROGRAM), vaoBefore = getInt(GL_VERTEX_ARRAY_BINDING);
        expectRGB(luminous({{{0, 0, -2}, {.16f, 0, 0}, 1}}, projection, origin),
                  {41, 0, 0}, "Luminous draw inherited caller culling or blend equations");
        if (glIsEnabled(GL_BLEND) || !glIsEnabled(GL_DEPTH_TEST) || !glIsEnabled(GL_CULL_FACE) ||
            getInt(GL_FRONT_FACE) != GL_CW || getInt(GL_CULL_FACE_MODE) != GL_FRONT_AND_BACK ||
            getInt(GL_BLEND_EQUATION_RGB) != GL_FUNC_REVERSE_SUBTRACT ||
            getInt(GL_BLEND_EQUATION_ALPHA) != GL_FUNC_SUBTRACT ||
            getInt(GL_BLEND_SRC_RGB) != GL_SRC_ALPHA || getInt(GL_BLEND_DST_RGB) != GL_ONE_MINUS_SRC_ALPHA ||
            getInt(GL_BLEND_SRC_ALPHA) != GL_DST_ALPHA || getInt(GL_BLEND_DST_ALPHA) != GL_ZERO ||
            getInt(GL_CURRENT_PROGRAM) != programBefore || getInt(GL_VERTEX_ARRAY_BINDING) != vaoBefore)
            throw std::runtime_error("Luminous draw did not restore OpenGL state");
        glFrontFace(GL_CCW);
        glCullFace(GL_BACK);
        glDisable(GL_CULL_FACE);
        glViewport(0, 0, width, height);
        // Clear only color: the nearer emitter must have left no depth to occlude the opaque cubes.
        glClear(GL_COLOR_BUFFER_BIT);
        points.setPoints({{{0, 0, -4}, {1, 0, 0}, 0.8f}, {{0, 0, -6}, {0, 1, 0}, 0.8f}});
        points.drawCubes(projection, 1);
        read();
        if (pixels != opaqueBaseline) throw std::runtime_error("Luminous draw changed the opaque cube pass");
        if (glGetError() != GL_NO_ERROR) throw std::runtime_error("OpenGL error in luminous box test");
        std::cout << "Luminous path lengths, additive overlap, grazing, inside view and opaque isolation verified\n";

        std::vector<Point> largeCloud(100000);
        for (size_t i = 0; i < largeCloud.size(); ++i) {
            largeCloud[i] = {{float(i % 100) * 0.04f - 2, float((i / 100) % 100) * 0.04f - 2,
                             -4.0f - float(i / 10000) * 0.04f}, {1, 0.8f, 0.5f}, 0.04f};
        }
        points.setPoints(largeCloud);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        points.drawCubes(projection, 1);
        glFinish();
        if (glGetError() != GL_NO_ERROR) throw std::runtime_error("Large instanced draw failed");
        std::cout << "100,000-star cube draw passed\n";
    } catch (const std::exception& error) { std::cerr << error.what() << '\n'; result = 1; }
    glfwDestroyWindow(window);
    glfwTerminate();
    return result;
}
