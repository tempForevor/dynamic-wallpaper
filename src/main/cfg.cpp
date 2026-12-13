#include "app.hpp"
#include <locale>
#include <stdexcept>

namespace DynamicBg {
    void DynamicBgApp::computeCfg(){
        if(cfg.contains("locale")){
            try{
                std::locale::global(std::locale(cfg.value("locale", "")));
                std::clog << "Loaded locale : " << cfg.value("locale", "");
            }catch(std::runtime_error error){
                std::cerr << "Error: loading locale : " << error.what() << std::endl;
            }
        }
        // Startup Target
        // Will instantly set the target and play.
        if(cfg.contains("target")){
            video_path = cfg.value("target", "");
            triggerLoadVideo();
        }
        if(cfg.contains("sleeping_interval")){
            hd.interval = cfg.value("sleeping_interval", 100);
        }
    }
}