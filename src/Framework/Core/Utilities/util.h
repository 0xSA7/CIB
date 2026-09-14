/*
 * util.h
 *
 *  Created on: 02-Jun-2014
 *      Author: vinnoth_k1
 */

#ifndef UTIL_H_
#define UTIL_H_
#include "stdint.h"
//#include "Screens_ViewControllers/Bendigo/AdminReportPrintController.h"
#include "Framework/Core/Shared/Common.h"
#include <vector>
namespace utility
{
namespace util
{

//Carrefour
unsigned int getHexLength(std::string len);
std::string getCommandName(common::CommandType _commandType);
std::string getHexMessage(unsigned char *data, const short dataLen);
int getResponseMessage(std::string message , unsigned char* response);
void RemoveEscChars(unsigned char  * a_buff, int * a_bufSiz);
void AddEscChars(unsigned char* a_buff, int *a_bufSiz);
std::string calculateLRC(std::string message);
void split_str( std::string const &str, const char delim,std::vector <std::string> &out );
std::string intToHexString(int num, int numBytes);
/////////////////////

bool checkSIMBar();
bool ValidateDate(std::string YYYYMMDD);
bool isTrxEnabled(common::TransactionType type);
bool checkPassword(common::TransactionType trxType);
std::string getPassword();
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

int base64_encode_new(unsigned char in[], unsigned char out[], int len, int newline_flag);

int base64_encode_new(std::string &in, std::string &out, int len, int newline_flag);

int PNG2base64(const std::string &in,std::string &out);

int base64_encode_new(const std::string &in,std::string &out, int len, int newline_flag);
/*
ADD: Option to strip out newlines
*/
int base64_decode_new(unsigned char in[], unsigned char out[], int len);

int base64_decode_new(std::string in, std::string out, int len);

long long GetTimeinSeconds(std::string time);
long long GettimerDiffinSec(std::string sttime,std::string endtime);
std::string intToString(int32_t /*[in]*/value, size_t /*[in]*/width);
std::string getCurrentDate();

bool isTrxEnabled(common::TransactionType type);
void GetEncryptedMasterKey(char * a_buff1,char *a_buff2 ,char *ao_buff, long a_bufSiz);
std::string generateMasterKey(std::string mk1, std::string mk2, std::string mk3);

//bool checkDCC(std::string pan,int EGPBIN =0);
bool checkDCCFullPan(std::string pan,int EGPBIN =0);

bool checkCIBCards(std::string pan, std::string fileName = "./flash/CIBLICENSEDBINS.TXT");
bool checkCIBPANfromSearchContext(std::string pan, std::string context);
bool CheckSettelmentStatusMultiAPPS();
bool CheckSettelmentStatus(int showMessage = 1);
std::string GetSettelTime();
int DoSettlementMultiApps(bool IsManualSettle);

int setComTech(int simTech);

void terminalRestart(std::string message="");

std::string getBatchHistoryLocation(std::string baseDir="");

void setClock(std::string date);
bool connectCasheir();
}
}

#endif /* UTIL_H_ */
