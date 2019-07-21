/*
 * util.h
 *
 *  Created on: 02-Jun-2014
 *      Author: vinnoth_k1
 */

#ifndef UTIL_H_
#define UTIL_H_

//#include "Screens_ViewControllers/Bendigo/AdminReportPrintController.h"

namespace utility
{
namespace util
{

void printHexLog(unsigned char *data, const short dataLen);

bool ValidateTime(std::string HHMMSS);

bool isFileExists(const char* filename);


unsigned char * string_to_buffer(char *s);
int char2int(char input);

// This function assumes src to be a zero terminated sanitized string with
// an even number of [0-9a-f] characters, and target to be sufficiently large
void hex2bin(const char* src, char* target);
unsigned char * string_to_buffer(std::string &s);
std::string & buffer_to_string(unsigned char *uc, int len);

long long GetTimeinSeconds(std::string time);
long long GettimerDiffinSec(std::string sttime,std::string endtime);

}
}
#endif /* UTIL_H_ */
