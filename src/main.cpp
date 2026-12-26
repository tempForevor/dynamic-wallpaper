// #include <iostream>
#include "center_logger.hpp"
#include "main/app.hpp"
#include <fstream>
#include <ios>
#include <locale>
#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>
#include <spdlog/spdlog.h>

#include <windows.h>
#include <timeapi.h>
#pragma comment(lib, "winmm.lib")

#undef max
#undef min

#ifdef WIN32
constexpr int MAX_PATH_LENGTH = 1024;
void PreferIntegratedGPU() {
    wchar_t exePath[MAX_PATH_LENGTH];
    GetModuleFileNameW(nullptr, exePath, MAX_PATH_LENGTH);

    HKEY hKey;
    if (RegCreateKeyExW(HKEY_CURRENT_USER,
            L"Software\\Microsoft\\DirectX\\UserGpuPreferences",
            0, nullptr, 0, KEY_WRITE, nullptr, &hKey, nullptr) == ERROR_SUCCESS) {
        RegSetValueExW(hKey, exePath, 0, REG_SZ,
            (const BYTE*)L"GpuPreference=1;", sizeof(L"GpuPreference=1;"));
        RegCloseKey(hKey);
    }
}
#endif

int main(int argc, char **argv) {
    #ifdef WIN32
        SetConsoleOutputCP(CP_UTF8);
        timeBeginPeriod(1);
        SIZE_T minWS = 160ULL * 1024 * 1024;
        SIZE_T maxWS = 256ULL * 1024 * 1024;
        SetProcessWorkingSetSize(GetCurrentProcess(), minWS, maxWS);
        PreferIntegratedGPU();
    #endif
    // CenterLogger::globalInit();
    auto main_logger = CenterLogger::getLogger("Main");

    std::locale::global(std::locale(".UTF-8"));
    main_logger->info("Setting locale to UTF-8");
    main_logger->info("Hello world!");
    main_logger->warn("{}\n{}",
        "This program will automatically set preferred gpu to integrated gpu(only impact this program itself).",
        "So the program will restart if you use it for the first time.");
    if(!std::filesystem::exists("./reg_flag.flag_cache")){
        std::ofstream ftest("./reg_flag.flag_cache",std::ios_base::ate);
        ftest.close();
        return 1;
    }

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
