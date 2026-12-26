#pragma once

#include <atomic>
#include <cstdlib>
// #include <iostream>
#include <imgui.h>
#include <GLFW/glfw3.h>
// #include <memory>
#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>
#include <spdlog/async_logger.h>
#include <spdlog/logger.h>
#include <spdlog/sinks/rotating_file_sink.h>
#include <spdlog/spdlog.h>
#include <spdlog/spdlog-inl.h>
#include <thread>
#include "lumin_extra.hpp"
#include "sample_int.hpp"
#include "center_logger.hpp"

namespace DynamicBg{
    static auto logger = CenterLogger::getLogger("DynamicBgApp");
    class Application{
        public:
            bool has_cleaned = false;
            std::atomic<bool> loop_entered = false;
        protected:
            virtual int init() = 0;
            virtual int mainLoop(bool &flag_alert) = 0;
            virtual int cleanup() = 0;
        public:
            void FinalCleanUp(){
                loop_entered = true;
                if(has_cleaned)return;
                has_cleaned = true;
                int res = cleanup();
                if(res){
                    logger->error("An error occurs when cleaning up application");
                    logger->error("This may lead to memory leaks or other problems");
                }
                logger->info("================Application Abort================");
            }
            void Initialize(){
                int res = init();
                if(res){
                    logger->error("An error occurs when initializing application.");
                    FinalCleanUp();
                    exit(res);
                }
            }
            Application(){
            }
            ~Application(){
                FinalCleanUp();
            }

            int startLoop(){
                bool flag_alert = false;
                int flag_res = 0;
                loop_entered = true;
                while(!flag_alert){
                    flag_res = mainLoop(flag_alert);
                }
                FinalCleanUp();
                return flag_res;
            }
    };
    class DynamicBgApp : public Application{
        public:
            GLFWwindow *control;
            GLFWwindow *bg;
            LuminHandler hd;
            std::thread hd_thread;
            std::string video_path;
            WinPerf::SampleTimer timer;
            WinPerf::SampleTimer::TickStamp interval = WinPerf::SampleTimer::getTickFromMilisecond(50.0);
            int bg_frame_delta = 0;
            int bg_frame_cache = 0;
            nlohmann::json cfg;
            DynamicBgApp(nlohmann::json v_cfg):cfg(v_cfg),Application(){}
            void triggerLoadVideo();
        protected:
            int init();
            int mainLoop(bool &flag_alert);
            void drawControl();
            int cleanup();
            void computeCfg();
    };

}