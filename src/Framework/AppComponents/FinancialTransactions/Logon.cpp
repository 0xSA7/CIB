/*
 * Logon.cpp
 *
 *  Created on: Mar 31, 2015
 *      Author: Alex Paniutin
 */

#include "Logon.h"

#include "Framework\AppComponents\AppComponents.h"
#include "Framework\AppComponents\Config\keys_config.h"
#include "Framework\Core\Shared\TransactionInfo.h"


#define LOG_CLS_LOGON

#if defined( LOG_CLS_LOGON )
    #define LG_LOGON        LOGF_TRACE
#else
    #define LG_LOGON        LOGAPI_EMPTYSTMT
#endif

namespace vfiafc
{

Logon::Logon(const TransactionParams& params)
    : Transaction(params)
{
}

Logon::~Logon()
{
}

void Logon::prepareDataContainer()
{
    LG_LOGON("entry");
    m_pTxnDC->SetDataInt(TAG_TXN_TRN_TYPE, common::LOGON);
//    dataContainer.SetDataString(TAG_TXN_TRN_NAME, tr(UI_STR_TRANSACTION_LOGON));

    config::IConfigProvider *cfg = AppComponents::getInstance()->getConfig();
    LG_LOGON("config manager");
    if (cfg == NULL)
    {
        DBGF_ERROR("Config is not setup");
        return;
    }

    m_pTxnDC->SetDataInt(TAG_TXN_TRN_STATUS, common::INITIAL);
    cfg->set(config::CONFIG_MERCHANT_LOGON_STATE, STATE_LOGON_REQUIRED);

    int batchNumber;
    cfg->get(config::CONFIG_HOST_MERCHANT_CONFIG_BATCH_NUMBER, batchNumber);
    m_pTxnDC->SetDataLong(TAG_ACQ_M_BATCH_NUMBER, batchNumber);
    LG_LOGON("done");
}

bool Logon::execute(int& extendedError)
{
    LG_LOGON("entry");

    IAcquirer* acquirer = AppComponents::getInstance()->getAcquirer();

    LG_LOGON("Check acquirer");
    if (acquirer == NULL)
    {
        DBGF_ERROR("Acquirer is not setup");
        return false;
    }

    LG_LOGON("prepareDataContainer...");
    prepareDataContainer();


//    DBGF_TRACE("DisplayProcessing...");
//    generic::StatusVC statusMsg;
//    statusMsg.setStyle(generic::WAIT_STYLE);
//    statusMsg.setTitle(tr(UI_STR_TRANSACTION_LOGON));
//    statusMsg.setHeader(tr(UI_STR_PLEASE_WAIT));
//    statusMsg.setMessage(tr(UI_STR_PROCESSING_MESSAGE));
//    statusMsg.executeAsMessage();
//    DBGF_TRACE("DisplayProcessing End");

    LG_LOGON("Select...");
    int ret = acquirer->Select(*m_pTxnDC);
    LG_LOGON("Select returned [%d]", ret);
    if (ret != SUCCESS)
    {
        extendedError = ret;
        return false;
    }

    LG_LOGON("Connect...");
    ret = acquirer->Connect(*m_pTxnDC);
    LG_LOGON("Connect returned [%d]", ret);
    if (ret != SUCCESS)
    {
        extendedError = ret;
        return false;
    }

    LG_LOGON("ProcessLogon...");
    ret = acquirer->ProcessLogon(*m_pTxnDC);
    LG_LOGON("ProcessLogon returned [%d]", ret);
    if (ret != SUCCESS)
    {
        extendedError = ret;
        return false;
    }

    LG_LOGON("processHostResponse...");
    processHostResponse();
    LG_LOGON("processHostResponse returned");
    if (ret != SUCCESS)
    {
        extendedError = ret;
        return false;
    }

    LG_LOGON("Disconnect...");
    ret = acquirer->Disconnect();
    LG_LOGON("Disconnect returned [%d]", ret);
    if (ret != SUCCESS)
    {
        extendedError = ret;
        return false;
    }

    LG_LOGON("done");
    return true;
}

void Logon::processHostResponse()
{
    LG_LOGON("entry");
    int hostDecision = 0;
    long txnInfo = 0L;

    m_pTxnDC->GetDataInt(TAG_TXN_HOST_DECISION, hostDecision);
    LG_LOGON("Host decision [%d]", hostDecision);
    m_pTxnDC->GetDataLong(TAG_TXN_INFO, txnInfo);
    LG_LOGON("transaction info [%x]", hostDecision);

    switch(hostDecision)
    {
        case HOST_APPROVED:
            LG_LOGON("host approved");
            txnInfo |= TXN_INFO_COMPLETED_ONLINE | TXN_INFO_HOST_APPROVED;
            break;

        case HOST_DECLINED:
            LG_LOGON("host declined");
            txnInfo |= TXN_INFO_COMPLETED_ONLINE | TXN_INFO_HOST_DECLINED;
            break;

        case PROCESS_SIGNATURE:
            LG_LOGON("process signature");
            txnInfo |= TXN_INFO_COMPLETED_ONLINE | TXN_INFO_HOST_APPROVED | TXN_INFO_CVM_SIGNATURE;
            break;
    }

    LG_LOGON("update the transaction info %x", txnInfo);
    m_pTxnDC->SetDataLong(TAG_TXN_INFO, txnInfo);
    LG_LOGON("done");
}

} /* namespace vfiafc */
