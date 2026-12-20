// #include <iostream>
#include "center_logger.hpp"
#include "main/app.hpp"
#include <fstream>
#include <locale>
#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>
#include <spdlog/spdlog.h>

#include <windows.h>
#include <timeapi.h>
#pragma comment(lib, "winmm.lib")

#undef max
#undef min

int main(int argc, char **argv) {
    #ifdef WIN32
        SetConsoleOutputCP(CP_UTF8);
        timeBeginPeriod(1);
        SIZE_T minWS = 160ULL * 1024 * 1024;
        SIZE_T maxWS = 256ULL * 1024 * 1024;
        SetProcessWorkingSetSize(GetCurrentProcess(), minWS, maxWS);
    #endif
    // CenterLogger::globalInit();
    auto main_logger = CenterLogger::getLogger("Main");

    std::locale::global(std::locale(".UTF-8"));
    main_logger->info("Setting locale to UTF-8");
    main_logger->info("Hello world!");

    std::fstream f{"./config.json"};
    nlohmann::json cfg;
    if(f){
        cfg = nlohmann::json::parse(f);
        main_logger->info("Got config: {}",cfg.dump());
    }else{
        cfg = {};
    }
    DynamicBg::DynamicBgApp app{cfg};

    app.Initialize();
    return app.startLoop();
}
