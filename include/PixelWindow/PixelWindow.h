#pragma once

#include "Window.h"

#include <cstdint>

namespace pw {

    class PixelWindow : public Window {
    private:
        int width = 0;
        int height = 0;
        bool resized = false;
        int* pixelBuffer = nullptr;

        // Geometry
        std::uint32_t vertVbo = 0;
        std::uint32_t texVbo = 0;
        std::uint32_t vao = 0;

        // Shaders
        std::uint32_t shader = 0;

        // Texture
        std::uint32_t textureId = 0;

        // PBOs
        std::uint32_t pbos[2]{ 0, 0 };
        int pboIndex = 0;

        void resizeBuffers() noexcept;

    protected:
        void onResize(int newWidth, int newHeight) override;

    public:
        explicit PixelWindow(int width, int height, const char* title);
        explicit PixelWindow(int width, int height, const char* title, bool resizable);

        PixelWindow(const PixelWindow& other) = delete;
        PixelWindow(PixelWindow&& other) noexcept;

        PixelWindow& operator=(const PixelWindow& other) = delete;
        PixelWindow& operator=(PixelWindow&& other) noexcept;

        ~PixelWindow() override;

        friend void swap(PixelWindow& w1, PixelWindow& w2) noexcept;

        void setBackgroundColor(int color);
        void setPixel(int x, int y, int color);
        void beginFrame();
        void endFrame();

        int getWidth() const noexcept;
        int getHeight() const noexcept;
    };

}
