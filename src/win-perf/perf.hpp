#pragma once

#include "pdh_counter.hpp"
#include "sample_int.hpp"
#include <cstdint>
#include <string>
#include <windows.h>
#include <minwindef.h>

#undef max
#undef min

namespace WinPerf{
    inline uint64_t Filetime2Uint64(FILETIME *filetime){
        ULARGE_INTEGER integer;
        integer.LowPart = filetime->dwLowDateTime;
        integer.HighPart = filetime->dwHighDateTime;
        return integer.QuadPart;
    }
    inline std::string GPU_WILDCARD_PATH{"\\GPU Engine(*engtype_3d*)\\Utilization Percentage"};
    class WinPerf{
        private:
            WinPerf(){}
        public:
            static WinPerf& instance(){
                static WinPerf INSTANCE;
                return INSTANCE;
            }

            WinPdhCounter counter{GPU_WILDCARD_PATH};
            bool cpu_inited = false;
            uint64_t prev_cpu_idle,prev_cpu_kernel,prev_cpu_user;

            // Range : [0,100
            float _getCPUUsage(){
                uint64_t idle;
                uint64_t kernel;
                uint64_t user;
                FILETIME idlet,kernelt,usert;
                BOOL res = GetSystemTimes(&idlet,&kernelt,&usert);
                if(!res)return 0.00;
                idle = Filetime2Uint64(&idlet);
                kernel = Filetime2Uint64(&kernelt);
                user = Filetime2Uint64(&usert);
                if(!cpu_inited){
                    prev_cpu_idle = idle;
                    prev_cpu_kernel = kernel;
                    prev_cpu_user = user;
                    cpu_inited = true;
                    return 0.00;
                }
                
                uint64_t idle_diff = idle - prev_cpu_idle;
                uint64_t kernel_diff = kernel - prev_cpu_kernel;
                uint64_t user_diff = user - prev_cpu_user;

                uint64_t total = kernel_diff + user_diff;

                prev_cpu_idle = idle;
                prev_cpu_kernel = kernel;
                prev_cpu_user = user;
                if (total == 0) return 0.00;

                return (float)(total - idle_diff) * 1.0 / total * 100.0;
            };
    
            // Range : [0,100
            float getMemUsage(){
                MEMORYSTATUSEX memInfo;
                memInfo.dwLength = sizeof(MEMORYSTATUSEX);  // 必须初始化！
                if(!GlobalMemoryStatusEx(&memInfo))return 0.0;
                float memUsage = memInfo.dwMemoryLoad;  // 直接就是百分比
                return memUsage;
            }

            // Range : [0,100]
            float _getGPUUsage(){
                float res = 0.0;
                auto vec = counter.getData();
                for(auto i:vec){
                    if(i > res)res = i;
                }
                return res;
                return 0.00;
            }

            SampleListener<float> gpu_rate{1000,[this](){return _getGPUUsage();}};
            SampleListener<float> cpu_rate{1000,[this](){return _getCPUUsage();}};

            float getGPUUsage(){
                return gpu_rate.query();
            }
            float getCPUUsage(){
                return cpu_rate.query();
            }
    };
}

extern "C" {
    inline float winPerfGetGPUUsage(){
        return WinPerf::WinPerf::instance().getGPUUsage();
    }
    inline float winPerfGetCPUUsage(){
        return WinPerf::WinPerf::instance().getCPUUsage();
    }
    inline float winPerfGetMemUsage(){
        return WinPerf::WinPerf::instance().getMemUsage();
    }
}