#include "app.hpp"
#include "sample_int.hpp"
#include "decoder.hpp"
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
        if(cfg.contains("hardware")){
            VideoDecoder::enable_hardware = cfg.value("hardware",false);
            logger->info("Hardware {}",cfg.value("hardware",false)?"enabled":"disabled");
        }
        // Startup Target
        // Will instantly set the target and play.
        if(cfg.contains("target")){
            video_path = cfg.value("target", "");
            triggerLoadVideo();
        }
        // Milisecond
        if(cfg.contains("occluded_sleep")){
            hd.interval = WinPerf::SampleTimer::getTickFromMilisecond(cfg.value("occluded_sleep", 100LL));
        }
        // Milisecond
        if(cfg.contains("min_interval")){
            hd.min_interval = WinPerf::SampleTimer::getTickFromMilisecond(cfg.value("min_interval", 33LL));
        }
    }
}