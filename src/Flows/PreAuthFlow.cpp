#if 1
/*


* PreAuthFlow.cpp
 *
 *  Created on: Feb 10, 2015
 *      Author: Alex Paniutin
 */

#include "Flows/PreAuthFlow.h"
#include "Framework/Presentation/Controllers/TransactionNoEntryViewController.h"//--aelshal
#include "Framework/Presentation/Controllers/AmountEntryViewController.h"
#include "Framework/Presentation/Controllers/StatusVC.h"
#include "Framework/Presentation/Controllers/IdleViewController.h"
#include <log/liblog.h>
#include "Framework/AppComponents/FinancialTransactions/Refund.h"
#include "Framework/Presentation/Controllers/PresentCardViewController.h"


#include "Framework/Presentation/UI/Translation.h"
#include "Framework/Presentation/UI/UIDefines.h"

#include "Framework/Core/Utilities/string_utils.h"//--HSHM--190418--

#include "Framework/AppComponents/Config/keys.h"//--HSHM--071117--
namespace RefPayApp {

PreAuthFlow::PreAuthFlow() : BaseFlow() {
	params.type = common::PRE_AUTH;
	params.name = "PreAuth";
	m_ptr_preAuth=NULL;
	mTransaction_result=false;//--HSHM--200518--
	mCardResult=false;//--HSHM--200518--
	mVendingResult=false;//--HSHM--200518--


    m_FlowContainer.SetDataInt(TAG_TXN_TRN_TYPE,common::PRE_AUTH);//--HSHM--071117--use container

    params.name = "PreAuth";
//    params.txnReceiptFooter=tr(UI_STR_RECEIPTFOOTER);

    m_FlowContainer.SetDataString(TAG_TXN_TRN_NAME, tr(UI_STR_FLATMENU_PREAUTH));//--HSHM--071117--use container
}

PreAuthFlow::~PreAuthFlow() {
	if(m_ptr_preAuth)
	{
		delete m_ptr_preAuth;
		m_ptr_preAuth=NULL;
	}
}

FlowReturn PreAuthFlow::execute() {

	if(CheckSettelmentStatus())
			{return FLOW_RET_FAIL;}
	if(!GetBaseAmount())
		return FLOW_RET_CANCEL;

	std::string totalAmt = params.totalAmount.GetValue();

	//TODO: Update params from Card reader
	PresentCardViewController presentCardVC(params,&m_FlowContainer);
	presentCardVC.execute();


	if(presentCardVC.isCancelled()) {
			return FLOW_RET_CANCEL;
		}

	if (presentCardVC.isCardAvailable() == false) {

		if(presentCardVC.isCancelled()) {
			return FLOW_RET_CANCEL;
		}
		else {
			DBGF_ERROR("Failed to process card");
			showError("Card not accepted");
			return FLOW_RET_FAIL;
		}
	}

	presentCardVC.populate(params);
	DBGF_TRACE("Card Number = %s", params.cardPAN.c_str());

	DBGF_TRACE("continue card Processing");
	//Do any additional amount entry scenarios
    // continue transaction
	presentCardVC.updateParams(params);
	DBGF_TRACE("Card Number = %s", params.cardPAN.c_str());
	if(presentCardVC.continueCardProcessing()!=CARD_SUCCESS)
	{
				showError("Card not accepted");
				return FLOW_RET_FAIL;
	}

	presentCardVC.populate(params);

	showProgress();

	FlowReturn flowResult = FLOW_RET_FAIL;

	DBGF_TRACE("Initiating PreAuth");

	m_ptr_preAuth=new vfiafc::PreAuth(params,&m_FlowContainer);////--HSHM--200518--
	int extendedError = 0;
	bool result = m_ptr_preAuth->execute(extendedError);//purchase.execute(extendedError);
	mTransaction_result=result;//--HSHM--200518--

	//
	int cardresult = presentCardVC.completeCardProcessing();

	mCardResult=result;//(cardresult==CARD_SUCCESS);//--HSHM--200518--
	//
	if (!mCardResult)//should be considered failed if card decision failed or the flow result is failure
	{
		DBGF_TRACE("PreAuth failed, error = %d", extendedError);

		showError("Failed");
		flowResult = FLOW_RET_FAIL;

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
bool PreAuthFlow::GetBaseAmount() {

	AmountEntryViewController avc;

	avc.setMinAmount(1L);
	avc.setMaxAmount(MAX_AMOUNT);
	avc.setTitle(params.name);

	avc.execute();

	bool bRet = false;

	switch(avc.getReturnType()) {
	case VC_EVT_RET_VALUE: {
			setBaseAmount(avc.getAmount());
			bRet = true;
		}
	case VC_EVT_RET_CANCEL:
	case VC_EVT_RET_TIMEOUT:
	default:
		break;
	}

	return bRet;
}


void PreAuthFlow::doCommit()//--HSHM--200518--
{
	if(NULL==m_ptr_preAuth)
		return;

	m_ptr_preAuth->Commit(mTransaction_result,mCardResult,mVendingResult);//--HSHM--190418-- update transaction record and send reversal if needed
	if(mTransaction_result&&mCardResult&&mVendingResult)//--HSHM--190418--
	{

		   LOGF_TRACE("check if update Batch open time needed");
		   std:string batchOpenTime;
		   std::string currTime;
			mConfigProvider->get(config::CONFIG_ACQUIRER_BATCH_OPEN_TIME, batchOpenTime);

			long long ll_batchOpenTime=0L;

			if(  batchOpenTime.empty()||
				 (false==utility::strtoll(batchOpenTime.c_str(),ll_batchOpenTime,10)) ||
				 (ll_batchOpenTime==0L))
			{
				LOGF_TRACE("need to update Batch open time: %s",batchOpenTime.c_str());

				//utility::getCurrentDateTime(utility::YYYYMMDD,batchOpenTime);

				utility::getCurrentDateTime(utility::YYYYMMDD,batchOpenTime);
				utility::getCurrentDateTime(utility::HHMMSS, currTime);
				batchOpenTime=batchOpenTime+currTime;
				if (false==mConfigProvider->set(config::CONFIG_ACQUIRER_BATCH_OPEN_TIME, batchOpenTime))
				{
					LOGF_TRACE("Failed to set  Batch open time: %s",batchOpenTime.c_str());
				}
			}
			else
			{
				LOGF_TRACE("no need to update Batch open time: %s",batchOpenTime.c_str());

			}

	}


}

} /* namespace RefPayApp */
#endif
