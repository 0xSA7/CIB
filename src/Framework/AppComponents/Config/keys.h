/**
 * @file
 * @brief Declaration of config keys and paths
 */

#ifndef KEYS_H_
#define KEYS_H_

//#include <string>

#include "keys_config.h"
//#include "Custom/Bendigo/Config/keys_comms.h"

#if _WE_DONT_NEED_THIS
namespace config {

/**
 * @{
 * @name Config keys
 * @brief Constants for key names and paths for use with config::ConfigData
 * @warning DO NOT USE THESE CONSTANTS AS INPUT TO INITIALIZATION OF OTHER STATIC OBJECTS or BAD THINGS WILL HAPPEN
 */

// Config path separator char
extern const char* const KEY_PATH_SEP;
extern const std::string KEY_PATH_SEP_STR;

extern const char* const COMMS_NETWORK ;
extern const char* const COMMS_GPRS ;
extern const char* const COMMS_ETHERNET ;
extern const char* const COMMS_WIFI ;
extern const char* const COMMS_HOST ;
extern const char* const COMMS_STATIC_IP ;
extern const char* const CONFIG_HOST ;
extern const char* const COMMS_DIAL;
extern const char* const COMMS_DIAL_SETUP ;

// Config section short names
extern const char* const SECTION_NAME_TERM_SETTINGS;
extern const char* const SECTION_NAME_TERM_CAPS;
extern const char* const SECTION_NAME_CARD_SUPPORT;
extern const char* const SECTION_NAME_CARD_SUPPORTED_APPS;
extern const char* const SECTION_NAME_CARD_SUPPORTED_TECH;
extern const char* const SECTION_NAME_PROG_SETTINGS;
extern const char* const SECTION_NAME_VPI_SETTINGS;

// Config section full paths
extern const char* const SECTION_PATH_TERM_SETTINGS;
extern const char* const SECTION_PATH_TERM_CAPS;
extern const char* const SECTION_PATH_CARD_SUPPORT;
extern const char* const SECTION_PATH_CARD_SUPPORTED_APPS;
extern const char* const SECTION_PATH_CARD_SUPPORTED_TECH;
extern const char* const SECTION_PATH_PROG_SETTINGS;
extern const char* const SECTION_PATH_VPI_SETTINGS;
extern const char* const SECTION_PATH_COUNTRY_CURRENCY_CODE;

// Config key short names
extern const char* const KEY_NAME_TERM_TYPE;
extern const char* const KEY_NAME_CAP_OFFLINE_PIN;
extern const char* const KEY_NAME_CAP_ONLINE_PIN;
extern const char* const KEY_NAME_CAP_SIGNATURE;
extern const char* const KEY_NAME_CAP_NO_CVM;
extern const char* const KEY_NAME_COUNTRY_CODE;
extern const char* const KEY_NAME_CURRENCY_CODE;
extern const char* const KEY_NAME_HOST_MODE;
extern const char* const KEY_NAME_HOST_AUTO_ANSWER;
extern const char* const KEY_NAME_VPI_ENABLED;
extern const char* const KEY_NAME_TRANS_TYPE;
extern const char* const KEY_NAME_LANGUAGE;
extern const char* const KEY_NAME_LOG_LEVEL;
extern const char* const KEY_NAME_LOG_EMV;
extern const char* const KEY_NAME_SHOWCASE;
extern const char* const KEY_NAME_TRACK2_DATA;
extern const char* const KEY_NAME_RECEIPT_PRINT;
extern const char* const KEY_NAME_SCREENSAVER_TIMEOUT;
extern const char* const KEY_NAME_PRINT_DEBUG_INFO;

// Config key full paths
extern const char* const KEY_PATH_TERM_TYPE;
extern const char* const KEY_PATH_CAP_OFFLINE_PIN;
extern const char* const KEY_PATH_CAP_ONLINE_PIN;
extern const char* const KEY_PATH_CAP_SIGNATURE;
extern const char* const KEY_PATH_CAP_NO_CVM;
extern const char* const KEY_PATH_COUNTRY_CODE;
extern const char* const KEY_PATH_CURRENCY_CODE;
extern const char* const KEY_PATH_HOST_MODE;
extern const char* const KEY_PATH_HOST_AUTO_ANSWER;
extern const char* const KEY_PATH_LOG_LEVEL;
extern const char* const KEY_PATH_SHOWCASE;
extern const char* const KEY_PATH_LOG_EMV;
extern const char* const KEY_PATH_TRACK2_DATA;
extern const char* const KEY_PATH_VPI_ENABLED;
extern const char* const KEY_PATH_TRANS_TYPE;
extern const char* const KEY_PATH_LANGUAGE;
extern const char* const KEY_PATH_RECEIPT_PRINT;
extern const char* const KEY_PATH_SCREENSAVER_TIMEOUT;
extern const char* const KEY_PATH_PIN_BYPASS_KEY;
extern const char* const KEY_PATH_PRINT_DEBUG_INFO;
extern const char* const KEY_PATH_SCREEN_SAVER;
extern const char* const KEY_PATH_SKIN;
/**
 * @}
 */

extern const char* const CONFIG_TERMINAL;
extern const char* const CONFIG_MERCHANT;
extern const char* const CONFIG_ACQUIRER;
extern const char* const CONFIG_SPS_CONFIG;
extern const char* const CONFIG_HOST_MERCHANT_CONFIG;
extern const char* const CONFIG_ISSUER;
extern const char* const CONFIG_CARD;
extern const char* const CONFIG_EMV_TERM_CONFIG;
extern const char* const CONFIG_EMV_AID_CONFIG;
extern const char* const CONFIG_EMV_CAPK_KEYS;
extern const char* const CONFIG_SERVER_CONFIG;
extern const char* const CONFIG_EMV_SCHEME_CONFIG;
extern const char* const CONFIG_SPS_PARAMETERS;

extern const char* const CONFIG_TERMINAL_ID;
extern const char* const CONFIG_TERMINAL_MODEL;
extern const char* const CONFIG_TERMINAL_COUNTRY_CODE;
extern const char* const CONFIG_TERMINAL_CURRENCY_CODE;
extern const char* const CONFIG_TERMINAL_SW_VER;
extern const char* const CONFIG_TERMINAL_IDLE_LOGO_FILE_NAME;
extern const char* const CONFIG_TERMINAL_IDLE_DISPLAY_TXT;
extern const char* const CONFIG_TERMINAL_TERM_PWD;
extern const char* const CONFIG_TERMINAL_MERCHANT_PWD;
extern const char* const CONFIG_TERMINAL_SUPER_PWD;
extern const char* const CONFIG_TERMINAL_TIP_ADJUST_PWD;
extern const char* const CONFIG_TERMINAL_DEMO_PWD;
extern const char* const CONFIG_TERMINAL_VOID_PWD;
extern const char* const CONFIG_TERMINAL_REFUND_PWD;
extern const char* const CONFIG_TERMINAL_SETTLE_PWD;
extern const char* const CONFIG_TERMINAL_SETUP_PWD;
extern const char* const CONFIG_TERMINAL_OFFLINE_PWD;
extern const char* const CONFIG_TERMINAL_MAX_OFFLINE_TXN_COUNT;
extern const char* const CONFIG_TERMINAL_AUTO_TXN_BACK_OFF_TIME;
extern const char* const CONFIG_TERMINAL_USER_ENTRY_TIMEOUT;
extern const char* const CONFIG_TERMINAL_ERR_MSG_TIMEOUT;
extern const char* const CONFIG_TERMINAL_OOB_CONFIG_REQUIRED;
extern const char* const CONFIG_TERMINAL_TERM_BEEP_ENABLED;
extern const char* const CONFIG_TERMINAL_KBD_LOCK_ENABLED;
extern const char* const CONFIG_TERMINAL_ERR_BEEP_ENABLED;
extern const char* const CONFIG_TERMINAL_PREDIAL_ENABLED;
extern const char* const CONFIG_TERMINAL_DEMO_MODE_ENABLED;
extern const char* const CONFIG_TERMINAL_EXTENDED_PWD_ENABLED;
extern const char* const CONFIG_TERMINAL_MANUAL_ENTRY_ENABLED;
extern const char* const CONFIG_TERMINAL_CTLS_ENABLED;
extern const char* const CONFIG_TERMINAL_EMV_ENABLED;
extern const char* const CONFIG_TERMINAL_PURCHASE_ENABLED;
extern const char* const CONFIG_TERMINAL_CASHOUT_ENABLED;
extern const char* const CONFIG_TERMINAL_REFUND_ENABLED;
extern const char* const CONFIG_TERMINAL_VOID_ENABLED;
extern const char* const CONFIG_TERMINAL_TIP_ADJ_ENABLED;
extern const char* const CONFIG_TERMINAL_TIP_AT_TABLE_ENABLED;
extern const char* const CONFIG_TERMINAL_UMT_OFFSET_ACTION;
extern const char* const CONFIG_TERMINAL_UMT_OFFSET_IN_MINUTES;
extern const char* const CONFIG_TERMINAL_ENCRYPTION_ENABLED;
extern const char* const CONFIG_TERMINAL_AUTO_SETTLE_TIME;
extern const char* const CONFIG_TERMINAL_CONF_CHECK_TIME;
extern const char* const CONFIG_TERMINAL_CURRENCY_SIGN;
extern const char* const CONFIG_TERMINAL_CURRENCY_NAME;
extern const char* const CONFIG_TERMINAL_CURRENCY_DECIMALS;
extern const char* const CONFIG_TERMINAL_PRIVACY_LEVEL;
extern const char* const CONFIG_TERMINAL_BAUD_RATE;
extern const char* const CONFIG_TERMINAL_SIGNATURE_CHECK_TIMEOUT;
extern const char* const CONFIG_TERMINAL_DATE_FORMAT;
extern const char* const CONFIG_TERMINAL_ZERO_SETTLEMENT_ENABLED;
extern const char* const CONFIG_TERMINAL_ENABLE_SETTLEMENT;
extern const char* const CONFIG_TERMINAL_MAX_PIN_SIZE;
extern const char* const CONFIG_TERMINAL_MIN_PIN_SIZE;
extern const char* const CONFIG_TERMINAL_PIN_ENTRY_TIMEOUT;
extern const char* const CONFIG_TERMINAL_TRANSACTION_TIMEOUT;
extern const char* const CONFIG_TERMINAL_TRICKLE_FEED;
extern const char* const CONFIG_TERMINAL_TERMINAL_MESSAGE;
extern const char* const CONFIG_TERMINAL_TERMINAL_MESSAGE_ACTION;
extern const char* const CONFIG_TERMINAL_ALLOW_FULL_PAN_PRINT;
extern const char* const CONFIG_TERMINAL_DEMO_MODE_TIMEOUT;
extern const char* const CONFIG_TERMINAL_IDLE_TIMEOUT;
extern const char* const CONFIG_TERMINAL_MERCHANT_PWD_ENABLED;
extern const char* const CONFIG_TERMINAL_LAST_CONFIG_DOWNLOAD_TIME;


extern const char* const CONFIG_MERCHANT_ID;
extern const char* const CONFIG_MERCHANT_MERCHANT_NAME;
extern const char* const CONFIG_MERCHANT_MERCHANT_ADDRESS;
extern const char* const CONFIG_MERCHANT_MERCHANT_PASSWORD;
extern const char* const CONFIG_MERCHANT_ADVERTISING_TEXT;
extern const char* const CONFIG_MERCHANT_RECEIPT_HEADER_LOGO_FILE_NAME;
extern const char* const CONFIG_MERCHANT_RECEIPT_FOOTER_LOGO_FILE_NAME;
extern const char* const CONFIG_MERCHANT_INVOICE_NUMBER;
extern const char* const CONFIG_MERCHANT_MAX_TIP_PERCENTAGE;
extern const char* const CONFIG_MERCHANT_NEXT_SETTLE_DATE_TIME;
extern const char* const CONFIG_MERCHANT_LAST_SETTLE_DATE_TIME;
extern const char* const CONFIG_MERCHANT_MAX_REFUND_LIMIT;
extern const char* const CONFIG_MERCHANT_MAX_TXN_AMOUNT;
extern const char* const CONFIG_MERCHANT_MAX_CASHOUT_AMOUNT;
extern const char* const CONFIG_MERCHANT_CREDIT_TXN_LIMIT;
extern const char* const CONFIG_MERCHANT_DEBIT_TXN_LIMIT;
extern const char* const CONFIG_MERCHANT_MANUAL_ENTRY_ENABLED;
extern const char* const CONFIG_MERCHANT_CTLS_ENABLED;
extern const char* const CONFIG_MERCHANT_EMV_ENABLED;
extern const char* const CONFIG_MERCHANT_PURCHASE_ENABLED;
extern const char* const CONFIG_MERCHANT_CASHOUT_ENABLED;
extern const char* const CONFIG_MERCHANT_REFUND_ENABLED;
extern const char* const CONFIG_MERCHANT_VOID_ENABLED;
extern const char* const CONFIG_MERCHANT_TIP_ADJ_ENABLED;
extern const char* const CONFIG_MERCHANT_TIP_AT_TABLE_ENABLED;
extern const char* const CONFIG_MERCHANT_SUCHARGE_ENABLED;
extern const char* const CONFIG_MERCHANT_TECHNICAL_FALLBACK_ENABLED;
extern const char* const CONFIG_MERCHANT_LOGON_STATE;
extern const char* const CONFIG_MERCHANT_MERCHANT_CATEGORY_CODE;
extern const char* const CONFIG_MERCHANT_MAX_TIP_ALLOWED;
extern const char* const CONFIG_MERCHANT_RECEIPT_FOOTER;
extern const char* const CONFIG_MERCHANT_RECEIPT_HEADER;
extern const char* const CONFIG_MERCHANT_ALLOW_PRE_AUTHORISATION;
extern const char* const CONFIG_MERCHANT_ALLOW_EFB;
extern const char* const CONFIG_MERCHANT_ALLOW_SALE;
extern const char* const CONFIG_MERCHANT_ALLOW_REFUND_ONLINE;
extern const char* const CONFIG_MERCHANT_ALLOW_REFUND_OFFLINE;
extern const char* const CONFIG_MERCHANT_ALLOW_TIPPING;
extern const char* const CONFIG_MERCHANT_ALLOW_VOID_ADJUSTMENT;
extern const char* const CONFIG_MERCHANT_ALLOW_VOID_OFFLINE;
extern const char* const CONFIG_MERCHANT_ALLOW_VOID_SALE;
extern const char* const CONFIG_MERCHANT_ALLOW_VOID_REFUND;
extern const char* const CONFIG_MERCHANT_ALLOW_VOID_TIP;
extern const char* const CONFIG_MERCHANT_ALLOW_MERCHANT_DEPOSIT;
extern const char* const CONFIG_MERCHANT_ALLOW_TXN_ADJUST;
extern const char* const CONFIG_MERCHANT_ALLOW_CASH_BACK;
extern const char* const CONFIG_MERCHANT_PASSWORD_ADJUST;
extern const char* const CONFIG_MERCHANT_PASSWORD_MANAGER;
extern const char* const CONFIG_MERCHANT_PASSWORD_OFFLINE;
extern const char* const CONFIG_MERCHANT_PASSWORD_REFUND;
extern const char* const CONFIG_MERCHANT_PASSWORD_SETTLEMENT;
extern const char* const CONFIG_MERCHANT_PASSWORD_SUPERVISOR;
extern const char* const CONFIG_MERCHANT_PASSWORD_TERMINAL;
extern const char* const CONFIG_MERCHANT_PASSWORD_TERMINAL_STATISTICS;
extern const char* const CONFIG_MERCHANT_PASSWORD_TIP;
extern const char* const CONFIG_MERCHANT_PASSWORD_VOID;
extern const char* const CONFIG_MERCHANT_LIMIT_MAX_CASH_AMOUNT;
extern const char* const CONFIG_MERCHANT_LIMIT_REFUND_FLOOR;
extern const char* const CONFIG_MERCHANT_LIMIT_REFUND_MAX;
extern const char* const CONFIG_MERCHANT_LIMIT_REFUND_PASSWORD;
extern const char* const CONFIG_MERCHANT_LIMIT_SALE_FLOOR;
extern const char* const CONFIG_MERCHANT_LIMIT_MAX_DAILY_OFFLINE;
extern const char* const CONFIG_MERCHANT_ENABLE_MOTO;

extern const char* const CONFIG_ACQUIRER_ID;
extern const char* const CONFIG_ACQUIRER_ACQUIRER_NAME;
extern const char* const CONFIG_ACQUIRER_TERMINAL_ID;
extern const char* const CONFIG_ACQUIRER_AIIC;
extern const char* const CONFIG_ACQUIRER_NETWORK_PROFILE_ID;
extern const char* const CONFIG_ACQUIRER_PRIORITY;
extern const char* const CONFIG_ACQUIRER_HOST_IP_PROFILE_ID;
extern const char* const CONFIG_ACQUIRER_HOST_DIAL_PROFILE_ID;
extern const char* const CONFIG_ACQUIRER_ACQUIRER_RESPONSE_TIMEOUT;
extern const char* const CONFIG_ACQUIRER_MAX_TIP_PERCENTAGE;
extern const char* const CONFIG_ACQUIRER_STAN;
extern const char* const CONFIG_ACQUIRER_NII;
extern const char* const CONFIG_ACQUIRER_MAC_ENABLED;
extern const char* const CONFIG_ACQUIRER_TIME_SYNC_WITH_HOST_ENABLED;
extern const char* const CONFIG_ACQUIRER_OFFLINE_TXN_ENABLED;
extern const char* const CONFIG_ACQUIRER_MESSAGE_ENCRYPTION_ENABLED;
extern const char* const CONFIG_ACQUIRER_SETTLEMENT_ENABLED;
extern const char* const CONFIG_ACQUIRER_LOGON_ENABLED;
extern const char* const CONFIG_ACQUIRER_RKI_STATE;
extern const char* const CONFIG_ACQUIRER_BATCH_LIMIT;
extern const char* const CONFIG_ACQUIRER_NII_SWITCH;
extern const char* const CONFIG_ACQUIRER_NII_TMS;
extern const char* const CONFIG_ACQUIRER_NUMBER_OF_RETIRES;
extern const char* const CONFIG_ACQUIRER_STARTING_BATCH_NUMBER;
extern const char* const CONFIG_ACQUIRER_STARTING_STAN;
extern const char* const CONFIG_ACQUIRER_TPDU;
extern const char* const CONFIG_ACQUIRER_TRICKLE_FEED_LIMIT;

extern const char* const CONFIG_SPS_CONFIG_ID;
extern const char* const CONFIG_SPS_CONFIG_ACQUIRER_NAME;
extern const char* const CONFIG_SPS_CONFIG_AIIC;
extern const char* const CONFIG_SPS_CONFIG_BATCH_LIMIT;
extern const char* const CONFIG_SPS_CONFIG_BAUD_RATE_SELECTION;
extern const char* const CONFIG_SPS_CONFIG_CARRIER_TIMEOUT;
extern const char* const CONFIG_SPS_CONFIG_ENABLE_SETTLEMENT;
extern const char* const CONFIG_SPS_CONFIG_FIIC;
extern const char* const CONFIG_SPS_CONFIG_MAX_DIGITS_AMOUNT;
extern const char* const CONFIG_SPS_CONFIG_NII_SWITCH;
extern const char* const CONFIG_SPS_CONFIG_NII_TMS;
extern const char* const CONFIG_SPS_CONFIG_NUMBER_OF_RETIRES;
extern const char* const CONFIG_SPS_CONFIG_PHONE_PABX_PREFIX;
extern const char* const CONFIG_SPS_CONFIG_PHONE_PRIMARY_AUTH_NUM;
extern const char* const CONFIG_SPS_CONFIG_PHONE_PRIMARY_SETTLEMENT;
extern const char* const CONFIG_SPS_CONFIG_PHONE_PRIMARY_TMS;
extern const char* const CONFIG_SPS_CONFIG_PHONE_SECONDARY_AUTH;
extern const char* const CONFIG_SPS_CONFIG_PHONE_SECONDARY_SETTLEMENT;
extern const char* const CONFIG_SPS_CONFIG_PHONE_SECONDARY;
extern const char* const CONFIG_SPS_CONFIG_REDIAL_DELAY;
extern const char* const CONFIG_SPS_CONFIG_STARTING_BATCH_NUMBER;
extern const char* const CONFIG_SPS_CONFIG_STARTING_STAN;
extern const char* const CONFIG_SPS_CONFIG_TPDU;
extern const char* const CONFIG_SPS_CONFIG_TRICKLE_FEED_LIMIT;
extern const char* const CONFIG_SPS_CONFIG_PRIMARY_AUTH_IP_ADDRESS;
extern const char* const CONFIG_SPS_CONFIG_PRIMARY_DLL_HOST_IP;
extern const char* const CONFIG_SPS_CONFIG_SECONDARY_AUTH_IP;
extern const char* const CONFIG_SPS_CONFIG_ACCESS_POINT_NAME;
extern const char* const CONFIG_SPS_CONFIG_PPP_USER_NAME;

extern const char* const CONFIG_HOST_MERCHANT_CONFIG_MERCHANT_NUMBER;
extern const char* const CONFIG_HOST_MERCHANT_CONFIG_ACQUIRER_ID;
extern const char* const CONFIG_HOST_MERCHANT_CONFIG_CARD_ACCEPTOR_ID;
extern const char* const CONFIG_HOST_MERCHANT_CONFIG_BUSINESS_DAY_HOST;
extern const char* const CONFIG_HOST_MERCHANT_CONFIG_BUSINESS_DAY_TERMINAL;


extern const char* const CONFIG_ISSUER_ID;
extern const char* const CONFIG_ISSUER_ISSUER_NAME;
extern const char* const CONFIG_ISSUER_ISSUER_ABBREVATION;
extern const char* const CONFIG_ISSUER_SURCHARGE_TYPE;
extern const char* const CONFIG_ISSUER_SURCHARGE_PERCENTAGE;
extern const char* const CONFIG_ISSUER_SURCHARGE_AMOUNT;
extern const char* const CONFIG_ISSUER_DEFAULT_ACCOUNT_TYPE;
extern const char* const CONFIG_ISSUER_PAN_TRUNC_FORMAT_SWIPE_MC;
extern const char* const CONFIG_ISSUER_PAN_TRUNC_FORMAT_SWIPE_CC;
extern const char* const CONFIG_ISSUER_PAN_TRUNC_FORMAT_EMV_MC;
extern const char* const CONFIG_ISSUER_PAN_TRUNC_FORMAT_EMV_CC;
extern const char* const CONFIG_ISSUER_PAN_TRUNC_FORMAT_MANUAL_MC;
extern const char* const CONFIG_ISSUER_PAN_TRUNC_FORMAT_MANUAL_CC;
extern const char* const CONFIG_ISSUER_PAN_TRUNC_FORMAT_CTLS_MC;
extern const char* const CONFIG_ISSUER_PAN_TRUNC_FORMAT_CTLS_CC;
extern const char* const CONFIG_ISSUER_PAN_TRUNC_FORMAT_EFB_MC;
extern const char* const CONFIG_ISSUER_PAN_TRUNC_FORMAT_EFB_CC;
extern const char* const CONFIG_ISSUER_PIN_BYPASS_ENABLED;
extern const char* const CONFIG_ISSUER_CVV_ON_MANUAL_ENTRY_ENABLED;
extern const char* const CONFIG_ISSUER_CVV_ON_SWIPE_ENABLED;
extern const char* const CONFIG_ISSUER_MANUAL_ENTRY_ENABLED;
extern const char* const CONFIG_ISSUER_MERCHANT_COPY_ENABLED;
extern const char* const CONFIG_ISSUER_CUSTOMER_COPY_ENABLED;
extern const char* const CONFIG_ISSUER_EXPIRY_DATE_CHECK_ENABLED;
extern const char* const CONFIG_ISSUER_LUHN_CHECK_ENABLED;
extern const char* const CONFIG_ISSUER_ACCOUNT_SELECTION_ENABLED;
extern const char* const CONFIG_ISSUER_MASK_EXPIRY_DATE_ON_MC_ENABLED;
extern const char* const CONFIG_ISSUER_MASK_EXPIRY_DATE_ON_CC_ENABLED;

extern const char* const CONFIG_CARD_CARD_ABBREVATION;
extern const char* const CONFIG_CARD_CARD_NAME;
extern const char* const CONFIG_CARD_PAN_RANGE_LOW;
extern const char* const CONFIG_CARD_PAN_RANGE_HIGH;
extern const char* const CONFIG_CARD_ISSUER_NUMBER;
extern const char* const CONFIG_CARD_ACQUIRER_NUMBER;
extern const char* const CONFIG_CARD_MIN_PAN_DIGIT;
extern const char* const CONFIG_CARD_MAX_PAN_DIGIT;
extern const char* const CONFIG_CARD_CVV2_DIGITS;
extern const char* const CONFIG_CARD_DEFAULT_ACCOUNT;
extern const char* const CONFIG_CARD_FLOOR_LIMIT;
extern const char* const CONFIG_CARD_SURCHARGE_TYPE;
extern const char* const CONFIG_CARD_SURCHARGE_PERCENTAGE;
extern const char* const CONFIG_CARD_FIXED_SURCHARGE;
extern const char* const CONFIG_CARD_MANUAL_PAN_ENTRY_ENABLED;
extern const char* const CONFIG_CARD_LUHN_CHECK_ENABLED;
extern const char* const CONFIG_CARD_EXPIRY_DATE_CHECK_ENABLED;
extern const char* const CONFIG_CARD_SERVICE_CODE_CHECK_ENABLED;
extern const char* const CONFIG_CARD_ACCOUNT_SELECTION_ENABLED;
extern const char* const CONFIG_CARD_SAVINGS_ENABLED;
extern const char* const CONFIG_CARD_CHEQUE_ENABLED;
extern const char* const CONFIG_CARD_CREDIT_ENABLED;
extern const char* const CONFIG_CARD_CCV2_PROMPT_ENABLED;
extern const char* const CONFIG_CARD_PURCHASE_TXN_ENABLED;
extern const char* const CONFIG_CARD_REFUND_ENABLED;
extern const char* const CONFIG_CARD_CREDIT_REFUND_OFFLINE_ENABLED;
extern const char* const CONFIG_CARD_DEBIT_FBKE_ENABLED;
extern const char* const CONFIG_CARD_CREDIT_FBKE_ENABLED;
extern const char* const CONFIG_CARD_PURCHASE_DEBIT_FBKV_ENABLED;
extern const char* const CONFIG_CARD_REFUND_DEBIT_FBKV_ENABLED;
extern const char* const CONFIG_CARD_PURCHASE_CREDIT_FBKV_ENABLED;
extern const char* const CONFIG_CARD_REFUND_CREDIT_FBKV_ENABLED;
extern const char* const CONFIG_CARD_CASHBACK_DEBIT_ENABLED;
extern const char* const CONFIG_CARD_CASHBACK_CREDIT_ENABLED;
extern const char* const CONFIG_CARD_CASHOUT_DEBIT_ENABLED;
extern const char* const CONFIG_CARD_CASHOUT_CREDIT_ENABLED;
extern const char* const CONFIG_CARD_PRE_AUTH_ENABLED;
extern const char* const CONFIG_CARD_TIP_ADJ_ENABLED;
extern const char* const CONFIG_CARD_MERCHANT_DEPOSIT_ENABLED;
extern const char* const CONFIG_CARD_VOID_PURCHASE_ENABLED;
extern const char* const CONFIG_CARD_VOID_REFUND_ENABLED;
extern const char* const CONFIG_CARD_VOID_TIP_ADJ_ENABLED;
extern const char* const CONFIG_CARD_PIN_PROCESSING_ENABLED;
extern const char* const CONFIG_CARD_PIN_BYPASS_ENABLED;
extern const char* const CONFIG_CARD_MASK_EXPIRY_DATE_ENABLED;
extern const char* const CONFIG_CARD_MASK_PAN_ENABLED;
extern const char* const CONFIG_CARD_RFU1;
extern const char* const CONFIG_CARD_RFU2;
extern const char* const CONFIG_CARD_RFU3;
extern const char* const CONFIG_CARD_RFU4;
extern const char* const CONFIG_CARD_RFU5;
extern const char* const CONFIG_CARD_RFU6;
extern const char* const CONFIG_CARD_RFU7;
extern const char* const CONFIG_CARD_RFU8;
extern const char* const CONFIG_CARD_RFU9;
extern const char* const CONFIG_CARD_RFU10;

extern const char* const CONFIG_EMV_TERM_CONFIG_ID;
extern const char* const CONFIG_EMV_TERM_CONFIG_TERMINAL_TYPE;
extern const char* const CONFIG_EMV_TERM_CONFIG_DEFAULT_KERNEL_CONFIG_ID_CONTACT;
extern const char* const CONFIG_EMV_TERM_CONFIG_DEFAULT_KERNEL_CONFIG_ID_CONTACTLESS;
extern const char* const CONFIG_EMV_TERM_CONFIG_COUNTRY_CODE;
extern const char* const CONFIG_EMV_TERM_CONFIG_TERM_CAP_CONTACT;
extern const char* const CONFIG_EMV_TERM_CONFIG_TERM_ADD_CAP_CONTACT;
extern const char* const CONFIG_EMV_TERM_CONFIG_TERM_CAP_CONTACTLESS;
extern const char* const CONFIG_EMV_TERM_CONFIG_TERM_ADD_CAP_CONTACTLESS;
extern const char* const CONFIG_EMV_TERM_CONFIG_CURRENCY_TRANS;
extern const char* const CONFIG_EMV_TERM_CONFIG_SUPP_LANG;
extern const char* const CONFIG_EMV_TERM_CONFIG_IFD_SERIAL_NUMBER;
extern const char* const CONFIG_EMV_TERM_CONFIG_KERNEL_VERSION;
extern const char* const CONFIG_EMV_TERM_CONFIG_FRAMEWORK_VERSION;
extern const char* const CONFIG_EMV_TERM_CONFIG_EMV_ENABLED;
extern const char* const CONFIG_EMV_TERM_CONFIG_CONTACTLESS_ENABLED;
extern const char* const CONFIG_EMV_TERM_CONFIG_RFU3;
extern const char* const CONFIG_EMV_TERM_CONFIG_TECHNICAL_FALLBACK_ENABLED;
extern const char* const CONFIG_EMV_TERM_CONFIG_RFU5;
extern const char* const CONFIG_EMV_TERM_CONFIG_RFU6;
extern const char* const CONFIG_EMV_TERM_CONFIG_RFU7;
extern const char* const CONFIG_EMV_TERM_CONFIG_RFU8;
extern const char* const CONFIG_EMV_TERM_CONFIG_RFU9;
extern const char* const CONFIG_EMV_TERM_CONFIG_RFU10;
extern const char* const CONFIG_EMV_TERM_CONFIG_RFU11;
extern const char* const CONFIG_EMV_TERM_CONFIG_RFU12;
extern const char* const CONFIG_EMV_TERM_CONFIG_RFU13;
extern const char* const CONFIG_EMV_TERM_CONFIG_RFU14;
extern const char* const CONFIG_EMV_TERM_CONFIG_RFU15;
extern const char* const CONFIG_EMV_TERM_CONFIG_RFU16;

extern const char* const CONFIG_EMV_AID_CONFIG_AID_LABEL;
extern const char* const CONFIG_EMV_AID_CONFIG_AID_LENGTH;
extern const char* const CONFIG_EMV_AID_CONFIG_AID;
extern const char* const CONFIG_EMV_AID_CONFIG_AID_DOMESTIC_DEBIT_FLOOR_LIMIT_CONTACT;
extern const char* const CONFIG_EMV_AID_CONFIG_AID_DOMESTIC_CREDIT_FLOOR_LIMIT_CONTACT;
extern const char* const CONFIG_EMV_AID_CONFIG_AID_INTL_DEBIT_FLOOR_LIMIT_CONTACT;
extern const char* const CONFIG_EMV_AID_CONFIG_AID_INTL_CREDIT_FLOOR_LIMIT_CONTACT;
extern const char* const CONFIG_EMV_AID_CONFIG_AID_DOMESTIC_DEBIT_FLOOR_LIMIT_CONTACTLESS;
extern const char* const CONFIG_EMV_AID_CONFIG_AID_DOMESTIC_CREDIT_FLOOR_LIMIT_CONTACTLESS;
extern const char* const CONFIG_EMV_AID_CONFIG_AID_INTL_DEBIT_FLOOR_LIMIT_CONTACTLESS;
extern const char* const CONFIG_EMV_AID_CONFIG_AID_INTL_CREDIT_FLOOR_LIMIT_CONTACTLESS;
extern const char* const CONFIG_EMV_AID_CONFIG_AID_VERSION1;
extern const char* const CONFIG_EMV_AID_CONFIG_AID_VERSION2;
extern const char* const CONFIG_EMV_AID_CONFIG_AID_VERSION3;
extern const char* const CONFIG_EMV_AID_CONFIG_DEFAULT_ACCOUNT;
extern const char* const CONFIG_EMV_AID_CONFIG_ENABLE;
extern const char* const CONFIG_EMV_AID_CONFIG_RFU2;
extern const char* const CONFIG_EMV_AID_CONFIG_RFU3;
extern const char* const CONFIG_EMV_AID_CONFIG_RFU4;
extern const char* const CONFIG_EMV_AID_CONFIG_RFU5;
extern const char* const CONFIG_EMV_AID_CONFIG_PARTIAL_SELECTION;
extern const char* const CONFIG_EMV_AID_CONFIG_RFU7;
extern const char* const CONFIG_EMV_AID_CONFIG_RFU8;
extern const char* const CONFIG_EMV_AID_CONFIG_RFU9;
extern const char* const CONFIG_EMV_AID_CONFIG_RFU10;
extern const char* const CONFIG_EMV_AID_CONFIG_RFU11;
extern const char* const CONFIG_EMV_AID_CONFIG_RFU12;
extern const char* const CONFIG_EMV_AID_CONFIG_RFU13;
extern const char* const CONFIG_EMV_AID_CONFIG_RFU14;
extern const char* const CONFIG_EMV_AID_CONFIG_RFU15;
extern const char* const CONFIG_EMV_AID_CONFIG_RFU16;

extern const char* const CONFIG_EMV_CAPK_KEYS_RID;
extern const char* const CONFIG_EMV_CAPK_KEYS_CAPK_INDEX;
extern const char* const CONFIG_EMV_CAPK_KEYS_CAPK_MODULUS_LENGTH;
extern const char* const CONFIG_EMV_CAPK_KEYS_CAPK_MODULUS;
extern const char* const CONFIG_EMV_CAPK_KEYS_CAPK_EXPONENT_LENGTH;
extern const char* const CONFIG_EMV_CAPK_KEYS_CAPK_EXPONENT;
extern const char* const CONFIG_EMV_CAPK_KEYS_HASH_VALUE;
extern const char* const CONFIG_EMV_CAPK_KEYS_EXPIRY_DATE;

extern const char* const CONFIG_SERVER_CONFIG_ID;
extern const char* const CONFIG_SERVER_CONFIG_CLERK_ID;
extern const char* const CONFIG_SERVER_CONFIG_CLERK_PWD;

extern const char* const CONFIG_EMV_SCHEME_CONFIG_SCHEME_NAME;
extern const char* const CONFIG_EMV_SCHEME_CONFIG_RID;
extern const char* const CONFIG_EMV_SCHEME_CONFIG_TAC_DEFAULT;
extern const char* const CONFIG_EMV_SCHEME_CONFIG_TAC_DENIAL;
extern const char* const CONFIG_EMV_SCHEME_CONFIG_TAC_ONLINE;
extern const char* const CONFIG_EMV_SCHEME_CONFIG_TARGET_PERCENTAGE;
extern const char* const CONFIG_EMV_SCHEME_CONFIG_MAX_TARGET_PERCENTAGE;
extern const char* const CONFIG_EMV_SCHEME_CONFIG_THRESHOLD_LIMIT;
extern const char* const CONFIG_EMV_SCHEME_CONFIG_DEFAULT_TDOL;
extern const char* const CONFIG_EMV_SCHEME_CONFIG_DEFAULT_DDOL;
extern const char* const CONFIG_EMV_SCHEME_CONFIG_TRANSACTION_CATEGORY_CODE;
extern const char* const CONFIG_EMV_SCHEME_CONFIG_ADDITIONAL_SCHEME_TAGS;
extern const char* const CONFIG_EMV_SCHEME_CONFIG_SCHEME_OPTIONS;
extern const char* const CONFIG_EMV_SCHEME_CONFIG_EMV_ENABLED;
extern const char* const CONFIG_EMV_SCHEME_CONFIG_CONTACTLESS_ENABLED;
extern const char* const CONFIG_EMV_SCHEME_CONFIG_DOMESTIC_PIN_BYPASS_ENABLED;
extern const char* const CONFIG_EMV_SCHEME_CONFIG_DOMESTIC_TECH_FALLBACK_ENABLED;
extern const char* const CONFIG_EMV_SCHEME_CONFIG_INTNL_PIN_BYPASS_ENABLED;
extern const char* const CONFIG_EMV_SCHEME_CONFIG_INTNL_TECH_FALLBACK_ENABLED;
extern const char* const CONFIG_EMV_SCHEME_CONFIG_TC_UPLOAD_ENABLED;
extern const char* const CONFIG_EMV_SCHEME_CONFIG_KEY_REVOCATION_ENABLED;
extern const char* const CONFIG_EMV_SCHEME_CONFIG_AAC_UPLOAD_ENABLED;
extern const char* const CONFIG_EMV_SCHEME_CONFIG_RFU1;
extern const char* const CONFIG_EMV_SCHEME_CONFIG_RFU2;
extern const char* const CONFIG_EMV_SCHEME_CONFIG_RFU3;
extern const char* const CONFIG_EMV_SCHEME_CONFIG_RFU4;
extern const char* const CONFIG_EMV_SCHEME_CONFIG_RFU5;
extern const char* const CONFIG_EMV_SCHEME_CONFIG_RFU6;
extern const char* const CONFIG_EMV_SCHEME_CONFIG_RFU7;

extern const char* const CONFIG_SPS_PARAMETERS_TAG;
extern const char* const CONFIG_SPS_PARAMETERS_LENGTH;
extern const char* const CONFIG_SPS_PARAMETERS_VALUE;
extern const char* const CONFIG_SPS_PARAMETERS_FORMAT;
extern const char* const CONFIG_SPS_PARAMETERS_VALIDATION_TYPE;
extern const char* const CONFIG_SPS_PARAMETERS_VALIDATION_DATA;
extern const char* const CONFIG_SPS_PARAMETERS_STATUS;
extern const char* const CONFIG_SPS_PARAMETERS_CONFIG_NAME;
extern const char* const CONFIG_SPS_PARAMETERS_KEY_ID;
extern const char* const CONFIG_SPS_PARAMETERS_CATEGORY;

//keys for  network profile table
extern const char* const COMMS_NETWORK_PROFILE_ID ;
extern const char* const COMMS_NETWORK_MEDIA_TYPE ;
extern const char* const COMMS_NETWORK_IP_MEDIA_PROFILE_ID ;

// keys for GPRS profile table
extern const char* const COMMS_GPRS_PROFILE_ID ;
extern const char* const COMMS_GPRS_APN ;
extern const char* const COMMS_GPRS_AUTH_TYPE ;
extern const char* const COMMS_GPRS_USER_NAME ;
extern const char* const COMMS_GPRS_PASSWORD ;

// keys for ethernet profile table
extern const char* const COMMS_ETHERNET_PROFILE_ID ;
extern const char* const COMMS_ETHERNET_IP_TYPE ;
extern const char* const COMMS_ETHERNET_STATIC_IP_CONFIG_PROFILE_ID ;

//keys for wifi profile table
extern const char* const COMMS_WIFI_PROFILE_ID ;
extern const char* const COMMS_WIFI_SSID ;
extern const char* const COMMS_WIFI_CHANNEL ;
extern const char* const COMMS_WIFI_WEP_MODE ;
extern const char* const COMMS_WIFI_WEP_KEY_INDEX ;
extern const char* const COMMS_WIFI_WEP_KEY_VALUE_1 ;
extern const char* const COMMS_WIFI_WEP_KEY_VALUE_2 ;
extern const char* const COMMS_WIFI_WEP_KEY_VALUE_3 ;
extern const char* const COMMS_WIFI_WEP_KEY_VALUE_4 ;

// keys for host profile table
extern const char* const COMMS_HOST_PROFILE_ID ;
extern const char* const COMMS_HOST_IP_URL ;
extern const char* const COMMS_HOST_PORT ;
extern const char* const COMMS_HOST_SSL_ENABLED ;
extern const char* const COMMS_HOST_SSL_CERTIFICATION_FILE ;
extern const char* const COMMS_HOST_CONNECTION_TIME_OUT ;

// keys for dial profile
extern const char* const COMMS_DIAL_ID ;
extern const char* const COMMS_DIAL_PABX_CODE ;
extern const char* const COMMS_DIAL_PHONE_NUM ;

// keys for dial setup table
extern const char* const COMMS_DIAL_SETUP_ID ;
extern const char* const COMMS_DIAL_SETUP_WAIT_FOR_DIAL_TONE ;
extern const char* const COMMS_DIAL_SETUP_BLIND_DIAL_ENABLED ;
extern const char* const COMMS_DIAL_SETUP_DIAL_TYPE ;

//keys for static ip profile table
extern const char* const COMMS_STATIC_IP_PROFILE_ID ;
extern const char* const COMMS_STATIC_TERMINAL_IP ;
extern const char* const COMMS_STATIC_IP_SUBNET_MASK ;
extern const char* const COMMS_STATIC_IP_GATEWAY_ADDRESS ;
extern const char* const COMMS_STATIC_IP_DNS_PRIMARY_ADDRESS ;
extern const char* const COMMS_STATIC_IP_DNS_SECONDARY_ADDRESS ;

}
#endif

#endif /* KEYS_H_ */
