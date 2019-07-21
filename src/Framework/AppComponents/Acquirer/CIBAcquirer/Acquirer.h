//  Acquirer.h
//  VrX
//
//  Created by Sandeep Kakkar on 4/21/14.
//
//

#ifndef _CIBACQUIRER_H_
#define _CIBACQUIRER_H_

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
#include "AcquirerError.h"
#include "Framework\Core\Shared\GenericDataContainer.h"
#include "Framework\Presentation\UI\UIDefines.h"
#include "Framework\AppComponents\Journal\IJournal.h"
#include "Framework\AppComponents\Acquirer\CIBAcquirerMessageData.h"

#include <sec/libseccmd.h>

#define MSG_SIZE				1024

#ifndef SUCCESS
#define    SUCCESS    0x00000000
#endif

namespace _MessagePacker
{
	class ISO8583MessagePacker ;
}
using namespace transaction;
enum CIBMessageID
{
    CIBMSGID_UNDEFINED = 0,
//	CIBMSGID_9820_191,
//	CIBMSGID_9820_192,
//	CIBMSGID_9820_193,
//	CIBMSGID_1800_001,
//	CIBMSGID_1820_101,
//	CIBMSGID_1200,
//	CIBMSGID_1100,
//	CIBMSGID_1220,
//	CIBMSGID_1221,
//	CIBMSGID_1420,
//	CIBMSGID_1421,
//	CIBMSGID_1304,
//	CIBMSGID_1520,
//	CIBMSGID_1521,
	CIBMSGID_0200,
	CIBMSGID_0500,
	CIBMSGID_0800,
	CIBMSGID_0400,
	CIBMSGID_0320,
	CIBMSGID_END
};
enum CIBResponseCodeStatus
{
    CIB_RESPONSE_CODE_FOUND=0,
    CIB_RESPONSE_CODE_NOTFOUND
};
struct CIBBitmapDef
{
    CIBMessageID MsgID;
    DL_MSG_PARAM *ReqParams;
    DL_MSG_PARAM *RspParams;
    std::string SecondaryBitmap;
    std::string NMIC;
    bool MACEnabled;
    bool EncryptionEnabled;
};
class AcquirerMessageData ;

class AcquirerConfigParams
{
public:
	AcquirerConfigParams()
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
		currencyCode = "818";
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

	AcquirerConfigParams& operator=(const AcquirerConfigParams& other) // copy assignment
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

	//--HSHM--190418--
	int FetchAcquirerConfigParams();
	//--HSHM--190418--
	int CommitAcquirerConfigParams();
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
	long stan;//CONFIG_ACQUIRER_STAN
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

}; //class AcquirerConfigParams

class Acquirer: public IAcquirer
{

  public:

	 static const int DefaultTimeout = 60;
	 static Acquirer* getInstance(IMessagePackerFactory *factory, const AcquirerConfigParams& configParams);
	 void SetLogonFlowCallBack(void (*CallBack)(GenericDataContainer* TxnDataContainer));
	 int ProcessLogon(GenericDataContainer& /*[in,out]*/TxnDataContainer);
	 int Connect(GenericDataContainer& /*[in,out]*/TxnDataContainer);
	    int ConnectAsync(GenericDataContainer& /*[out]*/TxnDataContainer);
	    int ConnectWait(GenericDataContainer& /*[out]*/TxnDataContainer);
	    int Disconnect(void);
    int ProcessPayment(GenericDataContainer& /*[in,out]*/TxnDataContainer);
    int ProcessSettlement(GenericDataContainer& /*[in,out]*/TxnDataContainer);
    int ProcessReversal(GenericDataContainer& /*[in,out]*/TxnDataContainer);
    int FetchReversal(transaction::GenericDataContainer& /*[in,out]*/ReversalTxnData, bool &reversalAvailable);
    int ExecuteReversal(transaction::GenericDataContainer& /*[in,out]*/ReversalTxnData);
    void UpdateCurrentTransaction(transaction::GenericDataContainer& /*[in,out]*/TxnData, transaction::GenericDataContainer& /*[in,out]*/childTxnData);
    int AnalyseReversalResponse(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);

    int ProcessAdvices(GenericDataContainer& /*[in,out]*/TxnDataContainer);
    static int InitializeSecModule();
    int IncrementStan(void);
    int GetStan(long& Value);
    int SetStan(long Value);
    bool GetMerchantID(std::string& Value);

    bool GetTerminalID(std::string& Value);
    void SetRKIRequired();
       int GetRKIState();
       int ProcessRKI(GenericDataContainer& /*[in,out]*/TxnDataContainer);
       int GetWorkingKeyState();
       int Select(GenericDataContainer& /*[in,out]*/TxnDataContainer);
    //--HSHM--190418-- fetch configuration from config.db
    void FetchAcquirerConfig();
    //--HSHM--190418-- Commit configuration to config.db
    void CommitAcquirerConfig();
  private:
    static Acquirer* ptrAcquirerInstance;
    _MessagePacker::ISO8583MessagePacker* ptrMsgPacker;
    AcquirerConfigParams m_configParams;
    CIBAcquirerMessageData *ptrAcqMsgData;
    common::TransactionType TransactionType;
    _protocol::Protocol *Host;
    journal::IJournal *journal;
    std::map<int, std::string> ReqData;
    std::map<int, std::string> RespData;
    std::map<std::string, ResponseCode> CIBRespCodeTable;
    std::string ConnectionProfile;
    std::string ConnectionProfilePath;
    std::string NetworkProfilePath;
    static bool SecInitialized;
    bool kiReady;
    int HostRspTimeout;
    Acquirer(IMessagePackerFactory *factory, const AcquirerConfigParams& configParams);
    Acquirer(Acquirer const &Obj){};
    ~Acquirer();
    int GetBitmapDef(CIBMessageID /*[in]*/ ID, CIBBitmapDef **BmpDef );
    int GetMessageHeader(DL_UINT8*  /*[out]*/MessageHeader, DL_UINT16& /*[out]*/ HeaderLength, bool EncryptionEnabled, GenericDataContainer& /*[in,out]*/TxnDataContainer);
    void InitConnectParams();
    int InitializeSEC(void);
    int GetTransactionMsgID(GenericDataContainer /*[in]*/TxnDataContainer, CIBMessageID &ID);
    int BuildMessage(CIBMessageID MsgID, DL_UINT8* MessageBuf, DL_UINT16& MessageSize, GenericDataContainer& /*[in,out]*/TxnDataContainer);
    void ProcessProtocolException(GenericDataContainer& /*[in, out]*/TxnDataContainer, int result);
    int ParseResponse(CIBMessageID MsgID, DL_UINT8* MessageBuf, DL_UINT16 MessageSize);
    int AnalysePaymentResponse(GenericDataContainer& /*[in,out]*/TxnDataContainer);
    int AnalyseSettlementResponse(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);
    void InitalizeCIBResponseCodeTable();
    int SetConnectionString(std::string &strConnectionString) { m_configParams.strConnectionString = strConnectionString; return 0; }
    int AnalyseBaseResponse(GenericDataContainer& /*[out]*/TxnDataContainer);
    int ValidateField(int FieldId);
    int SetHostResponseText(GenericDataContainer& /*[out]*/TxnDataContainer, std::string RespCode);
    CIBResponseCodeStatus GetSPSResponseCode(const std::string rc, ResponseCode &responseCode);



    void IncrementBatchNumber();
    void UpdateConfigState(void);
    void UpdateConfigType(void);


    int ExecuteSettlement(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);
    int UpdateSettlementData(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);

    //Eid 02052018
    int ExecuteGetWorkingKey(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);
    int AnalyseGetWorkeyResponse(transaction::GenericDataContainer& /*[out]*/TxnDataContainer);

    int ProcessBatchUpload(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);
    int GetApprovedTransactionCount();
    int FetchApprovedTxn(transaction::GenericDataContainer& /*[in,out]*/AdviceTxnData, bool &adviceAvailable);
    int AnalyseTxnUploadResponse(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);
    int ExecuteTxnUpload(transaction::GenericDataContainer& /*[in,out]*/AdviceTxnData);
    int SendSeconed500Message(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);
    int ReverseLastTxn();
};

#endif /* _CIBACQUIRER_H_ */
