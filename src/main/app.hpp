#pragma once

#include <cstdlib>
#include <iostream>
#include <imgui.h>
#include <GLFW/glfw3.h>
#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>
#include "lumin_extra.hpp"
#include "sample_int.hpp"

namespace DynamicBg{

    class Application{
        public:
            bool has_cleaned = false;
        protected:
            virtual int init() = 0;
            virtual int mainLoop(bool &flag_alert) = 0;
            virtual int cleanup() = 0;
        public:
            void FinalCleanUp(){
                if(has_cleaned)return;
                has_cleaned = true;
                int res = cleanup();
                if(res){
                    std::cerr << "An error occurs when cleaning up application." << std::endl;
                    std::cerr << "This may lead to memory leaks or other problems." << std::endl;
                }
            }
            void Initialize(){
                int res = init();
                if(res){
                    std::cerr << "An error occurs when initializing application." << std::endl;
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
            std::string video_path;
            WinPerf::SampleTimer timer;
            WinPerf::SampleTimer::TickStamp interval = 10;
            nlohmann::json cfg;
            DynamicBgApp(nlohmann::json v_cfg):cfg(v_cfg),Application(){}
        protected:
            int init();
            int mainLoop(bool &flag_alert);
            void drawControl();
            int cleanup();
            void computeCfg();
            void triggerLoadVideo();
    };

}