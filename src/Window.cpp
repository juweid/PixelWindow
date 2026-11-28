#include <glad/gl.h>

#include "PixelWindow/Window.h"

#include <stdexcept>
#include <utility>

namespace pw {

    namespace {

        class GlfwGuard {
        public:
            GlfwGuard() {
                if (!glfwInit()) {
                    throw std::runtime_error("Failed to initialize GLFW");
                }
            }

            ~GlfwGuard() {
                glfwTerminate();
            }

            GlfwGuard(const GlfwGuard&) = delete;
            GlfwGuard& operator=(const GlfwGuard&) = delete;
        };

        void ensureGlfwInitialized() {
            static const GlfwGuard guard;
            (void)guard;
        }

        void initGlad() {
            if (!gladLoadGL(reinterpret_cast<GLADloadfunc>(glfwGetProcAddress))) {
                throw std::runtime_error("Failed to initialize GLAD");
            }
        }

    }

    void Window::windowSizeCallback(GLFWwindow* window, int width, int height) {
        auto* w = static_cast<Window*>(glfwGetWindowUserPointer(window));
        if (w == nullptr) {
            return;
        }

        w->onResize(width, height);
        for (const auto& callback : w->windowResizeCallbacks) {
            callback(width, height);
        }
    }

    void Window::windowRefreshCallback(GLFWwindow* window) {
        auto* w = static_cast<Window*>(glfwGetWindowUserPointer(window));
        if (w == nullptr) {
            return;
        }

        for (const auto& callback : w->windowRefreshCallbacks) {
            callback();
        }
    }

    void Window::windowMouseCallback(GLFWwindow* window, int button, int action, int modes) {
        auto* w = static_cast<Window*>(glfwGetWindowUserPointer(window));
        if (w == nullptr) {
            return;
        }

        for (const auto& callback : w->windowMouseCallbacks) {
            callback(button, action, modes);
        }
    }

    bool Window::hasWindow() const noexcept {
        return this->handle != nullptr;
    }

    void Window::onResize(int /*width*/, int /*height*/) {}

    Window::Window(int width, int height, const char* title)
        : Window(width, height, title, true) {}

    Window::Window(int width, int height, const char* title, bool resizable) {
        ensureGlfwInitialized();

        glfwWindowHint(GLFW_RESIZABLE, resizable ? GLFW_TRUE : GLFW_FALSE);

        this->handle = glfwCreateWindow(width, height, title, nullptr, nullptr);
        if (this->handle == nullptr) {
            throw std::runtime_error("Failed to create GLFW window");
        }

        this->makeCurrent();

        glfwSetWindowUserPointer(this->handle, this);
        glfwSetFramebufferSizeCallback(this->handle, Window::windowSizeCallback);
        glfwSetWindowRefreshCallback(this->handle, Window::windowRefreshCallback);
        glfwSetMouseButtonCallback(this->handle, Window::windowMouseCallback);

        try {
            initGlad();
        } catch (...) {
            glfwDestroyWindow(this->handle);
            this->handle = nullptr;
            throw;
        }
    }

    Window::~Window() {
        if (this->handle != nullptr) {
            glfwDestroyWindow(this->handle);
            this->handle = nullptr;
        }
    }

    Window::Window(Window&& other) noexcept {
        swap(*this, other);
    }

    Window& Window::operator=(Window&& other) noexcept {
        if (this != &other) {
            Window tmp(std::move(other));
            swap(*this, tmp);
        }
        return *this;
    }

    void swap(Window& w1, Window& w2) noexcept {
        using std::swap;

        if (w1.handle != nullptr) {
            glfwSetWindowUserPointer(w1.handle, &w2);
        }

        if (w2.handle != nullptr) {
            glfwSetWindowUserPointer(w2.handle, &w1);
        }

        swap(w1.handle, w2.handle);
        swap(w1.windowMouseCallbacks, w2.windowMouseCallbacks);
        swap(w1.windowRefreshCallbacks, w2.windowRefreshCallbacks);
        swap(w1.windowResizeCallbacks, w2.windowResizeCallbacks);
    }

    bool Window::isActive() const noexcept {
        if (this->handle == nullptr) {
            return false;
        }
        return !glfwWindowShouldClose(this->handle);
    }

    void Window::pollEvents() const noexcept {
        glfwPollEvents();
    }

    void Window::makeCurrent() const noexcept {
        glfwMakeContextCurrent(this->handle);
    }

    void Window::swapBuffers() const noexcept {
        glfwSwapBuffers(this->handle);
    }

    void Window::forceClose() noexcept {
        if (this->handle != nullptr) {
            glfwDestroyWindow(this->handle);
            this->handle = nullptr;
        }
    }

    void Window::addResizeCallback(std::function<void(int, int)> callback) {
        this->windowResizeCallbacks.push_back(std::move(callback));
    }

    void Window::addRefreshCallback(std::function<void(void)> callback) {
        this->windowRefreshCallbacks.push_back(std::move(callback));
    }

    void Window::addMouseCallback(std::function<void(int, int, int)> callback) {
        this->windowMouseCallbacks.push_back(std::move(callback));
    }

}
