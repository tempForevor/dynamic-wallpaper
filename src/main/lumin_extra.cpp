/* This opengl part is from a github repostory called VideoPlayer-BackendProcessing-OpenGL (author @feritiro)
 * https://github.com/feritiro/VideoPlayer-BackendProcessing-OpenGL/blob/master/main.cpp
 * Lumin part is from Lumin's exmaple.
 */

#include "lumin_extra.hpp"

#include <glad/gl.h>
#include <iostream>
#include <windows.h>
#include <glad/gl.h>
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>

#include <thread>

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
        std::clog << "Bg window cleaned up" << std::endl;
    }
    int LuminHandler::init(){
        monitorInfo = lumin::GetWallpaperTarget(-1);
        // Improve HiDPI behavior and per-monitor scaling where supported
        #if defined(GLFW_SCALE_TO_MONITOR)
            glfwWindowHint(GLFW_SCALE_TO_MONITOR, GLFW_TRUE);
        #endif

        // Create GLFW window with the size of the monitor.
        window = glfwCreateWindow(
            monitorInfo.width, monitorInfo.height, "GLFW Wallpaper", nullptr, nullptr
        );
        if (!window) {
            std::cerr << "Failed to create GLFW window" << std::endl;
            return -1;
        }
        glfwMakeContextCurrent(window);
        if (!gladLoadGL(glfwGetProcAddress)) {
            std::cerr << "Failed to initialize GLAD" << std::endl;
            return -1;
        }
        // Retrieve the handle for the GLFW-created window and configure it with lumin.
        HWND hwnd = glfwGetWin32Window(window);
        lumin::ConfigureWallpaperWindow(hwnd, monitorInfo);
        // Enable vsync. (caps fps to monitor refresh rate)
        // glfwSwapInterval(1);
        std::clog << "Successfully created bg window" << std::endl;

        // Create Video Player Dependencies
        // TODO : Error handling
        {
            raw_init[0] = VideoDecoder::OpenGlHelper::CreateTexture(monitorInfo.width, monitorInfo.height);
            if(raw_init[0]==0){
                std::cerr << "Cannot create texture for rendering bg" << std::endl;
                return -1;
            }
            textureId.reset(&raw_init[0]);
        }
        {
            raw_init[1] = VideoDecoder::OpenGlHelper::CreateSimpleShader();
            if(raw_init[1]==0){
                std::cerr << "Cannot create shader for rendering bg" << std::endl;
                return -1;
            }
            shaderId.reset(&raw_init[1]);
        }
        glUseProgram(*shaderId);
        glUniform1i(glGetUniformLocation(*shaderId, "tex"), 0);
        if (glGetError() != GL_NO_ERROR){
            std::cerr << "Cannot create uniform for bg shader" << std::endl;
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
            std::cerr << "Cannot create data for bg shader" << std::endl;
            return -1;
        }
        std::clog << "Successfully loaded bg shader" << std::endl;
        return 0;
    }
    WinPerf::SampleTimer::TickStamp LuminHandler::getInterval(){
        if(occluded)return interval;
        return frame_delay*1000;
    }
    void LuminHandler::mainLoop(){
        if(!dis_timer.timeOut(getInterval())){return;}
        dis_timer.updateMs();
        occluded = false;
        // std::clog << "Frame " << now_frame << std::endl;
        // Update the mouse state of the replacement api.
        // lumin::UpdateMouseState();
        // Skip rendering if the wallpaper is occluded more than 95%.
        if (lumin::IsMonitorOccluded(monitorInfo, 0.95)) {
            occluded = true;
            // Why this is useful ??????
            // Idk.
            std::this_thread::sleep_for(std::chrono::milliseconds(interval));
            glfwPollEvents();
            return;
        }
        // Skip rendering if the desktop is locked.
        // This is useful to avoid unnecessary rendering when the user is not interacting with the desktop.
        if (lumin::IsDesktopLocked()) {
            occluded = true;
            std::this_thread::sleep_for(std::chrono::milliseconds(interval));
            glfwPollEvents();
            return;
        }
        glfwMakeContextCurrent(window);
        glViewport(0, 0, monitorInfo.width, monitorInfo.height);
        // Clear the screen with a dark blue color.
        // glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        // glClear(GL_COLOR_BUFFER_BIT);

        // Draw here ... 
        if(playing){
            now_frame++;
            decoder->decodeFrame(&raw_video_buffer_pointer);
            if(raw_video_buffer_pointer != nullptr){
                glBindTexture(GL_TEXTURE_2D, *textureId);
                glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
                glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 
                    monitorInfo.width, monitorInfo.height, GL_RGB, GL_UNSIGNED_BYTE, 
                    raw_video_buffer_pointer);
                if (glGetError() != GL_NO_ERROR) {
                    std::cerr << "Error while binding texture to opengl " << std::endl;
                    return;
                }
            }
        }
        glUseProgram(*shaderId);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, *textureId);
        glBindVertexArray(*vao);
        glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
        if (glGetError() != GL_NO_ERROR) {
            std::cerr << "Error while opengl renders textures " << std::endl;
        }
        glfwSwapBuffers(window);
        glfwPollEvents();
    }
}