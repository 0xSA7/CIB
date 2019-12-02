/*
 * Amount.cpp
 *
 *  Created on: Oct 6, 2014
 *      Author: kasin1
 */
#include <iostream>
#include <string>
#include <sstream>
#include <iomanip>
#include <math.h>
#include <limits>
#include <log/liblog.h>

#include "Framework\Core\Utilities\string_utils.h"
#include "AppException.h"
#include "Amount.h"
#include "Framework\AppComponents\Config\IConfigProvider.h"
#include "Framework\AppComponents\AppComponents.h"
#include "Framework\AppComponents\Config\keys_config.h"
namespace common
{

std::string Amount::s_currSymbol = "LE";
int Amount::s_currExponent = 2;

Amount::Amount()
{
	init();
    this->m_value = "0";
    this->m_symbol = s_currSymbol;
    this->m_exponent = s_currExponent;
}

Amount::Amount(unsigned long long value)
{
	init();
    this->m_value = utility::ulltostr(value);
    this->m_symbol = s_currSymbol;
    this->m_exponent = s_currExponent;
    DBGF_TRACE("Amount ULL [%s]", this->m_value.c_str());
}

Amount::Amount(long long value)
{
	init();
    this->m_value = utility::lltostr(value);
    this->m_symbol = s_currSymbol;
    this->m_exponent = s_currExponent;
    DBGF_TRACE("Amount UL [%s]", this->m_value.c_str());
}

Amount::Amount(long value)
{
	init();
    std::stringstream stream;
    stream << value;
    this->m_value = stream.str();
    this->m_symbol = s_currSymbol;
    this->m_exponent = s_currExponent;
}

Amount::Amount(std::string value)
{
	init();
    this->m_value = value;
    this->m_symbol = s_currSymbol;
    this->m_exponent = s_currExponent;
}

Amount::Amount(unsigned long long value, std::string currencySymbol, int exponent)
{
    this->m_value = utility::ulltostr(value);
    this->m_symbol = currencySymbol;
    this->m_exponent = exponent;
    DBGF_TRACE("Amount ULL [%s]", this->m_value.c_str());
}

Amount::Amount(long long value, std::string currencySymbol, int exponent)
{
    this->m_value = utility::lltostr(value);
    this->m_symbol = currencySymbol;
    this->m_exponent = exponent;
    DBGF_TRACE("Amount UL [%s]", this->m_value.c_str());
}

Amount::Amount(long value, std::string currencySymbol, int exponent)
{
    std::stringstream stream;
    stream << value;
    this->m_value = stream.str();
    this->m_symbol = currencySymbol;
    this->m_exponent = exponent;
}

Amount::Amount(std::string value, std::string currencySymbol, int exponent)
{
    this->m_value = value;
    this->m_symbol = currencySymbol;
    this->m_exponent = exponent;
}


void Amount::init(){
	std::string value="";
	int decimal=0;
	if(AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_CURRENCY_NAME), value)){
		if(value != "NA"){
			s_currSymbol = value;
		}
	}
	if(AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_CURRENCY_DECIMALS), decimal)){
		if(decimal != 0){
			s_currExponent = decimal;
		}
	}
}
Amount::operator long() const
{
    long amtVal = 0L;
    std::stringstream stream;
    stream.str(m_value);
    stream >> amtVal;
    return amtVal;
}

Amount::operator long long() const
{
    long long amtVal = 0;
    utility::strtoll((const char *)this->m_value.c_str(), amtVal, 10);
    return amtVal;
}

Amount::operator unsigned long long() const
{
    unsigned long long amtVal = 0;
    utility::strtoull((const char *)this->m_value.c_str(), &amtVal, 10);
    return amtVal;
}

void Amount::operator =(const Amount & amt)
{
    this->m_value = amt.m_value;
    this->m_symbol = amt.m_symbol;
    this->m_exponent = amt.m_exponent;
}

void Amount::operator =(const long long & amt)
{
	this->m_value = utility::ulltostr(amt);
}

Amount Amount::operator +(const Amount & amt)
{
    // TODO[kasi] : Instead of long long, operation should depend on string
    long long x = 0, y = 0, z = 0;
    unsigned int exp = 0;
    exp = this->GetExponent() < amt.GetExponent() ? amt.GetExponent() : this->GetExponent();

    x = *this;
    y = amt;

    x *= ((exp == this->GetExponent()) ? 1 : (long long )::pow(10.0, (int)(exp - this->GetExponent())));
    y *= ((exp == amt.GetExponent()) ? 1 : (long long )::pow(10.0, (int)(exp - amt.GetExponent())));
    z = x + y;

    Amount result(z, this->m_symbol, exp);
    return result;
}

Amount Amount::operator +(const long long & y)
{
    // TODO[kasi] : Instead of long long, operation should depend on string
    long long x = 0, z = 0;

    x = *this;
    z = x + y;

    Amount result(z, this->m_symbol, this->GetExponent());
    return result;
}

Amount Amount::operator -(const Amount & amt)
{
    // TODO[kasi] : Instead of long long, operation should depend on string
    long long x = 0, y = 0, z = 0;
    unsigned int exp = 0;
    exp = this->GetExponent() < amt.GetExponent() ? amt.GetExponent() : this->GetExponent();

    x = *this;
    y = amt;

    x *= ((exp == this->GetExponent()) ? 1 : (long long )::pow(10.0, (int)(exp - this->GetExponent())));
    y *= ((exp == amt.GetExponent()) ? 1 : (long long )::pow(10.0, (int)(exp - amt.GetExponent())));
    z = x - y;

    Amount result(z, this->m_symbol, exp);
    return result;
}

Amount Amount::operator -(const long long & y)
{
    // TODO[kasi] : Instead of long long, operation should depend on string
    long long x = 0, z = 0;

    x = *this;
    z = x - y;

    Amount result(z, this->m_symbol, this->GetExponent());
    return result;
}

Amount Amount::operator +=(const Amount & amt)
{
    // TODO[kasi] : Instead of long long, operation should depend on string
    long long x = 0, y = 0, z = 0;
    unsigned int exp = 0;
    exp = this->GetExponent() < amt.GetExponent() ? amt.GetExponent() : this->GetExponent();

    x = *this;
    y = amt;

    x *= ((exp == this->GetExponent()) ? 1 : (long long )::pow(10.0, (int)(exp - this->GetExponent())));
    y *= ((exp == amt.GetExponent()) ? 1 : (long long )::pow(10.0, (int)(exp - amt.GetExponent())));
    z = x + y;

    this->m_value = utility::lltostr(z);
    this->m_exponent = exp;
    return *this;
}

Amount Amount::operator +=(const long long & y)
{
    // TODO[kasi] : Instead of long long, operation should depend on string
    long long x = 0, z = 0;

    x = *this;
    z = x + y;

    this->m_value = utility::lltostr(z);

    return *this;
}

Amount Amount::operator -=(const Amount & amt)
{
    // TODO[kasi] : Instead of long long, operation should depend on string
    long long x = 0, y = 0, z = 0;
    unsigned int exp = 0;
    exp = this->GetExponent() < amt.GetExponent() ? amt.GetExponent() : this->GetExponent();

    x = *this;
    y = amt;

    x *= ((exp == this->GetExponent()) ? 1 : (long long )::pow(10.0, (int)(exp - this->GetExponent())));
    y *= ((exp == amt.GetExponent()) ? 1 : (long long )::pow(10.0, (int)(exp - amt.GetExponent())));
    z = x - y;

    this->m_value = utility::lltostr(z);
    this->m_exponent = exp;
    return *this;
}

Amount Amount::operator -=(const long long & y)
{
    // TODO[kasi] : Instead of long long, operation should depend on string
    long long x = 0, z = 0;

    x = *this;
    z = x - y;

    this->m_value = utility::lltostr(z);
    return *this;
}

bool Amount::operator > (const Amount & rhs)
{
    long long lhsValue = *this;
    long long rhsValue = rhs;

    return (lhsValue > rhsValue) ? true : false;
}

bool Amount::operator <(const Amount & rhs)
{
    long long lhsValue = *this;
    long long rhsValue = rhs;

    return (lhsValue < rhsValue) ? true : false;
}

bool Amount::operator > (const long long & rhsValue)
{
    long long lhsValue = *this;

    return (lhsValue > rhsValue) ? true : false;
}

bool Amount::operator <(const long long & rhsValue)
{
    long long lhsValue = *this;

    return (lhsValue < rhsValue) ? true : false;
}

bool Amount::operator ==(const Amount & rhs)
{
    long long lhsValue = *this;
    long long rhsValue = rhs;

    return (lhsValue == rhsValue) ? true : false;
}

bool Amount::operator ==(const long long & rhsValue)
{
    long long lhsValue = *this;

    return (lhsValue == rhsValue) ? true : false;
}

std::string Amount::GetFormattedValue(AmountFormat amtFormat) const
{
    std::stringstream stream;
    std::string amtVal = m_value;

    std::string sign = "";
    if (amtVal.at(0) == '-')
    {
    	amtVal.erase(0,1);
    	sign = "-";
    }

    if (amtVal.length() <= m_exponent)
    {
        stream << std::setfill('0') << std::setw(m_exponent + 1) << std::right << amtVal;
        amtVal = stream.str();
    }

    amtVal = sign + amtVal;
    amtVal.insert(amtVal.length() - m_exponent, 1, '.');

    switch (amtFormat)
    {
        case PREFIX_CURR_SYMBOL:
            amtVal = m_symbol + amtVal;
            break;

        case PREFIX_CURR_SYMBOL_AND_SPACE:
            amtVal = m_symbol + " "+ amtVal;
            break;

        case PREFIX_NONE:
            break;
    }
   // DBGF_TRACE("FORMATTED [%s]", amtVal.c_str());
    return amtVal;
}

int Amount::GetValue(long long & value)
{
    if (utility::strtoll((const char *)this->m_value.c_str(), value, 10) == false)
    {
        ERROR_RETURN(AMOUNT_CONVERSION_FAILED);
    }

    return AMOUNT_SUCCESS;
}

int Amount::GetValue(unsigned long long & value)
{
    if (utility::strtoull((const char *)this->m_value.c_str(), &value, 10) == false)
    {
        ERROR_RETURN(AMOUNT_CONVERSION_FAILED);
    }

    return AMOUNT_SUCCESS;
}


std::string Amount::GetSymbol() const
{
    return m_symbol;
}

void Amount::SetSymbol(const std::string& currencySymbol)
{
    this->m_symbol = currencySymbol;
}

unsigned int Amount::GetExponent() const
{
    return m_exponent;
}

void Amount::SetExponent(unsigned int exponent)
{
    this->m_exponent = exponent;
}

std::string Amount::GetValue() const
{
    return m_value;
}

void Amount::SetValue(const std::string& value)
{
    this->m_value = value;
}

void Amount::SetCurrencySymbol(std::string currSym)
{
    s_currSymbol = currSym;
}

std::string Amount::GetCurrencySymbol()
{
    return s_currSymbol;
}

void Amount::SetCurrencyExponent(int currExp)
{
    s_currExponent = currExp;
}

int Amount::GetCurrencyExponent()
{
    return s_currExponent;
}

} /* namespace common */
