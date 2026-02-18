/*
 * IPNIPNDuplicateFlow.cpp
 *
 *  Created on: April 22, 2025
 *      Author: Abdelazim
 */

#include "IPNDuplicateFlow.h"
#include "Framework\Presentation\Controllers\TransactionNoEntryViewController.h"
#include "Framework\Presentation\Controllers\StatusVC.h"
#include "Framework\Presentation\Controllers\IdleViewController.h"
#include <log/liblog.h>
#include "Framework\AppComponents\FinancialTransactions\Refund.h"
#include "Framework\Presentation\Controllers\PresentCardViewController.h"

#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\UI\UIDefines.h"

#include "Framework\Core\Utilities\string_utils.h"//--HSHM--190418--

#include "Framework\AppComponents\Config\keys.h"//--HSHM--071117--
#include "Framework/AppComponents/Cashier/Cashier.h"

#include "Framework/AppComponents/IPNTransactions/IPNTransactionReceipt.h"
#include "Framework/AppComponents/IPNTransactions/IPNDuplicate.h"
#include "Framework/AppComponents/Acquirer/IPN_Tags.h"

using namespace cashier;
namespace RefPayApp {

IPNDuplicateFlow::IPNDuplicateFlow() : BaseFlow() {
	params.type = common::IPN_DUPLICATE;
	params.name = "Duplicate";
	m_ptr_duplicate=NULL;
	mTransaction_result=false;//--HSHM--200518--
	mCardResult=false;//--HSHM--200518--
#ifndef SEE_UX
	mVendingResult=true;//--HSHM--200518--
#else
	mVendingResult=false;
#endif
    m_FlowContainer.SetDataInt(TAG_TXN_TRN_TYPE,params.type);//--HSHM--071117--use container

    std::string strConfigParam;
	if ((AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_MERCHANT_NAME, strConfigParam)==true) && (strConfigParam != "NA"))
	{

	    params.merchantName=strConfigParam; // CONFIG_MERCHANT_MERCHANT_NAME = "Dr Max Payne"

	}
	strConfigParam.clear();
	if ((AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_MERCHANT_ADDRESS, strConfigParam)==true) && (strConfigParam != "NA"))
	{

	    params.merchantAddress=strConfigParam; // CONFIG_MERCHANT_MERCHANT_NAME = "Dr Max Payne"

	}
	strConfigParam.clear();
	if ((AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_CITY, strConfigParam)==true) && (strConfigParam != "NA"))
	{

		params.merchantCity=strConfigParam; // CONFIG_MERCHANT_MERCHANT_NAME = "Dr Max Payne"

	}
	strConfigParam.clear();
	if ((AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_COUNTRY_AMEX, strConfigParam)==true) && (strConfigParam != "NA"))
	{

		params.merchantCountry=strConfigParam; // CONFIG_MERCHANT_MERCHANT_NAME = "Dr Max Payne"

	}
    params.name = "Duplicate";
    //params.txnReceiptFooter=tr(UI_STR_RECEIPTFOOTER);

    m_FlowContainer.SetDataString(TAG_TXN_TRN_NAME, tr(UI_STR_TRANSACTION_DUPLICATE));//--HSHM--071117--use container
}



IPNDuplicateFlow::~IPNDuplicateFlow() {
	if(m_ptr_duplicate)
	{
		delete m_ptr_duplicate;
		m_ptr_duplicate=NULL;
	}
}

FlowReturn IPNDuplicateFlow::execute() {


	std::string cashierOn = "";
	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CASHIERON,cashierOn);
	if(cashierOn == "1"){
		CashierMngr* cashierMgr = CashierMngr::GetInstance();
		if(cashierMgr->isCashierTxn()){
			std::string receiptNo = "";
			receiptNo = cashierMgr->GetCashierData(CASHIER_DATA_RECEIPTNO);
			uint64_t ltxnNumber=0;
			utility::strtoull(receiptNo.c_str(),&ltxnNumber,10);
			params.txnNumber=ltxnNumber;
		}else{
			if(!GetTrxnRRN())
				return FLOW_RET_CANCEL;
		}
	}else{
		if(!GetTrxnRRN())
			return FLOW_RET_CANCEL;
	}


	showProgress();
	int extendedError = 0;

	FlowReturn flowResult = FLOW_RET_FAIL;

	DBGF_TRACE("Initiating duplicate");

	std::string tempString;
	m_ptr_duplicate=new vfiafc::IPNDuplicate(&m_FlowContainer);////--HSHM--200518--
	bool result = m_ptr_duplicate->execute(extendedError);

//	vfiafc::IPNDuplicate duplicate(&m_FlowContainer);
//	bool result=duplicate.execute(extendedError);

	mTransaction_result=result;//--HSHM--200518--

	mCardResult=result;//(cardresult==CARD_SUCCESS);//--HSHM--200518--
	//
	if (!mCardResult)//should be considered failed if card decision failed or the flow result is failure
	{
		DBGF_TRACE("duplicate failed, error = %d", extendedError);
		std::string statusAdditionalText;
		m_FlowContainer.GetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT, statusAdditionalText);
		showError("Failed\n"+statusAdditionalText);
		flowResult = FLOW_RET_FAIL;
		return flowResult;
	}

	else
	{
		//showSuccessMessage("Approved");
		flowResult = FLOW_RET_OK;
	}

	//--HSHM--200518--
#ifndef SEE_UX
	doCommit();//--HSHM--190418-- update transaction record and send reversal if needed
#endif

	return flowResult;
}
void IPNDuplicateFlow::doCommit()//--HSHM--200518--
{
	if(NULL==m_ptr_duplicate)
		return;
    DBGF_TRACE("DisplayProcessing...");

    generic::StatusVC::displayWaitingStatus("Duplicate",tr(UI_STR_PLEASE_WAIT),tr(UI_STR_PROCESSING_MESSAGE));

    /*generic::StatusVC statusMsg;
    statusMsg.setStyle(generic::WAIT_STYLE);
    statusMsg.setTitle(tr(UI_STR_TRANSACTION_LOGON));
    statusMsg.setHeader(tr(UI_STR_PLEASE_WAIT));
    statusMsg.setMessage(tr(UI_STR_PROCESSING_MESSAGE));
    statusMsg.executeAsMessage();*/
	m_ptr_duplicate->Commit(mTransaction_result,mCardResult,mVendingResult);//--HSHM--190418-- update transaction record and send reversal if needed


}
bool IPNDuplicateFlow::GetTrxnRRN() {
	TransactionNoEntryViewController TrxIDvc;

	std::string MerRrn ;
	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	if (acquirer == NULL) {
		DBGF_TRACE("Acquirer is not setup");
		return false;
	}
	AppComponents::getInstance()->getConfig()->get(config::CONFIG_IPN_MER_RRN, MerRrn);

	TrxIDvc.setTitle(params.name);
	TrxIDvc.setMaxLength();
	TrxIDvc.setHeader("Enter Merchant Ref. NO.");
	TrxIDvc.setTransactionNo(std::stol(MerRrn));
	TrxIDvc.execute();

	bool bRet = false;

	switch(TrxIDvc.getReturnType()) {
	case VC_EVT_RET_VALUE: {
		uint64_t ltxnNumber=0;
		utility::strtoull(TrxIDvc.getTransactionNo().c_str(),&ltxnNumber,10);
		params.txnNumber=ltxnNumber;
		m_FlowContainer.SetDataString(TAG_IPN_data_merchant_ref_number,utility::ulltostr(ltxnNumber));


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
