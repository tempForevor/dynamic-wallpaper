#pragma once

#include <spdlog/logger.h>
#include <spdlog/spdlog.h>
#include <spdlog/async.h>
#include <spdlog/sinks/rotating_file_sink.h>
#include "center_logger.hpp"

#include "decode_context.hpp"
#include "lumin.h"
#include "sample_int.hpp"

#include "opengl_helper.hpp"
// #include "vd_def.hpp"
#include <atomic>
#include <gl/GL.h>
#include <memory>
#include <mutex>

#define GLFW_EXPOSE_NATIVE_WIN32
#include <GLFW/glfw3.h>
namespace DynamicBg {
    class LuminHandler{
        public:
            std::shared_ptr<spdlog::logger> hd_logger = CenterLogger::getLogger("LuminBgExtra");
            std::atomic<bool> should_exit = false;
            std::atomic<long long> real_interval = 0;
            WinPerf::UsTimer ustimer;
            WinPerf::SampleTimer::TickStamp min_interval = WinPerf::SampleTimer::getTickFromSecond(0.033);

            bool has_cleaned = false;
            WinPerf::SampleTimer dis_timer;
            WinPerf::SampleTimer real_interval_checker;
            WinPerf::SampleTimer::TickStamp interval = WinPerf::SampleTimer::getTickFromMilisecond(100.0);
            std::atomic<bool> occluded = true;
            // I have no choice... ?
            bool startup_wait = false;
            WinPerf::SampleTimer startup_timer;
            WinPerf::SampleTimer::TickStamp startup_wait_interval = WinPerf::SampleTimer::getTickFromSecond(0.1223);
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
            // VideoDecoder::SP_AVBuffer decoded_buffer{nullptr};
            std::mutex decoder_mutex;
            // The content below is protected by the mutex "decoder_mutex"
                std::unique_ptr<VideoDecoder::DecoderContext> decoder{nullptr};
                double frame_delay = 1.0;
                uint8_t *raw_video_buffer_pointer = nullptr;
                std::atomic<int> now_frame = 0;
                bool had_draw = false;
                std::atomic<bool> playing = false;
            GLFWwindow *window;
            // From Application
            GLFWwindow *control = nullptr;
            lumin::MonitorInfo monitorInfo;
            GLuint raw_init[16];
        public:
            WinPerf::SampleTimer::TickStamp getInterval();
            int getFpsScale();
            void cleanup();
            int init();
            void mainLoop();
            void threadMainLoop(){
                // glfwMakeContextCurrent(window);
                dis_timer.updateTime();
                startup_timer.updateTime();
                real_interval_checker.updateTime();
                while(!should_exit){
                    mainLoop();
                }
            }
            LuminHandler(){
            }
            ~LuminHandler(){
                cleanup();
            }
    };
}