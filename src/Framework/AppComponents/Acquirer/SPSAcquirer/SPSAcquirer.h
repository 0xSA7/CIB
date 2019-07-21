#if 0
//  Acquirer.h
//  VrX
//
//  Created by Sandeep Kakkar on 4/21/14.
//
//

#ifndef _ACQUIRER_H_
#define _ACQUIRER_H_

#ifdef _VRXEVO
#include <svc_net.h>
#endif


#include <vector>
#include <string>
#include <map>
#include <sys/types.h>
#include "Framework\AppComponents\Acquirer\IAcquirer.h"
#include "Framework\Core\Shared\ResponseCode.h"
#include "Framework\AppComponents\Acquirer\Protocol.h"
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Core\Utilities\bcd_utils.h"
#include "SPSAcquirerError.h"
#include "Framework\Core\Shared\GenericDataContainer.h"
#include "Framework\Presentation\UI\UIDefines.h"
#include "Framework\AppComponents\Journal\IJournal.h"


#include <sec/libseccmd.h>

using namespace _protocol;
class AcquirerMessageData ;
class IMessagePackerFactory ;
namespace _MessagePacker
{
	class AS2805MessagePacker ;
}

#ifndef SUCCESS
#define    SUCCESS    0x00000000
#endif


#define    ACTION_ADD_OFFSET_TIME    0x0C


#define SPS_MSG_SIZE				1024
#define MESSAGE_BLOCK_SIZE			8
#define CONNECTION_PROFILE_SIZE		20
#define MSG_HEADER_LENGTH			17


enum MessageID
{
    MSGID_UNDEFINED = 0,
    MSGID_9820_191,
    MSGID_9820_192,
    MSGID_9820_193,
    MSGID_1800_001,
    MSGID_1820_101,
    MSGID_1200,
    MSGID_1100,
    MSGID_1220,
    MSGID_1221,
    MSGID_1420,
    MSGID_1421,
    MSGID_1304,
    MSGID_1520,
    MSGID_1521,
    MSGID_END
};

enum ResponseCodeStatus
{
    RESPONSE_CODE_FOUND=0,
    RESPONSE_CODE_NOTFOUND
};

struct BitmapDef
{
    MessageID MsgID;
    DL_MSG_PARAM *ReqParams;
    DL_MSG_PARAM *RspParams;
    std::string SecondaryBitmap;
    std::string NMIC;
    bool MACEnabled;
    bool EncryptionEnabled;
};

namespace transaction
{
    class GenericDataContainer ;
}

class SPSAcquirerConfigParams
{
public:
	SPSAcquirerConfigParams()
	{
		networkProfilePath = "com/networks/SPS/";
		connectionProfilePath = "com/con/SPS/";
		hostRspTimeout = 30;
		firstLogonTime = "";
		sslEnabled = "1";
		media = "";
		rkiState = 1;
		batchNumber = 1;
		terminalBusinessDate = "1231";//"0000";
		hostBusinessDate = "1231";//"0000";
		nii = "524";
		privacyLevel = "F";
		cardAcceptorId = "123456789123456";
		acquirerId = "123";
		trickelFeedLimit = 1;
		keyExchangeState = 7;
		logonState = 5;
		stan = 1;
		currencyCode = "36";
		lastSettlementInfo = 0;
		lastAutoSettleDate = "";
		failedSettlementRetryCount = 0;
		settlementState = 0;
		umtOffsetAction = 0;
		umtOffsetInMinutes = 0;
		configUpdateType = "0";
		configImplIndicator = 0;
		configUpdateState = 0;
		terminalConfigRequired = 1;
		merchantName = "Dr Max Payne";
		terminalID = "";
		spsParametersStatus = "I";
	}

	SPSAcquirerConfigParams& operator=(const SPSAcquirerConfigParams& other) // copy assignment
	{
		if (this != &other)
		{
			networkProfilePath = other.networkProfilePath;
			connectionProfilePath = other.connectionProfilePath;
			hostRspTimeout = other.hostRspTimeout;
			firstLogonTime = other.firstLogonTime;
			sslEnabled = other.sslEnabled;
			media = other.media;
			rkiState = other.rkiState;
			batchNumber = other.batchNumber;
			terminalBusinessDate = other.terminalBusinessDate;
			hostBusinessDate = other.hostBusinessDate;
			nii = other.nii;
			privacyLevel = other.privacyLevel;
			cardAcceptorId = other.cardAcceptorId;
			acquirerId = other.acquirerId;
			trickelFeedLimit = other.trickelFeedLimit;
			keyExchangeState = other.keyExchangeState;
			logonState = other.logonState;
			stan = other.stan;
			lastSettlementInfo = other.lastSettlementInfo;
			lastAutoSettleDate = other.lastAutoSettleDate;
			failedSettlementRetryCount = other.failedSettlementRetryCount;
			settlementState = other.settlementState;
			umtOffsetAction = other.umtOffsetAction;
			umtOffsetInMinutes = other.umtOffsetInMinutes;
			configUpdateType = other.configUpdateType;
			configImplIndicator = other.configImplIndicator;
			configUpdateState = other.configUpdateState;
			terminalConfigRequired = other.terminalConfigRequired;
			merchantName = other.merchantName;
			terminalID = other.terminalID;
			spsParametersStatus = other.spsParametersStatus;
			
		
	    }
	    return *this;
	}

public:

    std::string connectionProfilePath;//CONFIG_ACQUIRER_CONNECT_PROFILE_PATH = "com/con/SPS/"
    std::string networkProfilePath; //CONFIG_ACQUIRER_NETWORK_PROFILE_PATH = "com/networks/SPS/"
    int hostRspTimeout; //CONFIG_TERMINAL_TRANSACTION_TIMEOUT = 30
	std::string firstLogonTime;//CONFIG_HOST_MERCHANT_CONFIG_FIRST_LOGON_TIME = ""
	std::string sslEnabled; //CONFIG_ACQUIRER_SSL_ENABLED = "1";
	std::string media; //CONFIG_ACQUIRER_ACTIVE_MEDIA = "";
	int rkiState; //CONFIG_ACQUIRER_RKI_STATE = 1
	long batchNumber; //CONFIG_HOST_MERCHANT_CONFIG_BATCH_NUMBER = 1
	std::string terminalBusinessDate; //CONFIG_HOST_MERCHANT_CONFIG_BUSINESS_DAY_TERMINAL = "0000"
	std::string hostBusinessDate; ////CONFIG_BUSINESS_DAY_HOST = "0000"
	std::string cardAcceptorId; //CONFIG_HOST_MERCHANT_CONFIG_CARD_ACCEPTOR_ID = "123456789123456"
	std::string acquirerId; //CONFIG_ACQUIRER_TERMINAL_ID = "123"
	std::string nii; // CONFIG_ACQUIRER_NII = "524" - "Network International Identifier"
	std::string privacyLevel; //CONFIG_TERMINAL_PRIVACY_LEVEL = "F" 
	int trickelFeedLimit; //CONFIG_ACQUIRER_TRICKLE_FEED_LIMIT = 1
	int keyExchangeState; //CONFIG_ACQUIRER_KEY_EXCHANGE_STATE = 7
	int logonState; //CONFIG_MERCHANT_LOGON_STATE = 5
	long stan;
	std::string currencyCode;			// CONFIG_TERMINAL_CURRENCY_CODE = "36" // Looks like Australia currency.
	long lastSettlementInfo; //CONFIG_MERCHANT_LAST_SETTLEMENT_INFO = 0
	std::string lastAutoSettleDate; //CONFIG_MERCHANT_LAST_AUTO_SETTLE_DATE = ""
	int failedSettlementRetryCount; //FAILED_SETTLEMENT_RETRY_COUNT
	int settlementState; // CONFIG_MERCHANT_SETTLEMENT_STATE = 0
	int umtOffsetAction;				// CONFIG_TERMINAL_UMT_OFFSET_ACTION = "0"
	int umtOffsetInMinutes;				// CONFIG_TERMINAL_UMT_OFFSET_IN_MINUTES = "0"
	std::string configUpdateType; // CONFIG_TERMINAL_CONFIG_UPDATE_TYPE = "0"
	int configImplIndicator; //CONFIG_IMPL_INDICATOR = 0
	int configUpdateState; // CONFIG_UPDATE_STATE = 0
	int terminalConfigRequired; //TERMINAL_CONFIG_REQUIRED = 1
	std::string merchantName; // CONFIG_MERCHANT_MERCHANT_NAME = "Dr Max Payne"
	std::string terminalID;
	std::string spsParametersStatus; //CONFIG_SPS_PARAMETERS_STATUS = "I"
	std::string strConnectionString;
	
}; //class SPSAcquirerConfigParams

class SPSAcquirer: public IAcquirer
{

  public:
    static const short KeyTypeSponsorRSAPublic = 5;           //Key Type for Updating Sponsorer Key
    static const short KeyTypeSponsorMaster = 6;              //Key Type for Updating Acquirer Key
    static const short KeyTypeAcquirerMaster = 9;             //Key Type for Updating Master Key
    static const short KeyTypeAcquirerSession = 11;            //Key Type for Updating Session Key
    static const short KeyTypeKVCOfKEK1 = 18;                  //Key Type for getting KVC of KEK1    SPSAcquirer(IMessagePackerFactory *factory);
    static const short EncryptionModeCBC = 0;                  //Message Encryption mode - CBC
    static const short MACModeAS2804_6_4 = 1;                  //MAC calculation mode AS2804.6.4
    static const short PADByte = 0xFF;                         //Pad data to use for padding message
    static const int DefaultTimeout = 60;
    static const int AdditionalRKITime = 120;

    /**
    * @brief This method executes Remote Key Injection, Logon and Key Exchange. 
    * @details This method will always forces the execution of all Remote Key Injection, Logon 
    * and Key Exchange regardless of their status.
    *
    * @return SUCCESS if succesful with Remote Key Injection, Logon and KeyExchange .
    *	Error code in case of failure. The calling reference will be responsible for dealing with the 
    *	type of failure and responding accordingly.
    */
    int ProcessRKI(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);

    static SPSAcquirer* getInstance(IMessagePackerFactory *factory, const SPSAcquirerConfigParams& configParams);

    /**
    * @brief This method executes Logon always. Remote Key Injection and Key Exchange if required. 
    * @details This method will always forces the execution of Logon regardless of itsstatus. 
    * Remote Key Injection and Key Exchange will be executes only if required.
    *
    * @return SUCCESS if succesful with Remote Key Injection, Logon and KeyExchange .
    *	Error code in case of failure. The calling reference will be responsible for dealing with the 
    *	type of failure and responding accordingly.
    */
    int ProcessLogon(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);
    void SetLogonFlowCallBack(void (*CallBack)(transaction::GenericDataContainer* TxnDataContainer));
    int ProcessPayment(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);
    int ProcessSettlement(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);
    int ProcessReversal(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);
    int ProcessAdvices(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);
    int Connect(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);
    int ConnectAsync(transaction::GenericDataContainer& /*[out]*/TxnDataContainer);
    int ConnectWait(transaction::GenericDataContainer& /*[out]*/TxnDataContainer);
    int Disconnect(void);
    bool GetMerchantID(std::string& Value);
    bool GetTerminalID(std::string& Value);
    int Select(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);
    int IncrementStan(void);
    int GetStan(long& Value);
    int SetStan(long Value);
    static int GetPPID(std::string& SpsPPID);
	/**
	 * @brief This method returns the path for infoDb
	 *
	 */
    void SetRKIRequired();
    int GetRKIState();
    static int InitializeSecModule();
    int  GetWorkingKeyState() {}
  private:

    void (*LogonFlowCallBack)(transaction::GenericDataContainer* TxnDataContainer);
    _MessagePacker::AS2805MessagePacker* ptrMsgPacker;
    static SPSAcquirer* ptrSPSAcquirerInstance;
	SPSAcquirerConfigParams m_configParams; 
    AcquirerMessageData *ptrSPSAcqMsgData;
    journal::IJournal *journal;
    common::TransactionType TransactionType;
    _protocol::Protocol *SPSHost;
    std::map<int, std::string> ReqData;
    std::map<int, std::string> RespData;
    std::map<std::string, ResponseCode> SPSRespCodeTable;
	std::map<std::string, ResponseCode> SPSSettleRespCodeTable;
    std::string ConnectionProfile;
    std::string ConnectionProfilePath;
    std::string NetworkProfilePath;
    static bool SecInitialized;
    int HostRspTimeout;
	bool kiReady;
	
	
    SPSAcquirer(IMessagePackerFactory *factory, const SPSAcquirerConfigParams& configParams);
    SPSAcquirer(SPSAcquirer const &Obj){};
    // de-allocating memory as req
    // returns: none 
     ~SPSAcquirer();
	void getConfigParams(SPSAcquirerConfigParams& configParams); 
    int GetMessageHeader(DL_UINT8*  /*[out]*/MessageHeader, DL_UINT16& /*[out]*/ HeaderLength, bool EncryptionEnabled, transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);
    int BuildMessage(MessageID MsgID, DL_UINT8* MessageBuf, DL_UINT16& MessageSize, transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);
    int ParseResponse(MessageID MsgID, DL_UINT8* MessageBuf, DL_UINT16 MessageSize);
    int AnalyseRKIResponse(transaction::GenericDataContainer& /*[out]*/TxnDataContainer);
    int AnalyseLogonResponse(transaction::GenericDataContainer& /*[out]*/TxnDataContainer);
    int AnalysePaymentResponse(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);
    int AnalyseSettlementResponse(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);
    int AnalyseReversalResponse(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);
    int AnalyseAdviceResponse(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);
    int AnalyseBaseResponse(transaction::GenericDataContainer& /*[out]*/TxnDataContainer);
    int ValidateField(int FieldId);
    void Asc2bcd(unsigned char * dst, char * src, unsigned int ascLen);
    int GetRKIMsgID(int state , MessageID &ID);
    int GetTransactionMsgID(transaction::GenericDataContainer /*[in]*/TxnDataContainer, MessageID &ID);
    int AnalyseRKIField60(int /*[in]*/NMIC, transaction::GenericDataContainer& /*[out]*/TxnDataContainer);
    int AnalyseLogonField60(int /*[in]*/NMIC,transaction::GenericDataContainer& /*[out]*/TxnDataContainer);
    int UpdateSponsorKey(const std::string FieldData);
    int UpdateAcquirerKey(const std::string FieldData);
    int UpdateMasterKey(const std::string FieldData);
    int UpdateTerminalTime(const std::string FieldData);
    int GetField60BusinessDate(const std::string FieldData, std::string& BuisinessDate);
    int UpdateSessionKeys(const std::string FieldData);
    int Bcd_To_Hex(char *Buffer, size_t BufferLength, std::string &OutValue);
    int SyncDateAndTime(char * UMTDate, char * UMTTime, char UMTOffsetAction, char *UMTOffsetInMinutes);
    int UpdateSystemDate(struct tm DateTime);
    int GetBitmapDef(MessageID /*[in]*/ ID, BitmapDef **BmpDef );
    int InitializeSEC(void);
    int GenerateMAC(DL_UINT8* PackedMsg, DL_UINT16 MsgSize);
    int VerifyMAC(DL_UINT8* PackedMsg, DL_UINT16 MsgSize);
    int EncryptData(uint8_t* PackedMsg, uint16_t& MsgSize);
    int DecryptData(uint8_t* PackedMsg, uint16_t& MsgSize);
    void ValidateTotals(transaction::GenericDataContainer& /*[in]*/TxnDataContainer, long &txnInfo);
    int SetHostResponseText(transaction::GenericDataContainer& /*[out]*/TxnDataContainer, std::string RespCode);
    int SetHostSettleResponseText(transaction::GenericDataContainer& /*[out]*/TxnDataContainer, std::string RespCode);
    int FetchReversal(transaction::GenericDataContainer& /*[in,out]*/ReversalTxnData, bool &reversalAvailable);
    int ExecuteReversal(transaction::GenericDataContainer& /*[in,out]*/ReversalTxnData);
    int GetAdviceCount();
    int GetTransactionCount();
    int FetchAdvice(transaction::GenericDataContainer& /*[in,out]*/AdviceTxnData, bool &adviceAvailable);
    int ExecuteAdvice(transaction::GenericDataContainer& /*[in,out]*/AdviceTxnData);
    void UpdateCurrentTransaction(transaction::GenericDataContainer& /*[in,out]*/TxnData, transaction::GenericDataContainer& /*[in,out]*/childTxnData);
    void UpdateRKILogonState(void);
    void UpdateConfigState(void);
    void UpdateConfigType(void);
    void IncrementBatchNumber();
    bool isValidBusinessDay(std::string businessDay);
    void InitalizeSPSResponseCodeTable();
    void InitConnectParams();
    ResponseCodeStatus GetSPSResponseCode(const std::string rc, ResponseCode &responseCode);
    ResponseCodeStatus GetSPSSettleResponseCode(const std::string rc, ResponseCode &responseCode);
    void ProcessProtocolException(transaction::GenericDataContainer& /*[in, out]*/TxnDataContainer, int result);
    void RegisterFirstLogonTime();
	/**
	 * @brief This method executes Remote Key Injection, Logon and Key Exchange if required. 
	 * @details This method will execute Remote Key Injection, Logon and  Key Exchange only if required.
	 *
	 * @return SUCCESS if succesful with Remote Key Injection, Logon and KeyExchange .
	 *	Error code in case of failure. The calling reference will be responsible for dealing with the 
	 *	type of failure and responding accordingly.
	 */
    int ExecuteAutoLogon(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);

	/**
	 * @brief This method executes Remote Key Injection.
	 * @details This method will force the execution of  Remote Key Injection.
	 *
	 * @return SUCCESS if succesful with Remote Key Injection. Error code in case of failure. 
	 *	The calling reference will be responsible for dealing with the type of failure and 
	 *	responding accordingly.
	 */
    int ExecuteRKI(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);


	/**
	 * @brief This method executes Logon. 
	 * @details This method will force the execution of  Logon.
	 *
	 * @return SUCCESS if succesful with Logon. Error code in case of failure. 
	 *	The calling reference will be responsible for dealing with the type of failure and 
	 *	responding accordingly.
	 */
    int ExecuteLogon(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);


	/**
	 * @brief This method executes Key Exchange. 
	 * @details This method will force the execution of Key Exchange.
	 *
	 * @return SUCCESS if succesful with Key Exchange. Error code in case of failure. 
	 *	The calling reference will be responsible for dealing with the type of failure and 
	 *	responding accordingly.
	 */
    int ExecuteKeyExchange(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);

    int ExecuteSettlement(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);

    int UpdateSettlementData(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);

    std::string  getPath(std::string key,std::string connectionMedia = "",int profileNumber = 0);
    void SetAllMerchantLogonState(transaction::GenericDataContainer& /*[out]*/TxnDataContainer);

	int SetConnectionString(std::string &strConnectionString) { m_configParams.strConnectionString = strConnectionString; return 0; }
	int ReverseLastTxn() {return 0;}


};

#endif /* _ACQUIRER_H_ */
#endif
