/*
 * RefundFlow.cpp
 *
 *  Created on: Feb 10, 2015
 *      Author: Alex Paniutin
 */

#include "RefundFlow.h"
#include "Framework\Presentation\Controllers\AmountEntryViewController.h"
#include "Framework\Presentation\Controllers\StatusVC.h"
#include "Framework\Presentation\Controllers\IdleViewController.h"
#include <log/liblog.h>
#include "Framework\AppComponents\FinancialTransactions\Refund.h"
#include "Framework\Presentation\Controllers\PresentCardViewController.h"

namespace RefPayApp {

RefundFlow::RefundFlow() : BaseFlow() {
	params.type = common::REFUND;
	params.name = "Refund";
}

RefundFlow::~RefundFlow() {
	// TODO Auto-generated destructor stub
}

FlowReturn RefundFlow::execute() {

	if(!GetBaseAmount())
		return FLOW_RET_CANCEL;

	std::string totalAmt = params.totalAmount.GetValue();

	//TODO: Update params from Card reader
	PresentCardViewController presentCardVC(params);
	presentCardVC.execute();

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

	showProgress();

	FlowReturn flowResult = FLOW_RET_FAIL;

	vfiafc::Refund refund(params);
	int extendedError = 0;
	bool result = refund.execute(extendedError);
	if (!result) {

		flowResult = FLOW_RET_FAIL;
		DBGF_TRACE("Refund failed, error = %d", extendedError);
		
		if(extendedError == -1) { //a network communication error

			if(!confirmContinueOffline())
				return FLOW_RET_CANCEL;

			if(processOffline(refund))
				flowResult = FLOW_RET_OK;
		}
	}
	else
		flowResult = FLOW_RET_OK;

	if(flowResult == FLOW_RET_OK) {

		refund.PrintMerchantCopy();

		if(!processSignature(&refund)) {

			refund.AcceptSignature(false);

			flowResult = FLOW_RET_FAIL;
		}
		else {
			refund.AcceptSignature(true);
		}
	}

	if(flowResult == FLOW_RET_OK) {

		showSuccessMessage("Approved");
	}
	else {
		showError("Failed");
	}

	return flowResult;
}

bool RefundFlow::GetBaseAmount() {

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


bool RefundFlow::processOffline(vfiafc::Refund &txn) {

	std::string strAuthCode;
	if(!processAuthCode(strAuthCode))
		return false;

	showProgress();

	DBGF_TRACE("processOffline");

	if(!txn.registerOffline(strAuthCode)) {
		DBGF_TRACE("ContinueOffline failed");
		return false;
	}

	return true;
}


} /* namespace RefPayApp */
