#include <iostream>

#include "main/app.hpp"
#include <fstream>
#include <nlohmann/json.hpp>
#include <nlohmann/json_fwd.hpp>

int main(int argc, char **argv) {
    std::cout << "hello world!" << std::endl;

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
