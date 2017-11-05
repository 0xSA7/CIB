/*
 * PurchaseFlow.cpp
 *
 *  Created on: Feb 10, 2015
 *      Author: Alex Paniutin
 */

#include "PurchaseFlow.h"

#include "Framework\Presentation\Controllers\AmountEntryViewController.h"
#include "Framework\Presentation\Controllers\AlertMessageViewController.h"
#include "Framework\Presentation\Controllers\StatusVC.h"
#include "Framework\Presentation\Controllers\IdleViewController.h"
#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\UI\UIDefines.h"
#include <log/liblog.h>
#include "Framework\AppComponents\FinancialTransactions\Purchase.h"
#include "Framework\Presentation\Controllers\PresentCardViewController.h"

namespace RefPayApp {

PurchaseFlow::PurchaseFlow() : BaseFlow(), allowedCashback(true), allowedTips(false) {
	// TODO Auto-generated constructor stub
    params.type = common::PURCHASE;
    params.name = "Purchase";
}

PurchaseFlow::~PurchaseFlow() {
	// TODO Auto-generated destructor stub
}

FlowReturn PurchaseFlow::execute() {

	
	showProgress();
	DBGF_TRACE("Process card reading");

	//TODO: Update params from Card reader
	PresentCardViewController presentCardVC(params);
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
    //TODO based on the pan check the service availability

	DBGF_TRACE("continue card Processing");
	//Do any additional amount entry scenarios

	// Get the cash-back amount if allowed
		if (allowedCashback) {
			if(!processCashbackAmount())
				return FLOW_RET_CANCEL;
		}

		// Get the tips amount if allowed
		if (allowedTips) {
			if(!processTipAmount())
				return FLOW_RET_CANCEL;
		}
	//	std::string totalAmt = params.totalAmount.GetValue();
		DBGF_TRACE("Total Amount %s", params.totalAmount.GetValue().c_str());

     //TODO HSHM-- continue transaction

	DBGF_TRACE("Card Number = %s", params.cardPAN.c_str());
	if(presentCardVC.continueCardProcessing()!=CARD_SUCCESS)
	{
				showError("Card not accepted");
				return FLOW_RET_FAIL;
	}
	presentCardVC.populate(params);
	showProgress();

	FlowReturn flowResult = FLOW_RET_FAIL;

	DBGF_TRACE("Initiating purchase");

	vfiafc::Purchase purchase(params);
	int extendedError = 0;
	bool result = purchase.execute(extendedError);
	if (!result) {

		DBGF_TRACE("Purchase failed, error = %d", extendedError);

		if(extendedError == -1) { //a network communication error

			if(!confirmContinueOffline())
				return FLOW_RET_CANCEL;

			if(processOffline(purchase))
				flowResult = FLOW_RET_OK;
			else
				flowResult = FLOW_RET_FAIL;
		}
		else
		{
			flowResult = FLOW_RET_FAIL;
		}
	}

	else
	{
		flowResult = FLOW_RET_OK;
	}

	//TODO some arguments need to be added
	presentCardVC.completeCardProcessing();

	if(flowResult == FLOW_RET_OK) {

		showSuccessMessage("Approved");

		purchase.PrintMerchantCopy();

		flowResult = FLOW_RET_OK;
	}
	else
	{
		showError("Failed");
	}

	return flowResult;
}

bool PurchaseFlow::processOffline(vfiafc::Purchase &txn) {
	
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

bool PurchaseFlow::processCashbackAmount() {

	bool success = false;

	std::string txnName = tr(UI_STR_PURCHASE);
	AmountEntryViewController amountCashBackVC;

	amountCashBackVC.setMinAmount(0L);
	amountCashBackVC.setMaxAmount(MAX_AMOUNT);
	amountCashBackVC.setTitle(txnName);
	amountCashBackVC.setHeader(tr(UI_STR_CASHOUT_AMOUNT_MESSAGE));

	ostringstream strm;
	strm << tr(UI_STR_TRANSACTION_PURCHASE) << " " << params.baseAmount.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL);
	amountCashBackVC.setMessage(strm.str());

	do {
		amountCashBackVC.execute();

		switch(amountCashBackVC.getReturnType()) {
		case VC_EVT_RET_CANCEL:
			break;

		case VC_EVT_RET_TIMEOUT:
			break;

		case VC_EVT_RET_VALUE: {
				common::Amount cashAmt(amountCashBackVC.getAmount());
				unsigned long long cashAmount = cashAmt;
				DBGF_TRACE("cashAmount [%s]", cashAmt.GetValue().c_str());

				if (cashAmount > 0) {
					params.cashoutAmount = cashAmount;
					params.totalAmount += params.cashoutAmount;
				}
				DBGF_TRACE("Total Amount [%s]", params.totalAmount.GetValue().c_str());
				success = true;
			}
			break;
		default:
			break;
		} //switch

		break;

		// continue only in exception scenario
	} while(1);

	return success;
}

bool PurchaseFlow::processTipAmount() {

	bool success = false;
	// Get the base amount from the user
	AmountEntryViewController amountVC;

	amountVC.setMinAmount(0L);
	amountVC.setMaxAmount(MAX_AMOUNT);
	amountVC.setTitle(tr(UI_STR_PURCHASE));
	amountVC.setHeader(tr(UI_STR_TIP_AMOUNT));

	amountVC.execute();

	switch(amountVC.getReturnType()) {
	case VC_EVT_RET_CANCEL:
		break;

	case VC_EVT_RET_TIMEOUT:
		break;

	case VC_EVT_RET_VALUE: {
		common::Amount tipAmt(amountVC.getAmount());
		params.tipAmount = tipAmt;
		params.totalAmount += params.tipAmount;
		success = true;
		break;
	}
	default:
		break;
	}

	return success;
}

void PurchaseFlow::setTipsAllowedStatus(bool status) {
	allowedTips =  status;
}

void PurchaseFlow::setCashbackAllowedStatus(bool status) {
	allowedCashback =  status;
}


} /* namespace RefPayApp */
