/*
 * IAcquirer.h
 *
 *  Created on: 23/06/2014
 *      Author: LionelB1
 */

#ifndef IACQUIRER_H_
#define IACQUIRER_H_

#include <string.h>
#include <iso8583/dl_base.h>
#include "Framework\Core\Shared\GenericDataContainer.h"
#include "AcquirerTags.h"
#include "Framework\AppComponents\MessagePacker\IMessagePackerFactory.h"
#include "Framework\AppComponents\Config\IConfigProcessor.h"
#include "Framework\Core\Shared\Common.h"
#ifndef SUCCESS
#define    SUCCESS    0x00000000
#endif

#define MEDIA_ETHERNET  "ETH"
#define MEDIA_GPRS      "GPRS"
#define MEDIA_WIFI 		"WIFI"
#define MEDIA_DIAL 		"ETH_FALLBACK"
enum RKI_LOGON_STATES			//Todo[Muni] - This needs to be moved to SPSAcquirer
{
    STATE_UNDEFINED = 0,
    STATE_RKI_191,
    STATE_RKI_192,
    STATE_RKI_193,
    STATE_RKI_COMPLETE,
    STATE_LOGON_REQUIRED,
    STATE_LOGON_COMPLETE,
    STATE_KEY_EXCHANGE_REQUIRED,
    STATE_KEY_EXCHANGE_COMPLETE,
};

typedef enum
{
    HOST_APPROVED = 1,    	// Transaction approved by host
    HOST_DECLINED,       	// Transaction declined by host
    PROCESS_SIGNATURE,   	// Transaction requires signature verification
    RKI_REQUIRED            // Host Requires RKI
}HostDecision;

/**
 * @brief This class abstracts out selection of acquirer and message exchange with host.
 */
class IAcquirer
{
    public:
        IAcquirer();

        IAcquirer(IMessagePackerFactory *factory):messagePackerFactory(factory) {}
        virtual ~IAcquirer(){
                	if(messagePackerFactory)
                	{
                		delete messagePackerFactory;
                		messagePackerFactory=NULL;
                	}
                }
        //virtual ~IAcquirer();
        /**
        * @brief Process logon request
        *
        * @param[in,out] TxnDataContainer   Transaction data container with transaction details
        */
        virtual int ProcessRKI(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer) = 0;
        virtual int GetWorkingKeyState() = 0;
        virtual int ProcessLogon(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer) = 0;
        virtual void SetLogonFlowCallBack(void (*CallBack)(transaction::GenericDataContainer* TxnDataContainer)) = 0;

        /**
        * @brief Process payment request
        *
        * @param[in,out] TxnDataContainer   Transaction data container with transaction details
        */

        //RM
        virtual int ProcessRM(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer){return 0;};
        virtual int ProcessQR(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer) {return 0;};
        virtual int ProcessPayment(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer) = 0;
        virtual int ProcessMPGSPayment(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer) = 0;
        virtual int ProcessIPN(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer) {return 0;};
        ////////////////////////////////////////////////////////////////////////////////////////////////////
        virtual int ProcessSettlement(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer) = 0;
        virtual int ProcessReversal(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer,bool aUpdateCurrentTXN=true) = 0;
        virtual int ProcessReversalMPGS(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer,bool aUpdateCurrentTXN=true) = 0;
        virtual int ProcessReversal_RetrieveMPGS(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer,bool aUpdateCurrentTXN=true) = 0;
        virtual int ProcessAdvices(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer) = 0;
        virtual int ProcessConfigDownload(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer) { return 0; }
        virtual int ProcessConfigImplementation() { return 0; }
        virtual int Connect(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer) = 0;
        virtual int ConnectAsync(transaction::GenericDataContainer& /*[out]*/TxnDataContainer) = 0;
        virtual int ConnectWait(transaction::GenericDataContainer& /*[out]*/TxnDataContainer) = 0;
        virtual int ConnectAsyncWait(transaction::GenericDataContainer& /*[out]*/TxnDataContainer,common::ActiveMediaModes mode=common::ActiveMediaModes::AUTH) = 0;
        virtual int Disconnect(void) = 0;
        virtual int FetchUPGReport(common::TransactionType type){return -1;};
        virtual bool GetMerchantID(std::string& Value) = 0;
        virtual bool GetTerminalID(std::string& Value) = 0;
        virtual bool GetBatchNumber(long& Value) = 0;
        virtual int Select(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer) = 0;
        virtual int IncrementStan(void) = 0;
        virtual int GetStan(long& Value) = 0;


        virtual int SetStan(long Value) = 0;
        virtual IConfigProcessor *getConfigProcessor() { return NULL; }

        virtual IConfigProcessor *GetConfigProcessor() { return NULL; }
        virtual int get(std::string key,std::string &value,std::string connectionMedia = "",int profileNumber = 0) { return 0; }
        virtual int set(std::string key,std::string value,std::string connectionMedia = "",int profileNumber = 0) { return 0; }


        virtual void SetRKIRequired() = 0;
        virtual int GetRKIState()=0;

        virtual int SetConnectionString(std::string &strConnectionString) = 0;

        virtual int ReverseLastTxn() = 0;
        virtual int ClearReversal() = 0;
        virtual int FetchTxnToVoid(transaction::GenericDataContainer& /*[in,out]*/AdviceTxnData, long aTxnNumber)=0;
        virtual int FetchTxn(transaction::GenericDataContainer& /*[in,out]*/AdviceTxnData, long aTxnNumber){return -1;};
        virtual int FetchIPNTxn(transaction::GenericDataContainer& /*[in,out]*/AdviceTxnData, long aTxnNumber){return -1;};
        virtual int FetchTxnAmricana(transaction::GenericDataContainer& /*[in,out]*/AdviceTxnData, std::string refNum){return -1;};
        virtual int FetchReversal(transaction::GenericDataContainer& /*[in,out]*/ReversalTxnData, bool &reversalAvailable)=0;
        virtual int FetchReport(common::TransactionType type){return -1;};
        virtual int GetApprovedTransactionCount() = 0;
    	virtual int FetchApprovedTxn(transaction::GenericDataContainer& /*[in,out]*/AdviceTxnData, bool &adviceAvailable)=0;
    	virtual int FetchApprovedTxn(transaction::GenericDataContainer& /*[in,out]*/AdviceTxnData, bool &adviceAvailable,bool &aFromStart)=0;
        //--HSHM--190418-- fetch configuration from config.db
        virtual void FetchAcquirerConfig(){}
        //--HSHM--190418-- Commit configuration to config.db
        virtual void CommitAcquirerConfig(){}

        virtual int GetExchangeRate(transaction::GenericDataContainer& TxnDataContainer) =0 ;
        virtual int SelectCurrency(const common::Amount& txnAmount, const common::Amount& dccAmount,const std::string& resMessage,std::string& margin, const std::string& exchRate )=0;
        virtual void IncrementBatchNumber()=0;
        virtual void AttachAvailableNetworkInterfaces(){return;};

        virtual int FetchIPNReport(common::TransactionType type){return -1;};

    protected:
        IMessagePackerFactory *getMessagePackerFactory() { return messagePackerFactory ; }
        IConfigProcessor *configProcessor;
    private:
        IMessagePackerFactory *messagePackerFactory ;

};


#endif /* IACQUIRER_H_ */
