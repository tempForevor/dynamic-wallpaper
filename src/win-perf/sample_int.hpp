#pragma once

#include <chrono>
#include <functional>
#include <thread>

#define _bg_UNSAFE_TIMER

#ifdef _bg_UNSAFE_TIMER
    #include <windows.h>

    #undef max
    #undef min
#endif

namespace WinPerf{
    class SampleTimer{
        public:
            using Clock = std::chrono::steady_clock;
            // TickStamp 对应为 微秒
            using TickStamp = std::chrono::microseconds;
            static TickStamp getTickFromSecond(double second){
                return TickStamp((long long)(second * 1000LL * 1000LL));
            }
            static TickStamp getTickFromMilisecond(double milisecond){
                return TickStamp((long long)(milisecond * 1000LL));
            }
            static long long getUsFromTick(TickStamp tick){
                return tick.count();
            }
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

            std::chrono::time_point<Clock> getTarget(TickStamp interval){
                return start_time + interval;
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
                    std::this_thread::sleep_until(getTarget(interval));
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

    // Unsafe

    #ifdef _bg_UNSAFE_TIMER
        class UsTimer
        {
        private:
            LARGE_INTEGER _freq;
            LARGE_INTEGER _start;
            LARGE_INTEGER _stop;
        public:
            UsTimer(){
                QueryPerformanceFrequency(&_freq);
            }
            inline void start(){
                QueryPerformanceCounter(&_start);
            }
            inline void flag(){
                QueryPerformanceCounter(&_stop);
            }
            inline double elapse(){
                return 1e3*(_stop.QuadPart - _start.QuadPart) / _freq.QuadPart;
            }
            inline long long ticks(){
                return _stop.QuadPart - _start.QuadPart;
            }
        };
    #endif
}