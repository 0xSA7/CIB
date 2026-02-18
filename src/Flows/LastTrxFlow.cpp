/*
 * LastTrxFlow.cpp
 *
 *  Created on: Feb 28, 2022
 *      Author: Mirna Mohsen
 */

#include "LastTrxFlow.h"
#include "Framework\Presentation\Controllers\TransactionNoEntryViewController.h"
#include "Framework\Presentation\Controllers\StatusVC.h"
#include "Framework\Presentation\Controllers\IdleViewController.h"
#include <log/liblog.h>
#include "Framework\AppComponents\FinancialTransactions\Refund.h"
#include "Framework\Presentation\Controllers\PresentCardViewController.h"

#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\UI\UIDefines.h"

#include "Framework\Presentation\Controllers\AlertMessageViewController.h"
#include "Framework\Core\Utilities\string_utils.h"//--HSHM--190418--

#include "Framework\AppComponents\Config\keys.h"//--HSHM--071117--
#include "Framework/AppComponents/Cashier/Cashier.h"
#include "Framework\AppComponents\Journal\VFIJournal.h"

using namespace cashier;
namespace RefPayApp {

LastTrxFlow::LastTrxFlow() : BaseFlow() {
	params.type = common::PRINT_LAST_TRX;
	params.name = "Last Trx";
	m_ptr_lastTrx=NULL;
	mTransaction_result=false;
	mCardResult=false;
#ifndef SEE_UX
	mVendingResult=true;
#else
	mVendingResult=false;
#endif
    m_FlowContainer.SetDataInt(TAG_TXN_TRN_TYPE,params.type);

    std::string strConfigParam;
	if ((AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_MERCHANT_NAME, strConfigParam)==true) && (strConfigParam != "NA"))
	{

	    params.merchantName=strConfigParam;

	}
	strConfigParam.clear();
	if ((AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_MERCHANT_ADDRESS, strConfigParam)==true) && (strConfigParam != "NA"))
	{

	    params.merchantAddress=strConfigParam;

	}
	strConfigParam.clear();
	if ((AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_CITY, strConfigParam)==true) && (strConfigParam != "NA"))
	{

		params.merchantCity=strConfigParam;

	}
	strConfigParam.clear();
	if ((AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_COUNTRY_AMEX, strConfigParam)==true) && (strConfigParam != "NA"))
	{

		params.merchantCountry=strConfigParam;

	}
    //params.txnReceiptFooter=tr(UI_STR_RECEIPTFOOTER);

    m_FlowContainer.SetDataString(TAG_TXN_TRN_NAME, tr(UI_STR_TRANSACTION_LAST));//--HSHM--071117--use container
}



LastTrxFlow::~LastTrxFlow() {
	if(m_ptr_lastTrx)
	{
		delete m_ptr_lastTrx;
		m_ptr_lastTrx=NULL;
	}
}

FlowReturn LastTrxFlow::execute() {

	FlowReturn flowResult = FLOW_RET_FAIL;
	m_FlowContainer.SetDataInt(TAG_TXN_CARREFOUR, 0);
	std::string cashierOn = "";
	transaction::GenericDataContainer dataContainer;
//	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CASHIERON,cashierOn);
//	if(cashierOn == "1"){
//		CashierMngr* cashierMgr = CashierMngr::GetInstance();
//		if(cashierMgr->isCashierTxn()){
//			std::string receiptNo = "";
//			receiptNo = cashierMgr->GetCashierData(CASHIER_DATA_RECEIPTNO);
//			uint64_t ltxnNumber=0;
//			utility::strtoull(receiptNo.c_str(),&ltxnNumber,10);
//			params.txnNumber=ltxnNumber;
//		}else{
//			if(!GetTrxnNo())
//				return FLOW_RET_CANCEL;
//		}
//	}else{
//		if(!GetTrxnNo())
//			return FLOW_RET_CANCEL;
//	}
	long Stan = 0;
		IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
		if (acquirer == NULL) {
			DBGF_TRACE("Acquirer is not setup");
			return flowResult;
		}
	//I can't use this way to get the stan number, because its value will be changed with every online trx
	//so it should read the journal to check whether it contains trx or not
	//acquirer->GetStan(Stan);
	//Stan--;


	showProgress();

	DBGF_TRACE("Initiating last trx");

	m_ptr_lastTrx=new vfiafc::LastTrx(params,&m_FlowContainer);
	int extendedError = 0;
	bool result = m_ptr_lastTrx->execute(extendedError);//purchase.execute(extendedError); //TODO handle prepare transaction failure
	mTransaction_result=result;//--HSHM--200518--

	mCardResult=result;
	//
	if (!mCardResult)//should be considered failed if card decision failed or the flow result is failure
	{
		DBGF_TRACE("Void failed, error = %d", extendedError);
		std::string statusAdditionalText;
		m_FlowContainer.GetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT, statusAdditionalText);
		showError("Failed\n"+statusAdditionalText);
		flowResult = FLOW_RET_FAIL;
		return flowResult;
	}

	else
	{
		showSuccessMessage("Approved");
		flowResult = FLOW_RET_OK;
	}

	//--HSHM--200518--
#ifndef SEE_UX
	doCommit();//--HSHM--190418-- update transaction record and send reversal if needed
#endif

	return flowResult;
}
void LastTrxFlow::doCommit()//--HSHM--200518--
{
	if(NULL==m_ptr_lastTrx)
		return;
    DBGF_TRACE("DisplayProcessing...");

    generic::StatusVC::displayWaitingStatus("Last Trx",tr(UI_STR_PLEASE_WAIT),tr(UI_STR_PROCESSING_MESSAGE));

    /*generic::StatusVC statusMsg;
    statusMsg.setStyle(generic::WAIT_STYLE);
    statusMsg.setTitle(tr(UI_STR_TRANSACTION_LOGON));
    statusMsg.setHeader(tr(UI_STR_PLEASE_WAIT));
    statusMsg.setMessage(tr(UI_STR_PROCESSING_MESSAGE));
    statusMsg.executeAsMessage();*/
    m_ptr_lastTrx->Commit(mTransaction_result,mCardResult,mVendingResult);//--HSHM--190418-- update transaction record and send reversal if needed


}
bool LastTrxFlow::GetTrxnNo() {
	TransactionNoEntryViewController TrxIDvc;

	long Stan = 0;
	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	if (acquirer == NULL) {
		DBGF_TRACE("Acquirer is not setup");
		return false;
	}
	acquirer->GetStan(Stan);
	TrxIDvc.setTitle(params.name);
	TrxIDvc.setTransactionNo(Stan-1);
	TrxIDvc.execute();

	bool bRet = false;

	switch(TrxIDvc.getReturnType()) {
	case VC_EVT_RET_VALUE: {
		uint64_t ltxnNumber=0;
		utility::strtoull(TrxIDvc.getTransactionNo().c_str(),&ltxnNumber,10);
		params.txnNumber=ltxnNumber;

			bRet = true;
		}
	break;
	case VC_EVT_RET_CANCEL:
	case VC_EVT_RET_TIMEOUT:
	default:
		break;
	}

	return bRet;
}




} /* namespace vfiafc */
