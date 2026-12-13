#pragma once

#include "sys_hd.hpp"
#include <string>
#include <windows.h>

#include <Pdh.h>
#include <basetsd.h>
#include <minwindef.h>
#include <winerror.h>
#include <winnt.h>
#include <winscard.h>
#include <PdhMsg.h>

#pragma comment(lib, "pdh.lib")

namespace WinPerf {
    class WinPdhCounter{
        public:
        private:
            SysHd::SysHd<PDH_HQUERY> query;
            SysHd::SysHd<PDH_HCOUNTER> counter;
        public:
            WinPdhCounter(std::string path)
                :query(SysHd::getPdhQuery()),counter(SysHd::getPdhCounter(query, path)){
            }
            void updateData(){
                PdhCollectQueryData(query.ptr);
            }
            std::vector<float> getData(){
                if(query.ptr == NULL) return {0.0};
                if(counter.ptr == NULL) return {0.0}; 
                updateData();

                std::vector<float> res;
                DWORD buffer_size = 0;
                DWORD item_count = 0;
                PPDH_FMT_COUNTERVALUE_ITEM_A items = NULL;

                PDH_STATUS status = PdhGetFormattedCounterArrayA(counter.ptr
                    ,PDH_FMT_DOUBLE
                    ,(LPDWORD)&buffer_size
                    ,(LPDWORD)&item_count
                    ,items);
                while(status == PDH_MORE_DATA){
                    if(items!=NULL)free(items);
                    items = (PPDH_FMT_COUNTERVALUE_ITEM_A)malloc(buffer_size);
                    status = PdhGetFormattedCounterArrayA(counter.ptr
                        ,PDH_FMT_DOUBLE
                        ,(LPDWORD)&buffer_size
                        ,(LPDWORD)&item_count
                        ,items);
                }
                if(status != ERROR_SUCCESS)goto cleanup_items;

                {
                    DWORD real_count = 0;

                    for (DWORD i = 0; i < item_count; i++){
                        // 只要*engtype_3d*
                        // if(std::string(items[i].szName).find("engtype_3d") == std::string::npos)continue;
                        // 截断吧,无所谓的,忘了吧
                        float value = float(items[i].FmtValue.doubleValue);
                        // 获取到所有数据,进行分析
                        res.push_back(value);
                    }
                }
                cleanup_items:
                    if(items!=NULL)free(items);
                
                return res;
            }
    };
}