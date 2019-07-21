/*
 * EMVCTCardTransaction.h
 *
 *  Created on: May 22, 2014
 *      Author: kasin1
 */
#ifndef NO_CONTACT

#ifndef EMVCTCARDTRANSACTION_H_
#define EMVCTCARDTRANSACTION_H_

#include "Card.h"
#include <emv/EMV_CT_Interface.h>
#include <EMV/E2E_EMV_CT_Serialize.h>
#include <emv/EMV_Common_Interface.h>
#include <EMV/btlv.h>
#include "CardTags.h"

namespace card
{
class EMVCTCardTransaction: public card::ICard
{
public:
    EMVCTCardTransaction();
    virtual ~EMVCTCardTransaction();

    virtual _CardEntryMode getCardKind() { return CONTACT; }

    virtual int InitSession();
    virtual int CloseSession();

    virtual int StartCardTransaction();
    virtual int ContinueCardTransaction();
    virtual int CompleteCardTransaction();
    virtual int ExcuteCardTransaction(int transactionId, unsigned char *inData, unsigned short inDataSize,
            unsigned char *outData, unsigned short & outDataSize);
    virtual int CheckCard();
    virtual int GetOnlinePin();

    virtual void waitForCardPresent();
    void demoPinParams();

protected:
    static void EmvCallback(unsigned char *pucSend, unsigned short sSendSize, unsigned char *pucReceive,
            unsigned short *psReceiveSize, void* extra);
private:
    bool SetupTransaction();
    bool SetupContinueCTData();
    void UpdateHostResponse();
    void UpdateTxnType();
    void UpdateAdditionalTags();
    // Re-entrant handle functions
    int PromptAccount();
    int SelectApplication();
    int ReadApplicationData();
    int GetOfflinePin();

    void UpdateEmvData(EMV_CT_TRANSRES_TYPE & transResult, GenACProcessingType genACType = Gen_AC_Unknown);
    void ParseAndUpdateAddTag(unsigned char *addTlv, unsigned short length);
    int SelectAccount();
    void UpdateIssuerICCResponse();
    bool IsAccountTypeInPDOL();
    bool IsEpalAidInCandidateList();
private:
    typedef struct EMV_TRX_CT_LOG_STRUCT
    {
      EMV_CT_TRANSRES_TYPE xEMVTransRes;
      unsigned char  ucRefNum[3];       // DF04
      EMV_ADK_INFO eEMVInfo;
    } EMV_TRX_CT_LOG_REC;

    int m_IsInitialized;

    unsigned char m_ReaderId;
    unsigned char m_PinResult[2];

    EMV_ADK_INFO m_EmvStatus;
    // parameters for start transaction (application selection processing)
    EMV_CT_SELECT_TYPE m_xEMVStartData;
    EMV_CT_SELECTRES_TYPE m_xSelectRes;

    // parameters for continue offline
    EMV_CT_TRANSAC_TYPE m_xEMVTransType;

    // parameters for continue online
    EMV_CT_HOST_TYPE m_xEMVOnlineType;

    // transaction recorder (including the result of the transaction delivered from EMVContinueOffline and EMVContinueOnline)
    EMV_TRX_CT_LOG_REC  m_xTrxRec;

    // parameters for terminal data and for data of the selected application
    EMV_CT_TERMDATA_TYPE m_xTerminalConfig;
    EMV_CT_APPLIDATA_TYPE m_xAppliData;

    std::string tag71;
    std::string tag72;
    std::string tag91;
    std::vector<std::string> aidCandidateList;


    // for demo pin params
    card::PinParams pinParams;
};

} /* namespace Card */
#endif /* EMVCTCARDTRANSACTION_H_ */

#endif
