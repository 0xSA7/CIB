/*
 * SystemUtils.h
 *
 *  Created on: 15-Oct-2014
 *      Author: t_manojg1
 */

#ifndef _SYSTEMUTILS_H_
#define _SYSTEMUTILS_H_

#include <time.h>
#include <errno.h>
#include <sysinfo/sysinfo.h>
#include <com/libcom.h>
#include <stdint.h>
#include <vector>
#include <stdio.h>

namespace utility
{
    class SystemUtils
    {
    private:
        SystemUtils();
        ~SystemUtils();
        SystemUtils(const SystemUtils& obj);
        void operator=(const SystemUtils& obj);

        // buffer for top command
        void* runlock;
        void hat();
        bool topStarted;

        void fillto(char *buffer, unsigned int to);
#ifdef _VRXEVO
        void formatTask(char *buffer, struct task_info *task);
#endif
        static SystemUtils* obj;
        static const int EnvMaxSize = 128;

    public:
        static bool IsSimPresent();
        static bool IsBatteryPresent();
        static std::string GetDevicePropertyStr(com_DeviceProperityString prop);
        static SystemUtils* GetInstance();
        static void checkSwitchMPGSSIM(bool isTMS);//--EMAD--040224--

        void LogHeapStats();
        void LogAvailableRAM();
		void getMemoryUsageForAllTasks(std::vector<std::pair<std::string, std::string> > &vecDump);
        int getEnvironmentVariableInt(const std::string& name);
        bool getEnvironmentVariableString(const std::string& name, std::string& value);
        bool setEnvironmentVariableString(const std::string& name, const std::string& value);
        bool RestartTerminal();

        static int CalculateHHMMValue(int inputValue, int inputOffsetValue, int inputModulus, int& outputValue);
        static int CalculateMMDDValue(int inputValue, int inputOffsetValue, int inputModulus, int& outputValue);
        static int DaysInAMonth(int month, int year);

        /**
         * @brief converts current date to umt based on UMTOffsetAction and UMTOffsetInMinutes
         * which can be found in CONFIG_TERMINAL_UMT_OFFSET_ACTION and CONFIG_TERMINAL_UMT_OFFSET_IN_MINUTES
         * respectively
         *
         * returns true if success
         */
        static bool ConvertToUMTDate(struct tm &dateAndTime, struct tm &UMTDateAndTime,
                    int UMTOffsetAction, int UMTOffsetInMinutes);

        /**
         * @brief takes a current date time and returns in UTM format. refer to ConvertToUMTDate.
         * returns true if success
         */
        static bool getCurrentUMTDate(struct tm &UMTDateAndTime,
                            int UMTOffsetAction, int UMTOffsetInMinutes, int hourShift = 0);

        static void DisablePeriodicalStatusBarRefresh();
        static void SetStatusBarRefreshTimeout(int timeoutInMillisecs);
        static void RegisterNetworkCallback();
        static void RefreshStatusBar();

        static std::string GetSysIntPropertyStr(enum vfisysinfo::SYSPropertyInt prop);
        static std::string GetSysPropertyStr(enum vfisysinfo::SYSPropertyString prop);

        static std::string GetCommIntPropertyStr(enum com_DeviceProperityInt prop);
        static uint64_t GetUTCInMillisecs();
    };

//////////////////////////////////////////////////////////////////////////

	class BinFile
	{
	public:
		BinFile();
		virtual ~BinFile();

		bool Open(const char *FileName, bool ReadOnly);
		void Close();

		int Read(void *buffer, int NumBytesToRead);
		int Write(const void *data, int NumBytesToWrite);

		operator FILE *() { return m_pFile; }
		inline bool IsOpen() const { return m_pFile != NULL; }
	private:
		FILE *m_pFile;
	};

}
#endif /* _SYSTEMUTILS_H_ */
