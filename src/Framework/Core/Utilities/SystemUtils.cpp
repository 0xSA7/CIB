/*
 * SystemUtils.h
 *
 *  Created on: 15-Oct-2014
 *      Author: t_manojg1
 */

#include <log/liblog.h>

#include "SystemUtils.h"
#include <sysinfo/sysbar.h>
#include "Framework\Core\Events\BaseEvents.h"
#include "string_utils.h"
#include <sstream>
#include "sys/time.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <sysinfo/sysinfo.h>

#include "Framework\AppComponents\AppComponents.h"//HSHM--071117--
#include "Framework\Core\PlatformSpecific\PlatformDependencyOwner.h"
#include "Framework\AppComponents\Journal\VFIJournal.h"
#include "Framework\Core\Shared\Common.h"
//using namespace std;

namespace utility
{
    static const char * const TOP_RUN_LOCK = "TOP_RUN_LOCK";
    static const int MAXENTRY = 100;
    static const int SYSTEMUTILS_INFINITE_TIMEOUT = -1;
    static const char* SYSTEMUTILS_REFAPP_EVENT_ID = "RefApp";
    static int SYSTEMUTILS_STATUSBAR_REGION_ID = 1;

    SystemUtils* SystemUtils::obj = NULL;

    SystemUtils::SystemUtils()
    {
        topStarted = false;
        runlock = NULL;
    }

    SystemUtils::~SystemUtils()
    {
#ifdef _VRXEVO
        if (runlock != NULL)
            shm_close(runlock);
#endif
    }

    SystemUtils::SystemUtils(const SystemUtils& obj)
    {
        topStarted = false;
        runlock = NULL;
    }

    SystemUtils* SystemUtils::GetInstance()
    {
        if (obj == NULL)
        {
            obj = new SystemUtils;
        }

        return obj;
    }

    void SystemUtils::operator=(const SystemUtils& obj)
    {

    }

    void SystemUtils::LogHeapStats()
    {
#ifdef _VRXEVO
        if (!topStarted)
        {
            runlock = shm_open(TOP_RUN_LOCK, O_CREAT | O_EXCL, 1);
            LOGF_ERROR("return for heap buffer: (Task %d), runlock = [%u]", get_task_id(), runlock);
            topStarted = true;
        }

        hat();
#endif
    }

    bool SystemUtils::IsSimPresent()
    {
        bool ret = false;
        // Check that the SIM is present
        int simPresent = -1;
        enum com_ErrorCodes comErrno = (com_ErrorCodes)-1;
        int result = com_GetDevicePropertyInt(COM_PROP_GSM_SIM_PRESENT, &simPresent, &comErrno);
        DBGF_TRACE("sim = [%d], return = [%d], commerr = [%d]", simPresent, result, comErrno);
        if (simPresent == 1)
        {
            ret = true;
        }

        return ret;
    }

	//--EMAD-040224-- Check if the Forced SIM selection is selected
    void SystemUtils::checkSwitchMPGSSIM(bool isTMS){
    		int result=-1;
    		int selectedSIM =-1;
    		com_ErrorCodes com_errno;

    		result = com_GetDevicePropertyInt(COM_PROP_SELECT_SIM_SLOT ,&selectedSIM,&com_errno);
    		DBGF_TRACE("Current SIM %d, %d",selectedSIM,com_errno);
    		std::string forceSIM = "";
    		AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_FORCE_SIM, forceSIM);
    		if(isTMS && (utility::inttostr(selectedSIM)==forceSIM)){


    			std::string profile ="";
    			profile = AppComponents::getInstance()->getNetworkProfile()->ApplyProfile(common::ActiveMediaModes::TMS);

    			if(!AppComponents::getInstance()->getNetworkProfile()->SwitchSIM(profile,selectedSIM)){
    										DBGF_TRACE("Failed to Switch");
    									}
    			vfisysinfo::sysRefreshStatusBar(1);
    				platform::PlatformDependencyOwner::getStub().sleep(3000);
    					profile = AppComponents::getInstance()->getNetworkProfile()->ApplyProfile(common::ActiveMediaModes::TMS);

    					AppComponents::getInstance()->getNetworkProfile()->WaitForSIMState();

    					com_AttachNetwork(AppComponents::getInstance()->getNetworkProfile()->gitProfileProp(profile,common::ProfileProps::NETWORK).c_str(),&com_errno);

    					vfisysinfo::sysRefreshStatusBar(1);
    					platform::PlatformDependencyOwner::getStub().sleep(3000);
    					transaction::GenericDataContainer dataContainer;
    					IAcquirer *acquirer = AppComponents::getInstance()->getCIBAcquirer();
    					if (acquirer != NULL) {
    						transaction::GenericDataContainer dataContainer;
    						acquirer->ConnectAsync(dataContainer);
    						DBGF_TRACE("Try to connect wait");
    						result =acquirer-> ConnectWait(dataContainer);
    					}



    		}
    		else if(!isTMS && utility::inttostr(selectedSIM)!=forceSIM){
    			std::string profile ="";
    			profile = AppComponents::getInstance()->getNetworkProfile()->ApplyProfile(common::ActiveMediaModes::MPGS);

    			if(!AppComponents::getInstance()->getNetworkProfile()->SwitchSIM(profile,selectedSIM)){
    										DBGF_TRACE("Failed to Switch");
    									}
    			vfisysinfo::sysRefreshStatusBar(1);
    				platform::PlatformDependencyOwner::getStub().sleep(3000);
    					profile = AppComponents::getInstance()->getNetworkProfile()->ApplyProfile(common::ActiveMediaModes::MPGS);

    					AppComponents::getInstance()->getNetworkProfile()->WaitForSIMState();

    					com_AttachNetwork(AppComponents::getInstance()->getNetworkProfile()->gitProfileProp(profile,common::ProfileProps::NETWORK).c_str(),&com_errno);

    					vfisysinfo::sysRefreshStatusBar(1);
    					platform::PlatformDependencyOwner::getStub().sleep(3000);
    					transaction::GenericDataContainer dataContainer;
    					IAcquirer *acquirer = AppComponents::getInstance()->getCIBAcquirer();
    					if (acquirer != NULL) {
    						transaction::GenericDataContainer dataContainer;
    						acquirer->ConnectAsync(dataContainer);
    						DBGF_TRACE("Try to connect wait");
    						result =acquirer-> ConnectWait(dataContainer);
    					}

    		}

    }

    std::string SystemUtils::GetDevicePropertyStr(com_DeviceProperityString prop)
    {
        enum com_ErrorCodes comErrno = (com_ErrorCodes)-1;
        char deviceDataStr[100];
        int result;
        std::string returnStr = "";

        memset(deviceDataStr, 0, sizeof(deviceDataStr));
        comErrno = (com_ErrorCodes)-1;
        result = com_GetDevicePropertyString(prop, deviceDataStr, sizeof(deviceDataStr), &comErrno);
        DBGF_TRACE("prop = [%d], propStr = [%s], return = [%d], commerr = [%d]", prop, deviceDataStr, result, comErrno);
        deviceDataStr[sizeof(deviceDataStr) - 1] = 0;

        if (result == 0)
        {
            returnStr = deviceDataStr;
        }

        return returnStr;
    }

    void SystemUtils::LogAvailableRAM()
    {
#ifdef _VRXEVO
        struct fs_size fileSizes;

        int ramAvail = dir_get_sizes ("I:", &fileSizes);
        LOGF_ERROR("RAM available: [%d] bytes, [%d] kb", ramAvail, ramAvail/1024);
#endif
    }

    void SystemUtils::getMemoryUsageForAllTasks(std::vector<std::pair<std::string, std::string> > &vecDump)
	{
#ifdef _VRXEVO
		static struct task_info task_array[MAXENTRY];
		static char valid[MAXENTRY];
		static char buffer[128];
		unsigned int i;
		int ramAvail;
		struct fs_size fileSizes;

		std::ostringstream stringStream;
		memset (valid,0,sizeof(valid));

		ramAvail = dir_get_sizes ("I:", &fileSizes);

		stringStream << ramAvail/1024 << " KB";
		vecDump.push_back(std::make_pair(std::string("RAM available"), stringStream.str()));

		stringStream.str("");
		stringStream << _heap_current()/1024 << " KB";
		vecDump.push_back(std::make_pair(std::string("Heap"), stringStream.str()));

		stringStream.str("");
		stringStream << _heap_max()/1024 << " KB";
		vecDump.push_back(std::make_pair(std::string("HeapMax"), stringStream.str()));

		for(i=0;i<MAXENTRY;i++){
			task_array[i].path[0]='\0';
			task_array[i].id = 0;
			task_array[i].group_id = 0;
			task_array[i].sts = 0;
			task_array[i].stacksize = 0;
			task_array[i].datasize = 0;
			task_array[i].msecs = 0;
			task_array[i].ct = 0;

			if(get_task_info (i+1, &task_array[i]) != -1)
			{
				stringStream.str("");
				stringStream << "ID " << task_array[i].id;

				vecDump.push_back(std::make_pair(std::string(task_array[i].path), stringStream.str()));

				stringStream.str("");
				stringStream << task_array[i].stacksize/1024 << " KB";
				vecDump.push_back(std::make_pair(std::string("Stack"), stringStream.str()));

				stringStream.str("");
				stringStream << task_array[i].datasize/1024 << " KB";
				vecDump.push_back(std::make_pair(std::string("Data"), stringStream.str()));

				stringStream.str("");
				stringStream << task_array[i].msecs << " ms";
				vecDump.push_back(std::make_pair(std::string("Time"), stringStream.str()));
			}
		}
#endif
	}

    void SystemUtils::hat()
    {
#ifdef _VRXEVO
        struct task_info task_array[MAXENTRY];
        char valid[MAXENTRY];
        char buffer[128];
        unsigned int i;
        int ramAvail;
        struct fs_size fileSizes;

        LOGF_ERROR("Start collecting task info");
        memset (valid,0,sizeof(valid));

        for(i=0;i<MAXENTRY;i++){
            task_array[i].path[0]='\0';
            task_array[i].id = 0;
            task_array[i].group_id = 0;
            task_array[i].sts = 0;
            task_array[i].stacksize = 0;
            task_array[i].datasize = 0;
            task_array[i].msecs = 0;
            task_array[i].ct = 0;

            if(get_task_info (i+1, &task_array[i]) != -1){
                valid[i] = 1;
            }
        }

        ramAvail = dir_get_sizes ("I:", &fileSizes);
        LOGF_ERROR("RAM available: %d bytes, %d kb", ramAvail, ramAvail/1024);

        LOGF_ERROR("Print task info");
        LOGF_ERROR("PATH,        (ID)  - STACKSIZE , DATASIZE - msecs  , ct");

        for(i=0;i<MAXENTRY;i++)
        {
            if(valid[i])
            {
                formatTask(buffer, &task_array[i]);
                LOGF_ERROR("%s", buffer);
            }
        }

        LOGF_ERROR("Finished printing task info");
#endif //#ifdef _VRXEVO
    }

    void SystemUtils::fillto(char *buffer, unsigned int to)
    {
        int size;
        size = strlen(buffer);

        if(size < to)
        {
            while(size < to)
            {
                buffer[size] = ' ';
                size++;
            }

            buffer[to] = 0;
        }
    }
#ifdef _VRXEVO
    void SystemUtils::formatTask(char *buffer, struct task_info *task)
    {
        char charbuf[128];

        buffer[0] = '\0';

        sprintf(charbuf, "%s", task->path);
        fillto(charbuf, 12);
        strcpy(buffer, charbuf);

        sprintf(charbuf, "%s, %hd", buffer, task->id);
        fillto(charbuf, 18);
        strcpy(buffer, charbuf);

        sprintf(charbuf, "%s - %ld", buffer, task->stacksize);
        fillto(charbuf, 31);
        strcpy(buffer, charbuf);

        sprintf(charbuf, "%s, %ld", buffer, task->datasize);
        fillto(charbuf, 41);
        strcpy(buffer, charbuf);

        sprintf(charbuf, "%s - %ld", buffer, task->msecs);
        fillto(charbuf, 51);
        strcpy(buffer, charbuf);

        sprintf(charbuf, "%s, %ld", buffer, task->ct);
        strcpy(buffer, charbuf);
    }
#endif

    bool SystemUtils::ConvertToUMTDate(struct tm &dateAndTime, struct tm &UMTDateAndTime,
            int UMTOffsetAction, int UMTOffsetInMinutes)
    {
        int carry = 0;
        int offsetHours = 0, offsetMinutes = 0;

        DBGF_TRACE("UMTOffsetAction: %d", UMTOffsetAction);
        DBGF_TRACE("UMTOffsetInMinutes: %d", UMTOffsetInMinutes);

        // Calculate offset of hours and Minutes based on host configuration
        if (UMTOffsetInMinutes > 0)
        {
            offsetHours = (UMTOffsetInMinutes / 60) % 24;
            offsetMinutes = UMTOffsetInMinutes % 60;
        }

        // Decrement offset of hours and Minutes based on host configuration
        if (UMTOffsetAction != 0x0D)
        {
            offsetHours = -offsetHours;
            offsetMinutes = -offsetMinutes;
        }

        // Calculate UMT seconds
        UMTDateAndTime.tm_sec = dateAndTime.tm_sec;

        // Calculate UMT month
        UMTDateAndTime.tm_mon = dateAndTime.tm_mon;

        // Calculate UMT minutes
        carry = CalculateHHMMValue(dateAndTime.tm_min, offsetMinutes, 60, UMTDateAndTime.tm_min);

        // Calculate UMT hours
        carry = CalculateHHMMValue(dateAndTime.tm_hour, offsetHours + carry, 24, UMTDateAndTime.tm_hour);

        if (carry != 0)
        {
            bool calculateDaysLater = false;

            // Calculate UMT days
            carry = CalculateMMDDValue(dateAndTime.tm_mday, carry, DaysInAMonth(UMTDateAndTime.tm_mon, dateAndTime.tm_year), UMTDateAndTime.tm_mday);

            if (carry == -1)
            {
                calculateDaysLater = true;
            }

            // Calculate UMT Month
            carry = CalculateMMDDValue(dateAndTime.tm_mon, carry, 12, UMTDateAndTime.tm_mon);

            // Calculate UMT month and days
            if (carry == -1)
            {
                UMTDateAndTime.tm_mon = 12;
                UMTDateAndTime.tm_mday = 31;
            }
            else if (carry == 1)
            {
                UMTDateAndTime.tm_mon = 1;
                UMTDateAndTime.tm_mday = 1;
            }

            // Re-calculate UMT days based on pre-existing condition
            if (calculateDaysLater)
            {
                UMTDateAndTime.tm_mday = DaysInAMonth(UMTDateAndTime.tm_mon, dateAndTime.tm_year);
            }
        }
        else
        {
            // Calculate Days
            UMTDateAndTime.tm_mday = dateAndTime.tm_mday;
        }

        // Calculate Year
        UMTDateAndTime.tm_year = dateAndTime.tm_year;

        // correct if we have a year jump
        if (dateAndTime.tm_mon == 1 && UMTDateAndTime.tm_mon == 12)
        {
            UMTDateAndTime.tm_year -= 1;
        }
        else if (UMTDateAndTime.tm_mon == 1 && dateAndTime.tm_mon == 12)
        {
            UMTDateAndTime.tm_year += 1;
        }

        DBGF_TRACE("ConvertToUMTDate DONE");

        return true;
    }

    /**
     * @brief builds a timestamp in UMT format
     * @param[out] UMTDateAndTime the reference for the result
     * @param[in] UMTOffsetAction Decrement offset of hours and Minutes based on host configuration
     * @param[in] UMTOffsetInMinutes Offset in minutes for current geo.
     * @param[in] hourShift. shift for current time in hours
     */
    bool SystemUtils::getCurrentUMTDate(struct tm& UMTDateAndTime,
                int UMTOffsetAction, int UMTOffsetInMinutes, int hourShift)
    {
        time_t t = time(0);
        struct tm *dateTime = ::localtime(&t);

        // apply hour shifting
        if (hourShift)
        {
            char *timeStr = asctime(dateTime);
            DBGF_TRACE("time_t before shift %s. secs %d", timeStr, dateTime->tm_sec);
            dateTime->tm_sec += hourShift * 60 * 60; // add an hour in seconds

            time_t x = mktime(dateTime);

            timeStr = asctime(dateTime);
            DBGF_TRACE("time_t after shift %s. secs %d", timeStr, dateTime->tm_sec);
        }

        return ConvertToUMTDate(*dateTime, UMTDateAndTime, UMTOffsetAction, UMTOffsetInMinutes);
    }

    int SystemUtils::CalculateHHMMValue(int inputValue, int inputOffsetValue, int inputModulus, int& outputValue)
    {
        outputValue = inputValue + inputOffsetValue;

        DBGF_TRACE("inputValue%d inputOffsetValue:%d inputModulus:%d outputValue:%d", inputValue, inputOffsetValue, inputModulus, outputValue);

        if (outputValue < 0)
        {
            outputValue += inputModulus;
            return -1;
        }
        else if (outputValue >= inputModulus)
        {
            outputValue -= inputModulus;
            return 1;
        }

        return 0;
    }

    int SystemUtils::CalculateMMDDValue(int inputValue, int inputOffsetValue, int inputModulus, int& outputValue)
    {
        outputValue = inputValue + inputOffsetValue;

        DBGF_TRACE("inputValue%d inputOffsetValue:%d inputModulus:%d outputValue:%d",inputValue, inputOffsetValue, inputModulus, outputValue);

        if (outputValue <= 0)
        {
            outputValue += inputModulus;
            return -1;
        }
        else if (outputValue > inputModulus)
        {
            outputValue -= inputModulus;
            return 1;
        }

        return 0;
    }

    int SystemUtils::DaysInAMonth(int month, int year)
    {
        int numberOfDays = 0;

        if (month == 4 || month == 6 || month == 9 || month == 11)
        {
            numberOfDays = 30;
        }
        else if (month == 2)
        {
            bool isLeapYear = (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);

            if (isLeapYear)
                numberOfDays = 29;
            else
                numberOfDays = 28;
        }
        else
          numberOfDays = 31;

        return numberOfDays;
    }

    void SystemUtils::DisablePeriodicalStatusBarRefresh()
    {
        // Set the timeout value for the status bar to infinite
        int retCode = vfisysinfo::sysSetRefreshTime(SYSTEMUTILS_STATUSBAR_REGION_ID, SYSTEMUTILS_INFINITE_TIMEOUT);
        DBGF_TRACE("Status bar infinite time setting return code = [%d]", retCode);
    }

    void SystemUtils::SetStatusBarRefreshTimeout(int timeoutInMillisecs)
    {
        // Set the timeout value for the status bar to infinite
        int retCode = vfisysinfo::sysSetRefreshTime(SYSTEMUTILS_STATUSBAR_REGION_ID, timeoutInMillisecs);
        DBGF_TRACE("Status bar timeout setting to [%d] millisecs return code = [%d]", timeoutInMillisecs, retCode);
    }

    static void NetworkCallbackImpl(enum com_NetworkEvent event, enum com_NetworkType type,
                         const void *data, void* priv, enum com_ErrorCodes com_errno)
    {
        char *eventId = (char*)priv;
        char *cdata = (char*)data;
        DBGF_TRACE("NetworkCallbackImpl invoked with parameters: event = [%d], type = [%d], com_errno = [%d]",
                   event, type, com_errno);

        // Check if the call is for refapp
        if (eventId == NULL || strcmp(eventId, SYSTEMUTILS_REFAPP_EVENT_ID) != 0)
        {
            // Interested only in the refapp
            DBGF_TRACE("Not a refapp signal event");
            return;
        }

        switch (event)
        {
            case COM_EVENT_NETWORK_SIGNAL:
            {
                int result = vfisysinfo::sysRefreshStatusBar(SYSTEMUTILS_STATUSBAR_REGION_ID);
                DBGF_TRACE("sysSetStatusbarValues: result [%d]", result);
                break;
            }

            case COM_EVENT_NETWORK_INTERFACE_UP:
            {
                DBGF_TRACE("NetworUp event is received");
                BaseEvents *bEvents = BaseEvents::getInstance();
                if (bEvents != NULL)
                {
                    bEvents->signalNetworkUpEvent();
                }

                break;
            }

            default:
            {
                // Interested only in the network signal
                DBGF_TRACE("Not a signal event");
                return;
            }
        }
    }

    void SystemUtils::RegisterNetworkCallback()
    {
        if (!IsSimPresent())
        {
            return;
        }

        static const char * eventId = SYSTEMUTILS_REFAPP_EVENT_ID;
        enum com_ErrorCodes com_errno;
        int retCode = com_NetworkSetCallback(NetworkCallbackImpl, (void *)eventId, &com_errno);
        DBGF_TRACE("Registering network callback returned = [%d], com_errno = [%d]",
                   retCode, com_errno);
    }

    void SystemUtils::RefreshStatusBar()
    {
        // Refresh the status bar
        int retCode = vfisysinfo::sysRefreshStatusBar(SYSTEMUTILS_STATUSBAR_REGION_ID);
        DBGF_TRACE("Refresh status retCode = [%d]", retCode);
    }

    bool SystemUtils::IsBatteryPresent()
    {
        std::string batteryPresent = GetSysIntPropertyStr(vfisysinfo::SYS_PROP_BATTERY_AVAILABLE);

        if (batteryPresent == "1")
        {
            return true;
        }

        return false;
    }

    std::string SystemUtils::GetSysIntPropertyStr(enum vfisysinfo::SYSPropertyInt prop)
    {
        int propValue = 0;
        int result = vfisysinfo::sysGetPropertyInt(prop, &propValue);
        DBGF_TRACE("return = [%d], prop = [%d], propValue = [%d]", result, prop, propValue);

        if (result == vfisysinfo::SYS_ERR_OK)
        {
            return utility::inttostr(propValue);
        }

        return "";
    }

    std::string SystemUtils::GetCommIntPropertyStr(enum com_DeviceProperityInt prop)
    {
        int propValue = -1;
        enum com_ErrorCodes comErrno;

        int result = com_GetDevicePropertyInt(prop, &propValue, &comErrno);
        DBGF_TRACE("return = [%d], prop = [%d], propValue = [%d], comErrno = [%d]", result, prop, propValue, comErrno);

        if (result == 0)
        {
            return utility::inttostr(propValue);
        }

        return "";
    }

    std::string SystemUtils::GetSysPropertyStr(enum vfisysinfo::SYSPropertyString prop)
    {
        std::string propValue = "";
        int result = vfisysinfo::sysGetPropertyString(prop, propValue);
        DBGF_TRACE("return = [%d], prop = [%d], propValue = [%s]", result, prop, propValue.c_str());

        if (result == vfisysinfo::SYS_ERR_OK)
        {
            return propValue;
        }

        return "";
    }

    int SystemUtils::getEnvironmentVariableInt(const std::string& name)
    {
    	int ret = 0;
        std::string value = "";
        if (getEnvironmentVariableString(name, value))
        {
        	DBGF_TRACE("getEnvironmentVariableInt: get_env returned %s", value.c_str());
        	ret = atoi(value.c_str());
        }
        return ret;
    }

    bool SystemUtils::getEnvironmentVariableString(const std::string& name, std::string& value)
	{
    	bool ret = false;
    	value = "";
		char val[EnvMaxSize] = {0};
		// res means how many bites have been read. 0 - key is not exists. -1 - error
		int res = 0;
	#if _VRXEVO
		res = get_env(name.c_str(), val, EnvMaxSize);
	#endif
		val[EnvMaxSize - 1] = 0;    // just to be safe :)

		DBGF_TRACE("getEnvironmentVariable: get_env [%s] returned %d. %s", name.c_str(), res, val);
		if (res > 0)
		{
			value = val;
			ret = true;
		}
		return ret;
	}

    bool SystemUtils::setEnvironmentVariableString(const std::string& name, const std::string& value)
	{
    	bool ret = false;
		int res = 0;
	#if _VRXEVO
		res = put_env(name.c_str(), value.c_str(), value.length());
	#endif

		DBGF_TRACE("setEnvironmentVariable: put_env [%s] returned %d.", name.c_str(), res);
		if (res > 0)
		{
			ret = true;
		}
		return ret;
	}

    bool SystemUtils::RestartTerminal()
	{
    	bool ret = false;
		int res = 0;
	#if _VRXEVO
		res = SVC_RESTART("");
	#endif

		DBGF_TRACE("RestartTerminal: SVC_RESTART returned %d.", res);
		if (res == 0)
			ret = true;

		return ret;
	}

    uint64_t SystemUtils::GetUTCInMillisecs()
    {
        uint64_t retVal = 0;

        struct timeval now;
        gettimeofday(&now, 0);
        retVal = now.tv_sec * 1000 + (now.tv_usec / 1000);

        return retVal;
    }

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////
	//BinFile class

	BinFile::BinFile()
	{
		m_pFile = NULL;
	}

	BinFile::~BinFile()
	{
		Close();
	}

	bool BinFile::Open(const char *FileName, bool ReadOnly)
	{
		m_pFile = fopen (FileName, ReadOnly ? "r" : "w+");
		return (m_pFile != NULL);
	}

	void BinFile::Close()
	{
		if(m_pFile != NULL)
		{
			fclose (m_pFile);
			m_pFile = NULL;	
		}
	}

	int BinFile::Read(void *buffer, int NumBytesToRead)
	{
		if(!IsOpen())
			return 0;

		int ret = fread(buffer, 1, NumBytesToRead, m_pFile);
		if(ret != NumBytesToRead)
			return 0;
		return ret;
	}

	int BinFile::Write(const void *data, int NumBytesToWrite)
	{
		if(!IsOpen())
			return 0;

		int ret = fwrite(data, 1, NumBytesToWrite, m_pFile);
		if(ret != NumBytesToWrite)
			return 0;
		return ret;
	}
}

