/* This opengl part is from a github repostory called VideoPlayer-BackendProcessing-OpenGL (author @feritiro)
 * https://github.com/feritiro/VideoPlayer-BackendProcessing-OpenGL/blob/master/main.cpp
 * Lumin part is from Lumin's exmaple.
 */

#include "lumin_extra.hpp"

// #include <chrono>
#include <algorithm>
// #include <cmath>
#include <glad/gl.h>
// #include <iostream>
#include <mutex>
#include <winbase.h>
#include <windows.h>
#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>

#include "opengl_helper.hpp"
#include "sample_int.hpp"

#undef max
#undef min

namespace DynamicBg {
    void LuminHandler::cleanup(){
        if(has_cleaned)return;
        has_cleaned = true;
        // Cleanup GLFW resources.
        glfwDestroyWindow(window);
        // Clean up the desktop window.
        // Restores the original wallpaper.
        lumin::Cleanup();
        hd_logger->info("Bg window cleaned up");
    }
    int LuminHandler::init(){
        monitorInfo = lumin::GetWallpaperTarget(-1);
        // Improve HiDPI behavior and per-monitor scaling where supported
        #if defined(GLFW_SCALE_TO_MONITOR)
            glfwWindowHint(GLFW_SCALE_TO_MONITOR, GLFW_TRUE);
        #endif

        // Create GLFW window with the size of the monitor.
        window = glfwCreateWindow(
            monitorInfo.width, monitorInfo.height, "GLFW Wallpaper", nullptr, control
        );
        if (!window) {
            hd_logger->error("Failed to create GLFW window");
            return -1;
        }
        glfwMakeContextCurrent(window);
        glfwHideWindow(window);
        if (!gladLoadGL(glfwGetProcAddress)) {
            hd_logger->error("Failed to initialize GLAD");
            return -1;
        }
        // Retrieve the handle for the GLFW-created window and configure it with lumin.
        HWND hwnd = glfwGetWin32Window(window);
        lumin::ConfigureWallpaperWindow(hwnd, monitorInfo);
        // Enable/Disabled vsync. (caps fps to monitor refresh rate)
        glfwSwapInterval(0);
        hd_logger->info("Successfully created bg window");

        // Create Video Player Dependencies
        // TODO : Error handling
        {
            raw_init[0] = VideoDecoder::OpenGlHelper::CreateTexture(monitorInfo.width, monitorInfo.height);
            if(raw_init[0]==0){
                hd_logger->error("Cannot create texture for rendering bg");
                return -1;
            }
            textureId.reset(&raw_init[0]);
        }
        {
            raw_init[1] = VideoDecoder::OpenGlHelper::CreateSimpleShader();
            if(raw_init[1]==0){
                hd_logger->error("Cannot create shader for rendering bg");
                return -1;
            }
            shaderId.reset(&raw_init[1]);
        }
        glUseProgram(*shaderId);
        glUniform1i(glGetUniformLocation(*shaderId, "tex"), 0);
        if (glGetError() != GL_NO_ERROR){
            hd_logger->error("Cannot get uniform of bg shader");
            return -1;
        }
        vao.reset(&raw_init[2]);
        vbo.reset(&raw_init[3]);
        ebo.reset(&raw_init[4]);
        glGenVertexArrays(1, vao.get());
        glGenBuffers(1, vbo.get());
        glGenBuffers(1, ebo.get());
        glBindVertexArray(*vao);
        glBindBuffer(GL_ARRAY_BUFFER, *vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, *ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
        glEnableVertexAttribArray(1);
        if (glGetError() != GL_NO_ERROR){
            hd_logger->error("Cannot create data for bg shader");
            return -1;
        }
        hd_logger->info("Successfully loaded bg shader");
        
        glfwShowWindow(window);
        glfwMakeContextCurrent(nullptr);

        // ustimer.start();

        return 0;
    }
    WinPerf::SampleTimer::TickStamp LuminHandler::getInterval(){
        if(occluded)return interval;
        return std::max(min_interval,WinPerf::SampleTimer::getTickFromSecond(frame_delay));    
    }
    int LuminHandler::getFpsScale(){
        return 1;
        // return std::max(1,int(std::ceil(getInterval().count() * double(1.0) / WinPerf::SampleTimer::getTickFromSecond(frame_delay).count() )));
    }
    void LuminHandler::mainLoop(){
        dis_timer.threadWait(getInterval());
        // while(ustimer.ticks() > WinPerf::SampleTimer::getUsFromTick(getInterval())){
        //     ustimer.flag();
        // }
        // ustimer.start();

        real_interval = real_interval_checker.timeDuration().count();
        real_interval_checker.updateTime();
        occluded = false;
        // glfwPollEvents();
        // Update the mouse state of the replacement api.
        lumin::UpdateMouseState();
        // Skip rendering if the wallpaper is occluded more than 95%.
        if (lumin::IsMonitorOccluded(monitorInfo, 0.95)) {
            occluded = true;
            return;
        }
        // Skip rendering if the desktop is locked.
        // This is useful to avoid unnecessary rendering when the user is not interacting with the desktop.
        if (lumin::IsDesktopLocked()) {
            occluded = true;
            return;
        }
        glfwMakeContextCurrent(window);
        glViewport(0, 0, monitorInfo.width, monitorInfo.height);
        // Clear the screen with a dark blue color.
        // However, since we will replace the whole screen with the result of the shader,
        // there's no need of clearing.
        // glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        // glClear(GL_COLOR_BUFFER_BIT);

        // Draw here ... 
        if(playing){
            std::lock_guard<std::mutex> temp_guard(decoder_mutex);
            now_frame.fetch_add(1);
            for(int i=1;i<=getFpsScale();i++){
                decoder->decodeFrame(&raw_video_buffer_pointer,(i>1));
            }
            if(raw_video_buffer_pointer != nullptr){
                glBindTexture(GL_TEXTURE_2D, *textureId);
                glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
                glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 
                    monitorInfo.width, monitorInfo.height, GL_RGB, GL_UNSIGNED_BYTE, 
                    raw_video_buffer_pointer);
                if (glGetError() != GL_NO_ERROR) {
                    hd_logger->error("Error while binding texture to opengl");
                    return;
                }
            }
        }had_draw = true;
        glUseProgram(*shaderId);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, *textureId);
        glBindVertexArray(*vao);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
        if (glGetError() != GL_NO_ERROR) {
            hd_logger->error("Error while opengl renders textures");
        }
        glfwSwapBuffers(window);
    }
}