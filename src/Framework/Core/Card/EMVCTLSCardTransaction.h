/*
 * EMVCTLSCardTransaction.h
 *
 *  Created on: Jul 4, 2014
 *      Author: kasin1
 */

#ifndef NO_CONTACTLESS

#ifndef EMVCTLSCARDTRANSACTION_1_H_
#define EMVCTLSCARDTRANSACTION_1_H_

#include "Card.h"
#include <emv/EMV_CTLS_Interface.h>
#include <emv/E2E_EMV_CTLS_Serialize.h>
#include <emv/btlv.h>
#include "CardTags.h"

namespace card
{

class EMVCTLSCardTransaction: public card::ICard
{
public:
    EMVCTLSCardTransaction();
    virtual ~EMVCTLSCardTransaction();

public:
    virtual int InitSession();
    virtual int CloseSession();

    virtual _CardEntryMode getCardKind() { return CTLS; }

    virtual int StartCardTransaction();
    virtual int ContinueCardTransaction();
    virtual int CompleteCardTransaction();
    virtual int ExcuteCardTransaction(int transactionId, unsigned char *inData, unsigned short inDataSize,
            unsigned char *outData, unsigned short & outDataSize);
    virtual int CheckCard();
    virtual int GetOnlinePin();

    void waitForCardPresent();
    void demoPinParams();

private:
    void UpdateHostResponse();
    void UpdateTxnType();
    void UpdateAdditionalTags();
    int SetupTransaction();
    int SelectAccount(EMV_CTLS_TRANSRES_TYPE & transResult);
    int UpdateCardData(EMV_CTLS_TRANSRES_TYPE & transResult);
    void UpdateEmvData(EMV_CTLS_TRANSRES_TYPE & transResult, GenACProcessingType genACType = Gen_AC_Unknown);
    void LogTrxResults(EMV_CTLS_TRANSRES_TYPE* pxTransRes);

private:
    typedef struct EMV_TRX_CTLS_LOG_STRUCT
    {
      EMV_CTLS_TRANSRES_TYPE xEMVTransRes;
      unsigned char  ucRefNum[3];       // DF04
      EMV_ADK_INFO eEMVInfo;
    } EMV_TRX_CTLS_LOG_REC;

    int m_IsInitialized;

    unsigned char m_ReaderId;
    unsigned char m_PinResult[2];

    EMV_ADK_INFO m_EmvStatus;
    // parameters for start transaction ()
    EMV_CTLS_START_TYPE m_xEMVStartData;
    EMV_CTLS_STARTRES_TYPE m_xSelectRes;

    // parameters for continue online
    EMV_CTLS_HOST_TYPE m_xEMVOnlineType;

    // transaction recorder (including the result of the transaction delivered from EMVContinueOffline and EMVContinueOnline)
    EMV_TRX_CTLS_LOG_REC  m_xTrxRec;

    // parameters for terminal data and for data of the selected application
    EMV_CTLS_TERMDATA_TYPE m_xTerminalConfig;
 //   EMV_CTLS_APPLIDATA_TYPE m_xAppliData;

    // for demo pin params
    card::PinParams pinParams;

};

} /* namespace card */
#endif /* EMVCTLSCARDTRANSACTION_H_ */

#endif /* NO_CONTACTLESS */
