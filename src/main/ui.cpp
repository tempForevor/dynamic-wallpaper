#include "app.hpp"

// #include "perf.hpp"
#include "gui_helper.hpp"
#include <cstdint>
#include <imgui.h>
#include <imgui_stdlib.h>

namespace DynamicBg {

    // TODO : use multi-thread to divide the main ui thread and dynamicbg thread.
    void DynamicBgApp::drawControl(){
        ImGuiIO &io = ImGui::GetIO();
        ImGui::Begin("Dynamic Bg Control");
            if (ImGui::Button("Mystery"))                            // Buttons return true when clicked (most widgets return true when edited/activated)
                logger->info("Ohh~");

            ImGui::Text("Application average %.3f ms/frame (%.1f FPS)", 1000.0f / io.Framerate, io.Framerate);
            // ImGui::Text("System usage :\t%.2f Mem,\t%.2f CPU,\t%.2f GPU"
            //     ,WinPerf::WinPerf::instance().getMemUsage()
            //     ,WinPerf::WinPerf::instance().getCPUUsage()
            //     ,WinPerf::WinPerf::instance().getGPUUsage());
            bg_frame_delta = hd.now_frame.load() - bg_frame_cache;
            bg_frame_cache = hd.now_frame.load();

            ImGui::Text("Now bg frame : %d",bg_frame_cache);
            ImGui::Text("Now bg frame delay : %.3f (%.1f fps)",hd.frame_delay,1.0/hd.frame_delay);
            ImGui::Text("Now bg interval : %lld",hd.getInterval().count());
            ImGui::Text("Now bg fps scale : %d",hd.getFpsScale());
            ImGui::Text("Decoded buffer address : %llu",uint64_t(hd.raw_video_buffer_pointer));
            if(hd.occluded){
                ImGui::Text("Occluded,will sleep for %lld ms at main thread...",hd.interval.count());
            }else{
                ImGui::Text("Real bg interval : %lld",hd.real_interval.load());
            }
            ImGui::NewLine();
            ImGui::Text("中文测试");
            ImGui::Separator();
            ImGui::TextColored(ImVec4(0.75,0.75,0.95,1.0), "Dynamic Background");
            if(ImGui::BeginItemTooltip()){
                ImGui::Text("Dependencies:");
                ImGui::BulletText("LuminWallpaper\nImGui\nFFmpeg\nlohmann/json\nspdlog");
                ImGui::BulletText("Code from VideoPlayer-BackendProcessing-OpenGL");
                ImGui::EndTooltip();
            }
            ImGui::SameLine();GuiHelper::HelpMarker("[Dev][WIP]");
            ImGui::InputText("Bg Video Path", &video_path);
            if(ImGui::Button("Click to load video")){
                triggerLoadVideo();
            }

        ImGui::End();
    }
}