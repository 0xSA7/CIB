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
#include <fstream>
#include <iostream>
#include <cstdlib>
#include <cstdio>
#include <iomanip>
#include <sstream>
#include <sys/stat.h>
#include "util.h"
#include "iosfwd"

#include<bits/stdc++.h>

#include <sysinfo/sysinfo.h>
#include <sysinfo/sysbar.h>
#include "Framework\AppComponents\Acquirer\AcquirerTags.h"
#include "Framework/AppComponents/Config/ConfigSQLite/ConfigManager.h"
#include "Framework/AppComponents/Config/keys_config.h"
#include "Framework/AppComponents/AppComponents.h"
#include "Flows/SettlementFlow.h"
#include "Flows\TMSDownload.h"
#include "string_utils.h"
#include "Framework\Presentation\Controllers\TextInputViewController.h"
#include "Framework/Presentation/Controllers/AlertMessageViewController.h"
#include <fstream>
#include "Framework\Core\Shared\TransactionInfo.h"
#include "Framework\Presentation\UI\Translation.h"
#include <com/libcom.h>
#include "Framework\Presentation\UI\UIDefines.h"
#include "Framework\Presentation\Controllers\StatusVC.h"
#include "RefPayAppApp.h"
#include "version.h"
#include "Framework/AppComponents/Network/SerialComm.h"
#include "Framework/AppComponents/Cashier/Cashier.h"

using namespace netutils;
using namespace cashier;
extern "C"
{
#include <svc.h>

//	#include "configIni/configIni.h"
};
namespace utility
{
namespace util
{

bool checkSIMBar(){
	std::string strConfigParam;
	strConfigParam.clear();

	if ((AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_SIGBAR), strConfigParam)==true))
	{
		int Signal =0;
		Signal = AppComponents::getInstance()->getNetworkProfile()->GetIntSIMSignal();

		int SigBar =0;
		SigBar = atoi(strConfigParam.c_str());
		if(Signal <= SigBar){
			generic::AlertMessageViewController::displayDetailedWarning("Signal Alert", "Weak Signal Strength","Switching SIM Now...");
			return true;
		}
	}
	return false;
}
bool ValidateDate(std::string YYYYMMDD)
{
   // Expected format is YYYYMMDD
   if(YYYYMMDD.length() != 8)
	        return false;

	int y, m,d;
	y= atoi(YYYYMMDD.substr(0, 4).c_str());
	m= atoi(YYYYMMDD.substr(4, 2).c_str());
	d= atoi(YYYYMMDD.substr(6, 2).c_str());

	struct tm t = {0};
	t.tm_mday = d;
	t.tm_mon = m - 1;
	t.tm_year = y - 1900;
	t.tm_isdst = -1;

	time_t NewTime = mktime(&t);
	const struct tm *norm = localtime(&NewTime);
	if(!norm)
		return false;

	return (norm->tm_mday == d    &&
			norm->tm_mon  == m - 1 &&
			norm->tm_year == y - 1900);
}


bool isTrxEnabled(common::TransactionType type){
	std::string allowedServices ="";

	AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_GLOBAL_SERVICES), allowedServices);
	char service='0';

	switch(type){
	case common::PURCHASE:
		if(allowedServices.size() >common::SaleService)
			service = allowedServices[common::SaleService];
		break;
	case common::VOID:
		if(allowedServices.size() >common::VoidService)
			service = allowedServices[common::VoidService];
		break;
	case common::REFUND:
		if(allowedServices.size() >common::RefundService)
			service = allowedServices[common::RefundService];
		break;
	case common::PRE_AUTH:
		if(allowedServices.size() >common::PreAuthService)
			service = allowedServices[common::PreAuthService];
		break;
	case common::PURCHASE_OFFLINE:
		if(allowedServices.size() >common::OfflineService)
			service = allowedServices[common::OfflineService];
		break;
	case common::COMPLETION:
		if(allowedServices.size() >common::PreAuthService)
			service = allowedServices[common::PreAuthService];
		break;
	case common::INSTALLMENT:
		if(allowedServices.size() >common::InstallmentService)
			service = allowedServices[common::InstallmentService];
		break;
	default:
		break;
	}
	return (service != '0');
}
bool checkPassword(common::TransactionType trxType){
	std::string password;
	switch(trxType){
		case common::PURCHASE:
		{
			AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_PURCHASE_PWD), password);
			break;
		}
		case common::VOID:
		{
			AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_VOID_PWD), password);
			break;
		}
		case common::REFUND:
		{
			AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_REFUND_PWD), password);
			break;
		}
		case common::PRE_AUTH:
		{
			AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_PREAUTH_PWD), password);
			break;
		}
		case common::PURCHASE_OFFLINE:
		{
			AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_OFFLINE_PWD), password);
			break;
		}
		case common::MANUAL_SETTLEMENT:
		{
			AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_SETTLE_PWD), password);
			break;
		}
		case common::COMPLETION:
		{
			AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_COMPLETION_PWD), password);
			break;
		}
		case common::INSTALLMENT:
		{
			AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_INSTALLMENT_PWD), password);
			break;
		}
		case common::FUNCTIONS_MENU:
		{
			AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_SUPER_PWD), password);
			break;
		}
		case common::IPN_REFUND:
		{
			AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_IPN_REFUND_PWD), password);
			break;
		}

	}

	if(password==""){
		//generic::AlertMessageViewController::displayError("Password Manager", "Failed to Read Password");
		return true;
	}
	std::string trxPassword = getPassword();
	if(trxPassword == password)
		return true;
	if(trxPassword == "###***####")
		return false;
	generic::AlertMessageViewController::displayError("Password Manager", "Invalid Password");
	return false;
}

std::string getPassword(){
	std::string password = "###***####";
	generic::TextInputViewController config;
	config.setInputType(presentation::INPUT_PASSWORD_NUMBERS);
	config.setHeader("Password");
	//config.setData(value);
	config.execute();
	if(config.getReturnType() == VC_EVT_RET_YES)
	{
		password =  config.getData();

	}
	return password;
}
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

std::string intToString(int32_t /*[in]*/value, size_t /*[in]*/width)
{
	std::ostringstream strm;

	if(width <= 0)
	{
		strm << value;
	}
	else
	{
		strm << std::setw(width) << std::setfill('0') << std::right << value;
	}

	return strm.str();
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
static unsigned char charset[] = { "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/" };

unsigned char revchar_new(char ch)
{
	if (ch >= 'A' && ch <= 'Z')
		ch -= 'A';
	else if (ch >= 'a' && ch <= 'z')
		ch = ch - 'a' + 26;
	else if (ch >= '0' && ch <= '9')
		ch = ch - '0' + 52;
	else if (ch == '+')
		ch = 62;
	else if (ch == '/')
		ch = 63;
	return(ch);
}

int base64_encode_new(unsigned char in[], unsigned char out[], int len, int newline_flag)
{
	int idx, idx2, blks, left_over;
	// Since 3 input bytes = 4 output bytes, figure out how many even sets of 3 input bytes
	// there are and process those. Multiplying by the equivilent of 3/3 (int arithmetic)
	// will reduce a number to the lowest multiple of 3.
	blks = (len / 3) * 3;
	for (idx = 0, idx2 = 0; idx < blks; idx += 3, idx2 += 4) {
		out[idx2] = charset[in[idx] >> 2];
		out[idx2 + 1] = charset[((in[idx] & 0x03) << 4) + (in[idx + 1] >> 4)];
		out[idx2 + 2] = charset[((in[idx + 1] & 0x0f) << 2) + (in[idx + 2] >> 6)];
		out[idx2 + 3] = charset[in[idx + 2] & 0x3F];
		// The offical standard requires insertion of a newline every 76 chars
		if (!(idx2 % 77) && newline_flag) {
			out[idx2 + 4] = '\n';
			idx2++;
		}
	}
	left_over = len % 3;
	if (left_over == 1) {
		out[idx2] = charset[in[idx] >> 2];
		out[idx2 + 1] = charset[(in[idx] & 0x03) << 4];
		out[idx2 + 2] = '=';
		out[idx2 + 3] = '=';
		idx2 += 4;
	}
	else if (left_over == 2) {
		out[idx2] = charset[in[idx] >> 2];
		out[idx2 + 1] = charset[((in[idx] & 0x03) << 4) + (in[idx + 1] >> 4)];
		out[idx2 + 2] = charset[(in[idx + 1] & 0x0F) << 2];
		out[idx2 + 3] = '=';
		idx2 += 4;
	}
	out[idx2] = '\0';
	return(idx2);
}
int base64_encode_new(std::string &in, std::string &out, int len, int newline_flag)
{
	int idx, idx2, blks, left_over;
	// Since 3 input bytes = 4 output bytes, figure out how many even sets of 3 input bytes
	// there are and process those. Multiplying by the equivilent of 3/3 (int arithmetic)
	// will reduce a number to the lowest multiple of 3.
	blks = (len / 3) * 3;
	for (idx = 0, idx2 = 0; idx < blks; idx += 3, idx2 += 4) {
		out[idx2] = charset[in[idx] >> 2];
		out[idx2 + 1] = charset[((in[idx] & 0x03) << 4) + (in[idx + 1] >> 4)];
		out[idx2 + 2] = charset[((in[idx + 1] & 0x0f) << 2) + (in[idx + 2] >> 6)];
		out[idx2 + 3] = charset[in[idx + 2] & 0x3F];
		// The offical standard requires insertion of a newline every 76 chars
		if (!(idx2 % 77) && newline_flag) {
			out[idx2 + 4] = '\n';
			idx2++;
		}
	}
	left_over = len % 3;
	if (left_over == 1) {
		out[idx2] = charset[in[idx] >> 2];
		out[idx2 + 1] = charset[(in[idx] & 0x03) << 4];
		out[idx2 + 2] = '=';
		out[idx2 + 3] = '=';
		idx2 += 4;
	}
	else if (left_over == 2) {
		out[idx2] = charset[in[idx] >> 2];
		out[idx2 + 1] = charset[((in[idx] & 0x03) << 4) + (in[idx + 1] >> 4)];
		out[idx2 + 2] = charset[(in[idx + 1] & 0x0F) << 2];
		out[idx2 + 3] = '=';
		idx2 += 4;
	}
	out[idx2] = '\0';
	return(idx2);
}
int PNG2base64(const std::string &in,std::string &out)
{

	char lBinBlock[300+1];
	char l64Block[600+1];


	std::ifstream infile(in.c_str(), std::ios::in|std::ios::binary|std::ios::ate);
	std::ofstream outfile(out.c_str(), std::ios::out|std::ios::binary|std::ios::ate);

	if(infile.good()&&infile.is_open()&&outfile.good()&&outfile.is_open())
	{

		infile.seekg (0, std::ios::beg);
		do{

			memset(lBinBlock,0,sizeof(lBinBlock));
			memset(l64Block,0,sizeof(l64Block));
			infile.read (lBinBlock, 300);
		    int encLen=utility::util::base64_encode_new((unsigned char*)lBinBlock,
		    								 (unsigned char*)l64Block,
											 infile.gcount(),false);

		    outfile.write(l64Block,encLen);
		}while(!infile.eof());

		infile.close();
		outfile.close();
		return 0;
	}
		return -1;
}
int base64_encode_new(const std::string &in,std::string &out, int len, int newline_flag)
{
	int idx, idx2, blks, left_over;
	// Since 3 input bytes = 4 output bytes, figure out how many even sets of 3 input bytes
	// there are and process those. Multiplying by the equivilent of 3/3 (int arithmetic)
	// will reduce a number to the lowest multiple of 3.
	blks = (len / 3) * 3;
	for (idx = 0, idx2 = 0; idx < blks; idx += 3, idx2 += 4) {
		out[idx2] = charset[in[idx] >> 2];
		out[idx2 + 1] = charset[((in[idx] & 0x03) << 4) + (in[idx + 1] >> 4)];
		out[idx2 + 2] = charset[((in[idx + 1] & 0x0f) << 2) + (in[idx + 2] >> 6)];
		out[idx2 + 3] = charset[in[idx + 2] & 0x3F];
		// The offical standard requires insertion of a newline every 76 chars
		if (!(idx2 % 77) && newline_flag) {
			out[idx2 + 4] = '\n';
			idx2++;
		}
	}
	left_over = len % 3;
	if (left_over == 1) {
		out[idx2] = charset[in[idx] >> 2];
		out[idx2 + 1] = charset[(in[idx] & 0x03) << 4];
		out[idx2 + 2] = '=';
		out[idx2 + 3] = '=';
		idx2 += 4;
	}
	else if (left_over == 2) {
		out[idx2] = charset[in[idx] >> 2];
		out[idx2 + 1] = charset[((in[idx] & 0x03) << 4) + (in[idx + 1] >> 4)];
		out[idx2 + 2] = charset[(in[idx + 1] & 0x0F) << 2];
		out[idx2 + 3] = '=';
		idx2 += 4;
	}
	out[idx2] = '\0';
	return(idx2);
}
/*
ADD: Option to strip out newlines
*/
int base64_decode_new(unsigned char in[], unsigned char out[], int len)
{

	int idx, idx2, blks, left_over;

	if (in[len - 1] == '=')
		len--;
	if (in[len - 1] == '=')
		len--;

	blks = (len / 4) * 4;
	for (idx = 0, idx2 = 0; idx2 < blks; idx += 3, idx2 += 4) {
		out[idx] = (revchar_new(in[idx2]) << 2) + ((revchar_new(in[idx2 + 1]) & 0x30) >> 4);
		out[idx + 1] = (revchar_new(in[idx2 + 1]) << 4) + (revchar_new(in[idx2 + 2]) >> 2);
		out[idx + 2] = (revchar_new(in[idx2 + 2]) << 6) + revchar_new(in[idx2 + 3]);
	}
	left_over = len % 4;
	if (left_over == 2) {
		out[idx] = (revchar_new(in[idx2]) << 2) + ((revchar_new(in[idx2 + 1]) & 0x30) >> 4);
		out[idx + 1] = (revchar_new(in[idx2 + 1]) << 4);
		idx += 2;
	}
	else if (left_over == 3) {
		out[idx] = (revchar_new(in[idx2]) << 2) + ((revchar_new(in[idx2 + 1]) & 0x30) >> 4);
		out[idx + 1] = (revchar_new(in[idx2 + 1]) << 4) + (revchar_new(in[idx2 + 2]) >> 2);
		out[idx + 2] = revchar_new(in[idx2 + 2]) << 6;
		idx += 3;
	}
	out[idx] = '\0';
	return(idx);
}
int base64_decode_new(std::string in, std::string out, int len)
{

	int idx, idx2, blks, left_over;

	if (in[len - 1] == '=')
		len--;
	if (in[len - 1] == '=')
		len--;

	blks = (len / 4) * 4;
	for (idx = 0, idx2 = 0; idx2 < blks; idx += 3, idx2 += 4) {
		out[idx] = (revchar_new(in[idx2]) << 2) + ((revchar_new(in[idx2 + 1]) & 0x30) >> 4);
		out[idx + 1] = (revchar_new(in[idx2 + 1]) << 4) + (revchar_new(in[idx2 + 2]) >> 2);
		out[idx + 2] = (revchar_new(in[idx2 + 2]) << 6) + revchar_new(in[idx2 + 3]);
	}
	left_over = len % 4;
	if (left_over == 2) {
		out[idx] = (revchar_new(in[idx2]) << 2) + ((revchar_new(in[idx2 + 1]) & 0x30) >> 4);
		out[idx + 1] = (revchar_new(in[idx2 + 1]) << 4);
		idx += 2;
	}
	else if (left_over == 3) {
		out[idx] = (revchar_new(in[idx2]) << 2) + ((revchar_new(in[idx2 + 1]) & 0x30) >> 4);
		out[idx + 1] = (revchar_new(in[idx2 + 1]) << 4) + (revchar_new(in[idx2 + 2]) >> 2);
		out[idx + 2] = revchar_new(in[idx2 + 2]) << 6;
		idx += 3;
	}
	out[idx] = '\0';
	return(idx);
}

std::string getCurrentDate(){
	std::string dateTime = "";
	char date[20];
	memset(date,0,sizeof(date));

	vfisysinfo::sysGetPropertyString(vfisysinfo::SYS_PROP_RTC ,date,sizeof(date));
	std::string currentDate(date);
	dateTime.append(currentDate.substr(0,4)).append("/").append(currentDate.substr(4,2)).append("/").append(currentDate.substr(6,2));
	return dateTime;
}

std::string generateMasterKey(std::string mk1, std::string mk2, std::string mk3){
	unsigned char mKey[32 + 1];

	char aMasterKey1[32 + 1];
	char aMasterKey2[32 + 1];
	char aMasterKey3[32 + 1];

	char abinMasterKey1[16 + 1];
	char abinMasterKey2[16 + 1];
	char abinMasterKey3[16 + 1];
	char abinResultKey[16 + 1];

	memset(mKey, 0, sizeof(mKey));
	memset(aMasterKey1, 0, sizeof(aMasterKey1));
	memset(aMasterKey2, 0, sizeof(aMasterKey2));
	memset(aMasterKey3, 0, sizeof(aMasterKey3));
	memset(abinMasterKey1, 0, sizeof(abinMasterKey1));
	memset(abinMasterKey2, 0, sizeof(abinMasterKey2));
	memset(abinMasterKey3, 0, sizeof(abinMasterKey3));
	memset(abinResultKey, 0, sizeof(abinResultKey));

	strcpy(aMasterKey1,mk1.c_str());
	strcpy(aMasterKey2,mk2.c_str());
	strcpy(aMasterKey3,mk3.c_str());

	utility::ascii2bin(reinterpret_cast<unsigned char*>(abinMasterKey1), reinterpret_cast<unsigned char*>(aMasterKey1), 32);
	utility::ascii2bin(reinterpret_cast<unsigned char*>(abinMasterKey2), reinterpret_cast<unsigned char*>(aMasterKey2), 32);
	utility::ascii2bin(reinterpret_cast<unsigned char*>(abinMasterKey3), reinterpret_cast<unsigned char*>(aMasterKey3), 32);

	GetEncryptedMasterKey(abinMasterKey1, abinMasterKey2, abinResultKey, 16);
	GetEncryptedMasterKey(abinResultKey, abinMasterKey3, abinResultKey, 16);

	utility::hex2asc(mKey,reinterpret_cast<unsigned char*>(abinResultKey),16);

	std::string masterKey(reinterpret_cast<char*>(mKey));
	return masterKey;
}

void GetEncryptedMasterKey(char * a_buff1,char *a_buff2 ,char *ao_buff, long a_bufSiz)
 {

	int i;
	unsigned char a= 0;
	unsigned char b=0;
	unsigned char c=0;

	for( i=0; i< a_bufSiz ; i++)
	{
		a = (unsigned char) a_buff1[i];
		b = (unsigned char) a_buff2[i];

		c = a^b;
		ao_buff [i] =c;

		//(unsigned char)a[i] =(unsigned char)a_buff1[i]^(unsigned char)a_buff2 [i];

	}


	return ;
}

//bool checkDCC(std::string pan, int EGPBIN){
//	DBGF_TRACE("checkDCC %s",pan.c_str());
//
//	if(!EGPBIN){
//		int dccON=0;
//		AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_DCC_ON), dccON);
//		if(dccON != 1)
//			return false;
//	}
//
//	std::ifstream dccFile("./flash/DCCLOCALBINS.TXT");
//	std::string bin;
//	while(dccFile >>bin){
//		//DBGF_TRACE("bin = %s", bin.c_str());
//		if(bin == pan){
//			dccFile.close();
//			DBGF_TRACE("bin found bin = %s", bin.c_str());
//			return false;
//		}
//		bin.clear();
//	}
//	dccFile.close();
//
//	DBGF_TRACE("DCC Card");
//	return true;
//}// checkDCC

bool checkDCCFullPan(std::string pan, int EGPBIN){
	DBGF_TRACE("checkDCC %s",pan.c_str());

	if(!EGPBIN){
		int dccON=0;
		AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_DCC_ON), dccON);
		if(dccON != 1)
			return false;
	}

	std::ifstream dccFile("./flash/DCCLOCALBINS.TXT");
	std::string bin;
	while(dccFile >>bin){
		//DBGF_TRACE("bin = %s", bin.c_str());
		if(pan.compare(0,bin.length(),bin) == 0){
			dccFile.close();
			DBGF_TRACE("bin found bin = %s", bin.c_str());
			return false;
		}
		bin.clear();
	}
	dccFile.close();

	DBGF_TRACE("DCC Card");
	return true;
}// checkDCC

//Add new function takes pan, row that contains bins data (range/single ban)
bool checkCIBPANfromSearchContext(std::string pan, std::string searchContext)
{
    DBGF_TRACE("[checkCIBPANfromSearchContext] checkCIBDiscountPANs %s", pan.c_str());
    DBGF_TRACE("[checkCIBPANfromSearchContext] Context %s", searchContext.c_str());
    std::string context = searchContext;
    std::vector<std::string> recordStroedPANs = SplitString(context, ",");

    for (std::string item : recordStroedPANs)
    {
        // std::ifstream licensedFile(context);
        // while(licensedFile >>bin){
        DBGF_TRACE("context item= %s", item.c_str());

        size_t Pos = item.find('-');
        if (Pos == std::string::npos)
        {
            if (pan.compare(0, item.length(), item) == 0)
            {
                // licensedFile.close();
                DBGF_TRACE("context item found = %s", item.c_str());
                return true;
            }
        }
        else // if file in ranges
        {
            std::string startStr = item.substr(0, Pos);
            std::string endStr = item.substr(Pos + 1);

            long long start = std::stoll(startStr);
            long long end = std::stoll(endStr);
            long long number = std::stoll(pan.substr(0, startStr.length()));

            if (number >= start && number <= end)
            {
                // licensedFile.close();
                DBGF_TRACE("context item found = %s", item.c_str());
                return true;
            }
        }
    }
    // licensedFile.close();

    DBGF_TRACE("DCC Card");
    return false;
}

//Abdelazim--#880--040625
bool checkCIBCards(std::string pan, std::string fileName){
	DBGF_TRACE("checkCIBCards %s",pan.c_str());

	std::ifstream licensedFile(fileName);
	std::string bin;
	while(licensedFile >>bin){
		//DBGF_TRACE("bin = %s", bin.c_str());

		size_t Pos = bin.find('-');
		if (Pos == std::string::npos)
		{
			if(pan.compare(0,bin.length(),bin) == 0){
				licensedFile.close();
				DBGF_TRACE("bin found bin = %s", bin.c_str());
				return true;
			}

		}
		else //if file in ranges
		{
			std::string startStr = bin.substr(0, Pos);
			std::string endStr = bin.substr(Pos + 1);

			long long start = std::stoll(startStr);
			long long end = std::stoll(endStr);
			long long number=std::stoll(pan.substr(0, startStr.length()));

			if (number >= start && number <= end)
			{
				licensedFile.close();
				DBGF_TRACE("bin found bin = %s", bin.c_str());
				return true;
			}
		}

		bin.clear();
	}
	licensedFile.close();

	DBGF_TRACE("DCC Card");
	return false;
}// checkCIBCards

std::string GetSettelTime()
{
	config::IConfigProvider* configProvider = AppComponents::getInstance()->getConfig();
	if(!configProvider)
	{
		DBGF_TRACE("Instance of configManager is not available");
		return "";
	}

   std::string settelTime;
   if ((configProvider->get(config::CONFIG_TERMINAL_AUTO_SETTLE_TIME, settelTime)==false) || (settelTime == "NA"))
   {
	LOGF_TRACE("Failed to get if purchase enabled");

	return "";
   }
   return settelTime;
}

int DoSettlementMultiApps(bool IsManualSettle){

		int settlResult_overall=SUCCESS;
	    std::string lAppName;
	    int lNumberOfApps=getApplication()->getApplicationsCount();
	    vfiafc::AppStrct lApp;
	    bool isMultiapps=false;
	    int ind=0;
	   bool lIsPWEntered=false;
	   std::string currApp = getApplication()->getLastActiveApp();
	   if(lNumberOfApps>0)
	   	{
		   getApplication()->setLastSettlState(0);
	   	}
	    do{
			if(lNumberOfApps>0)
			{
				vfiafc::AppStrct lApp;
				ind++;
			   if(SUCCESS==getApplication()->getApplicationByIndex(lApp,ind))
			   {
			    getApplication()->switchApplication(lApp.BaseDir);
			    isMultiapps=true;
			   }
			   else{
					lNumberOfApps--;
					continue;
			   }
			}

		    config::IConfigProvider* mConfigProvider=AppComponents::getInstance()->getConfig();
			mConfigProvider->get(std::string(config::CONFIG_ACQUIRER_DISPNAME), lAppName);

			RefPayApp::SettlementFlow lSettlFlow(0);

			// int trxType = 0;
			// m_FlowContainer.GetDataInt(TAG_TXN_TRN_TYPE, trxType);
		if(IsManualSettle)
		{
			int settlResult = (lSettlFlow.execute()==RefPayApp::FLOW_RET_OK)?SUCCESS:-1;
			settlResult_overall|=settlResult;

		}
		else
		{
					int settlResult = (lSettlFlow.autoExecute()==RefPayApp::FLOW_RET_OK)?SUCCESS:-1;
					// if(settlResult==SUCCESS)
					// settlResult_overall=true;
					settlResult_overall|=settlResult;
		}
			lNumberOfApps--;
	      }while(lNumberOfApps>0);

	    if(settlResult_overall==SUCCESS)
	    {

					getApplication()->setLastSettlState(1);
					RefPayApp::TMSDownloadFlow flow;
					flow.Execute_PartialDld();
	    }

	//when the settlement is full completed, it switches
	//to the app that invoked the settlement at first
	//set the last active app to be that app


	lNumberOfApps = getApplication()->getApplicationsCount();
	if (currApp != "" && lNumberOfApps > 1)
	{
		getApplication()->getApplicationByFileName(currApp, lApp);
		getApplication()->switchApplication(lApp.BaseDir);
		getApplication()->setLastActiveApp(currApp);
	}

		return settlResult_overall;
  }

bool CheckSettelmentStatusMultiAPPS()
{

	bool  settlResult_overall=false;
		    std::string lAppName;
		    int lNumberOfApps=getApplication()->getApplicationsCount();
		    vfiafc::AppStrct lApp;
		    bool isMultiapps=false;
		    int ind=0;
		   bool lIsPWEntered=false;
		   std::string currApp = getApplication()->getLastActiveApp();
		   if(lNumberOfApps>0)
		   	{
			   getApplication()->setLastSettlState(0);
		   	}
		    do{
				if(lNumberOfApps>0)
				{
					vfiafc::AppStrct lApp;
					ind++;
				   if(SUCCESS==getApplication()->getApplicationByIndex(lApp,ind))
				   {
				    getApplication()->switchApplication(lApp.BaseDir);
				    isMultiapps=true;
				   }
				   else{
						lNumberOfApps--;
						continue;
				   }
				}

				if(CheckSettelmentStatus(0)==true)
				{
					settlResult_overall=true;
				}

				lNumberOfApps--;
		      }while(lNumberOfApps>0);

		//when the settlement is full completed, it switches
		//to the app that invoked the settlement at first
		//set the last active app to be that app


		lNumberOfApps = getApplication()->getApplicationsCount();
		if (currApp != "" && lNumberOfApps > 1)
		{
			getApplication()->getApplicationByFileName(currApp, lApp);
			getApplication()->switchApplication(lApp.BaseDir);
			getApplication()->setLastActiveApp(currApp);
		}

			return settlResult_overall;


}
bool CheckSettelmentStatus(int showMessage){

	if(showMessage == 0){
	   std::string settelTime = GetSettelTime();
		if(settelTime.empty())
		{
			LOGF_TRACE("Failed to get Auto Settelment time");
			return false;
		}
	}
	config::IConfigProvider* configProvider = AppComponents::getInstance()->getConfig();
	long lConfigParam = 0L ;
	if (configProvider->get( config::CONFIG_MERCHANT_LAST_SETTLEMENT_INFO, lConfigParam)==true){
		if(lConfigParam & TXN_SETTLEMENT_INFO_REPEAT_SETTLEMENT  ){ //UI
			if(showMessage == 1)
				generic::AlertMessageViewController::displayDetailedWarning("Settlement Failed", "The transaction cannot be completed","terminal need to complete settlement.");
			return true;
		}
	}

	////--HSHM-- get batch open time YYYYMMDDHHMM after each settlement it should be set to 000000000000
	//if current date >
	std::string currTime;
    std::string batchOpenTime;
    long long ll_batchOpenTime=0L;
    std::string currentDateTime;
	if ((configProvider->get(config::CONFIG_ACQUIRER_BATCH_OPEN_TIME, batchOpenTime)==false) ||
			batchOpenTime.empty()||("00000000000000"==batchOpenTime))
    {
		LOGF_TRACE("Failed to get  Batch open time: %s",batchOpenTime.c_str());
		return false;
    }



	/*std::string softwareVersion="";
	configProvider->get(config::CONFIG_TERMINAL_SW_VER, softwareVersion);
	if(softwareVersion != SOFTWARE_VERSION){
		//generic::AlertMessageViewController::displayDetailedWarning("Settlement", "Different Software Version","Close Batch First");
		return true;
	}*/

	LOGF_TRACE("Get Batch open time: %s",batchOpenTime.c_str());
	utility::getCurrentDateTime(utility::YYYYMMDD,currentDateTime);
	utility::getCurrentDateTime(utility::HHMMSS, currTime);
	currentDateTime=currentDateTime+currTime;
	long long ll_currentDateTime=0L;

	LOGF_TRACE("currentDateTime:%s , batchOpenTime:%s",currentDateTime.c_str(),batchOpenTime.c_str());
	if(currentDateTime.compare(batchOpenTime)<0)
    {
		LOGF_TRACE("currentDateTime < batchOpenTime");
		return false;
    }

	if(0==(ll_batchOpenTime=utility::getTimeinSecs(batchOpenTime)))
	{
		LOGF_TRACE("failed to get batch open time long or no batch exists");
		return false;
	}

	if(0==(ll_currentDateTime=utility::getTimeinSecs(currentDateTime)))
	{
		LOGF_TRACE("failed to get batch current time long");
		return false;
	}
	if(/*1000000L*/(24*60*60)>(ll_currentDateTime-ll_batchOpenTime))//will fail for last day in month or last day in year so we use seconds instead
		{
		//diff is less than one day
		LOGF_TRACE("diff is less than one day: %d",(ll_currentDateTime-ll_batchOpenTime));


		std::string settleDateTime=batchOpenTime.substr(0,8);

		long long ll_SettlDateTime=0L;

	   std::string settelTime = GetSettelTime();

		if(settelTime.empty())
		{
			LOGF_TRACE("Failed to get Auto Settelment time");
			return false;
		}
		settleDateTime=settleDateTime+settelTime;
		ll_SettlDateTime=utility::getTimeinSecs(settleDateTime);
		if(ll_batchOpenTime>=ll_SettlDateTime){
			//batch was opened after settlement time
			ll_SettlDateTime+=(24*60*60);
		}

		if(ll_currentDateTime>=ll_SettlDateTime)
		{
			if(showMessage == 1)
				generic::AlertMessageViewController::displayDetailedWarning("Auto Settlement", "The transaction cannot be completed","Close Batch First");
			return true;
		}
		else
			return false;
	}
	else{
		std::string settelTime = GetSettelTime();

		if(settelTime.empty())
		{
			LOGF_TRACE("Failed to get Auto Settelment time");
			return false;
		}else{
			if(showMessage == 1)
				generic::AlertMessageViewController::displayDetailedWarning("Auto Settlement", "The transaction cannot be completed","Close Batch First");
			return true;
		}
	}
	return false;
}//check

int setComTech(int simTech){

	generic::StatusVC::displayWaitingStatus(tr(UI_STR_PLEASE_WAIT),
												tr(UI_STR_PLEASE_WAIT),
												tr(UI_STR_PROCESSING_MESSAGE));

		int attempt = 0,hsAttempt=0;
		com_ErrorCodes errorCode = COM_ERR_NONE,com_errno =COM_ERR_NONE;
		int retVal =-1;


	do{
		switch(simTech){
		case 2:
			retVal = com_SetDevicePropertyInt(COM_PROP_RADIO_ACCESS_TECH ,COM_RADIO_ACCESS_TECHNOLOGY_2G,&com_errno);
			break;
		case 3:
			retVal = com_SetDevicePropertyInt(COM_PROP_RADIO_ACCESS_TECH ,COM_RADIO_ACCESS_TECHNOLOGY_3G,&com_errno);
			break;
		case 4:
			retVal = com_SetDevicePropertyInt(COM_PROP_RADIO_ACCESS_TECH ,COM_RADIO_ACCESS_TECHNOLOGY_4G,&com_errno);
			break;
		default:
			retVal = com_SetDevicePropertyInt(COM_PROP_RADIO_ACCESS_TECH ,COM_RADIO_ACCESS_TECHNOLOGY_AUTO,&com_errno);
			break;
		}

		DBGF_TRACE("SIM TECH %d, error %d",retVal,com_errno);
		if (com_errno == COM_ERR_NONE)
			break;
		platform::PlatformDependencyOwner::getStub().sleep(2000);
		hsAttempt++;
	}while(hsAttempt<10);

	AppComponents::getInstance()->getConfig()->set(config::CONFIG_TERMINAL_HS,std::to_string(simTech));

	terminalRestart();
	return retVal;
}

void terminalRestart(std::string message){

	if(message.length()<=0)
		message = "Restarting Terminal";

	DBGF_TRACE("terminalRestart with Message: %s",message.c_str());
	generic::StatusVC::displayWaitingStatus(tr(UI_STR_PLEASE_WAIT),tr(UI_STR_PLEASE_WAIT),message);
	platform::PlatformDependencyOwner::getStub().sleep(1000);
	svcRestart();
}

std::string getBatchHistoryLocation(std::string baseDir){

	DBGF_TRACE("getBatchHistoryLocation : %s",baseDir.c_str());
	if(baseDir ==""){
		vfiafc::Application *app = getApplication();
		baseDir = app->getApplicationBaseDire();
		DBGF_TRACE("getBatchHistoryLocation : %s",baseDir.c_str());
	}

	std::string app = "";
	if (baseDir.find("./flash")!= std::string::npos) {
		app = baseDir.substr(8, baseDir.size() - 8 - 1);
	}
	else {
		app = baseDir.substr(0, baseDir.size() - 1);
	}
	std::string location = "/mnt/flash/logs/share/"+app+"BatchHistory.png";
	return location;
}

void setClock(std::string date){

	char currDateTime[15];  //yyyymmddhhmmss
	memset(currDateTime,0,sizeof(currDateTime));

	std::string formattedDate = date.substr(0, 4) + date.substr(5, 2) + date.substr(8, 2) + date.substr(11, 2) + date.substr(14, 2) + date.substr(17, 2);

	memcpy(currDateTime,formattedDate.c_str(),14);
	vfisysinfo::sysSetPropertyString(vfisysinfo::SYS_PROP_RTC, currDateTime);
	vfisysinfo::sysRefreshStatusBar(1);
	DBGF_TRACE("DateTime: %s",currDateTime);
}


bool connectCasheir(){
	std::string cashierOn = "";
	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CASHIERON, cashierOn);
	if (cashierOn == "1") {
		DBGF_TRACE("connectCasheir: Cashier is enabled");
		netutils::SerialComm *serCom =netutils::SerialComm::GetInstance();
		if (!serCom->isConnected()){
			DBGF_TRACE("connectCasheir: Cashier is not connected");
			if(serCom->Connect()){
				DBGF_TRACE("connectCasheir: Cashier connected Successfully");
			}else{
				DBGF_TRACE("connectCasheir: Failed to connect Cashier");
			}
		}
		return true;
	}
	return false;
}

//Carrefour

unsigned int getHexLength(std::string len) {
	unsigned int x;
	std::stringstream ss;
	ss << std::hex << len;
	ss >> x;

	return static_cast<int>(x);
}
std::string getHexMessage(unsigned char* request, const short size) {
	std::stringstream ss;
	for (int i = 0; i < size; ++i)
		ss << std::hex << std::setw(2) << std::setfill('0') << (int)request[i];

	std::string message = ss.str();

	transform(message.begin(),message.end(),message.begin(),::toupper);

	DBGF_TRACE("Hex data %s", message.c_str());
	return message;
}
std::string getCommandName(common::CommandType _commandType)
{
	std::string _commandName = "";
	switch (_commandType)
	{
	case common::CommandType::SETUP_LINK:
		_commandName = "SETUP_LINK";
		break;
	case common::CommandType::CLEAR_AID_LIST:
		_commandName = "CLEAR_AID_LIST";
		break;
	case common::CommandType::SUBMIT_AID:
		_commandName = "SUBMIT_AID";
		break;
	case common::CommandType::REVOKE_PUBLIC_KEYS:
		_commandName = "REVOKE_PUBLIC_KEYS";
		break;
	case common::CommandType::CLEAR_PUBLIC_KEYS:
		_commandName = "CLEAR_PUBLIC_KEYS";
		break;
	case common::CommandType::SUBMIT_PUBLIC_KEYS:
		_commandName = "SUBMIT_PUBLIC_KEYS";
		break;
	case common::CommandType::EMV_PIN_BYPASS:
		_commandName = "EMV_PIN_BYPASS";
		break;
	case common::CommandType::CONFIGURING_DISPLAY:
		_commandName = "CONFIGURING_DISPLAY";
		break;
	case common::CommandType::SETTING_AMOUNT_DOL:
		_commandName = "SETTING_AMOUNT_DOL";
		break;
	case common::CommandType::SETTING_ONLINE_DOL:
		_commandName = "SETTING_ONLINE_DOL";
		break;
	case common::CommandType::SETTING_RESPONSE_DOL:
		_commandName = "SETTING_RESPONSE_DOL";
		break;
	case common::CommandType::EXCHANGE_KEY:
		_commandName = "EXCHANGE_KEY";
		break;
	case common::CommandType::START_EMV_TRX:
		_commandName = "START_EMV_TRX";
		break;
	case common::CommandType::GET_EMV_TRX_DATA:
		_commandName = "GET_EMV_TRX_DATA";
		break;
	case common::CommandType::COMPLETE_EMV_TRX:
		_commandName = "COMPLETE_EMV_TRX";
		break;
	case common::CommandType::STOP_EMV_TRX:
		_commandName = "STOP_EMV_TRX";
		break;
	}
	return _commandName;
}
void RemoveEscChars(unsigned char  * a_buff, int * a_bufSiz)
{
	unsigned char * pkt = (unsigned char *) malloc(*a_bufSiz);
	int nEsc = 0;

	for (int i = 0, g = 0; i < *a_bufSiz; i ++, g++) {
		if (a_buff[i] == '\x07') {
			pkt[g] = a_buff[i+1] - 0x20;
			i++;
			nEsc++;
		} else {
			pkt[g] = a_buff[i];
		}
	}

	*a_bufSiz = *a_bufSiz - nEsc;
	memcpy(a_buff, pkt, *a_bufSiz);
	free(pkt);
}

void AddEscChars(unsigned char * a_buff, int* a_bufSiz)
{
	unsigned char* pkt = new unsigned char[*(a_bufSiz) *2](); //allocate double the size of the current

	int g = 0;
	for (int i = 0; i < *a_bufSiz; i++, g++) {
		if (i == 0) {//dont esc. the first character
			pkt[i] = a_buff[i];
			continue;
		}
		else if (i == *a_bufSiz - 1) {//dont esc. the last and before the last characters
			pkt[g] = a_buff[i];
			continue;
		}
		else if (a_buff[i] >= '\x00' && a_buff[i] <= '\x07') {
			pkt[g] = '\x07';
			pkt[g + 1] = (a_buff[i] + '\x20');
			g++;
		}
		else {
			pkt[g] = a_buff[i];
		}
	}
	*a_bufSiz = g;
	memcpy(a_buff, pkt, *a_bufSiz);
	delete[] pkt;
}

int getResponseMessage(std::string message, unsigned char* response){
	int index = 0;
	unsigned int c;
	for(int i =0 ;i < message.size();i+=2) {
		std::istringstream istream(message.substr(i,2));
		istream >> std::hex >> c;
		response[index++] = c;
	}
	return index;
}
std::string calculateLRC(std::string message) {
	int index = 0;
	unsigned int c;
	unsigned int lrc =0;
	for (int i = 0; i < message.size(); i += 2) {
		std::istringstream istream(message.substr(i, 2));
		istream >> std::hex >> c;
		lrc ^= c;
	}

	std::stringstream ss;
	ss << std::hex << std::setw(2) << std::setfill('0') << lrc;

	message = ss.str();
	std::string upperMessage = "";
	for (char c : message)
		upperMessage += toupper(c);
	return upperMessage;
}

void split_str( std::string const &str, const char delim,std::vector <std::string> &out )
{
	// create a stream from the string
	std::stringstream s(str);

	std::string s2;
	while (std:: getline (s, s2, delim) )
	{
		out.push_back(s2); // store the string in s2
	}
}



std::string intToHexString(int num, int numBytes) {
    std::stringstream stream;
    stream << std::setfill('0') << std::setw(numBytes * 2) << std::hex << num;
    std::string result = stream.str();

    return result;
}

////////////////////////////////////////////////

}

}

