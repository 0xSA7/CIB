#ifndef PERFORMANCE_H_
#define PERFORMANCE_H_

#ifndef _VRXEVO
#include <stdint.h>
#endif
#include <map>

namespace utility
{
    /**
     * @brief Performance counters
     *
     */
    class Performance
    {
    public:

        enum CounterName
        {
            cnInitTime, // No need to call Start() for this counters as it will initialize before main()
            cnTransactionSysTime,
            cnTransactionReceiptTime,
            cnGuiRenderingTime,
            cnPrintingTime,
			cnSocketPollTime,
        };

        /**
         * @brief Clear counter
         * @param[in] name - counter name
         */
        void clear(CounterName name);

        /**
         * @brief Start/continue time measure
         * @param[in] name - counter name
         */
        void start(CounterName name);

        /**
         * @brief Stop/pause time measure and update time value (see Get())
         * @param[in] name - counter name
         */
        void stop(CounterName name);

        /**
         * @brief Get counter's time value
         * @param[in] name - counter name
         */
        double get(CounterName name);

    protected:
        typedef unsigned long long TimeStamp;
        static TimeStamp GetTimeStamp();

        struct Object
        {
            Object() : m_opStartTime(0), m_opTakenTime(0)
            {
                // Empty
            }
            TimeStamp m_opStartTime;
            TimeStamp m_opTakenTime;
        };

        typedef std::map<CounterName, Object> PerformanceObjects;
        PerformanceObjects m_performanceObjects;
        static TimeStamp m_initTime;
        TimeStamp       m_endTime;
    };

} /* namespace utility */

#endif /* PERFORMANCE_H_ */
