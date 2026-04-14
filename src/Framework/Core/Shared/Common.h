//////////////////////////////////////////////////////////////////////////
/**
 * @brief Represents common
 */

#ifndef SHARED_COMMON_H_
#define SHARED_COMMON_H_

#include <string>
#include <list>

#ifndef BENDIGO
#define BENDIGO //TODO macro declaration should be moved in make rules
#endif

//#include "ViewControllerType.h"

namespace common
{

// Carrefour

enum ErrorCodes{
	UNDEFINED_ERROR = 0,
	TRANSACTION_NOT_ALLOWED,
	USER_CANCELLED,
	CARD_IS_NOT_SUPPORTED,
	TIME_OUT,
	INVALID_RESPONSE
};

struct TLV{
	std::string tag;
	int len;
	std::string value;
	TLV(){
		tag="";
		len =0;
		value="";
	}
};

enum class CommandType
{
	START,
	SETUP_LINK,
	CLEAR_AID_LIST,
	SUBMIT_AID,
	CLEAR_PUBLIC_KEYS,
	SUBMIT_PUBLIC_KEYS,
	REVOKE_PUBLIC_KEYS,
	EMV_PIN_BYPASS,
	CONFIGURING_DISPLAY,
	SETTING_AMOUNT_DOL,
	SETTING_ONLINE_DOL,
	SETTING_RESPONSE_DOL,
	EXCHANGE_KEY,
	SELECT_CURRENCY,
	START_EMV_TRX,
	GET_EMV_TRX_DATA,
	COMPLETE_EMV_TRX,
	STOP_EMV_TRX,
};
/////////////////////////////
	enum class ProfileProps{
		PRIMARY_IP=0,
		PRIMARY_PORT,
		SECONDRY_IP,
		SECONDRY_PORT,
		NETWORK
	};
	enum class ActiveMediaModes{
		AUTH= 0,
		DCC,
		TMS,
		TMSAPP,
		UPG,
		RM,
		MPGS,
		IPN
	};

	enum AllowedServices{
		SaleService =0,
		PreAuthService,
		CashService,
		OfflineService,
		RefundService,
		AdjustService,
		BalanceInquiryService,
		VoidService,
		CheckLRCService,
		KeyedService,
		MultiplierService,
		ConsecutiveService,
		LuhnCheckService,
		ServiceCodeCheckService,
		ExpiryDateCheckService,
		PINService,
		ReversalService,
		FleetPaymentService,
		InstallmentService,
		MobilePruchService
	};
    enum CommErrorCodes
    {
        commSuccess,           ///< Success in Communicating with Host
        commInitError,         ///< Failure in initialing the communication
        commConnectError,      ///< Comm Connect failure (Host Connect Failure)
        commGetFDError,        ///< Failure in getting the Socket Descriptor
        commSendError,         ///< Failure in sending the data to Host
        commRecvError,         ///< Failure in Receiving the data from the Host
        commDisconnectError    ///< Comm Disconnect failure (Host DisConnect Failure)
        
    };

	enum CID_INFO
	{
		TC = 0x40,
		ARQC = 0x80,
		AAC = 0x00
	};

	enum TransactionState
	{
		INITIAL = 0,
		CARD_CAPTURE = 1,
		CONFIGURE_CVM_COMPLETE = 2,                                                
		HOST_CONTACT = 3,
		HOST_COMM_IN_PROGRESS = 4,
		HOST_COMM_COMPLETE = 5,
		PRINT_MERCH_COPY_COMPLETE =6,
		PROCESS_SIGNATURE_COMPLETE=7,
		PRINT_CUST_COPY_COMPLETE=8,
		AUTO_SETTLEMENT_IN_PROGRESS =10,
		SETTLEMENT_REQUEST_SENT=11,
		REVERSAL_IN_PROGRESS=12,
		PRINT_SETTLEMENT_COMPLETE=13,
		OFFLINE_PROCESS_COMPLETE=16,
		COMPLETED =17,

		ERROR = 1000
	};

	enum TransactionType
	{
		UNDEFINED = 0,

		TRANSACTIONS_MENU,
		BATCH_MENU,
		REPORTS_MENU,
		FUNCTIONS_MENU,
		DCC,
		PURCHASE,
		CASH_OUT,
		REFUND,
		PRE_AUTH,
		PURCHASE_OFFLINE,
		COMPLETION,
		INSTALLMENT,
		CANCELLATION,
		TIP_ADJUST,
		VOID,
		LOGON,
		RKI,
		MANUAL_SETTLEMENT,
		PRINT_DUPLICATE,
		PRINT_LAST_TRX, //--Mirna--280222 //--EMAD--070722--
		DETAILED_REPORT,
		SUMMRY_REPORT,
		BATCH_HISTORY,
		AUTO_SETTLEMENT,
		FORCED_SETTLEMENT,
		FORCED_CONFIG_SETTLEMENT,
		MEMORY_FULL_SETTLEMENT,
		REPORTS,
		REPORT_SUBTOTALS,
		REPORT_DETAIL,
		REPORT_LAST_SETTLEMENT,
		REPORT_TERMINAL_STAT,
		REPORT_TIPS_TOTAL,
		REPORT_TIPS_DETAIL,
		REPORT_PENDING_OFFLINES,
		REPORT_CONFIG,
		REPORT_CONFIG_TERMINAL,
		REPORT_CONFIG_CARDS,
		REPORT_CONFIG_AID,
		REPORT_CONFIG_SCHEMES,
		REPORT_EMV_DEBUG,
		BATCH_TOTAL,
		BATCH_REVIEW,
		VOUCHER_ENTRY,
		VOUCHER_ENTRY_PURCHASE,
		VOUCHER_ENTRY_REFUND,
		MERCHANT_DEPOSIT,
		REPRINTS,
        REPRINT_LAST,
		REPRINT_ANY,
		MANUAL_CONFIG_UPDATE,
		REVERSAL,
		CLEAR_REVERSAL,
		CLEAR_ADVICE,
		UPLOAD_ADVICE,
		CLEAR_OFFLINES,
		BOOT,
        PREIDLE,
        IDLE,
		RESET_TERMINAL,
		CONTACT_VHQ_SERVER,
		SOFTWARE_UPDATE,
		SCHEDULED_CONFIG,
		UNDER_CONSTRUCTION,
		ADD_SERVER,
		MODIFY_SERVER,
		DELETE_SERVER,
		SERVER_PASSWORD,
		SELECT_COMMS,
		SELECT_NII,
		DIAL_SETTINGS,
		IP_SETTINGS,
		GPRS_SETTINGS,
		USER_MANAGEMENT,
		DEBUG_LOGS,
		REPORT_USER_TOTALS,
		ABOUT,
		DISPLAY_TEST,
		MSR_TEST,
		SMARTCARD_TEST,
		CONTACTLESS_TEST,
		PRINTER_TEST,
		KEYPAD_TEST,
		COMM_TEST,
		CALIBRATE_SCREEN_TEST,
		PFR,
		MEMORY_INFO,
		CLEAR_BATCH,
		WORKING_KEY,
		TERMINAL_SETUP,
		COMMS_SETTINGS,
		EDIT_CONFIG,
		TMS_MENU,
		TMS_PART,
		TMS_INIT,
		TMS_FULL,
		TMS_SWITCH_VERICENTER,
		TMS_SWITCH_ADK,
		EDIT_DATETIME,
		EDIT_DATE,
		EDIT_MONTH,
		EDIT_DAY,
		EDIT_TIME,
		EDIT_MINUTE,
		PASSWORD_REPORT,
		REPORTS_MANAGER,
		COMM_REPORT,
		CONFIG_REPORT,
		SETTELMENT_TRAILER,
		TEST,
		KEY_MANAGER,
		EDIT_TERMID_MENU,		//Alhassan_271119

		EDIT_APPNAME_MENU,		//Alhassan_271119
		SELECTAPP,
		//UPG
		 UPG_GEN_QR,
		 UPG_CHCKPAYMENT,
		 UPG_REFUND,
		 UPG_DETAILS,
		 UPG_SUMMARY,
		 UPG_MENU,
		 UPG_R2PAY,
		 //IPN
		 IPN_MENU,
		 IPN_CREATEKEY,
		 IPN_GENERATEPAYORDER,
		 IPN_REFUND,
		 IPN_PAYORDERNOTFICATION,
		 IPN_ORDERCANCEL,
		 IPN_FORCECLOSURE,
		 IPN_REFUND_INQ,
		 IPN_DETAILS,
		 IPN_SUMMARY,
		 IPN_DUPLICATE,
		 //COM TECK
		 SELECT_TECH,
		 TECK_AUTO,
		 TECK_2G,
		 TECK_3G,
		 TECK_4G,
		 CASHIER_MENU,
		 CASHIER_STATUS,
		 CASHIER_START,
		 CASHIER_STOP,
		GET_DATA,
		CVV_NOT_PROVIDED,
		CVV_PRESENT_BUT_ILLEGIBLE,
		CVV_NO_CVV2_VALUE_IS_PRESENT,
		UPG_LAST_TRX_INQ, //--EMAD--131220--
		UPG_FILTER_TRX,    //--EMAD--310121--
		RM_GEO,
		MPGS_PURCHASE,
		MPGS_VOID,
		MPGS_REFUND,
		MPGS_INSTALMENT,
		MPGS_PREAUTH,
		MPGS_COMPLETION,
		MPGS_RETRIEVE,
		MPGS_REVERSAL,
		SWITCH_SIM,
		// Should be at last
		TRANSACTION_END

	};
	
	enum TransactionStatus
	{
		UNKNOWN = 0,
		APPROVED,
		DECLINED,
		CANCELLED,
	};

	enum AccountType
	{
	    DEFAULT = 0,
		SAVINGS = 10,
		CHEQUE = 20,
		CREDIT = 30
	};

	enum CardType
	{
	    CREDIT_CARD = 1,
	    DEBIT_CARD,
	    DUAL_CARD,
	    CHARGE_CARD
	};

	enum PinStatus
	{
		PIN_NOT_PROMPTED = 0,
		PIN_PROMPTED_AND_CANCELLED,
		PIN_PROMPTED_AND_TIMEDOUT,
		PIN_PROMPTED_AND_ENTERED,
		PIN_PROMPTED_AND_BYPASSED
	};

	struct SerializedStruct {
		std::list<std::string> fieldNames;
		std::list<std::string> fieldValues;
	};

	enum ConfigDldType
	{
		CFG_DLD_NOTREQUIRED,
	    IMMEDIATE,
	    SCHEDULED,
		FORCE=9
	};

	// These are the transaction thresholds.
	// They are used to handle memory full settlements
	enum MemoryFullTransactionThresholds
	{
        TRANSACTION_THRESHOLD_1 = 950,
        TRANSACTION_THRESHOLD_2 = 1000
	};

}//namespace common

#endif //SHARED_COMMON_H_
