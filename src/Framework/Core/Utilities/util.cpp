/*
 * util.cpp
 *
 *  Created on: 02-Jun-2014
 *      Author: vinnoth_k1
 */

#include <log/liblog.h>
#include <string>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/stat.h>
#include "util.h"

#include "Framework\AppComponents\Acquirer\AcquirerTags.h"

namespace utility
{
namespace util
{
void printHexLog(unsigned char *data, const short dataLen)
{

    char *hexData = 0;
    hexData = new char[(dataLen * 2) + 1];
    if(hexData == 0)
    {
        DBGF_TRACE("Memory is not allocated and Full");
        return;
    }

    memset(hexData, 0x00, (dataLen * 2) + 1);
    for (int i = 0; i < dataLen; i++)
    {
        char tempData[3] = { 0 };
        sprintf(tempData, "%02X", data[i]);
        strncat(hexData, tempData, 2);
        if((i % 61) == 60)
        {
            DBGF_TRACE("Hex data %s", hexData);
            memset(hexData, 0x00, (dataLen * 2) + 1);
        }
    }

    if(strlen(hexData))
        DBGF_TRACE("Hex data %s", hexData);
    delete[] hexData;
}

bool ValidateTime(std::string HHMMSS)
{
    short hour, minute, seconds;
    std::string data;

    // Reset
    hour = minute = seconds = 0;

    // Expected format is HHMMSS
    if(HHMMSS.length() != 6)
        return false;

    data = HHMMSS.substr(0, 2); // HH
    hour = atoi(data.c_str());
    if(data.empty() || (hour < 0) || (hour > 23))
        return false;

    data = HHMMSS.substr(2, 2); // MM
    minute = atoi(data.c_str());
    if(data.empty() || (minute < 0) || (minute > 59))
        return false;

    data = HHMMSS.substr(4, 2); // SS
    seconds = atoi(data.c_str());
    if(data.empty() || (seconds < 0) || (seconds > 59))
        return false;

    if(!hour && !minute && !seconds)
        return false;

    return true;
}

long long GetTimeinSeconds(std::string time)
{
    std::string data;
    long long timeInSeconds = 0L;
    short hour, minute, seconds;

	data = time.substr(0, 2); // HH
	hour = atoi(data.c_str());

	timeInSeconds +=  (hour * 60) * 60;

	data = time.substr(2, 2); // MM
	minute = atoi(data.c_str());

	timeInSeconds +=  minute * 60;

	data = time.substr(4, 2); // SS
	seconds = atoi(data.c_str());

	timeInSeconds +=  seconds;

	return timeInSeconds;
}

long long GettimerDiffinSec(std::string sttime,std::string endtime)
{
    if(!ValidateTime(sttime) || !ValidateTime(endtime))
    	return -1;

    long long stTimeinSeconds = GetTimeinSeconds(sttime);
    long long endTimeinSeconds = GetTimeinSeconds(endtime);

    if(endTimeinSeconds > stTimeinSeconds)
    	return (endTimeinSeconds - stTimeinSeconds);
    else
    {
    	long long currDayDifinSec = GetTimeinSeconds("235959");

    	return (currDayDifinSec - endTimeinSeconds + stTimeinSeconds);
    }
}


bool isFileExists(const char* filename)
{
    struct stat st;
    int result = stat(filename, &st);  // this approach doesn't work if we don't have read access right to the DIRECTORY CONTAINING THE FILE
    return result == 0;
}


unsigned char * string_to_buffer(char *s)
{
	unsigned char *puc;
	puc = new unsigned char [strlen(s)];
	hex2bin(s, (char*)puc);
	return puc;
}

int char2int(char input)
{
  if(input >= '0' && input <= '9')
    return input - '0';
  if(input >= 'A' && input <= 'F')
    return input - 'A' + 10;
  if(input >= 'a' && input <= 'f')
    return input - 'a' + 10;

  return 0;
  //throw std::invalid_argument("Invalid input string");
}

// This function assumes src to be a zero terminated sanitized string with
// an even number of [0-9a-f] characters, and target to be sufficiently large
void hex2bin(const char* src, char* target)
{
  while(*src && src[1])
  {
    *(target++) = char2int(*src)*16 + char2int(src[1]);
    src += 2;
  }
}

unsigned char * string_to_buffer(std::string &s)
{
	unsigned char *puc;
	puc = new unsigned char [s.size()];
	hex2bin(s.c_str(),(char*)puc);
	return puc;
}

std::string & buffer_to_string(unsigned char *uc, int len)
{
	std::string *s;
	char mc[3];
	int i;
	s = new std::string("");

	for( i = 0; i < len; i++){
		sprintf(mc, "%02X", uc[i]);
		*s += mc;
	}

	return *s;
}

}

}

