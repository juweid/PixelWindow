#include <glad/gl.h>

#include "PixelWindow/PixelWindow.h"

#include <cassert>
#include <stdexcept>
#include <string>
#include <utility>

namespace pw {

    namespace {

        constexpr float vertices[12] = {
            -1.0f,  1.0f, // topLeft
             1.0f,  1.0f, // topRight
            -1.0f, -1.0f, // bottomLeft
            -1.0f, -1.0f, // bottomLeft
             1.0f,  1.0f, // topRight
             1.0f, -1.0f  // bottomRight
        };

        constexpr float texCoords[12] = {
            0.0f, 0.0f,
            1.0f, 0.0f,
            0.0f, 1.0f,
            0.0f, 1.0f,
            1.0f, 0.0f,
            1.0f, 1.0f
        };

        const char* const vertexShaderSource =
            "#version 420\n"
            "layout(location = 0) in vec2 vp;\n"
            "layout(location = 1) in vec2 texin;\n"
            "out vec2 texcoord;\n"
            "void main() {\n"
            "    gl_Position = vec4(vp, 0.0, 1.0);\n"
            "    texcoord = texin;\n"
            "}\n";

        const char* const fragmentShaderSource =
            "#version 420\n"
            "in vec2 texcoord;\n"
            "out vec4 fragout;\n"
            "layout(binding = 0) uniform sampler2D basic_texture;\n"
            "void main() {\n"
            "    fragout = texture(basic_texture, texcoord);\n"
            "}\n";

        GLuint compileShader(GLenum type, const char* source) {
            GLuint shader = glCreateShader(type);
            glShaderSource(shader, 1, &source, nullptr);
            glCompileShader(shader);

            GLint status = GL_FALSE;
            glGetShaderiv(shader, GL_COMPILE_STATUS, &status);
            if (status != GL_TRUE) {
                GLint logLength = 0;
                glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLength);
                std::string log(logLength > 0 ? static_cast<std::size_t>(logLength) : 0, '\0');
                if (logLength > 0) {
                    glGetShaderInfoLog(shader, logLength, nullptr, log.data());
                }
                glDeleteShader(shader);
                throw std::runtime_error("Failed to compile shader: " + log);
            }

            return shader;
        }

        GLuint createShaderProgram() {
            GLuint vs = compileShader(GL_VERTEX_SHADER, vertexShaderSource);
            GLuint fs = 0;
            try {
                fs = compileShader(GL_FRAGMENT_SHADER, fragmentShaderSource);
            } catch (...) {
                glDeleteShader(vs);
                throw;
            }

            GLuint program = glCreateProgram();
            glAttachShader(program, vs);
            glAttachShader(program, fs);
            glLinkProgram(program);

            glDetachShader(program, vs);
            glDetachShader(program, fs);
            glDeleteShader(vs);
            glDeleteShader(fs);

            GLint status = GL_FALSE;
            glGetProgramiv(program, GL_LINK_STATUS, &status);
            if (status != GL_TRUE) {
                GLint logLength = 0;
                glGetProgramiv(program, GL_INFO_LOG_LENGTH, &logLength);
                std::string log(logLength > 0 ? static_cast<std::size_t>(logLength) : 0, '\0');
                if (logLength > 0) {
                    glGetProgramInfoLog(program, logLength, nullptr, log.data());
                }
                glDeleteProgram(program);
                throw std::runtime_error("Failed to link shader program: " + log);
            }

            return program;
        }

    }

    PixelWindow::PixelWindow(int width, int height, const char* title)
        : PixelWindow(width, height, title, true) {}

    PixelWindow::PixelWindow(int width, int height, const char* title, bool resizable)
        : Window(width, height, title, resizable),
          width(width),
          height(height)
    {
        const GLsizeiptr dataSize = static_cast<GLsizeiptr>(this->width) * this->height * 4;

        // Buffer vertex positions
        glGenBuffers(1, &this->vertVbo);
        glBindBuffer(GL_ARRAY_BUFFER, this->vertVbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

        // Buffer texture coordinates
        glGenBuffers(1, &this->texVbo);
        glBindBuffer(GL_ARRAY_BUFFER, this->texVbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(texCoords), texCoords, GL_STATIC_DRAW);

        // Create VAO
        glGenVertexArrays(1, &this->vao);
        glBindVertexArray(this->vao);

        glBindBuffer(GL_ARRAY_BUFFER, this->vertVbo);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, nullptr);

        glBindBuffer(GL_ARRAY_BUFFER, this->texVbo);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 0, nullptr);

        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);

        // Shader creation
        this->shader = createShaderProgram();

        // Texture creation
        glGenTextures(1, &this->textureId);
        glBindTexture(GL_TEXTURE_2D, this->textureId);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, this->width, this->height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glBindTexture(GL_TEXTURE_2D, 0);

        // PBO creation
        glGenBuffers(2, this->pbos);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, this->pbos[0]);
        glBufferData(GL_PIXEL_UNPACK_BUFFER, dataSize, nullptr, GL_STREAM_DRAW);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, this->pbos[1]);
        glBufferData(GL_PIXEL_UNPACK_BUFFER, dataSize, nullptr, GL_STREAM_DRAW);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);

        this->resized = true;
    }

    PixelWindow::PixelWindow(PixelWindow&& other) noexcept
        : Window(std::move(other)),
          width(other.width),
          height(other.height),
          resized(other.resized),
          pixelBuffer(other.pixelBuffer),
          vertVbo(other.vertVbo),
          texVbo(other.texVbo),
          vao(other.vao),
          shader(other.shader),
          textureId(other.textureId),
          pbos{ other.pbos[0], other.pbos[1] },
          pboIndex(other.pboIndex)
    {
        other.width = 0;
        other.height = 0;
        other.resized = false;
        other.pixelBuffer = nullptr;
        other.vertVbo = 0;
        other.texVbo = 0;
        other.vao = 0;
        other.shader = 0;
        other.textureId = 0;
        other.pbos[0] = 0;
        other.pbos[1] = 0;
        other.pboIndex = 0;
    }

    PixelWindow& PixelWindow::operator=(PixelWindow&& other) noexcept {
        if (this != &other) {
            PixelWindow tmp(std::move(other));
            swap(*this, tmp);
        }
        return *this;
    }

    PixelWindow::~PixelWindow() {
        if (!this->hasWindow()) {
            return;
        }

        this->makeCurrent();

        if (this->vertVbo != 0) glDeleteBuffers(1, &this->vertVbo);
        if (this->texVbo != 0) glDeleteBuffers(1, &this->texVbo);
        if (this->vao != 0) glDeleteVertexArrays(1, &this->vao);
        if (this->shader != 0) glDeleteProgram(this->shader);
        if (this->textureId != 0) glDeleteTextures(1, &this->textureId);
        if (this->pbos[0] != 0 || this->pbos[1] != 0) glDeleteBuffers(2, this->pbos);
    }

    void swap(PixelWindow& w1, PixelWindow& w2) noexcept {
        using std::swap;

        swap(static_cast<Window&>(w1), static_cast<Window&>(w2));

        swap(w1.width, w2.width);
        swap(w1.height, w2.height);
        swap(w1.resized, w2.resized);
        swap(w1.pixelBuffer, w2.pixelBuffer);

        swap(w1.vertVbo, w2.vertVbo);
        swap(w1.texVbo, w2.texVbo);
        swap(w1.vao, w2.vao);

        swap(w1.shader, w2.shader);

        swap(w1.textureId, w2.textureId);

        swap(w1.pbos, w2.pbos);
        swap(w1.pboIndex, w2.pboIndex);
    }

    void PixelWindow::onResize(int newWidth, int newHeight) {
        if (newWidth <= 0 || newHeight <= 0) {
            return;
        }

        this->width = newWidth;
        this->height = newHeight;
        this->resized = false;
        glViewport(0, 0, newWidth, newHeight);
    }

    void PixelWindow::setBackgroundColor(int color) {
        assert(this->pixelBuffer != nullptr);
        const int nPixels = this->width * this->height;

        for (int i = 0; i < nPixels; ++i) {
            this->pixelBuffer[i] = color;
        }
    }

    void PixelWindow::setPixel(int x, int y, int color) {
        assert(this->pixelBuffer != nullptr);
        assert(x >= 0 && x < this->width && y >= 0 && y < this->height);
        this->pixelBuffer[this->width * y + x] = color;
    }

    void PixelWindow::beginFrame() {
        if (!this->resized) {
            this->resizeBuffers();
        }

        const GLsizeiptr dataSize = static_cast<GLsizeiptr>(this->width) * this->height * 4;

        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, this->pbos[this->pboIndex]);
        glBufferData(GL_PIXEL_UNPACK_BUFFER, dataSize, nullptr, GL_STREAM_DRAW);
        this->pixelBuffer = static_cast<int*>(glMapBuffer(GL_PIXEL_UNPACK_BUFFER, GL_WRITE_ONLY));

        this->pboIndex = (this->pboIndex + 1) % 2;
    }

    void PixelWindow::endFrame() {
        glUnmapBuffer(GL_PIXEL_UNPACK_BUFFER);
        this->pixelBuffer = nullptr;

        glClear(GL_COLOR_BUFFER_BIT);

        glUseProgram(this->shader);

        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, this->textureId);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, this->pbos[this->pboIndex]);

        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, this->width, this->height, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

        glBindVertexArray(this->vao);

        glEnableVertexAttribArray(0);
        glEnableVertexAttribArray(1);
        glDrawArrays(GL_TRIANGLES, 0, 6);
        glDisableVertexAttribArray(1);
        glDisableVertexAttribArray(0);

        glBindVertexArray(0);

        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);
        glBindTexture(GL_TEXTURE_2D, 0);

        glUseProgram(0);

        this->swapBuffers();
    }

    int PixelWindow::getWidth() const noexcept {
        return this->width;
    }

    int PixelWindow::getHeight() const noexcept {
        return this->height;
    }

    void PixelWindow::resizeBuffers() noexcept {
        const GLsizeiptr dataSize = static_cast<GLsizeiptr>(this->width) * this->height * 4;

        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, this->pbos[0]);
        glBufferData(GL_PIXEL_UNPACK_BUFFER, dataSize, nullptr, GL_STREAM_DRAW);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, this->pbos[1]);
        glBufferData(GL_PIXEL_UNPACK_BUFFER, dataSize, nullptr, GL_STREAM_DRAW);
        glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0);

        glBindTexture(GL_TEXTURE_2D, this->textureId);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, this->width, this->height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glBindTexture(GL_TEXTURE_2D, 0);

        this->resized = true;
    }

}
