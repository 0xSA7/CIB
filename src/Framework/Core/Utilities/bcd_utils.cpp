/**
 * @file
 * @brief Utility functions for working with PBCD-encoded data
 */

#include "bcd_utils.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>
#include <limits>

#include <stdexcept>

namespace utility
{

namespace bcd
{

bool bcd_to_decimal_string(const unsigned char* buffer, size_t bufferLength, std::string &value, uint8_t precision,
                           bool isPadded)
{
    //	TODO use currently activated locale
    uint64_t int_val = 0;
    if (!bcd_to_int(buffer, bufferLength, int_val, isPadded))
        return false;
    return int_to_decimal_string(int_val, value, precision);
}

bool int_to_decimal_string(uint64_t value, std::string &decString, uint8_t precision)
{
    //snprintf() is used due to the fact, that in the case of Verix platform
    //there is a mixup of STL implementations from both armcc toolchain and VRXSDK
    double decimal_val = double(value) / ::pow(10.0, (int) precision);
    //~len(2^64)
    char buf[21];
    //~len(2^8)
    char buf_fmt[4];
    snprintf(buf_fmt, sizeof(buf_fmt), "%d", precision);
    std::string fmt = std::string("%." + std::string(buf_fmt) + "f");
    snprintf(buf, sizeof(buf), fmt.c_str(), decimal_val);
    decString = std::string(buf);
    return true;
}

size_t get_int_length(uint64_t value)
{
    size_t len = 0;
    if (value == 0)
        len++;

    while (value > 0)
    {
        value /= 10;
        len++;
    }
    return len;
}

size_t get_int_length(uint64_t value, size_t base)
{
    size_t len = 0;
    if (value == 0)
        len++;

    while (value > 0)
    {
        value /= base;
        len++;
    }
    return len;
}


bool get_time(unsigned char *buf, size_t bufLen)
{
    if (bufLen < 3)
        return false;
    time_t t = time(0);
    struct tm *_tm = ::localtime(&t);
    if (_tm)
    {
        int_to_bcd(_tm->tm_hour, buf, 1);
        int_to_bcd(_tm->tm_min, buf + 1, 1);
        int_to_bcd(_tm->tm_sec, buf + 2, 1);
    }
    return true;
}

bool get_date(unsigned char *buf, size_t bufLen)
{
    if (bufLen < 3)
        return false;
    time_t t = time(0);
    struct tm *_tm = ::localtime(&t);
    if (_tm)
    {
        int_to_bcd(_tm->tm_year % 100, buf, 1);
        // tm_mon is 0-11, thus + 1
        int_to_bcd(_tm->tm_mon + 1, buf + 1, 1);
        int_to_bcd(_tm->tm_mday, buf + 2, 1);
    }
    return true;
}

bool double_to_bytes(double value, unsigned char* buffer, size_t bufferLen, uint8_t exponent)
{
    double exp = ::pow(10.0, (int)exponent);

    // Verify max() values of uint64_t as later value is converted to uint64_t
    if (value > std::numeric_limits<uint64_t>::max() / exp)
        return false;

    value *= exp;
    memset(buffer, 0, bufferLen);

    uint64_t int_val = (uint64_t)value;

    while (int_val > 0)
    {
        if(bufferLen == 0)
            return false;
        bufferLen--;
        buffer[bufferLen] = int_val & 0xff;
        int_val = int_val >> 8;
    }
    return true;
}

bool double_to_bcd(double value, unsigned char* buffer, size_t bufferLength, uint8_t exponent)
{
    double exp = ::pow(10.0, (int)exponent);

    // Verify max() values of uint64_t as later value is converted to uint64_t
    if (value > std::numeric_limits<uint64_t>::max() / exp)
        return false;

    value *= exp;

    return int_to_bcd((uint64_t)value, buffer, bufferLength);
}

bool int_to_bcd(uint64_t value, std::string & buffer, size_t bufferLength)
{
    unsigned int length = get_int_length(value);
    //  If the length of a value is an odd number, length is incremented by one
    //  so loop executes as many times as for even-length numbers.
    //  This is because value is packed by two digits every iteration.
    //  Basically, 1,2,3,4... turns into 01,02,03,04.
    //  E.g. in the both cases of values "03" and "12" loop iterates exactly one time.
    length += length % 2;
    if (length / 2 > bufferLength)
    {
        bufferLength = length / 2;
    }

    //  Fill the buffer with '0' first.
    buffer.clear();
    buffer.append(bufferLength, 0);
    //  Then convert the value.
    for (unsigned int i = 0; i < length / 2; i++)
    {
        (buffer[bufferLength - 1 - i]) = value % 10 | (((value / 10) % 10) << 4);
        value /= 100;
    }
    return true;
}

bool int_to_bcd(uint64_t value, unsigned char* buffer, size_t bufferLength)
{
    unsigned int length = get_int_length(value);
    //  If the length of a value is an odd number, length is incremented by one
    //  so loop executes as many times as for even-length numbers.
    //  This is because value is packed by two digits every iteration.
    //  Basically, 1,2,3,4... turns into 01,02,03,04.
    //  E.g. in the both cases of values "03" and "12" loop iterates exactly one time.
    length += length % 2;
    if (length / 2 > bufferLength)
        return false;

    //	Fill the buffer with '0' first.
    memset(buffer, 0, bufferLength);

    //	Then convert the value.
    for (unsigned int i = 0; i < length / 2; i++)
    {
        (buffer[bufferLength - 1 - i]) = value % 10 | (((value / 10) % 10) << 4);
        value /= 100;
    }
    return true;
}

bool bcd_to_int(const unsigned char* buffer, size_t bufferLength, uint64_t &value, bool isPadded)
{
    int digit = 0;
    value = 0;
    for (unsigned int i = 0; i < bufferLength; i++)
    {
        digit = (buffer[i] >> 4) & 0xF;
        if (digit > 9)
        {
            if ((digit == 0xF) && isPadded)
                break;
            else
                return false;
        }

        value *= 10;
        value += digit;

        digit = buffer[i] & 0xF;
        if (digit > 9)
        {
            if ((digit == 0xF) && isPadded)
                break;
            else
                return false;
        }

        value *= 10;
        value += digit;
    }
    return true;
}

bool bcd_to_double(const unsigned char* buffer, size_t bufferLength, double &value, uint8_t precision)
{
    uint64_t not_precised = 0;
    if (!bcd_to_int(buffer, bufferLength, not_precised))
        return false;
    value = double(not_precised / pow((float) 10, precision));
    return true;
}

bool string_to_bcd(const std::string& s, std::string& buffer, size_t bufferLength, unsigned char padding)
{
    const unsigned char single_padding = (padding & 0x0F);
    const int double_padding = (((int) single_padding) << 4) | ((int) single_padding);

    size_t nibble_idx = 0;
    size_t byte_idx = 0;

    for (std::string::const_iterator it = s.begin(); it != s.end(); it++, nibble_idx++)
    {
        char c = *it;

        unsigned char nibble = (unsigned char) (c - '0');
        if ((nibble_idx % 2) == 0)
            buffer.append(1, (nibble << 4) | single_padding);
        else
        {
            buffer[byte_idx] = (buffer[byte_idx] & 0xF0) | nibble;
            byte_idx++;
        }
    }

    if (buffer.length() < bufferLength)
    {
        buffer.append( (bufferLength - buffer.length()), double_padding);
    }

    return true;
}

bool string_to_bcd(const std::string& s, unsigned char* buffer, size_t bufferLength, unsigned char padding)
{
    const size_t total_nibbles = bufferLength * 2;
    const size_t input_digits = s.length();

    if (input_digits > total_nibbles)
        return false;    // buffer overflow

    const unsigned char single_padding = (padding & 0x0F);
    const int double_padding = (((int) single_padding) << 4) | ((int) single_padding);

    memset(buffer, double_padding, bufferLength);

    size_t nibble_idx = 0;
    size_t byte_idx = 0;

    for (std::string::const_iterator it = s.begin(); it != s.end(); it++, nibble_idx++)
    {
        char c = *it;

        unsigned char nibble = (unsigned char) (c - '0');
        if ((nibble_idx % 2) == 0)
            buffer[byte_idx] = (nibble << 4) | single_padding;
        else
        {
            buffer[byte_idx] = (buffer[byte_idx] & 0xF0) | nibble;
            byte_idx++;
        }
    }

    return true;
}

bool bcd_to_string(const uint8_t* buffer, size_t bufferLength, std::string& value, uint8_t padding,
                   bool ignore1stNibble)
{
    value.clear();
    int digit = 0;

    for (unsigned int i = 0; i < bufferLength; i++)
    {
        if ((i > 0) || !ignore1stNibble)
        {
            digit = (buffer[i] >> 4) & 0xF;
            if (digit > 9)
            {
                if ((padding > 9) && (digit == padding))
                    break;
                else
                    return false;
            }

            value += char(digit + '0');
        }

        digit = buffer[i] & 0xF;
        if (digit > 9)
        {
            if ((padding > 9) && (digit == padding))
                break;
            else
                return false;
        }

        value += char(digit + '0');
    }
    return true;
}

bool ascii_to_hex(const char ascii, unsigned char & value)
{
    char result = ascii;

    if(ascii >= 'a' && ascii <= 'f')
    {
        result -= ('a' - 10);
    }
    else if(ascii >= 'A' && ascii <= 'F')
    {
        result -= ('A' - 10);
    }
    else if(ascii >= '0' && ascii <= '9')
    {
        result -= '0';
    }
    else
    {
        return false;
    }

    value = result;
    return true;
}

bool ascii_to_hex_buffer(const std::string & str, std::string & output)
{
    size_t srcLen = str.length();

    for(size_t i =0 ;i < srcLen; i++)
    {
        const char ascii = str[i];
        unsigned char value = 0x00;

        if (!ascii_to_hex(ascii, value))
        {
            return false;
        }

        if(i%2 == 0)
        {
            output.append(1, value << 4);
        }
        else
        {
            output[i/2] |= value;
        }
    }
    return true;
}

bool ascii_to_hex_buffer(unsigned char * str, unsigned char* output, int* len)
{
    unsigned char ascii, result;
    unsigned char* value;
    result = ascii = *len = 0;

    if((str == NULL)||(output == NULL))
    	return false;
    for(unsigned int i =0 ;i <strlen((char*)str); i++)
    {
        result = ascii = str[i];
        value = &output[i/2];

        if(ascii >= 'a' && ascii <= 'f')
            result -= ('a' - 10);
        else if(ascii >= 'A' && ascii <= 'F')
            result -= ('A' - 10);
        else if(ascii >= '0' && ascii <= '9')
            result -= '0';
        else
        	return false;

        if(i%2 == 0)
        {
            *value= result<<4;
            *len+=1;
        }
        else
            *value|= result;
    }
    return true;
}

bool int_to_bytes(uint64_t value, unsigned char* buffer, size_t bufferLength)
{
    unsigned int length = get_int_length(value, 16);
    //  If the length of a value is an odd number, length is incremented by one
    //  so loop executes as many times as for even-length numbers.
    //  This is because value is packed by two digits every iteration.
    //  Basically, 1,2,3,4... turns into 01,02,03,04.
    //  E.g. in the both cases of values "03" and "12" loop iterates exactly one time.
    length += length % 2;
    if (length / 2 > bufferLength)
        return false;

    //  Fill the buffer with '0' first.
    memset(buffer, 0, bufferLength);

    //  Then convert the value.
    for (unsigned int i = 0; i < length / 2; i++)
    {
        (buffer[bufferLength - 1 - i]) = value % 16 | (((value / 16) % 16) << 4);
        value /= 256;
    }
    return true;
}

bool int_to_bytes(uint64_t value, std::string & buffer, size_t bufferLength)
{
    unsigned int length = get_int_length(value, 16);
    //  If the length of a value is an odd number, length is incremented by one
    //  so loop executes as many times as for even-length numbers.
    //  This is because value is packed by two digits every iteration.
    //  Basically, 1,2,3,4... turns into 01,02,03,04.
    //  E.g. in the both cases of values "03" and "12" loop iterates exactly one time.
    length += length % 2;
    if (length/2 > bufferLength)
    {
        return false;
    }

    //  Fill the buffer with '0' first.
    buffer.assign(bufferLength, 0);

    //  Then convert the value.
    for (unsigned int i = 0; i < length / 2; i++)
    {
        (buffer[bufferLength - 1 - i]) = value % 16 | (((value / 16) % 16) << 4);
        value /= 256;
    }
    return true;
}

bool hex_to_int(std::string buffer, uint64_t &value)
{
    int digit = 0;
    value = 0;
    for (unsigned int i = 0; i < buffer.length(); i++)
    {
        digit = (buffer[i] >> 4) & 0xF;

        value *= 16;
        value += digit;

        digit = buffer[i] & 0xF;

        value *= 16;
        value += digit;
    }
    return true;

}

bool hex_to_int(const unsigned char* buffer, size_t bufferLength, uint64_t &value)
{
    int digit = 0;
    value = 0;
    for (unsigned int i = 0; i < bufferLength; i++)
    {
        digit = (buffer[i] >> 4) & 0xF;

        value *= 16;
        value += digit;

        digit = buffer[i] & 0xF;

        value *= 16;
        value += digit;
    }
    return true;
}

bool is_odd(uint64_t number)
{
	if(number & 1)
		return true;
	return false;
}

}
}
