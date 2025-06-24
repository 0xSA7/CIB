//  AcquirerMessageData.h
//  VrX
//
//  Created by Iyappan Arunachalam on 4/16/14.
//
//

#ifndef AcquirerMessageData_
#define AcquirerMessageData_

#include <iostream>
#include <map>
// include time.h. For VRX its time2.h for VOS its time.h (std from linux)
#ifdef _VRXEVO
#include <time2.h>
#endif

#ifdef _VOS
#include <time.h>
#endif
#include "Framework\Core\Shared\GenericDataContainer.h"
#include "iso8583/dl_iso8583.h"
#include <sys/types.h>
#include "AcquirerTags.h"
#include "Framework\Core\Shared\AppException.h"
#include "Framework\AppComponents\MessagePacker\ISO8583MessagePacker.h"
#include "Framework\AppComponents\MessagePacker\JSONMessagePacker.h"
#include "AcquirerMessageDataError.h"
#include "Framework\AppComponents\Journal\IJournal.h"

//Tags Used to communicate with ADK-Security
#define TAG_PKSP_MOD 			"\xDF\x01"
#define TAG_PKSP_EXP 			"\xDF\x02"
#define TAG_PKTCU_EXP 			"\xDF\x02"
#define TAG_SSKMAN_PKTCU_MOD 	"\xDF\x03"
#define TAG_SSKMAN_PKTCU_EXP 	"\xDF\x04"
#define TAG_RANDOM_NUM			"\xDF\x05"
#define TAG_DATE_TIME_STAMP		"\xDF\x06"
#define TAG_SSKTCU_DATA			"\xDF\x07"
#define TAG_KI_VARIANT_FLAG		"\xDF\x08"
#define TAG_KI_KCA				"\xDF\x09"
#define TAG_KI_KMACH			"\xDF\x0A"
#define TAG_AIIC				"\xDF\x0B"
#define TAG_eKIAn_PPASN			"\xDF\x0C"
#define TAG_MAC_DATA			"\xDF\x0D"
#define TAG_eKIA_KEK1			"\xDF\x0F"
#define TAG_eKIA_KEK2			"\xDF\x10"
#define TAG_KEK_VARIANT_FLAG	"\xDF\x11"
#define TAG_eKEKn_KMACr			"\xDF\x12"
#define TAG_eKEKnV48_KMACs		"\xDF\x13"
#define TAG_eKEKnV22_KDr		"\xDF\x14"
#define TAG_eKEKnV44_KDs		"\xDF\x15"
#define TAG_eKEKnVxx_KPP		"\xDF\x16"
#define TAG_PPID	 			"\xDF\x17"
#define TAG_KVC_KIA				"\xDF\x19"
#define TAG_KVC_KEK1			"\xDF\x1A"


#define MSG_ID_TAG		0xD00
#define FIELD_1_TAG		0xD01
#define FIELD_2_TAG		0xD02
#define FIELD_3_TAG		0xD03
#define FIELD_4_TAG		0xD04
#define FIELD_5_TAG		0xD05
#define FIELD_7_TAG		0xD07
#define FIELD_11_TAG	0xD0B
#define FIELD_12_TAG	0xD0C
#define FIELD_13_TAG	0xD0D
#define FIELD_14_TAG	0xD0E
#define FIELD_18_TAG	0xD12
#define FIELD_19_TAG	0xD13
#define FIELD_22_TAG    0xD16
#define FIELD_23_TAG    0xD17
#define FIELD_24_TAG    0xD18
#define FIELD_25_TAG    0xD19
#define FIELD_30_TAG    0xD1E
#define FIELD_32_TAG	0xD20
#define FIELD_35_TAG	0xD23
#define FIELD_37_TAG	0xD25
#define FIELD_38_TAG	0xD26
#define FIELD_39_TAG	0xD27
#define FIELD_41_TAG	0xD29
#define FIELD_42_TAG	0xD2A
#define FIELD_44_TAG	0xD2C
#define FIELD_46_TAG	0xD2E
#define FIELD_48_TAG	0xD30
#define FIELD_49_TAG  	0xD31
#define FIELD_50_TAG	0xD32
#define FIELD_52_TAG	0xD34
#define FIELD_54_TAG	0xD36
#define FIELD_55_TAG	0xD37
#define FIELD_56_TAG  	0xD38
#define FIELD_57_TAG  	0xD39
#define FIELD_58_TAG  	0xD3A
#define FIELD_59_TAG  	0xD3B
#define FIELD_60_TAG	0xD3C
#define FIELD_62_TAG	0xD3E
#define FIELD_63_TAG	0xD3F
#define FIELD_64_TAG	0xD40
#define FIELD_68_TAG	0xD44
#define FIELD_70_TAG	0xD46
#define FIELD_71_TAG    0xD47
#define FIELD_72_TAG    0xD48
#define FIELD_74_TAG    0xD4A
#define FIELD_75_TAG    0xD4B
#define FIELD_76_TAG    0xD4C
#define FIELD_77_TAG    0xD4D
#define FIELD_86_TAG    0xD56
#define FIELD_87_TAG    0xD57
#define FIELD_88_TAG    0xD58
#define FIELD_89_TAG    0xD59
#define FIELD_97_TAG    0xD61
#define FIELD_101_TAG   0xD65
#define FIELD_109_TAG   0xD6D
#define FIELD_110_TAG   0xD6E
#define FIELD_128_TAG	0xD80


#ifndef SUCCESS
#define    SUCCESS    0x00000000
#endif


#define HEX_sSK_PKtcu_MOD_LEN           256
#define HEX_sSK_PKtcu_EXP_LEN           256
#define HEX_PKtcu_EXP_LEN               256
#define HEX_sSKtcu_Data_LEN             256
#define CC_PPID_LEN                     8
#define CC_KEK_LEN                      16
#define CC_PPASAN_LEN                   8
#define HEX_SINGLE_LENGTH_SIZE          8
#define HEX_DOUBLE_LENGTH_SIZE          16
#define HEX_AIIC_LEN                    6
#define ePPASN_LEN                      4
#define MAX_BUFF                        1024
#define CC_KEK_LEN                      16
#define CC_PPASAN_LEN                   8
#define KVC_KEK1_LEN                    3
#define KVC_KIA_LEN                     3

struct MessageParams
{
    std::string SecondaryBitmap;
    std::string ProcCode;
    std::string NMIC;
};

struct ProcessingCode{
    common::TransactionType TxnType;
    std::string ProcCode;
};

static ProcessingCode PROC_CODE[] = {
    {common::PURCHASE,                 "00xx00"},
    {common::PRE_AUTH,                 "xx0000"},
    {common::COMPLETION,               "00xx00"},
    {common::CANCELLATION,             "00xx00"},
    {common::CASH_OUT,                 "01xx00"},
    {common::TIP_ADJUST,               "02xx00"},
    {common::VOUCHER_ENTRY_PURCHASE,   "00xx00"},
    {common::VOUCHER_ENTRY_REFUND,     "2000xx"},
    {common::REFUND,                   "2000xx"},
    {common::MERCHANT_DEPOSIT,         "2000xx"},
    {common::VOID,         			   "02xx00"},
	{common::RKI,         			   "92xx00"},
	{common::MANUAL_SETTLEMENT,        "92xx00"},
	{common::AUTO_SETTLEMENT,          "92xx00"},
	{common::SETTELMENT_TRAILER,       "96xx00"},
	{common::PURCHASE_OFFLINE,         "00xx00"},
	{common::INSTALLMENT,	           "00xx00"},
	{common::DCC,			           "97xx00"},
    {common::TRANSACTION_END,          "000000"}
};

class AcquirerMessageDataConfigParams
{
public:
	AcquirerMessageDataConfigParams()
	{
		businessDayTerminal = "0000";
		nii = "524";
		emvEnabled = true;
		ctlsEnabled = true;
		aiic = "00000579944";
		currencyCode = "36";
		umtOffsetAction = 0;
		umtOffsetInMinutes = 0;
	}

	AcquirerMessageDataConfigParams& operator=(const AcquirerMessageDataConfigParams& other) // copy assignment
	{
		if (this != &other)
		{
			businessDayTerminal = other.businessDayTerminal;
			nii = other.nii;
			emvEnabled = other.emvEnabled;
			ctlsEnabled = other.ctlsEnabled;
			aiic = other.aiic;
			currencyCode = other.currencyCode;
			umtOffsetAction = other.umtOffsetAction;
			umtOffsetInMinutes = other.umtOffsetInMinutes;
	    }
	    return *this;
	}


	int FetchAcquirerMessageDataConfigParams();
public:
	std::string businessDayTerminal;	// CONFIG_HOST_MERCHANT_CONFIG_BUSINESS_DAY_TERMINAL = "0000"
	std::string nii;					// CONFIG_ACQUIRER_NII = "524" - "Network International Identifier"
	bool emvEnabled;					// CONFIG_EMV_TERM_CONFIG_EMV_ENABLED = "1"
	bool ctlsEnabled;					// CONFIG_EMV_TERM_CONFIG_CONTACTLESS_ENABLED = "1"
	std::string aiic;					// CONFIG_ACQUIRER_AIIC = "00000579944"
	std::string currencyCode;			// CONFIG_TERMINAL_CURRENCY_CODE = "36" // Looks like Australia currency.
	int umtOffsetAction;				// CONFIG_TERMINAL_UMT_OFFSET_ACTION = "0"
	int umtOffsetInMinutes;				// CONFIG_TERMINAL_UMT_OFFSET_IN_MINUTES = "0"
	std::string password;				// CONFIG_USER_CONFIG_PASSWORD = "0000"
}; //class AcquirerMessageDataConfigParams

class CIBAcquirerMessageData : public _MessagePacker::ISO8583MessagePacker::IAcquirerMessageData
{

public:
    static const short SC_CmdTimeOut = 0x30;                         // timeout of the command in Security Module
    static const int SC_APITimeOut = 20000;                           //timeout for receiving of answer in milliseconds
    static const short HostID = 2;                             //Host Id to set
    static const short KeyTypeTCURSAPublic = 4;                   //Key Type for getting TCU RSA Public Key
    static const short KeyTypeEncryptedKI = 13;                   //Key Type for getting Encrypted KI (Format 0)
    static const short KeyTypeKVCOfKIA = 17;                       //Key Type for getting KVC of KIA
    static const short KeyTypeEncryptedPPASN = 16;                 //Key Type for getting Encrypted PPASN

	CIBAcquirerMessageData(const AcquirerMessageDataConfigParams& configParams);
	virtual ~CIBAcquirerMessageData();

	// get the value of a Field
	virtual void GetFieldValue ( DL_UINT16  /*[in]*/msgId, DL_UINT16 /*[in]*/fieldNum, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength );
	// set the value of a Field
	virtual void SetFieldValue ( DL_UINT16  /*[in]*/msgId, DL_UINT16 /*[in]*/fieldNum, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength );

	void setTransactionDataContainer(transaction::GenericDataContainer* /*[in]*/TxnDataContainer);

	void setJournalReference(journal::IJournal *journalReference);

	transaction::GenericDataContainer* getTransactionDataContainer(void);

	void setMessageParams(MessageParams* /*[in]*/MsgDef);

	void Initialize(void); 

	void GetRequestData(std::map<int, std::string> &ReqData);

	void GetResponseData(std::map<int, std::string> &RespData);

	int AddTLV(char* buffer, int bufferSize, unsigned int bufferUsed, const char * tag, unsigned int tagSize, const char * value, unsigned int valueSize);

	static int FindTLV(const char* buffer, int bufferSize, const char * tag, unsigned int tagSize, char* value, unsigned int maxValueSize);

    int DaysInAMonth(int month, int year);

	int GetHostTotals();

	void FetchAcquirerMessageDataConfigParams();//--HSHM--190418--
private:
	//
	common::TransactionType m_Type;
	transaction::GenericDataContainer *m_dataContainer;
	MessageParams *m_messageParams;
	AcquirerMessageDataConfigParams m_configParams;
	journal::IJournal *m_journalReference;
	std::map<int, std::string> RequestData;
	std::map<int, std::string> ResponseData;

	//Host Total Params
	int CreditsNumber;
	int CreditsRevNumber;
	int DebitsNumber;
	int DebitsRevNumber;
	common::Amount CreditsAmount;
	common::Amount CreditsRevAmount;
	common::Amount DebitsAmount;
	common::Amount DebitsRevAmount;
	common::Amount NetSettlementAmount;
	common::Amount CreditsFeeAmount;
	common::Amount DebitsFeeAmount;
	int GetProcessingCode(std::string &SProcCode);

	void GetField1Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField2Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	int GetField3Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField4Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField5Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField7Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField11Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField12Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField13Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField14Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField18Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField19Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField22Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField23Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);
	
	void GetField24Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField25Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField30Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField32Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField35Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField37Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField38Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField39Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField41Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField42Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField46Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField48Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField49Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField50Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField52Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField54Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField55Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField56Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	int  GetField60Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);
	void Get500Field60Value(std::string& fieldValue, DL_UINT16& fieldLength);
	void Get320Field60Value(std::string& fieldValue, DL_UINT16& fieldLength);
	
	void GetField62Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);
	void GetField63Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);
	void Get0500Field63Value(/*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);
	void GetInstallmentField63Value(/*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);
	int Get191Field60Value(/*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	int Get192Field60Value(/*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);
	
	int Get193Field60Value(/*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	int Get001or101Field60Value(/*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField64Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField70Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField71Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField72Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField74Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField75Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField76Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField77Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField86Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField87Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField88Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField89Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

	void GetField97Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

    void GetField101Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

    void GetField109Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

    void GetField110Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

    void GetField128Value(DL_UINT16  /*[in]*/msgId, /*[out]*/std::string& fieldValue, /*[out]*/DL_UINT16& fieldLength);

    void SetField3Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength );

    void SetField4Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength );

    void SetField5Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength );

    void SetField7Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength );

	void SetField11Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength );

	void SetField12Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength );

	void SetField13Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength );

	void SetField14Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength );

	void SetField18Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength );

	void SetField19Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength );

	void SetField24Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength );

	void SetField32Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength );

	void SetField37Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength );

	void SetField38Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength );

	void SetField39Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength );

	void SetField41Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength );

	void SetField42Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength );

	void SetField44Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength );

	void SetField46Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength );

	void SetField50Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength );

	void SetField97Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength );

	void SetField55Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength );

	void SetField56Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength );

	void SetField57Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength );

	void SetField58Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength );

	void SetField59Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength );

	void SetField60Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength );
	
	void SetField62Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength );

	void SetField64Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength );

	void SetField68Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength );

	void SetField70Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength );

	void SetField71Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength );
    void SetField72Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength );
    void SetField101Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength );
    void SetField128Value( DL_UINT16  /*[in]*/msgId, std::string /*[in]*/fieldValue, /*[in]*/DL_UINT16 fieldLength );

    std::string intToString(DL_SINT32 /*[in]*/value, size_t /*[in]*/width = 0);

    int CalculateHHMMValue(int inputValue, int inputOffsetValue, int inputModulus, int& outputValue);

    int CalculateMMDDValue(int inputValue, int inputOffsetValue, int inputModulus, int& outputValue);

    void ConvertToUMTDate(struct tm dateAndTime, struct tm& UMTDateAndTime);
    std::vector<std::string> InitializeMandateTagList(transaction::GenericDataContainer & txnData);
    std::vector<std::string> InitializeTagListCtls(transaction::GenericDataContainer & txnData);
    bool AppendTLV(std::string tag, std::string & tlv, transaction::GenericDataContainer & txnData);
    int DeserializeSchemeAdditionalTags(transaction::GenericDataContainer & txnData);
};
class QRMessageData : public _MessagePacker::JSONMessagePacker::IAcquirerMessageData{
public:
	QRMessageData(const AcquirerMessageDataConfigParams& configParams);
	virtual ~QRMessageData();
	// get the value of a Field
	virtual void GetFieldValue ( uint16_t fieldNum, std::string& fieldValue, uint16_t& fieldLength );
	// set the value of a Field
	virtual void SetFieldValue (  uint16_t fieldNum, std::string fieldValue, uint16_t fieldLength );

	void setTransactionDataContainer(transaction::GenericDataContainer* /*[in]*/TxnDataContainer);

	transaction::GenericDataContainer* getTransactionDataContainer(void);

//	void setMessageParams(MessageParams* /*[in]*/MsgDef);

	void Initialize(void);

	void GetRequestData(std::map<std::string, std::string> &ReqData);

	void GetResponseData(std::map<std::string, std::string> &RespData);


private:
	common::TransactionType m_Type;
	transaction::GenericDataContainer *m_dataContainer;

	AcquirerMessageDataConfigParams m_configParams;

	std::map<std::string, std::string> RequestData;
	std::map<std::string, std::string> ResponseData;

	/*
 	 *	 |           		  |         |     	|    |
			AmountTrxn 		  | Integer | 1-15	| M  | The amount in piasters to be
	                            		|     	|    |encoded at QR data and should
							    		|     	|    |be greater than zero
 	 */
	void GetField_AmountTrxn_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void SetField_AmountTrxn_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);

	/*--------------------------------------------------------------------
	Currency   		  | Integer | 3-3 	| M  | The Transaction Currency shall
	           	   	  |         |     	|    | conform to [ISO 4217] and shall
							    |	  	|    | contain the 3-digit numeric
							    |	  	|    | representation of the currency.
							    |	  	|    | For example, EGP is
							    |	  	|    | represented by the value "818"
	 */
	void GetField_Currency_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void SetField_Currency_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);

	/*--------------------------------------------------------------------
	MerchantReference | String  | 0-300 | O  | Merchant Reference for this
	 */
	void GetField_MerchantReference_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void SetField_MerchantReference_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);

	/*
	-------------------------------------------------------------------						 					 | transaction
	TahweelQR 		  | Boolean | 4-5   | M  | QR to contain Tahweel
											 | merchant data
	 */
	void GetField_TahweelQR_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void SetField_TahweelQR_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);

	/*--------------------------------------------------------------------
	mVisaQR 		  | Boolean | 4-5   | M  | QR to contain mVisa merchant
	 */
	void GetField_mVisaQR_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void SetField_mVisaQR_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);

	/*												data
	--------------------------------------------------------------------
	MerchantId 		  | String 	| 11-18 | M  | The UPG merchant ID
	 */
	void GetField_MerchantId_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);

	/*--------------------------------------------------------------------
	TerminalId 		  | String  | 6-8   | M  | The UPG terminal ID
	 */
	void GetField_TerminalId_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);

	/*--------------------------------------------------------------------
	DateTimeLocalTrxn | String  | 12-12 | M  | The request execution date and
											   time with format
											   ï¿½YYMMDDHHMMSSï¿½ and it
											   should be unique per terminal
											   requests
	 */
	void GetField_DateTimeLocalTrxn_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);


	/*--------------------------------------------------------------------
	Validity 		  | String  | 0-15   | O |Transaction validity in minutes.
											  If not provided, defaults to
									    	  system default configuration
									          ConsumerMobileNumber String 0-25 O Encode consumer mobile
											  number at QR data. To prompt
											  the consumer for this value,
											  please set field value with
											  "***".
	 */
	void GetField_Validity_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void SetField_Validity_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);

	/*--------------------------------------------------------------------
	LoyaltyNumber     | String  | 0-25   | O |Encode loyalty number at QR
											  data. To prompt the consumer
											  for this value, please set field
											  value with "***".
	 */
	void GetField_LoyaltyNumber_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);


	/*--------------------------------------------------------------------
	CustomerLabel 	  | String  | 0-25   | O | Encode customer label at QR
											   data. To prompt the consumer
												for this value, please set field
												value with "***".
    */
	void GetField_CustomerLabel_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);

	/*--------------------------------------------------------------------
	PurposeOfTransaction | String  | 0-25  | O |Encode purpose of transaction
												at QR data. To prompt the
												consumer for this value, please
												set field value with "***".
	 */
	void GetField_PurposeOfTransaction_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);


	/*--------------------------------------------------------------------
	BillNumber 	       | String  | 0-25   | O | Encode bill number at QR data.
												To prompt the consumer for
												this value, please set field value
												with "***".
	 */
	void GetField_BillNumber_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);

	/*--------------------------------------------------------------------
	Tip				   |  Boolean| 4-5    | C | Encode special value at QR to
												have mobile application to
												prompt the consumer to input
												tip amount. Absent if the
												request has
												ConvenienceFeeFixed or
												ConvenienceFeePercentage
	 */
	void GetField_Tip_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);


	/*--------------------------------------------------------------------
	ConvenienceFeeFixed |Decimal | 1-15  | C  |The convenience fee fixed
												amount in piasters to be
												encoded at QR data. Absent if
												the request Tip enabled or has
												ConvenienceFeePercentage
	 */
	void GetField_ConvenienceFeeFixed_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);


	/*--------------------------------------------------------------------
	ConvenienceFeePercentage | Decimal | 1-5  | C  |The convenience fee
													percentage to be encoded at
													QR data. Only two decimal
													places allowed. Absent if the
													request Tip enabled or has
													ConvenienceFeeFixed
	 */
	void GetField_ConvenienceFeePercentage_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);


	/*
	--------------------------------------------------------------------
	SecureHash  			| String  | 20-250  | M  |	A keyed hash message
														authorization code (HMAC) is aD
	 */
	void GetField_SecureHash_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);

	/*
	--------------------------------------------------------------------

	Message 				  String     0-250   M  The message describes the
								 	 	 	 	 	 transaction execution result
	 */
	void GetField_Message_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void SetField_Message_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);

	/*
	TxnDate 				  String      12-12   O The QR transaction initiation
								 	 	 	 	     datetime
	 */
	void SetField_TxnDate_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);

	/*
	Success     			  Boolean      4-5    M  True, if the QR transaction initiated
													 successfully
	 */
	void SetField_Success_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);

	/*
	ISOQR 	                  String     150-500  M  The QR code formatted in ISO.
	*/
	void GetField_ISOQR_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void SetField_ISOQR_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);

	/*
	MName       			  String      1-250   M The UPG merchant name
	 */
	void SetField_MName_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);

	/*
	SystemReference 		  Integer     1-10    M  QR initiated UPG transaction ID.
												  This fields will be used at check
												   payment status request so that in
													success payment it enables you to
													replace QR with transaction
													receipt. Also, this field value is
													encoded at QR data as Reference
													label and consumer mobile
													application send it back to backend
													server for transaction
													confirmation.
	*/
	void GetField_SystemReference_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void SetField_SystemReference_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);

	/*----------------------------------------------------------------------
	NetworkReference 		  String 		10-36 M Tahweel transaction ID in case of
													original transaction is Tahweel
													transaction. Or mVisa reference
													number in case of original
													transaction is mVisa transaction.
													Absent if the request includes value
													for TxnId
	*/
	void GetField_NetworkReference_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void SetField_NetworkReference_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);

	/*-----------------------------------------------------------------------
	RefundReason    		String          0-250 O The refund reason
	*/
	void GetField_RefundReason_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);

	/*-----------------------------------------------------------------------
	ReceiverAccountNumber   String           9-14 O Registered
													Consumer/Merchant Mobile
													Number or Merchant Id for
													Tahweel transactions and
													masked mVisa card number
													for mVisa transactions
	*/
	void SetField_ReceiverAccountNumber_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);

	/*-----------------------------------------------------------------------

	ReceiverName 			String 			1-64 O Receiver consumer name as
													per receiver scheme response
													for Tahweel transactions or
													receiver name for mVisa
													transactions
	 */
	void SetField_ReceiverName_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);

	/*-----------------------------------------------------------------------

	ReceiverScheme 			String 			3-20 O Receiver Tahweel Scheme
													Name
	 */
	void SetField_ReceiverScheme_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);

	/*-----------------------------------------------------------------------

	MobileNumber 			String 			9-14 M (consumer mobile number,
													or merchant mobile
													number, or Tahweel
													merchant ID) registered at
													Tahweel to receive the R2P
													request
	*/
	void GetField_MobileNumber_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void SetField_MobileNumber_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);

	/*-----------------------------------------------------------------------

	IsPaid 					Boolean          4-5 M Transaction payment
													status
	*/
	void SetField_IsPaid_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);

	/*-----------------------------------------------------------------------

	PaidThrough 			String 			4-50 M The source of transaction
							  	  	  	  	  	  	  execution (Card, Tahweel,
							  	  	  	  	  	  	  mVisa)

	*/
	void GetField_PaidThrough_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void SetField_PaidThrough_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);

	/*-----------------------------------------------------------------------

	Payer 					String 			9-16 O Masked card number in
							 	 	 	 	 	   case of (card or mVisa)
												  transaction or (mobile
													number or Tahweel
													merchant ID) in case of
													Tahweel transaction
	*/
	void SetField_Payer_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);

	/*-----------------------------------------------------------------------

	PayerName 				String        0-100 O payer name that
												  confirmed/paid the
												  transaction
	*/
	void SetField_PayerName_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);

	/*-----------------------------------------------------------------------

	Scheme 					String 		  3-20  O  payer Tahweel Scheme
													Name for Tahweel
													transactions
	*/
	void SetField_Scheme_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);

	/*-----------------------------------------------------------------------

	SystemTxnId 			String 		  10-14 O The transaction Id in UPG.

	*/
	void SetField_SystemTxnId_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);


	/*-----------------------------------------------------------------------

	IsTahweelQR 			Boolean		 4-5 M True if the returned QR contain
												Tahweel block
	*/
	void SetField_IsTahweelQR_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);

	/*-----------------------------------------------------------------------

	IsmVisaQR 				Boolean 	4-5 M True if the returned QR contain
													mVisa block
	*/
	void SetField_IsmVisaQR_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	/*FetchType 					String 		1-1 					M 				0 = Fetch by Transaction
																																				Number
																																				1 = Fetch for Merchant
																																				2 = Fetch within dates range
																																				 */

	void GetField_FetchType_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
		/*DisplayLength 				String 		1-5	 				M 				Number of Transactions
																											required to be returned for the
																											request
																											*/
		void GetField_DisplayLength_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
		/*DisplayStart 					String 		1-5 					M 				The index to start fetch data
																																							from
																																							*/
		void GetField_DisplayStart_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);


	/*DateFrom 			String 				12-12 				O 				The transaction execution date
																																		and time with format
																																		â€œyyyyMMddâ€� to start search
																																		from
				-----------------------------------------------------------------------

																																		*/
		void GetField_FromDate_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	/*DateTo 					String 				12-12 				O 				The transaction execution date
																																		and time with format
																																		â€œyyyyMMddâ€� to end search to
				-----------------------------------------------------------------------

																																		*/
		void GetField_ToDate_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);

		/*Transactions
			 *The array of transactions returned from
			applying search parameters
			 */

		void SetField_Transactions_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);


};

class RM_MessageData : public _MessagePacker::JSONMessagePacker::IAcquirerMessageData{
public:
	RM_MessageData(const AcquirerMessageDataConfigParams& configParams);
	virtual ~RM_MessageData();
	// get the value of a Field
	virtual void GetFieldValue ( uint16_t fieldNum, std::string& fieldValue, uint16_t& fieldLength );
	// set the value of a Field
	virtual void SetFieldValue (  uint16_t fieldNum, std::string fieldValue, uint16_t fieldLength );

	void setTransactionDataContainer(transaction::GenericDataContainer* /*[in]*/TxnDataContainer);

	transaction::GenericDataContainer* getTransactionDataContainer(void);

//	void setMessageParams(MessageParams* /*[in]*/MsgDef);

	void Initialize(void);

	void GetRequestData(std::map<std::string, std::string> &ReqData);

	void GetResponseData(std::map<std::string, std::string> &RespData);


private:
	common::TransactionType m_Type;
	transaction::GenericDataContainer *m_dataContainer;

	AcquirerMessageDataConfigParams m_configParams;

	std::map<std::string, std::string> RequestData;
	std::map<std::string, std::string> ResponseData;

	void GetField_Vendor_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_TermType_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_TermSerial_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_StatMsgInterval_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_Software_Ver_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_Software_UTD_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_Software_LUDT_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_Firmware_Ver_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_Firmware_UTD_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_Firmware_LUDT_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);

	void GetField_AppData_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_TermID_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_MerchantID_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_MasterApp_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_Config_Ver_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_Config_UTD_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_TraceNo_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_Config_LUDT_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_BatchData_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_AppDataprepare_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_TNeeded_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_TEnquiry_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_TChoosed_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_TicketID_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_AutoTicket_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_TVisit_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_TVisitorId_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_SimData_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_CellTowersData_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
};
class MPGS_MessageData : public _MessagePacker::JSONMessagePacker::IAcquirerMessageData{
public:
	MPGS_MessageData(const AcquirerMessageDataConfigParams& configParams);
	virtual ~MPGS_MessageData();
	// get the value of a Field
	virtual void GetFieldValue ( uint16_t fieldNum, std::string& fieldValue, uint16_t& fieldLength );
	// set the value of a Field
	virtual void SetFieldValue (  uint16_t fieldNum, std::string fieldValue, uint16_t fieldLength );

	void setTransactionDataContainer(transaction::GenericDataContainer* /*[in]*/TxnDataContainer);

	transaction::GenericDataContainer* getTransactionDataContainer(void);

//	void setMessageParams(MessageParams* /*[in]*/MsgDef);

	void Initialize(void);

	void GetRequestData(std::map<std::string, std::string> &ReqData);

	void GetResponseData(std::map<std::string, std::string> &RespData);


private:
	common::TransactionType m_Type;
	transaction::GenericDataContainer *m_dataContainer;

	AcquirerMessageDataConfigParams m_configParams;

	std::map<std::string, std::string> RequestData;
	std::map<std::string, std::string> ResponseData;


	///GetField
//----------------------------
	void GetField_apiOperation_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//----------------------------
	void GetField_transaction_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//----------------------------
	void GetField_currency_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//----------------------------
	void GetField_amount_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//----------------------------
	void GetField_source_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//----------------------------
	void GetField_sourceOfFunds_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//----------------------------
	void GetField_type_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//----------------------------
	void GetField_provided_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//----------------------------
	void GetField_card_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//----------------------------
	void GetField_number_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//----------------------------
	void GetField_expiry_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//----------------------------
	void GetField_month_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//----------------------------
	void GetField_year_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//----------------------------
	void GetField_emvRequest_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//----------------------------
	void GetField_TAG_82_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//----------------------------
	void GetField_TAG_95_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//----------------------------
	void GetField_TAG_9F02_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//----------------------------
	void GetField_TAG_9A_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//----------------------------
	void GetField_TAG_5F2A_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//----------------------------
	void GetField_TAG_9F1A_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//----------------------------
	void GetField_TAG_9F10_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//----------------------------
	void GetField_TAG_9F34_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//----------------------------
	void GetField_TAG_9F36_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//----------------------------
	void GetField_TAG_9C_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//----------------------------
	void GetField_TAG_9F26_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//----------------------------
	void GetField_TAG_9F27_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//----------------------------
	void GetField_TAG_9F37_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//----------------------------
	void GetField_TAG_9F33_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//----------------------------
	void GetField_posTerminal_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//----------------------------
	void GetField_inputCapability_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//----------------------------
	void GetField_panEntryMode_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//----------------------------
	void GetField_pinEntryCapability_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//----------------------------
	void GetField_location_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//----------------------------
	void GetField_lane_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//----------------------------
	void GetField_attended_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//----------------------------
	void GetField_serialNumber_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
//----------------------------
	void GetField_onlineReasonCode_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
	void GetField_cardPresenceCapability_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
	void GetField_authorizationMethod_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
	void GetField_address_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
	void GetField_country_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
	void GetField_City_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
	void GetField_gatewayEntryPoint_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
	void GetField_merchant_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
	void GetField_order_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
	void GetField_creationTime_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
	void GetField_id_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
	void GetField_status_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
	void GetField_totalAuthorizedAmount_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
	void GetField_totalCapturedAmount_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
	void GetField_totalRefundedAmount_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
	void GetField_cardholderActivated_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
	void GetField_response_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
	void GetField_gatewayCode_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
	void GetField_result_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
	void GetField_brand_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
	void GetField_emvResponse_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
	void GetField_TAG_4D3E_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
	void GetField_TAG_5A2F_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
	void GetField_fundingMethod_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
	void GetField_issuer_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
	void GetField_scheme_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
	void GetField_timeOfRecord_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
	void GetField_acquirer_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
	void GetField_receipt_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
	void GetField_terminal_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
	void GetField_version_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
	void GetField_sequenceNumber_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
	void GetField_frequency_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
	void GetField_airline_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);

	//----------------------------------------------------
	//SetField
	//----------------------------
		void SetField_response_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
		void SetField_result_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
		void SetField_sourceOfFunds_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
		void SetField_transaction_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
		void SetField_order_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
		void SetField_posTerminal_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
		void SetField_error_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
		void SetField_id_ACQ_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
		void SetField_Merchantid_ACQ_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
		void SetField_receipt_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------
		void SetField_terminal_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	//----------------------------



};

class IPNMessageData : public _MessagePacker::JSONMessagePacker::IAcquirerMessageData{
public:
	IPNMessageData(const AcquirerMessageDataConfigParams& configParams);
	virtual ~IPNMessageData();
	// get the value of a Field
	virtual void GetFieldValue ( uint16_t fieldNum, std::string& fieldValue, uint16_t& fieldLength );
	// set the value of a Field
	virtual void SetFieldValue (  uint16_t fieldNum, std::string fieldValue, uint16_t fieldLength );

	void setTransactionDataContainer(transaction::GenericDataContainer* /*[in]*/TxnDataContainer);

	transaction::GenericDataContainer* getTransactionDataContainer(void);


	void Initialize(void);

	void GetRequestData(std::map<std::string, std::string> &ReqData);

	void GetResponseData(std::map<std::string, std::string> &RespData);


private:
	common::TransactionType m_Type;
	transaction::GenericDataContainer *m_dataContainer;

	AcquirerMessageDataConfigParams m_configParams;

	std::map<std::string, std::string> RequestData;
	std::map<std::string, std::string> ResponseData;

	void GetField_api_key_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_terminal_id_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_merchant_id_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_currency_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_amount_cents_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_gateway_type_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_integration_type_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_terminal_integration_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_payment_token_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_transaction_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_source_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_transaction_id_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_merchant_reference_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_original_transaction_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void GetField_additional_reference_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);

	void SetField_success_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void SetField_message_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void SetField_qr_code_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void SetField_data_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void SetField_id_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void SetField_payment_token_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);
	void SetField_pending_Value(/*[out]*/std::string& fieldValue, /*[out]*/uint16_t& fieldLength);

};

#endif /* defined(AcquirerMessageData_) */
