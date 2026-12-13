#pragma once

#include <chrono>
#include <functional>

namespace WinPerf{
    class SampleTimer{
        public:
            using Clock = std::chrono::steady_clock;
            // TickStamp 对应为 毫秒
            using TickStamp = long long;
        private:
            Clock::time_point start_time;
        public:
            SampleTimer():start_time(Clock::now()){}
            SampleTimer(SampleTimer &copy) = delete;
            SampleTimer& operator=(SampleTimer &copy) = delete;
            SampleTimer(const SampleTimer &copy) = delete;
            SampleTimer& operator=(const SampleTimer &copy) = delete;

            SampleTimer(SampleTimer &&rref) = default;

            TickStamp uptimeMs(){
                return std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - start_time).count();
            }

            void updateMs(){
                start_time = Clock::now();
            }
    
            bool timeOut(TickStamp interval){
                if(uptimeMs()>=interval){
                    // updateMs();
                    return true;
                }
                return false;
            }
    };
    template<typename Result,typename Predicate=std::function<Result(void)>>
    class SampleListener{
        private:
            SampleTimer timer;
            SampleTimer::TickStamp interval;
            Result cache;
            Predicate predicate;
            bool inited = false;
        public:
            SampleListener(SampleTimer::TickStamp v_interval,Predicate v_predicate)
                :timer(),interval(v_interval),predicate(v_predicate){}
            SampleListener(SampleListener &copy) = delete;
            SampleListener& operator=(SampleListener &copy) = delete;
            SampleListener(const SampleListener &copy) = delete;
            SampleListener& operator=(const SampleListener &copy) = delete;

            SampleListener(SampleListener &&rref) = default;

            Result query(){
                if(inited){
                    if(!timer.timeOut(interval))return cache;
                }
                inited = true;
                cache = predicate();
                timer.updateMs();
                return cache;
            }

            void overwriteInterval(SampleTimer::TickStamp v_interval){
                interval = v_interval;
            }
    };
}