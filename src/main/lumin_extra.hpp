#pragma once

#include "decode_context.hpp"
#include "lumin.h"
#include "sample_int.hpp"

#include "opengl_helper.hpp"
// #include "vd_def.hpp"
#include <gl/GL.h>
#include <memory>

#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3.h>
namespace DynamicBg {
    class LuminHandler{
        public:
            bool has_cleaned = false;
            WinPerf::SampleTimer dis_timer;
            WinPerf::SampleTimer::TickStamp interval = 100;
            bool occluded = false;
            double frame_delay = 1.0;
            VideoDecoder::OpenGlHelper::SP_GLProgram shaderId{};
            VideoDecoder::OpenGlHelper::SP_GLTexture textureId{};
            VideoDecoder::OpenGlHelper::SP_GLBuffer vbo{};
            VideoDecoder::OpenGlHelper::SP_GLBuffer ebo{};
            VideoDecoder::OpenGlHelper::SP_GLVertexArray vao{};
            static constexpr GLuint indices[]{0, 1, 2, 2, 3, 0 };
            static constexpr float quad[]{
            -1,  1,  0.0,  0.0,
            -1, -1,  0.0,  1.0,
             1, -1, 1.0, 1.0,
            1, 1, 1.0, 0.0,
            };
            std::unique_ptr<VideoDecoder::DecoderContext> decoder{nullptr};
            // VideoDecoder::SP_AVBuffer decoded_buffer{nullptr};
            uint8_t *raw_video_buffer_pointer = nullptr;
            int now_frame = 0;
            bool playing = false;
            GLFWwindow *window;
            // From Application
            GLFWwindow *control = nullptr;
            lumin::MonitorInfo monitorInfo;
            GLuint raw_init[16];
        public:
            WinPerf::SampleTimer::TickStamp getInterval();
            void cleanup();
            int init();
            void mainLoop();
            LuminHandler(){
            }
            ~LuminHandler(){
                cleanup();
            }
    };
}