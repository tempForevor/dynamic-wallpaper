#pragma once
#include <spdlog/common.h>
#include <spdlog/spdlog.h>
#include <spdlog/sinks/rotating_file_sink.h>
#include <spdlog/sinks/stdout_color_sinks.h>

namespace CenterLogger{
    static auto rotating_log_file = std::make_shared<spdlog::sinks::rotating_file_sink_mt>(
        "./normal.log",1024*1024*5,5
    );

    static auto console_sink = std::make_shared<spdlog::sinks::stdout_color_sink_mt>();

    static spdlog::sinks_init_list sink_list = { rotating_log_file,console_sink };

    inline auto getLogger(std::string name){
        return std::make_shared<spdlog::logger>(name,sink_list.begin(),sink_list.end());
    }

}