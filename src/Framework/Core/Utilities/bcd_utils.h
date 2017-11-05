/**
 * @file
 * @brief Utility functions for working with PBCD-encoded data
 */

#ifndef BCD_UTILS_H_
#define BCD_UTILS_H_

#include <stddef.h>
#include <string>

extern "C"
{
#include <stdint.h>
}
namespace utility
{

enum
{
    stConversionFailed
};

namespace bcd
{

/**
 * @brief Gets  current time in the format HHMMSS
 * @param[out]  buf buffer which time will be written to
 * @param[in]   bufLen length of a buffer
 * @return bool outcome
 */
bool get_time(unsigned char *buf, size_t bufLen);

/**
 * @brief Gets  current date in the format YYMMDD
 * @param[out]  buf buffer which date will be written to
 * @param[in]   bufLen length of a buffer
 * @return      outcome
 */
bool get_date(unsigned char *buf, size_t bufLen);

/**
 * @brief Convert double to char byte buffer. Ex.: int 100.13 exp. 2 => char 0x27, 0x1D
 * @param[in]    value                  value to convert
 * @param[in]    buffer                 buffer
 * @param[in]    bufferLe               buffer's length
 * @param[in]    exponent               exponent (number of digits after decimal point)
 * @return       bool                   outcome
 */
bool double_to_bytes(double value, unsigned char* buffer, size_t bufferLen, uint8_t exponent);

/**
 * @brief Convert double to BCD.
 * @param[in]    value                  value to convert
 * @param[in]    bufferLength           BCD buffer's length
 * @param[out]   buffer                 BCD buffer that will hold the converted value
 * @param[in]    exponent               exponent (number of digits after decimal point)
 * return        bool                   outcome
 */
bool double_to_bcd(double value, unsigned char* buffer, size_t bufferLength, uint8_t exponent);

/**
 * @brief Convert BCD to int.
 * @param[in]    buffer                 BCD buffer
 * @param[in]    bufferLength           BCD buffer's length
 * @param[out]   value                  converted value
 * @param[in]    isPadded               whether the BCD data is 0xF-padded on the right side
 * @return       bool                   outcome
 */
bool bcd_to_int(const unsigned char* buffer, size_t bufferLength, uint64_t &value, bool isPadded = false);

/**
 * @brief Convert BCD to int.
 * @tparam T type of characters in source array
 * @tparam L size of the array
 * @param[in]    buffer                 BCD buffer -- an array
 * @param[out]   value                  converted value
 * @param[in]    isPadded               whether the BCD data is 0xF-padded on the right side
 * @return       bool                   outcome
 */
template<class T, size_t L>
bool bcd_to_int(const T(&buffer)[L], uint64_t &value, bool isPadded = false)
{
    return bcd_to_int(buffer, L, value, isPadded);
}

/**
 * @brief Convert int to BCD.
 * @param[in]    value                  value to convert
 * @param[in]    bufferLength           BCD buffer's length
 * @param[out]   buffer                 BCD buffer that will hold the converted value
 * return        bool                   outcome
 */
bool int_to_bcd(uint64_t value, std::string & buffer, size_t bufferLength);

/**
 * @brief Convert int to BCD.
 * @param[in]    value                  value to convert
 * @param[in]    bufferLength           BCD buffer's length
 * @param[out]   buffer                 BCD buffer that will hold the converted value
 * return        bool                   outcome
 */
bool int_to_bcd(uint64_t value, unsigned char* buffer, size_t bufferLength);

/**
 * @brief Convert BCD-encoded number to string, with floating point.
 * @param[in]    buffer                 address of BCD value
 * @param[in]    bufferLength           BCD buffer's length
 * @param[out]   value                  resulting value in a formatted string form
 * @param[in]    precision              exponent (number of digits after decimal point)
 * @param[in]    isPadded               whether the BCD value is padded with 0xF nibbles on the right
 * @return       bool                   outcome (@c true for success, @c false for error)
 * @details
 * This method is equivalent to the following call chain:
 * -# bcd_to_int()
 * -# int_to_decimal_string()
 *
 *
 */
bool bcd_to_decimal_string(const unsigned char* buffer, size_t bufferLength, std::string &value, uint8_t precision = 0,
                           bool isPadded = false);

/**
 * @brief Convert BCD-encoded number to string, with floating point.
 * @tparam T type of characters in source array
 * @tparam L size of the array
 * @param[in]    buffer                 address of BCD value
 * @param[out]   value                  resulting value in a formatted string form
 * @param[in]    precision              exponent (number of digits after decimal point)
 * @param[in]    isPadded               whether the BCD value is padded with 0xF nibbles on the right
 * @return       bool                   outcome (@c true for success, @c false for error)
 */
template<class T, size_t L>
bool bcd_to_decimal_string(const T(&buffer)[L], std::string &value, uint8_t precision = 0, bool isPadded = false)
{
    return bcd_to_decimal_string(buffer, L, value, precision, isPadded);
}

/**
 * @brief[in]   Convert integer amount to string with precision (exponent)
 * @param[in]   value        the integer encoded decimal value ignoring precision, i.e. for 1.23, value would be 123 (precision is 2)
 * @param[in]   precision    number of digits after decimal point, as specified for the currency
 * @param[out]  dec_string  string with appropriately formatted number
 * @return      bool         outcome
 */
bool int_to_decimal_string(uint64_t value, std::string &decString, uint8_t precision = 0);

/**
 * @brief Get length of integer value.
 * @param[in]    value                  value to get length of
 * @return       size_t                 length of a value
 */
size_t get_int_length(uint64_t value);
size_t get_int_length(uint64_t value, size_t base);
/**
 * @brief Convert BCD to double.
 * @param[in]    buffer                 BCD buffer with value to convert
 * @param[in]    bufferLength           length of the buffer
 * @param[in]    precision
 * @param[out]   double                 converted value
 * @return       bool                   outcome
 */
bool bcd_to_double(const unsigned char* buffer, size_t bufferLength, double &value, uint8_t precision);

/**
 * @brief Convert a string of digits to packed BCD
 * @param[in] s source string of digits
 * @param[in] buffer address of destination BCD buffer
 * @param[in] bufferLength size of BCD buffer in bytes
 * @param[in] padding the nibble value to use as a tail padding if converted value is shorter than the target buffer
 * @raturn @c true if conversion succeeds, @c false otherwise.
 */
bool string_to_bcd(const std::string& s, unsigned char* buffer, size_t bufferLength, unsigned char padding = 0x0f);

/**
 * @brief Convert a string of digits to packed BCD
 * @param[in] s source string of digits
 * @param[in] buffer destination string of BCD values
 * @param[in] bufferLength size of BCD buffer in bytes
 * @param[in] padding the nibble value to use as a tail padding if converted value is shorter than the target buffer
 * @raturn @c true if conversion succeeds, @c false otherwise.
 */
bool string_to_bcd(const std::string& s, std::string& buffer, size_t bufferLength, unsigned char padding = 0x0f);

/**
 * @brief Convert a string of digits to packed BCD
 * @tparam T type of characters in target array
 * @tparam L size of the array
 * @param[in] s source string of digits
 * @param[in] buffer destination BCD buffer
 * @param[in] padding the nibble value to use as a tail padding if converted value is shorter than the target buffer
 * @raturn @c true if conversion succeeds, @c false otherwise.
 */
template<class T, size_t L>
bool string_to_bcd(const std::string& s, T(&buffer)[L], unsigned char padding = 0x0f)
{
    return string_to_bcd(s, buffer, L, padding);
}

/**
 * @brief Convert a ascii buffer of digits to packed HEX buffer
 * @param[in] source ascii buffer of digits
 * @param[in] buffer address of destination HEX buffer
 * @raturn @c true if conversion succeeds, @c false otherwise.
 */
bool ascii_to_hex_buffer(const std::string & src, std::string & dest);

/**
 * @brief Convert a ascii buffer of digits to packed HEX buffer
 * @param[in] source ascii buffer of digits
 * @param[in] buffer address of destination HEX buffer
 * @param[in] bufferLength size of bytes written in HEX buffer in bytes
 * @raturn @c true if conversion succeeds, @c false otherwise.
 */
bool ascii_to_hex_buffer(unsigned char * str, unsigned char* output, int* len);


/**
 * @brief Convert a packed BCD value to a string of digits
 * @param[in] buffer address of BCD buffer
 * @param[in] bufferLength size of BCD buffer in bytes
 * @param[out] value variable that receives the converted value, up to the first nibble that failed to convert
 * @param[in] padding if > 9, nibble value that signals the end of the BCD value, otherwise ignored
 * @param[in] ignore1stNibble whether to ignore 1st nibble of the 1st input BCD byte
 * @return @c true if succeeded, @c false if failed
 */
bool bcd_to_string(const uint8_t* buffer, size_t bufferLength, std::string& value, uint8_t padding = 0,
                   bool ignore1stNibble = false);

/**
 * @brief Convert a packed BCD value to a string of digits
 * @tparam T type of characters in source array
 * @tparam L size of the array
 * @param[in] buffer BCD buffer
 * @param[out] value variable that receives the converted value, up to the first nibble that failed to convert
 * @param[in] padding if > 9, nibble value that signals the end of the BCD value, otherwise ignored
 * @param[in] ignore1stNibble whether to ignore 1st nibble of the 1st input BCD byte
 * @return @c true if succeeded, @c false if failed
 */
template<class T, size_t L>
bool bcd_to_string(const T(&buffer)[L], std::string& value, uint8_t padding = 0, bool ignore1stNibble = false)
{
    return bcd_to_string(buffer, L, value, padding, ignore1stNibble);
}

/**
 * @brief Convert an ascii character to hex ('A' ==> 0x0A)
 * @param[in] ascii ascii value
 * @parma[out] value converted value
 * return @c true if succeeded, @c false if failed
 */
bool ascii_to_hex(const char ascii, unsigned char & value);
bool int_to_bytes(uint64_t value, unsigned char* buffer, size_t bufferLength);
bool int_to_bytes(uint64_t value, std::string & buffer, size_t bufferLength);

bool hex_to_int(std::string buffer, uint64_t &value);
bool hex_to_int(const unsigned char* buffer, size_t bufferLength, uint64_t &value);

bool is_odd(uint64_t number);
}
}

#endif /* BCD_UTILS_H_ */
