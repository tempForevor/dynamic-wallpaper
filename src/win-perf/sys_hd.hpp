#pragma once

#include <functional>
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
    namespace SysHd {
        template<typename Ptr>
        class SysHd{
            public:
                using ReleasePredicate = std::function<void(Ptr)>;
                Ptr ptr;
                ReleasePredicate release;

                SysHd(Ptr raw,ReleasePredicate release_pre):ptr(raw),release(release_pre){}
                SysHd(SysHd &ref) = delete;
                SysHd(const SysHd &ref) = delete;
                SysHd(SysHd&& other) noexcept 
                    : ptr(other.ptr), release(std::move(other.release)) {
                    other.ptr = NULL;
                }

                SysHd& operator=(SysHd &ref) = delete;
                SysHd& operator=(const SysHd &ref) = delete;
                SysHd& operator=(SysHd&& other) noexcept {
                    if (this != &other) {
                        release(ptr);
                        ptr = other.ptr;
                        release = std::move(other.release);
                        other.ptr = NULL;
                    }
                    return *this;
                }
                ~SysHd(){
                    release(ptr);
                }
        };

        inline std::function<void(PDH_HQUERY)> pdh_query_free = [](PDH_HQUERY query){
            if(query == NULL)return;
            PdhCloseQuery(query);
        };
        inline std::function<void(PDH_HCOUNTER)> pdh_counter_free = [](PDH_HCOUNTER counter){
            if(counter == NULL)return;
            PdhRemoveCounter(counter);
        };

        [[nodiscard("move")]] inline SysHd<PDH_HQUERY> getPdhQuery(){
            SysHd<PDH_HQUERY> query{NULL,pdh_query_free};
            PdhOpenQueryA(NULL,0LL,&(query.ptr));
            return query;
        }
        [[nodiscard("move")]] inline SysHd<PDH_HCOUNTER> getPdhCounter(SysHd<PDH_HQUERY> &query,std::string path){
            SysHd<PDH_HCOUNTER> counter{NULL,pdh_counter_free};
            PdhAddCounterA(
                    query.ptr
                    ,(LPCSTR)(path.c_str())
                    ,0
                    ,&(counter.ptr));
            return counter;
        }
    }
}