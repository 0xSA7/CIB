#include "Performance.h"
#include <sys/time.h>

namespace utility
{
Performance::TimeStamp Performance::m_initTime = GetTimeStamp();

void Performance::clear(Performance::CounterName name)
{
    Object clean;
    m_performanceObjects[name] = clean;
}

void Performance::start(Performance::CounterName name)
{
    m_endTime = 0;
    Object &obj = m_performanceObjects[name];
    obj.m_opStartTime = GetTimeStamp();
}

void Performance::stop(Performance::CounterName name)
{
    m_endTime = GetTimeStamp();
    Object &obj = m_performanceObjects[name];
    TimeStamp start_time = obj.m_opStartTime;
    if (name == cnInitTime)
    {
        start_time = m_initTime;
    }

    // Timer could be stopped if it was started
    if (start_time > 0)
    {
        obj.m_opTakenTime += (m_endTime - start_time);
        obj.m_opStartTime = 0;
    }
}

double Performance::get(Performance::CounterName name)
{
    Object &obj = m_performanceObjects[name];
    double result = obj.m_opTakenTime / 1000000.0L;
    if(m_endTime == 0)
    {
        TimeStamp end_time = GetTimeStamp();
        TimeStamp start_time = obj.m_opStartTime;
        result +=  (end_time - start_time) / 1000000.0L;
    }
    return result;
}

Performance::TimeStamp Performance::GetTimeStamp()
{
    struct timeval now;
    gettimeofday(&now, 0);
    return now.tv_usec + (unsigned long long)now.tv_sec * 1000000;
}

}
