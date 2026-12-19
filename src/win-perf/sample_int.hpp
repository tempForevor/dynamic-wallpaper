#pragma once

#include <chrono>
#include <functional>
#include <thread>

namespace WinPerf{
    class SampleTimer{
        public:
            using Clock = std::chrono::steady_clock;
            // TickStamp 对应为 毫秒
            using TickStamp = std::chrono::milliseconds;
        private:
            Clock::time_point start_time;
        public:
            SampleTimer():start_time(Clock::now()){}
            SampleTimer(SampleTimer &copy) = delete;
            SampleTimer& operator=(SampleTimer &copy) = delete;
            SampleTimer(const SampleTimer &copy) = delete;
            SampleTimer& operator=(const SampleTimer &copy) = delete;

            SampleTimer(SampleTimer &&rref) = default;

            TickStamp timeDuration(){
                return std::chrono::duration_cast<TickStamp>(Clock::now() - start_time);
            }

            TickStamp timeLeft(TickStamp interval){
                return (interval - timeDuration());
            }

            void updateTime(){
                start_time = Clock::now();
            }
    
            bool isTimeOut(TickStamp interval){
                if(timeDuration()>=interval){
                    return true;
                }
                return false;
            }

            void threadWait(TickStamp interval){
                if(!isTimeOut(interval)){
                    std::this_thread::sleep_for(timeLeft(interval));
                }
                updateTime();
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
                    if(!timer.isTimeOut(interval))return cache;
                }
                inited = true;
                cache = predicate();
                timer.updateTime();
                return cache;
            }

            void overwriteInterval(SampleTimer::TickStamp v_interval){
                interval = v_interval;
            }
    };
}