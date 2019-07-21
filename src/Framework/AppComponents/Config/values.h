/**
 * @file
 * @brief Declaration of default config values
 */

#ifndef VALUES_H_
#define VALUES_H_

namespace config {

// config value constants

// host emulation modes
static const int KEY_VALUE_PROG_SET_HOST_MODE_AUTO = 0;
static const int KEY_VALUE_PROG_SET_HOST_MODE_MANUAL = 1;
static const int KEY_DEFAULT_PROG_SET_HOST_MODE = 1;
static const int KEY_DEFAULT_PROG_SET_HOST_ANSWER = 0;

// Corresponds to LOGAPI_TRACE
static const int KEY_DEFAULT_LOG_LEVEL = 4;

// terminal types
static const int KEY_VALUE_TERM_TYPE_BANK_ATTENDED_ONL_ONLY = 0;
static const int KEY_VALUE_TERM_TYPE_ATTENDED_ONLINE_ONLY = 1;
static const int KEY_VALUE_TERM_TYPE_ATTENDED_ONLINE_OFFLINE = 2;
static const int KEY_VALUE_TERM_TYPE_UNATTENDED_ONLINE_ONLY = 3;
static const int KEY_VALUE_TERM_TYPE_UNATTENDED_ONLINE_OFFLINE = 4;
static const int KEY_DEFAULT_TERM_TYPE = 0;

//terminal capabilities
static const bool KEY_DEFAULT_CAP_OFFLINE_PIN = false;
static const bool KEY_DEFAULT_CAP_ONLINE_PIN = false;
static const bool KEY_DEFAULT_CAP_SIGNATURE = false;
static const bool KEY_DEFAULT_CAP_NO_CVM = false;

//techs
static const bool KEY_DEFAULT_VALUE_TECH_SUPPORT_MSR = true;
static const bool KEY_DEFAULT_VALUE_TECH_SUPPORT_CT = true;
static const bool KEY_DEFAULT_VALUE_TECH_SUPPORT_CTLS = false;

static const bool KEY_DEFAULT_VALUE_RECEIPT_PRINT = true;

// country code
static const int KEY_DEFAULT_COUNTRY_CODE = 250;

static const bool KEY_DEFAULT_SIGNATURE = false;
static const bool KEY_DEFAULT_TRACK2_DATA = true;

// currency code
static const int KEY_DEFAULT_CURRENCY_CODE = 818;

// screensaver timeout
static const int KEY_DEFAULT_SCREENSAVER_TIMEOUT = 2 * 60 * 1000;

// print debug info
static const bool KEY_DEFAULT_PRINT_DEBUG_INFO = false;

static const bool KEY_DEFAULT_SHOWCASE = false;
static const bool KEY_DEFAULT_SCREEN_SAVER = true;

static const int KEY_VALUE_SKIN_01 = 0;
static const int KEY_VALUE_SKIN_02 = 1;

}

#endif /* VALUES_H_ */
