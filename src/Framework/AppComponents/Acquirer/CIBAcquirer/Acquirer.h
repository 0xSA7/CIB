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
#include "Framework\Core\Shared\Common.h"
#include <sec/libseccmd.h>
#include <fstream>
#include "curl/curl.h"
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
	CIBMSGID_0200,
	CIBMSGID_0500,
	CIBMSGID_0800,
	CIBMSGID_0400,
	CIBMSGID_0320,
	CIBMSGID_0200_VOID,
	CIBMSGID_0100_PREAUTH,
	CIBMSGID_0200_REFUND,
	CIBMSGID_0220,
	CIBMSGID_0220_COMPLETTION,
	CIBMSGID_0200_INSTALLMENT,
	CIBMSGID_0904_DCC,
	CIBMSGID_0400_INSTALLMENT,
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

///JSON defs
enum CIBJSONMessageID
{
	CIBJSONMSGID_UNDEFINED = 0,
	//CIBJSONMSGID_UPLOADRECEIPT,
	CIBJSONMSGID_GENERATEQR,
	CIBJSONMSGID_CHCKPAYSTATUS,
	CIBJSONMSGID_REFUND,
	CIBJSONMSGID_R2PAY,
	CIBJSONMSGID_FILTER,
	CIBJSONMSGID_RM_GEO,
	CIBJSONMSGID_MPGS_PAY,
	CIBJSONMSGID_MPGS_VOID,
	CIBJSONMSGID_MPGS_REFUND,
	CIBJSONMSGID_MPGS_INSTALMENT,
	CIBJSONMSGID_MPGS_PREAUTH,
	CIBJSONMSGID_MPGS_COMPLETION,
	CIBJSONMSGID_MPGS_RETRIEVE,

	CIBJSONMSGID_END

};

struct CIBJSONBitmapDef
{
	CIBJSONMessageID MsgID;
	DL_JSON_MSG_PARAM *ReqParams;
	DL_JSON_MSG_PARAM *RspParams;
};
struct AttachNetworkData;	

///IPN
enum CIBIPNMessageID
{
	CIBIPNMSGID_UNDEFINED = 0,
	CIBIPNMSGID_CREATEKEY,
	CIBIPNMSGID_GENERATEPAYORDER,
	CIBIPNMSGID_PAYORDERNOTFICATION,
	CIBIPNMSGID_REFUND,
	CIBIPNMSGID_ORDERCANCEL,
	CIBIPNMSGID_FORCECLOSURE,
	CIBIPNMSGID_REFUNDINQUIRY,
	CIBIPNMSGID_END
};
struct CIBIPNBitmapDef
{
	CIBIPNMessageID MsgID;
	DL_IPN_MSG_PARAM *ReqParams;
	DL_IPN_MSG_PARAM *RspParams;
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
		//spsParametersStatus = "I";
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
			TransactionId=other.TransactionId;
			OrderId=other.OrderId;
			MPGSBatchNo=other.MPGSBatchNo;
			//spsParametersStatus = other.spsParametersStatus;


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
	std::string merchantAddress; // CONFIG_MERCHANT_MERCHANT_NAME = "Dr Max Payne"
	std::string merchantCity;
	std::string merchantCountry;
	std::string terminalID;
	std::string spsParametersStatus; //CONFIG_SPS_PARAMETERS_STATUS = "I"
	std::string strConnectionString;
	std::string TransactionId;//CONFIG_ACQ_TRANSACTIONID
	std::string OrderId;//CONFIG_ACQ_ORDERID
	std::string MPGSBatchNo;
}; //class AcquirerConfigParams


struct CurrInfo{
	std::string symbol, code, masterDec, visaDec;

	CurrInfo(std::string currCode) :code(currCode){}
	bool getCurrInfo(){
		bool isFound = false;

		std::string lCode="";

		DBGF_TRACE("CurrencyCode = %s", code.c_str());
		std::ifstream currenciesFile("./flash/CURRENCIESINFO.TXT");
		std::string info;
		while(currenciesFile >>info){
			//DBGF_TRACE("bin = %s", bin.c_str());
			lCode = info.substr(3,3);
			if(/*info.find(code) != std::string::npos*/ lCode == code){
				currenciesFile.close();
				DBGF_TRACE("Currency found Currency = %s", info.c_str());
				symbol = info.substr(0,3);
				masterDec = info.substr(6,1);
				visaDec = info.substr(7,1);
				isFound =true;
				break;
			}
			info.clear();
		}
		currenciesFile.close();
		return isFound;
	}
};
class Acquirer: public IAcquirer
{

  public:

	static const int DefaultTimeout = 60;
	static Acquirer* getInstance(IMessagePackerFactory *factory, const AcquirerConfigParams& configParams);
	 static void DestroyInstance();
	void SetLogonFlowCallBack(void (*CallBack)(GenericDataContainer* TxnDataContainer));
	int ProcessLogon(GenericDataContainer& /*[in,out]*/TxnDataContainer);
	int Connect(GenericDataContainer& /*[in,out]*/TxnDataContainer);
	int ConnectAsync(GenericDataContainer& /*[out]*/TxnDataContainer);
	int ConnectWait(GenericDataContainer& /*[out]*/TxnDataContainer);
	int ConnectAsyncWait(GenericDataContainer& /*[out]*/TxnDataContainer,common::ActiveMediaModes mode = common::ActiveMediaModes::AUTH);
	int Disconnect(void);
    int ProcessPayment(GenericDataContainer& /*[in,out]*/TxnDataContainer);
    int ProcessSettlement(GenericDataContainer& /*[in,out]*/TxnDataContainer);
    int ProcessReversal(GenericDataContainer& /*[in,out]*/TxnDataContainer,bool aUpdateCurrentTXN=false);
    int ProcessReversalMPGS(GenericDataContainer& /*[in,out]*/TxnDataContainer,bool aUpdateCurrentTXN=false);
    int ProcessReversal_RetrieveMPGS(GenericDataContainer& /*[in,out]*/TxnDataContainer,bool aUpdateCurrentTXN=false);
    int FetchReversal(transaction::GenericDataContainer& /*[in,out]*/ReversalTxnData, bool &reversalAvailable);
    int FetchReversalMPGS(transaction::GenericDataContainer& /*[in,out]*/ReversalTxnData, bool &reversalAvailable);
    int ExecuteReversal(transaction::GenericDataContainer& /*[in,out]*/ReversalTxnData);
    int ExecuteReversalMPGS(transaction::GenericDataContainer& /*[in,out]*/ReversalTxnData);
    int ExecuteRetrieveMPGS(transaction::GenericDataContainer& /*[in,out]*/ReversalTxnData);
    void UpdateCurrentTransaction(transaction::GenericDataContainer& /*[in,out]*/TxnData, transaction::GenericDataContainer& /*[in,out]*/childTxnData);
    int AnalyseReversalResponse(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);

    int ProcessAdvices(GenericDataContainer& /*[in,out]*/TxnDataContainer);
    static int InitializeSecModule();
    int IncrementStan(void);
    int GetStan(long& Value);
    int SetStan(long Value);
    int GetTransactionId(long& Value);
    int SetTransactionId(long Value);
    int GetOrderId(long& Value);
    int SetOrderId(long Value);
    bool GetMerchantID(std::string& Value);
    bool GetBatchNumber(long& Value);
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
    _protocol::Protocol* GetHost();
    int InitCurl();
    int CleanCurl();
    void SetCurlRespData(std::string aCurl_Resp_data_buff){mCurl_Resp_data_buff=aCurl_Resp_data_buff;};
    void AddCurlRespData(std::string aCurl_Resp_data_buff){mCurl_Resp_data_buff.append(aCurl_Resp_data_buff);};

    _protocol::Protocol *Host;

    int ParseQRResponse(CIBJSONMessageID ID, std::string aMessageBuf,
        		GenericDataContainer& /*[in,out]*/TxnDataContainer,std::map<string, std::string>& aResData);
    int AnalyseQRResponse(CIBJSONMessageID ID,
         		GenericDataContainer& /*[out]*/TxnDataContainer,std::map<std::string,std::string> &aResData);
    std::string getConnectedIP();
    void setConnectedIP(std::string ip);
    std::string getConnectedPort();
	void setConnectedPort(std::string port);

	void AttachAvailableNetworkInterfaces();
    
    int ProcessIPN(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);

    int ParseAndAnalyse(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);
    int curlIsRunning = 0;
    CURLMcode curlMCode;
    CURLM *curlm;

    CURL *mptrCurlHnd;
  private:
    std::string connectedIP;
    std::string connectedPort;
    static Acquirer* ptrAcquirerInstance;
    _MessagePacker::ISO8583MessagePacker* ptrMsgPacker;
    AcquirerConfigParams m_configParams;
    CIBAcquirerMessageData *ptrAcqMsgData;
    common::TransactionType TransactionType;
   // _protocol::Protocol *Host;

    std::string mCurl_Resp_data_buff;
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
    static std::map <int,AttachNetworkData> m_AttachedNetworks;
    //--EMAD--281221-- //--EMAD--070722--
	bool isAmricana;

	std::string RequestMessage;
	std::string ResponseMessage;

    Acquirer(IMessagePackerFactory *factory, const AcquirerConfigParams& configParams);
    Acquirer(Acquirer const &Obj){};
    ~Acquirer();
	int GetBitmapDef(CIBIPNMessageID /*[in]*/ID,CIBIPNBitmapDef **BmpDef);
    int GetBitmapDef(CIBMessageID /*[in]*/ ID, CIBBitmapDef **BmpDef );
    int GetBitmapDef(CIBJSONMessageID /*[in]*/ ID, CIBJSONBitmapDef **BmpDef );
    int GetMessageHeader(DL_UINT8*  /*[out]*/MessageHeader, DL_UINT16& /*[out]*/ HeaderLength, bool EncryptionEnabled, GenericDataContainer& /*[in,out]*/TxnDataContainer);
    void InitConnectParams();
    void InitConnectParamsDynamic(std::string &media,common::ActiveMediaModes Mode);
    int InitializeSEC(void);
    int GetTransactionMsgID(GenericDataContainer /*[in]*/TxnDataContainer, CIBMessageID &ID);
    int BuildMessage(CIBMessageID MsgID, DL_UINT8* MessageBuf, DL_UINT16& MessageSize, GenericDataContainer& /*[in,out]*/TxnDataContainer);
    void ProcessProtocolException(GenericDataContainer& /*[in, out]*/TxnDataContainer, int result);
    int ParseResponse(CIBMessageID MsgID, DL_UINT8* MessageBuf, DL_UINT16 MessageSize);
    int AnalysePaymentResponse(GenericDataContainer& /*[in,out]*/TxnDataContainer);
    int ProcessQR(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);
    int AnalyseSettlementResponse(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);
    void InitalizeCIBResponseCodeTable();
    int SetConnectionString(std::string &strConnectionString) { m_configParams.strConnectionString = strConnectionString; return 0; }
    int AnalyseBaseResponse(GenericDataContainer& /*[out]*/TxnDataContainer);
    int ValidateField(int FieldId);
    int SetHostResponseText(GenericDataContainer& /*[out]*/TxnDataContainer, std::string RespCode);
    CIBResponseCodeStatus GetSPSResponseCode(const std::string rc, ResponseCode &responseCode);

    ///RM
        int AnalyseRMResponse(
    			GenericDataContainer& /*[out]*/TxnDataContainer,std::map<std::string,std::string> &aResData);
        int BuildRMMessage(CIBJSONMessageID MsgID,
        		std::string& MessageBuf, DL_UINT16& MessageSize,
        		GenericDataContainer& /*[in,out]*/TxnDataContainer);


    	  int ParseRMResponse(CIBJSONMessageID ID, std::string aMessageBuf,
    	         		GenericDataContainer& /*[in,out]*/TxnDataContainer,std::map<string, std::string>& aResData);
    	  int GetRMTransactionMsgID(GenericDataContainer /*[in]*/TxnDataContainer, CIBJSONMessageID &ID);
    	    int ProcessRM(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);
        ///

    	    ///MPGS
    	           int AnalyseMPGSResponse(
    	       			GenericDataContainer& /*[out]*/TxnDataContainer,std::map<std::string,std::string> &aResData);
    	           int BuildMPGSMessage(CIBJSONMessageID MsgID,
    	           		std::string& MessageBuf, DL_UINT16& MessageSize,
    	           		GenericDataContainer& /*[in,out]*/TxnDataContainer);


    	       	  int ParseMPGSResponse(CIBJSONMessageID ID, std::string aMessageBuf,
    	       	         		GenericDataContainer& /*[in,out]*/TxnDataContainer,std::map<string, std::string>& aResData);
    	       	  int GetMPGSTransactionMsgID(GenericDataContainer /*[in]*/TxnDataContainer, CIBJSONMessageID &ID);
    	       	    int ProcessMPGSPayment(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);
    	       	 void GET_TRX_ORD_ID(std::string  &OrderId, std::string &TrxID);

    	       	    ///


    void IncrementBatchNumber();
    void UpdateConfigState(void);
    void UpdateConfigType(void);


    int ExecuteSettlement(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);
    int UpdateSettlementData(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);

    int SaveSettelmentDateTime();
    int GetAdviceCount(int &nTotalCount);
    int FetchAdvice(transaction::GenericDataContainer& /*[in,out]*/AdviceTxnData, bool &adviceAvailable);
    int FetchAdvice(transaction::GenericDataContainer& /*[in,out]*/AdviceTxnData, bool &adviceAvailable, int totalCount, journal::Position pos);

    int ExecuteAdvice(transaction::GenericDataContainer& /*[in,out]*/AdviceTxnData);
    //Eid 02052018
    int ExecuteGetWorkingKey(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);
    int AnalyseGetWorkeyResponse(transaction::GenericDataContainer& /*[out]*/TxnDataContainer);

    int ProcessBatchUpload(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);
    int GetApprovedTransactionCount();
    int FetchApprovedTxn(transaction::GenericDataContainer& /*[in,out]*/AdviceTxnData, bool &adviceAvailable);
    int FetchApprovedTxn(transaction::GenericDataContainer& /*[in,out]*/AdviceTxnData, bool &adviceAvailable,bool &aFromStart);
    int AnalyseTxnUploadResponse(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);
    int AnalyseAdviceResponse(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);
    int ExecuteTxnUpload(transaction::GenericDataContainer& /*[in,out]*/AdviceTxnData);
    int SendSeconed500Message(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer);
    int ReverseLastTxn();
    int ClearReversal();
    int GetReversalCount(int &nTotalCount);
    int FetchTxnToVoid(transaction::GenericDataContainer& /*[in,out]*/AdviceTxnData, long aTxnNumber);
    int FetchTxn(transaction::GenericDataContainer& /*[in,out]*/AdviceTxnData, long aTxnNumber);
    int FetchIPNTxn(transaction::GenericDataContainer& /*[in,out]*/AdviceTxnData, long aTxnNumber);
    int FetchTxnAmricana(transaction::GenericDataContainer& /*[in,out]*/AdviceTxnData, std::string refNum);
    int FetchReport(common::TransactionType type);
    int FetchUPGReport(common::TransactionType type);
    int FetchIPNReport(common::TransactionType type);


    int GetExchangeRate(transaction::GenericDataContainer& TxnDataContainer);
    int ProcessFixco(GenericDataContainer& /*[in,out]*/TxnDataContainer);
    int AnalyseDCCResponse(GenericDataContainer& /*[in,out]*/TxnDataContainer);
    int SelectCurrency(const common::Amount& txnAmount, const common::Amount& dccAmount,const std::string& resMessage,std::string& margin, const std::string& exchRate );
    int GetQRTransactionMsgID(GenericDataContainer /*[in]*/TxnDataContainer, CIBJSONMessageID &ID);
    int BuildQRMessage(CIBJSONMessageID MsgID, std::string& MessageBuf,
        		 DL_UINT16& MessageSize, GenericDataContainer& /*[in,out]*/TxnDataContainer);

    bool AttachNetworkInterface(int aInterface,std::string aNetwork);

	//IPN
	int GetIPNTransactionMsgID(GenericDataContainer /*[in]*/TxnDataContainer,CIBIPNMessageID &ID) ;
	int BuildIPNMessage(CIBIPNMessageID MsgID, std::string& MessageBuf,
		DL_UINT16& MessageSize, GenericDataContainer& /*[in,out]*/TxnDataContainer);
	int ParseIPNResponse(CIBIPNMessageID ID, std::string aMessageBuf,
		GenericDataContainer& /*[in,out]*/TxnDataContainer,std::map<string, std::string>& aResData);
	int AnalyseIPNResponse(GenericDataContainer& /*[out]*/TxnDataContainer,std::map<std::string,std::string> &aResData);
};

#endif /* _CIBACQUIRER_H_ */
