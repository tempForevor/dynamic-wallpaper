#include "app.hpp"
#include "sample_int.hpp"
#include <locale>
#include <stdexcept>

namespace DynamicBg {
    void DynamicBgApp::computeCfg(){
        if(cfg.contains("locale")){
            try{
                std::locale::global(std::locale(cfg.value("locale", "")));
                logger->info("Loaded locale : {}",cfg.value("locale", ""));
            }catch(std::runtime_error error){
                logger->error("Error: loading locale : {}",error.what());
            }
        }
        // Startup Target
        // Will instantly set the target and play.
        if(cfg.contains("target")){
            video_path = cfg.value("target", "");
            triggerLoadVideo();
        }
        if(cfg.contains("occluded_sleep")){
            hd.interval = WinPerf::SampleTimer::TickStamp{cfg.value("occluded_sleep", 100LL)};
        }
    }
}