#include "app.hpp"

// #include <iostream>
#include <mutex>
#include <spdlog/spdlog.h>
#include <thread>
#include <windows.h>
#include <GLFW/glfw3.h>
#include <gl/GL.h>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>
#include "decoder.hpp"

#undef max
#undef min

namespace DynamicBg {
    void DynamicBgApp::triggerLoadVideo(){
        if(!VideoDecoder::file_exist(video_path)){
            logger->warn("No file exists at {}",video_path);
        }else{
            std::lock_guard<std::mutex> temp_guard(hd.decoder_mutex);
            int res = VideoDecoder::decode(video_path,
                hd.monitorInfo.width,
                hd.monitorInfo.height,
                hd.frame_delay,
                hd.decoder);
            if(res<0){
                hd.playing = false;
            }else{
                // hd.decoder->getTarget(hd.decoded_buffer);
                hd.playing = true;
                hd.now_frame = 0;
                // hd.frame_delay *= 0.9;
                logger->info("Successfully set the target {} (hardware={})",video_path,hd.decoder->hardware);
            }
        }
    }

    int DynamicBgApp::init(){
        // Imgui Initializing 
        glfwSetErrorCallback([](int error, const char* description) {
            logger->error("GLFW Error {} : {}",error,description);
        });
        // In order to use lumin-impl-glfw,we need to init lumin before init glfw.
        lumin::Initialize();
        glfwInit();
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();

        ImGuiIO &io = ImGui::GetIO();

        io.ConfigFlags |= ImGuiConfigFlags_::ImGuiConfigFlags_NavEnableKeyboard;
        io.ConfigFlags |= ImGuiConfigFlags_::ImGuiConfigFlags_NavEnableGamepad;
        io.ConfigFlags |= ImGuiConfigFlags_::ImGuiConfigFlags_DockingEnable;
        
        ImFontConfig config;
        config.MergeMode = true;
        ImGui::StyleColorsDark();
        ImFont * font = io.Fonts->AddFontFromFileTTF("./font.ttf",20.0,nullptr,io.Fonts->GetGlyphRangesDefault());
        io.Fonts->AddFontFromFileTTF("./font2.ttf",16.0,&config,io.Fonts->GetGlyphRangesChineseFull());
        ImGuiStyle &style = ImGui::GetStyle();
        style.FontSizeBase = 20;
        style.FrameRounding = 12;

        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

        control = glfwCreateWindow(600, 400, "Dynamic Wallpaper Controller", nullptr, nullptr);
        hd.control = control;
        if (!control) {
            logger->error("Failed to create GLFW window");
            return -1;
        }

        logger->info("Successfully created contorl window");

        glfwMakeContextCurrent(control);

        ImGui_ImplGlfw_InitForOpenGL(control, true);
        ImGui_ImplOpenGL3_Init();

        glfwSwapInterval(0); // Enable/Disabled vsync

        if(hd.init()){
            return -1;
        }

        computeCfg();
        glfwMakeContextCurrent(control);

        hd_thread = std::thread{[this](){
            while(!this->loop_entered){};
            this->hd.threadMainLoop();
        }};
        // std::clog << "what";
        return 0;
    }

    int DynamicBgApp::mainLoop(bool &flag_alert){

        timer.threadWait(interval);

        // Lumin Wallpaper Render
        // hd.mainLoop();

        glfwMakeContextCurrent(control);
        glfwPollEvents();

        if(glfwWindowShouldClose(control)){
            flag_alert = true;
        }

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        // Main Body    
        glClearColor(0.1f, 0.2f, 0.3f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);
        // ImGui::ShowDemoWindow();
        
        drawControl();

        // hd.mainLoop();
        // glfwMakeContextCurrent(control);
        // End Main Body
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        glfwSwapBuffers(control);

        return 0;
    }

    int DynamicBgApp::cleanup(){
        hd.should_exit = true;
        hd_thread.join();

        glfwMakeContextCurrent(control);
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        if(control != nullptr){
            glfwDestroyWindow(control);
            control = nullptr;
        }

        logger->info("Control window cleaned up");

        hd.cleanup();
        glfwTerminate();
        return 0;
    }
}