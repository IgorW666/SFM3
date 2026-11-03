#include <iostream>
#include <chrono>

class Timer {
public:
    Timer(const char* name)
        : m_Name(name), m_Stopped(false) {        
        m_StartTimepoint = std::chrono::steady_clock::now();
    }

    ~Timer() { // stop when timer goes out of scope
        if (!m_Stopped) {
            Stop();
        }
    }

    void Stop() {
        auto endTimepoint = std::chrono::steady_clock::now();
        long long start = std::chrono::time_point_cast<std::chrono::microseconds>(m_StartTimepoint).time_since_epoch().count();
        long long end = std::chrono::time_point_cast<std::chrono::microseconds>(endTimepoint).time_since_epoch().count();
        auto duration = end - start;
        double ms = duration * 0.001; // microseconds to milliseconds
        std::cout << "[Timer] " << m_Name << " took " << ms << "ms\n";
        m_Stopped = true;
    }

private:
    const char* m_Name;
    std::chrono::time_point<std::chrono::steady_clock> m_StartTimepoint;
    bool m_Stopped;
};