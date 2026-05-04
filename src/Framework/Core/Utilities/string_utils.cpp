/**
 * @file
 * @brief string utilities
 */
#include "string_utils.h"

#include <math.h>
#include <ctype.h>
#include <stdio.h>
#include <cstring>

#include <string>
#include <sstream>
#include <iomanip>

#include <algorithm>

#include <log/liblog.h>

namespace utility
{
    const std::string STRUTILS_SEMICOLON_CHAR = ";";
    const std::string STRUTILS_COLON_CHAR = ":";
    const std::string STRUTILS_PERIOD_CHAR = ".";
    const std::string STRUTILS_SPACE_CHAR = " ";

int getCurrentDateTime(Format format, std::string &CurrentDateTime)
{
	time_t t = time(0);
	struct tm *dateTime = ::localtime(&t);
	
	if(dateTime == NULL)
		return -1;

	std::ostringstream OutStream;
	CurrentDateTime.clear();
	
	switch(format)
	{
		case YYYYMMDDHHMMSS:
			OutStream << std::setw(4) << std::setfill('0') << std::right << dateTime->tm_year + 1900;
			OutStream << std::setw(2) << std::setfill('0') << std::right << dateTime->tm_mon + 1;
			OutStream << std::setw(2) << std::setfill('0') << std::right << dateTime->tm_mday;
			OutStream << std::setw(2) << std::setfill('0') << std::right << dateTime->tm_hour;
			OutStream << std::setw(2) << std::setfill('0') << std::right << dateTime->tm_min;
			OutStream << std::setw(2) << std::setfill('0') << std::right << dateTime->tm_sec;
			break;
	    case YYYYMMDDHHMM:
	        OutStream << std::setw(4) << std::setfill('0') << std::right << dateTime->tm_year + 1900;
	        OutStream << std::setw(2) << std::setfill('0') << std::right << dateTime->tm_mon + 1;
	        OutStream << std::setw(2) << std::setfill('0') << std::right << dateTime->tm_mday;
	        OutStream << std::setw(2) << std::setfill('0') << std::right << dateTime->tm_hour;
	        OutStream << std::setw(2) << std::setfill('0') << std::right << dateTime->tm_min;
	        break;

	    case YYYYMMDD:
	        OutStream << std::setw(4) << std::setfill('0') << std::right << dateTime->tm_year + 1900;
	        OutStream << std::setw(2) << std::setfill('0') << std::right << dateTime->tm_mon + 1;
	        OutStream << std::setw(2) << std::setfill('0') << std::right << dateTime->tm_mday;
	        break;

	    case MMDD:
	        OutStream << std::setw(2) << std::setfill('0') << std::right << dateTime->tm_mon + 1;
	        OutStream << std::setw(2) << std::setfill('0') << std::right << dateTime->tm_mday;
	        break;

	    case HHMMSS:
	        OutStream << std::setw(2) << std::setfill('0') << std::right << dateTime->tm_hour;
	        OutStream << std::setw(2) << std::setfill('0') << std::right << dateTime->tm_min;
	        OutStream << std::setw(2) << std::setfill('0') << std::right << dateTime->tm_sec;
	        break;

	    case DDMMYYYY:
	        OutStream << std::setw(2) << std::setfill('0') << std::right << dateTime->tm_mday;
	        OutStream << std::setw(2) << std::setfill('0') << std::right << dateTime->tm_mon + 1;
	        OutStream << std::setw(4) << std::setfill('0') << std::right << dateTime->tm_year + 1900;

	        break;
	    default:
	        return -1;
	}

	CurrentDateTime = OutStream.str();
	return 0;
}

std::string formatDateTime(struct tm* dt, const std::string &format)
{
    if(dt == NULL)
        return "";

    std::string formattedDT = "";
    std::ostringstream OutStream;

    if(format == "YYMMDDhh")
    {
        OutStream << std::setw(2) << std::setfill('0') << std::right << (dt->tm_year + 1900) % 100;
        OutStream << std::setw(2) << std::setfill('0') << std::right << dt->tm_mon + 1;
        OutStream << std::setw(2) << std::setfill('0') << std::right << dt->tm_mday;
        OutStream << std::setw(2) << std::setfill('0') << std::right << dt->tm_hour;

        formattedDT = OutStream.str();
    }
    else if(format == "YYMMDDhhmmss")
    {
        OutStream << std::setw(2) << std::setfill('0') << std::right << (dt->tm_year + 1900) % 100;
        OutStream << std::setw(2) << std::setfill('0') << std::right << dt->tm_mon + 1;
        OutStream << std::setw(2) << std::setfill('0') << std::right << dt->tm_mday;
        OutStream << std::setw(2) << std::setfill('0') << std::right << dt->tm_hour;
        OutStream << std::setw(2) << std::setfill('0') << std::right << dt->tm_min;
        OutStream << std::setw(2) << std::setfill('0') << std::right << dt->tm_sec;

        formattedDT = OutStream.str();
    }

    return formattedDT;
}

unsigned long getTimeinSecs(std::string StrDateTime)
{
	struct tm DateTime;
	char Y1,Y2,Y3,Y4,M1,M2,D1,D2,h1,h2,m1,m2,s1,s2;//--HSHM--190418-- add s1 and s2

	Y1 = StrDateTime[0];  Y2 = StrDateTime[1]; Y3 = StrDateTime[2]; Y4 = StrDateTime[3];
	M1 = StrDateTime[4];  M2 = StrDateTime[5];
	D1 = StrDateTime[6];  D2 = StrDateTime[7];
	h1 = StrDateTime[8];  h2 = StrDateTime[9];
	m1 = StrDateTime[10]; m2 = StrDateTime[11];
	if(StrDateTime.length()==14)
	{
	s1 = StrDateTime[12]; s2 = StrDateTime[13];//--HSHM--190418-- add s1 and s2
	}

	Y1-='0';Y2-='0';Y3-='0';Y4-='0';M1-='0';M2-='0';D1-='0';D2-='0';
	h1-='0';h2-='0';m1-='0';m2-='0';

	DateTime.tm_year = (Y1*1000+Y2*100+Y3*10+Y4)-1900;
	DateTime.tm_mon  = (M1*10+M2)-1;
	DateTime.tm_mday = (D1*10+D2);
	DateTime.tm_hour = (h1*10+h2);
	DateTime.tm_min  = (m1*10+m2);
	if(StrDateTime.length()==14)
	{
		DateTime.tm_sec = (s1*10+s2); //--HSHM--190418-- add for seconds
	}
	else
		DateTime.tm_sec = 0;
	time_t newtime = mktime(&DateTime);
	return newtime;
}

std::string to_string(int number){
    std::string number_string = "";
    char ones_char = 0;
    int ones = 0;
    while(true){
        ones = number % 10;
        switch(ones){
            case 0: ones_char = '0'; break;
            case 1: ones_char = '1'; break;
            case 2: ones_char = '2'; break;
            case 3: ones_char = '3'; break;
            case 4: ones_char = '4'; break;
            case 5: ones_char = '5'; break;
            case 6: ones_char = '6'; break;
            case 7: ones_char = '7'; break;
            case 8: ones_char = '8'; break;
            case 9: ones_char = '9'; break;
            default : break;
        }
        number -= ones;
        number_string = ones_char + number_string;
        if(number == 0){
            break;
        }
        number = number/10;
    }
    return number_string;
}

std::string to_stringll(long long llNumber)
{
	std::string number_string = "";
	char ones_char = 0;
	int ones = 0;
	while(true)
	{
		ones = llNumber % (long long)10;
		switch(ones)
		{
		case 0: ones_char = '0'; break;
		case 1: ones_char = '1'; break;
		case 2: ones_char = '2'; break;
		case 3: ones_char = '3'; break;
		case 4: ones_char = '4'; break;
		case 5: ones_char = '5'; break;
		case 6: ones_char = '6'; break;
		case 7: ones_char = '7'; break;
		case 8: ones_char = '8'; break;
		case 9: ones_char = '9'; break;
		default : break;
		}
		llNumber -= ones;
		number_string = ones_char + number_string;
		if(llNumber == 0){
			break;
		}
		llNumber = llNumber/(long long)10;
	}
	return number_string;
}

int qto_int(const char *str)
{
	if(!str || !str[0])
		return 0;

	const char *digit = str + strlen(str) - 1;

	int num = 0;
	int ones = 0;
	int tens = 0;

	while(*digit)
	{
		//if any of the symbols is not a number return 0
		if(!qisAlphaNum(*digit))
			return 0;

		ones = *digit - '0';

		num = num + ones*tens;

		if(!tens)
			num += ones;

		if(digit == str)
			break;

		digit--;

		if(!tens)
			tens = 1;

		tens = 10*tens;

	}

	return num;
}

bool qisAlphaNum(char ch)
{
	if(ch >= '0' && ch <= '9')
		return true;
	return false;
}

int strcasecmp(const char *s1, const char *s2)
{
    int i = 0;
    int delta = tolower(s1[i]) - tolower(s2[i]);
    while (!delta && (s1[i] && s2[i]))
        i++;
    return delta;
}

bool strtoull(const char *str, uint64_t *ull, int base)
{
    int source_length = strlen(str);
    int i = 0;
    (*ull) = 0;

    if (source_length == 0)
        return false;

    // Hexadecimal numbers starting with 0x must be accepted.
    if (base == 16 && str[0] == '0' && str[1] == 'x' && str[source_length - 1] != 'h' && source_length > 2)
        i += 2;
    // Hexadecimal numbers ending with 'h' must be accepted.
    else if (base == 16 && str[source_length - 1] == 'h' && source_length > 1)
        source_length--;

    // Variable which holds a result from the previous iteration.
    uint64_t prev_res = 0;
    int digit = 0;
    for (; i < source_length; i++)
    {
        char curr_ch = str[i];

        if (isdigit(curr_ch))
        {
            digit = curr_ch - '0';
        }
        else if (isxdigit(curr_ch))
        {
            digit = tolower(curr_ch) - 'a' + 10;
        }

        if (!isxdigit(curr_ch) || digit >= base)
        {
            *ull = 0;
            return false;
        }
        (*ull) = (*ull) * base + digit;

        // Check against overflow
        if ((*ull) < prev_res)
        {
            *ull = 0;
            return false;
        }
        prev_res = (*ull);
    }
    return true;
}

std::string ulltostr(uint64_t ull)
{
    std::string res;
    if (!ull)
        res = "0";
    else
    {
        const int num_digits = 1 + (int) floor(log10((double)ull));
        res.reserve(num_digits);

        for (int i = num_digits - 1; i >= 0; i--)
        {
            uint64_t base = pow((double)10, i);
            uint64_t q = ull / base;

            res += ('0' + (char)q);
            ull = ull % base;
        }
    }
    return res;
}

bool strtoll(const char *str, int64_t &value, int base)
{
    int source_length = strlen(str);
    int i = 0;
    bool isNegative = false;
    (value) = 0;

    if (source_length == 0)
        return false;

    if(str[0] == '-')
    {
        isNegative = true;
        i += 1;
    }

    // Hexadecimal numbers starting with 0x must be accepted.
    if (base == 16 && str[0] == '0' && str[1] == 'x' && str[source_length - 1] != 'h' && source_length > 2)
        i += 2;
    // Hexadecimal numbers ending with 'h' must be accepted.
    else if (base == 16 && str[source_length - 1] == 'h' && source_length > 1)
        source_length--;

    // Variable which holds a result from the previous iteration.
    int64_t prev_res = 0;
    int digit = 0;
    for (; i < source_length; i++)
    {
        char curr_ch = str[i];

        if (isdigit(curr_ch))
        {
            digit = curr_ch - '0';
        }
        else if (isxdigit(curr_ch))
        {
            digit = tolower(curr_ch) - 'a' + 10;
        }

        if (!isxdigit(curr_ch) || digit >= base)
        {
            value = 0;
            return false;
        }
        (value) = (value) * base + digit;

        // Check against overflow
        if ((value) < prev_res)
        {
            value = 0;
            return false;
        }
        prev_res = (value);
    }

    value = isNegative ? -(value) : value;
    return true;
}

std::string lltostr(int64_t value)
{
    std::string res;
    if (!value)
        res = "0";
    else
    {
        if (value < 0)
        {
            value = -value;
            res = "-";
        }

        const int num_digits = 1 + (int) floor(log10((double)value));
        res.reserve(num_digits);

        for (int i = num_digits - 1; i >= 0; i--)
        {
            int64_t base = pow((double)10, i);
            int64_t q = value / base;

            res += ('0' + (char)q);
            value = value % base;
        }
    }
    return res;
}

std::string inttostr(int source)
{
    std::stringstream stream;
    stream << source;
    return stream.str();
}


std::string intToPrintStr(int source)
{
	std::stringstream stream;
	stream << std::setw(6) << std::setfill('0') << source;
	return stream.str();
}

std::string bytes_to_hex(const unsigned char* data, size_t len)
{

    if (len == 0)
        return std::string();

    std::ostringstream strm;
    for (size_t i = 0; i < len; i++)
    {
        strm << std::hex << std::uppercase << std::setw(2) << std::setfill('0') << std::right << (int) data[i];
    }

    return strm.str();
}

void hex2asc(unsigned char *outp, unsigned char *inp, int length)
{
    int i;

	for(i=0;i<length;i++)
	{
		if((inp[i] >> 4) > 9)
			outp[i*2] = (unsigned char) ((inp[i]>>4) + 'A' - 10);
		else
			outp[i*2] = (unsigned char) ((inp[i]>>4) + '0');

		if((inp[i] & 0x0f) > 9)
			outp[i*2+1] = (unsigned char) ((inp[i] & 0x0f) + 'A' - 10);
		else
			outp[i*2+1] = (unsigned char) ((inp[i] & 0x0f) + '0');
	}
	outp[i*2] = 0;

	return;
}//hex2ascii
void ascii2bin(unsigned char *dest, unsigned char *src, int length)
{	/* length = length of source */
	int  i=0;
	unsigned char digit_val;

	if (length & 0x0001)
	{	// length is odd, so do some adjustment to put a zero at the start
		if ((src[0] - '0') > 9)
		{
			if ((src[0] - 'A') > 5)
				digit_val = (src[0] - 'a' + 10);
			else
				digit_val = (src[0] - 'A' + 10);
		}
		else
			digit_val = (src[0] - '0');

		dest[0] = 0;
		dest[0] |= (digit_val & 0x0F);
		dest++;
		src++;
		length--;
	}

	while(i < length)
	{
		if ((src[i] - '0') > 9)
		{
			if ((src[0] - 'A') > 5)
				digit_val = (src[i] - 'a' + 10);
			else
				digit_val = (src[i] - 'A' + 10);
		}
		else
			digit_val = (src[i] - '0');

		if (i & 0x0001)
			dest[i/2] |= (digit_val & 0x0F);
		else
		{
			dest[i/2] = 0;
			dest[i/2] |= ((digit_val << 4) & 0xF0);
		}

		i++;
	}

	return;
}//ascii2bin
std::string hex_to_binary(std::string _strHex)
{
	uint64_t n64 = 0;
	strtoull(_strHex.c_str(), &n64, 16);

    std::string _strBinary;
    do
    {
        _strBinary.push_back('0' + (n64 & 1));
    } while (n64 >>= 1);

	int szLen = _strBinary.length();
	if( szLen < 64 )
	{
		for(int i = 0; i < (64 - szLen); i++)
		{
			_strBinary.push_back('0');
		}
	}
    std::reverse(_strBinary.begin(), _strBinary.end());
	return _strBinary;
}

bool is_AlphaNumeric(const std::string &text)
{
	std::string::size_type i=0;
	while ( (i<text.length()) && (std::isalnum(text[i])) )
	{
		++i;
	}
	if(i == text.length())
	{
	   return true;
	}
	return false;
}

bool is_Alphabetic(const std::string &data)
{
	std::string::size_type i=0;
	while ( (i<data.length()) && (std::isalpha(data[i])) )
	{
		++i;
	}
	if(i == data.length())
	{
	   return true;
	}
	return false;
}

bool is_number(const std::string& data){
   for(int i = 0; i < data.length(); i++)
      if(! (data[i] >= '0' && data[i] <= '9')) return false;

   return true;
}

bool is_hhmmssFormat(const std::string& data)
{
	if(is_number(data.c_str()))
	{
		if(atoi(data.substr(0,2).c_str()) < 24 &&  atoi(data.substr(2,2).c_str()) < 60 && atoi(data.substr(4,2).c_str()) < 60)
		{
				return true;
		}
	}
	return false;
}

void replaceStringInPlace(std::string& subject, const std::string& search,
                          const std::string& replace) {
    int pos = 0;
    while ((pos = subject.find(search, pos)) != std::string::npos) {
         subject.replace(pos, search.length(), replace);
         pos += replace.length();
    }
}

std::string stripLastChar(std::string str)
{
    if (str.length() > 1)
    {
#ifdef _VRXEVO
        str.pop_back();
#else
        if (str.size() >=1)
        {
           std::string shortenedString = str.substr(0, str.size()-1);
           str = shortenedString;
        }
#endif
    }
    else
    {
        str = "";
    }

    return str;
}


std::string sprintfAmount(long lAmount)
{
	static char str[64];
	sprintf(str, "%d.%.2d", lAmount/(long)100, lAmount % (long)100);
	return str;
}

std::string sprintfAmountll(long long llAmount)
{
	std::string num = to_stringll(llAmount/(long long)100);
	num.append(".");

	long long rem = llAmount % (long long)100;

	std::string frac = "";
	if(rem < 10)
	{
		frac = "0";
	}
	frac.append(to_stringll(rem));
	
	num.append(frac);
	
	return num;
}

std::string formatAmount(std::string CurrencySymbol, int Precision, long Amount)
{
	std::string AmountString;
	std::stringstream AmountStream;
	
	//Prefixing the currency symbol before amount
	AmountString.append(CurrencySymbol); 
	
	if(Amount >= 0)
		AmountStream << std::setfill('0') << std::setw(3) << std::right << Amount;
	else
	{
		std::string TempAmt;
		std::stringstream Stream;
		Stream << Amount;
		TempAmt = Stream.str();

		if(TempAmt.length() >  (Precision+1))
			AmountStream << std::setfill('0') << std::setw(3) << std::right << Amount;
		else
		{
			int Pos = TempAmt.find('-');
			if(Pos != std::string::npos)
				TempAmt.replace(Pos,1,"0");

			AmountStream << "-";
			AmountStream << std::setfill('0') << std::setw(3) << std::right << TempAmt;
		}
		
	}
	
	AmountString.append(AmountStream.str().c_str(),AmountStream.str().length());
	int PrecisionPos = AmountString.length() - Precision;
	AmountString.insert(PrecisionPos,1,'.');

	return AmountString;
}

void toUpper(std::string &strInOut)
{
	//std::transform(strInOut.begin(), strInOut.end(), strInOut.begin(), ::toupper);
	//for some reason the transform crashes on verix
	for(unsigned int l = 0; l < strInOut.length(); l++)
	{
		strInOut[l] = toupper(strInOut[l]);
	}
}

std::string formatTime(const std::string &strTimeFromConfig)
{
	if(strTimeFromConfig.length() < 6)
		return "00:00:00";

	int Hour = qto_int((strTimeFromConfig.substr(0,2)).c_str());
	int Min  = qto_int((strTimeFromConfig.substr(2,2)).c_str());
	int Sec  = qto_int((strTimeFromConfig.substr(4,2)).c_str());

	std::stringstream strm;
	strm << std::setfill('0') << std::setw(2) << std::right<< Hour << ":" << std::setfill('0') << std::setw(2) << std::right<< Min << ":" <<std::setfill('0') << std::setw(2) << std::right<< Sec;
	return strm.str();
}

int getDigit(int source, int indexFromEnd)
{
    int digitOnIndex = 0;

    if (indexFromEnd <= 0)
        return digitOnIndex;

    /* cut everything behind the digit what we need
     * e.g. source 9985404. index = 3
     * we need to get digit 5. so we need to cut the source to 9985 by deviding by 10^3
     */
    int devider = 1;
    for (int i=0; i < indexFromEnd; ++i, devider *= 10);

    source = source / devider;      // source now = 9985

    // get the last digit
    digitOnIndex = source % 10;     // digit = 5

    return digitOnIndex;
}

std::vector<std::string> SplitString(const std::string &str, const std::string &delimiter)
{
    std::vector<std::string> outStrs;

    if (str.empty() || delimiter.empty())
        return outStrs;
    
    if(str.find(delimiter) == std::string::npos)
    {
        outStrs.push_back(str);
        return outStrs;
    }

    bool continueLoop = true;
    size_t pos = 0;
    size_t prevPos = 0;

    // Find the first occurrence of the delimiter
    pos = str.find_first_of(delimiter, prevPos);

    while (pos != std::string::npos)
    {
        std::string substr = str.substr(prevPos, pos - prevPos);
        prevPos = pos + 1;
        pos = str.find_first_of(delimiter, prevPos);
        outStrs.push_back(substr);
    }

    // Check if there exists a single delimiter
    if (outStrs.size() > 0 && prevPos < str.length())
    {
        std::string substr = str.substr(prevPos, str.length() - prevPos);
        outStrs.push_back(substr);
    }

    return outStrs;
}

bool GetSubString(const std::string &str, const std::string &delimiter, int pos, std::string &substr)
{
    substr = "";
    std::vector<std::string> outStrs = SplitString(str, delimiter);

    if (pos >= outStrs.size())
    {
        return false;
    }

    substr = outStrs[pos];
    return true;
}

bool ValidateIPString(const std::string& ipStr, bool isIPV4)
{
    bool retVal = true;
    unsigned int maxIpv4 = 0;

    unsigned int ipLen = ipStr.length();

    // Break the IP string into sections
    if (isIPV4)
    {
        const unsigned int octetCnt = 4;
        const unsigned int octetMaxLen = 3;
        const unsigned int octetMinLen = 1;
        const unsigned int octetUpperLimit = 255;
        const unsigned int octetLowerLimit = 0;

        std::vector<std::string> ipOctets;
        ipOctets = SplitString(ipStr, utility::STRUTILS_PERIOD_CHAR);
        if (octetCnt != ipOctets.size())
        {
            return false;
        }

        char periodChar = *((utility::STRUTILS_PERIOD_CHAR).c_str());
        if (ipStr.at(0) == periodChar || ipStr.at(ipLen - 1) == periodChar)
            return false;

        // Iterate through the vector and check the numerical range of each octet
        for (int i = 0; i < ipOctets.size(); i++)
        {
            std::string octetStr = ipOctets[i];

            // Check if the octet is all numbers
            if(!is_number(octetStr))
            {
                return false;
            }

            // check the length of each octet
            if (octetStr.length() > octetMaxLen || octetStr.length() < octetMinLen)
            {
                return false;
            }

            // Convert the string to int
            int octetVal = qto_int(octetStr.c_str());
            if (octetVal > octetUpperLimit || octetVal < octetLowerLimit)
            {
                return false;
            }
        }
    }

    return retVal;
}
void RemoveDecimalPoint(char* dest,char* src)
{
	short j=0;
	short i=0;
	short len = strlen(src);

	if (dest != NULL)
	{
		for( i=0,j=0 ; i < len ; i++)
		{
			if((src[i] == '.') || (src[i] == 0x20))
			{
				continue;
			}//if
			dest[j] = src[i];
			j++;
		}//for
		dest[j]='\0';
	}
	else
	{
		while (src[i] != '.' && src[i] != '\0')
		{
			i++;
		}

		if (src[i] == '\0')
			return;

		while (src[i] != '\0')
		{

			src[i] =src[i+1];
			i++;
		}
		src[i] ='\0';
	}

}//RemoveDecimalPoint

} /* namespace utility */
