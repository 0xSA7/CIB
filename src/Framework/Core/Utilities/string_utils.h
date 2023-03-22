/**
 * @file
 * @brief string utilities
 */

#ifndef STRING_UTILS_H_
#define STRING_UTILS_H_

#include <stdint.h>
#include <string>
#include <vector>
#include "time.h"

namespace utility
{

enum Format
{
	YYYYMMDDHHMMSS,
    YYYYMMDDHHMM,
    YYYYMMDD,
    MMDD,
    HHMMSS,
	DDMMYYYY
};

std::string to_string(int number);
std::string to_stringll(long long llNumber);

//quick string to int and isAlphaNum functions
int qto_int(const char *str);
bool qisAlphaNum(char ch);

/**
 * Compares two strings, ignoring the case of the characters.
 * @return less than, equal or greater than zero if s1 is
 * respectively less than, matches or greater than s2
 */
int strcasecmp(const char *s1, const char *s2);

/**
 * Converts a string to an unsigned long long integer (uint64_t).
 * @param[in] str pointer to a char* to be converted
 * @param[out] ull pointer to a variable that will contain the result
 * @param[in] base radix
 * @return bool true if success, false otherwise
 *
 */
bool strtoull(const char *str, uint64_t *ull, int base);

/**
 * @brief Convert unsigned long long to string
 * @param[in] ull unsigned long long to convert
 * @return default string representation of @a ull, that is, decimal, no leading or trailing padding, no sign.
 */
std::string ulltostr(uint64_t ull);

bool strtoll(const char *str, int64_t &value, int base);
std::string lltostr(int64_t ll);

std::string inttostr(int source);

std::string intToPrintStr(int source);

std::string bytes_to_hex(const unsigned char* data, size_t len);

/// Type for passing format arguments to @c format_string()
typedef std::vector<std::string> FormatArgs;

/**

 * @brief Convert hex string to binary string
 * @param[in] std::string in hex
 * @return default string representation of binary equivalent
 */
std::string hex_to_binary(std::string _strHex);

/**
 * @brief Check if String contains only Alphanumeric
 * @param[in] std::string in hex
 * @return true or false
 */
bool is_AlphaNumeric(const std::string &text);

/**
 * @brief Check if String contains only Alphabetic
 * @param[in] std::string in hex
 * @return true or false
 */
bool is_Alphabetic(const std::string &data);

/**
 * @brief Check if String contains only numbers
 * @param[in] std::string in hex
 * @return true or false
 */
bool is_number(const std::string& data);

/**
 * @brief Check if String is in format hhmmss
 * @param[in] std::string in hex
 * @return true or false
 */
bool is_hhmmssFormat(const std::string& data);

/**
 * @brief Check if String is in format hhmmss
 * @param[in] std::string in hex
 * @return true or false
 */
void replaceStringInPlace(std::string& subject, const std::string& search,
                          const std::string& replace);

std::string stripLastChar(std::string str);


//2 versions of functions converting amount in cents to string with long and "long long" arguments
//99999 => "999.99". Currency symbol is not included
std::string sprintfAmount(long lAmount);
std::string sprintfAmountll(long long llAmount);

std::string formatAmount(std::string CurrencySymbol, int Precision, long Amount);

void toUpper(std::string &strInOut);

int daysinMonth(int month,int year);

unsigned long getTimeinSecs(std::string StrDateTime);

int getCurrentDateTime(Format format, std::string &CurrentDateTime);
std::string formatDateTime(struct tm* dt, const std::string &format);

std::string formatTime(const std::string &strTimeFromConfig);

int getDigit(int source, int indexFromEnd);

/**
 * @brief Split the input string into substrings based on the input delimiter
 * @param[in] string to be split
 * @param[in] delimiter to split the string
 * @return vector of split strings based on delimiter or empty vector in case of error
 */
extern std::vector<std::string> SplitString(const std::string &data, const std::string &delimiter);

/**
 * @brief Get the substring extracted from the input string based on the input delimiter
 * @param[in] string to be search for substring
 * @param[in] delimiter to split the string
 * @param[in] pos of the substring in the string starting from 0,
 *            suppose str is "A:B:C", if delimiter is ":" and pos 0 then it will extract "A"
 * @return vector of split strings based on delimiter or empty vector in case of error
 */
extern bool GetSubString(const std::string &str, const std::string &delimiter, int pos, std::string &substr);

/**
 * @brief Validate the input string for IP address. The input string can be IPV4 or IPV6 address.
 *          Currently the validation is for IPV4 address only. IPV6 is left for future implementation.
 * @param[in] ipStr - The string to be validated
 * @param[in] isIPV4 - true if IPV4 false if IPV6. Default is IPV4
 * @return true if string is valid IP string, false in case of error
 */
extern bool ValidateIPString(const std::string& ipStr, bool isIPV4 = true);

extern const std::string STRUTILS_SEMICOLON_CHAR;
extern const std::string STRUTILS_COLON_CHAR;
extern const std::string STRUTILS_PERIOD_CHAR;
extern const std::string STRUTILS_SPACE_CHAR;


void hex2asc(unsigned char *outp, unsigned char *inp, int length);
void ascii2bin(unsigned char *dest, unsigned char *src, int length);
void RemoveDecimalPoint(char* dest,char* src);

} /* namespace utility */

#endif /* STRING_UTILS_H_ */
