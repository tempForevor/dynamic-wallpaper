#include <iostream>

#include "main/app.hpp"
#include <fstream>
#include <locale>
#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>

int main(int argc, char **argv) {
    std::clog << "Setting to the user preferred locale." << std::endl;
    std::locale::global(std::locale(".UTF-8"));
    std::cout << "Hello world!" << std::endl;

    std::fstream f{"./config.json"};
    nlohmann::json cfg;
    if(f){
        cfg = nlohmann::json::parse(f);
        std::cout << cfg << std::endl;
    }else{
        cfg = {};
    }
    DynamicBg::DynamicBgApp app{cfg};

    app.Initialize();
    return app.startLoop();
}
