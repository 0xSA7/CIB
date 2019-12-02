/*
 * Amount.h
 *
 *  Created on: Oct 6, 2014
 *      Author: kasin1
 */

#ifndef AMOUNT_HELPER_H_
#define AMOUNT_HELPER_H_
#include <string>
#include "AmountError.h"

#define MAX_AMOUNT 999999999999L
#define MIN_AMOUNT 0L
namespace common
{
class Amount
{
public:
    typedef enum _AmountFormat
    {
        PREFIX_NONE = 0,
        PREFIX_CURR_SYMBOL,
        PREFIX_CURR_SYMBOL_AND_SPACE
    }AmountFormat;

private:
    static std::string s_currSymbol; // "$"
    static int s_currExponent;
    std::string m_value;
    std::string m_symbol;
    unsigned int m_exponent;
public:
    Amount();
    Amount(unsigned long long value);
    Amount(long long value);
    Amount(long value);
    Amount(std::string value);
    Amount(unsigned long long value, std::string currencySymbol, int exponent);
    Amount(long long value, std::string currencySymbol, int exponent);
    Amount(long value, std::string currencySymbol, int exponent);
    Amount(std::string value, std::string currencySymbol, int exponent);
    void init();

    virtual ~Amount() {};

    operator long () const;
    operator long long () const;
    operator unsigned long long () const;
    void operator =(const Amount & amt);
	void operator =(const long long & amt);
    Amount operator +(const Amount & amt);
    Amount operator +(const long long & amt);

    Amount operator -(const Amount & amt);
    Amount operator -(const long long & amt);

    Amount operator +=(const Amount & amt);
    Amount operator +=(const long long & amt);

    Amount operator -=(const Amount & amt);
    Amount operator -=(const long long & amt);

    bool operator > (const Amount & rhs);
    bool operator > (const long long & rhs);

    bool operator < (const Amount & rhs);
    bool operator < (const long long & rhs);


    bool operator == (const Amount & rhs);
	bool operator == (const long long & rhs);
    std::string GetFormattedValue(AmountFormat amtFormat = PREFIX_NONE) const;
    int GetValue(long long & value);
    int GetValue(unsigned long long & value);

    std::string GetSymbol() const;
    void SetSymbol(const std::string& currencySymbol);
    unsigned int GetExponent() const;
    void SetExponent(unsigned int exponent);
    std::string GetValue() const;
    void SetValue(const std::string& value);

    static void SetCurrencySymbol(std::string currSym);
    static std::string GetCurrencySymbol();

    static void SetCurrencyExponent(int currExp);
    static int  GetCurrencyExponent();

};

} /* namespace common */
#endif /* AMOUNT_HELPER_H_ */
