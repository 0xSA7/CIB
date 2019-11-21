/*
 * ConfigDB.cpp
 *
 *  Created on: 31 Oct 2019
 *      Author: Eid
 */

#include "ConfigDB.h"


//FORMAT   :  CONFIG TYPE  , TABLE NAME  ,  COLUMN NAME  , ROWID
//=====Config Type=======//
//1  APP CONFIG  DB
//2  COMM DB
//=========Tables========//
//  CONFIG                COMM
//1  Acquirer     ,     "con/misr/ETH/"
//2  Merchant     ,		"con/misr/GPRS/"
//3  Terminal	  ,		"networks/misr/"
//4  Card
//5  Issuer
//6  HostMerchantConfig
//7  Installment
//=========CONFIG/COMM TABLES COLUMNS===========//
//  CONFIG                    COMM
//1  Acquirer columns ,     {"ETH0/","SSL/","TMS/"}
//2  Merchant columns ,     {"VODAFONE/","ORANGE/","ETISALAT/"}
//3  Terminal columns ,     {"ETH/","GPRS/"}
//4  Card	columns   ,
//5  Issuer columns	  ,
//6  HostMerchantConfig columns,
//7  Installment columns ,
//=========ROW IDS===========//
//in case CONFIG  it loads ROWID
//in case COMM
//1   {"0/","1/"}
//2 {"TMS/0/","CLEAR/0/","SSL/0/"}
//3  {"ETH0/","VODAFONE/","ORANGE/","ETISALAT/"}



//////////////////////////////////////////////////
const char ConfigTypes[][CONFIG_TYPE_SIZE]   =  {"CONFIG.","com/"};

const char ConfigTables[][TABLE_NAME_SIZE]  =  {"ACQUIRER.","MERCHANT.","TERMINAL.","CARD.","ISSUER.","HOSTMERCHANTCONFIG.","INSTALLMENT."};
const char CommTables[][TABLE_NAME_SIZE]    =  {"con/misr/ETH/","con/misr/GPRS/","networks/misr/"};


const std::map<std::string,int> ConfigTableNames = {{"acq",1} , {"mer",2} ,{"ter",3},{"crd",4},{"iss",5},{"hst",6},{"ins",7}};
const std::map<std::string,int> CommTableNames   = {{"eth",1} , {"gprs",2} ,{"net",3}};
////////////////////////////////////////////////////////////////
const char ConfigTable1Columns[][COLUMN_NAME_SIZE]   = {
												"ID",
												"ACQUIRER_NAME",
												"TERMINAL_ID",
												"AIIC",
												"NETWORK_PROFILE_ID",
												"PRIORITY",
												"HOST_IP_PROFILE_ID",
												"HOST_DIAL_PROFILE_ID",
												"ACQUIRER_RESPONSE_TIMEOUT",
												"MAX_TIP_PERCENTAGE",
												"STAN",
												"NII",
												"MAC_ENABLED",
												"TIME_SYNC_WITH_HOST_ENABLED",
												"OFFLINE_TXN_ENABLED",
												"MESSAGE_ENCRYPTION_ENABLED",
												"SETTLEMENT_ENABLED",
												"LOGON_ENABLED",
												"RKI_STATE",
												"BATCH_LIMIT",
												"NII_SWITCH",
												"NII_TMS",
												"NUMBER_OF_RETIRES",
												"STARTING_STAN",
												"TPDU",
												"TRICKLE_FEED_LIMIT",
												"CONNECT_PROFILE_PATH",
												"NETWORK_PROFILE_PATH",
												"ACTIVE_MEDIA",
												"SSL_ENABLED",
												"KEY_EXCHANGE_STATE",
												"WORKING_KEY",
												"BATCH_OPEN_TIME"
											  };
const char ConfigTable2Columns[][COLUMN_NAME_SIZE]    = {
												"ID",
												"MERCHANT_NAME",
												"MERCHANT_ADDRESS",
												"MERCHANT_PASSWORD",
												"ADVERTISING_TEXT",
												"RECEIPT_HEADER_LOGO_FILE_NAME",
												"RECEIPT_FOOTER_LOGO_FILE_NAME",
												"INVOICE_NUMBER",
												"MAX_TIP_PERCENTAGE",
												"MAX_TIP_PERCENTAGE",
												"MAX_REFUND_LIMIT",
												"CREDIT_TXN_LIMIT",
												"DEBIT_TXN_LIMIT",
												"MANUAL_ENTRY_ENABLED",
												"PURCHASE_ENABLED",
												"VOID_ENABLED",
												"TIP_ADJ_ENABLED",
												"SUCHARGE_ENABLED",
												"TECHNICAL_FALLBACK_ENABLED",
												"LOGON_STATE",
												"MERCHANT_CATEGORY_CODE",
												"MAX_TIP_ALLOWED",
												"RECEIPT_FOOTER",
												"RECEIPT_HEADER",
												"PROMPT_CUSTOMER_COPY",
												"ALLOW_PRE_AUTHORISATION",
												"ALLOW_EFB",
												"ALLOW_SALE",
												"ALLOW_REFUND_ONLINE",
												"ALLOW_REFUND_OFFLINE",
												"ALLOW_TIPPING",
												"ALLOW_VOID_ADJUSTMENT",
												"ALLOW_VOID_OFFLINE",
												"ALLOW_VOID_SALE",
												"ALLOW_VOID_REFUND",
												"ALLOW_VOID_TIP",
												"ALLOW_MERCHANT_DEPOSIT",
												"ALLOW_TXN_ADJUST",
												"ALLOW_CASH_BACK",
												"PASSWORD_ADJUST",
												"PASSWORD_MANAGER",
												"PASSWORD_OFFLINE",
												"PASSWORD_REFUND",
												"PASSWORD_SETTLEMENT",
												"PASSWORD_SUPERVISOR",
												"PASSWORD_TERMINAL",
												"PASSWORD_TERMINAL_STATISTICS",
												"PASSWORD_TIP",
												"PASSWORD_VOID",
												"LIMIT_MAX_CASH_AMOUNT",
												"LIMIT_REFUND_FLOOR",
												"LIMIT_REFUND_MAX",
												"LIMIT_REFUND_PASSWORD",
												"LIMIT_SALE_FLOOR",
												"LIMIT_MAX_DAILY_OFFLINE",
												"ENABLE_MOTO",
												"SETTLEMENT_STATE",
												"LAST_AUTO_SETTLE_DATE",
												"LAST_SETTLEMENT_INFO",
												"CONFIG_IMPL_INDICATOR"
											 };
const char ConfigTable3Columns[][COLUMN_NAME_SIZE]    = {
												"ID",
												"MODEL",
												"COUNTRY_CODE",
												"CURRENCY_CODE",
												"SW_VER",
												"IDLE_LOGO_FILE_NAME",
												"IDLE_DISPLAY_TXT",
												"TERM_PWD",
												"MERCHANT_PWD",
												"SUPER_PWD",
												"TIP_ADJUST_PWD",
												"DEMO_PWD",
												"VOID_PWD",
												"REFUND_PWD",
												"SETTLE_PWD",
												"SETUP_PWD",
												"OFFLINE_PWD",
												"MAX_OFFLINE_TXN_COUNT",
												"AUTO_TXN_BACK_OFF_TIME",
												"USER_ENTRY_TIMEOUT",
												"ERR_MSG_TIMEOUT",
												"OOB_CONFIG_REQUIRED",
												"TERM_BEEP_ENABLED",
												"KBD_LOCK_ENABLED",
												"ERR_BEEP_ENABLED",
												"PREDIAL_ENABLED",
												"DEMO_MODE_ENABLED",
												"EXTENDED_PWD_ENABLED",
												"MANUAL_ENTRY_ENABLED",
												"PURCHASE_ENABLED",
												"CASHOUT_ENABLED",
												"REFUND_ENABLED",
												"VOID_ENABLED",
												"TIP_ADJ_ENABLED",
												"TIP_AT_TABLE_ENABLED",
												"UMT_OFFSET_ACTION",
												"UMT_OFFSET_IN_MINUTES",
												"AUTO_SETTLE_TIME",
												"CONF_CHECK_TIME",
												"CURRENCY_SIGN",
												"CURRENCY_NAME",
												"CURRENCY_DECIMALS",
												"PRIVACY_LEVEL",
												"BAUD_RATE",
												"SIGNATURE_CHECK_TIMEOUT",
												"DATE_FORMAT",
												"ZERO_SETTLEMENT_ENABLED",
												"ENABLE_SETTLEMENT",
												"MAX_PIN_SIZE",
												"MIN_PIN_SIZE",
												"PIN_ENTRY_TIMEOUT",
												"TRANSACTION_TIMEOUT",
												"TRICKLE_FEED",
												"TERMINAL_MESSAGE",
												"TERMINAL_MESSAGE_ACTION",
												"ALLOW_FULL_PAN_PRINT",
												"DEMO_MODE_TIMEOUT",
												"IDLE_TIMEOUT",
												"MERCHANT_PWD_ENABLED",
												"LAST_CONFIG_DOWNLOAD_TIME",
												"CONFIG_UPDATE_TYPE",
												"CONFIG_UPDATE_STATE",
												"CONFIG_REQUIRED",
												"TIP_ENTRY_METHOD",
												"SETTLEMENT_BACK_OFF_TIME",
												"MAX_SETTLEMENT_RETRIES",
												"FAILED_SETTLEMENT_RETRY_COUNT",
												"SCREEN_SAVER_TIMEOUT",
												"FALLBACK_TRY_COUNT",
												"MAX_CONFIG_DLD_RETRIES",
												"CONFIG_DLD_RETRY_CNT",
												"CONFIG_DWD_BACKOFF_TIME",
												"BACKLIGHT_TIME",
												"SLEEP_TIME",
												"POWER_OFF_TIME",
												"PROMPT_SERVER_PASSWORD",
												"SOFTWARE_DOWNLOAD_TIME",
												"SOFTWARE_IMPLEMENTATION_TIME",
												"APP_INSTALLATION_DATE_TIME",
												"CANCELLED_ENTRY_TIME_OUT",
												"PAN_TRUNC_FORMAT_DISPLAY",
												"WARNING_MESSAGE_TIMEOUT",
												"LOGGING_ENABLED"
											   };
const char ConfigTable4Columns[][COLUMN_NAME_SIZE]    = {
												"CARD_ABBREVATION",
												"CARD_NAME",
												"PAN_RANGE_LOW",
												"PAN_RANGE_HIGH",
												"ISSUER_NUMBER",
												"ACQUIRER_NUMBER",
												"MIN_PAN_DIGIT",
												"MAX_PAN_DIGIT",
												"CVV2_DIGITS",
												"DEFAULT_ACCOUNT",
												"FLOOR_LIMIT",
												"SURCHARGE_TYPE",
												"SURCHARGE_PERCENTAGE",
												"FIXED_SURCHARGE",
												"MANUAL_PAN_ENTRY_ENABLED",
												"LUHN_CHECK_ENABLED",
												"EXPIRY_DATE_CHECK_ENABLED",
												"SERVICE_CODE_CHECK_ENABLED",
												"ACCOUNT_SELECTION_ENABLED",
												"SAVINGS_ENABLED",
												"CHEQUE_ENABLED",
												"CREDIT_ENABLED",
												"CCV2_PROMPT_ENABLED",
												"PURCHASE_TXN_ENABLED",
												"REFUND_ENABLED",
												"CREDIT_REFUND_OFFLINE_ENABLED",
												"DEBIT_FBKE_ENABLED",
												"CREDIT_FBKE_ENABLED",
												"PURCHASE_DEBIT_FBKV_ENABLED",
												"REFUND_DEBIT_FBKV_ENABLED",
												"PURCHASE_CREDIT_FBKV_ENABLED",
												"REFUND_CREDIT_FBKV_ENABLED",
												"CASHBACK_DEBIT_ENABLED",
												"CASHBACK_CREDIT_ENABLED",
												"CASHOUT_DEBIT_ENABLED",
												"CASHOUT_CREDIT_ENABLED",
												"PRE_AUTH_ENABLED",
												"TIP_ADJ_ENABLED",
												"MERCHANT_DEPOSIT_ENABLED",
												"VOID_PURCHASE_ENABLED",
												"VOID_TIP_ADJ_ENABLED",
												"PIN_PROCESSING_ENABLED",
												"PIN_BYPASS_ENABLED",
												"MASK_EXPIRY_DATE_ENABLED",
												"MASK_PAN_ENABLED",
												"ENABLE_CONSECUTIVE",
												"CONNECT_PROFILE_PATH_AUTH",
												"ACTIVE_MEDIA_AUTH"
											  };
const char ConfigTable5Columns[][COLUMN_NAME_SIZE]    = {
												"ID",
												"ISSUER_NAME",
												"ISSUER_ABBREVATION",
												"SURCHARGE_TYPE",
												"SURCHARGE_PERCENTAGE",
												"SURCHARGE_AMOUNT",
												"DEFAULT_ACCOUNT_TYPE",
												"PAN_TRUNC_FORMAT_SWIPE_MC",
												"PAN_TRUNC_FORMAT_SWIPE_CC",
												"PAN_TRUNC_FORMAT_EMV_MC",
												"PAN_TRUNC_FORMAT_EMV_CC",
												"PAN_TRUNC_FORMAT_MANUAL_MC",
												"PAN_TRUNC_FORMAT_MANUAL_CC",
												"PAN_TRUNC_FORMAT_CTLS_MC",
												"PAN_TRUNC_FORMAT_CTLS_CC",
												"PAN_TRUNC_FORMAT_EFB_MC",
												"PAN_TRUNC_FORMAT_EFB_CC",
												"PIN_BYPASS_ENABLED",
												"CVV_ON_MANUAL_ENTRY_ENABLED",
												"CVV_ON_SWIPE_ENABLED",
												"MANUAL_ENTRY_ENABLED",
												"MERCHANT_COPY_ENABLED",
												"CUSTOMER_COPY_ENABLED",
												"EXPIRY_DATE_CHECK_ENABLED",
												"LUHN_CHECK_ENABLED",
												"ACCOUNT_SELECTION_ENABLED",
												"MASK_EXPIRY_DATE_ON_MC_ENABLED",
												"MASK_EXPIRY_DATE_ON_CC_ENABLED"
											  };
const char ConfigTable6Columns[][COLUMN_NAME_SIZE]    = {
												"ID",
												"ACQUIRER_ID",
												"CARD_ACCEPTOR_ID",
												"BUSINESS_DAY_HOST",
												"BUSINESS_DAY_TERMINAL",
												"BATCH_NUMBER",
												"FIRST_LOGON_TIME"
												};

const char ConfigTable7Columns[][COLUMN_NAME_SIZE]    =  {
												"ID",
												"INST_PERIODS",
												"INST_TID",
												"INST_MID"
											    };
/////////////////////////////////////////////////////////////
const char CommTable1Columns[3][TABLE_NAME_SIZE]    = {"ETH0/","SSL/","TMS/"};
const char CommTable2Columns[3][TABLE_NAME_SIZE]    = {"VODAFONE/","ORANGE/","ETISALAT/"};
const char CommTable3Columns[3][TABLE_NAME_SIZE]    = {"ETH/","GPRS/"};

//////////////////////////////////////////////////////////////
const char CommTable1RowIDs[3][TABLE_NAME_SIZE]    = {"0/","1/"};
const char CommTable2RowIDs[3][TABLE_NAME_SIZE]    = {"CLEAR/0/","SSL/0/","TMS/0/"};
const char CommTable3RowIDs[4][TABLE_NAME_SIZE]    = {"ETH0/","VODAFONE/","ORANGE/","ETISALAT/"};

