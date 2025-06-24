/*
 * IPNRefundFlow.cpp
 *
 *  Created on: 23 May 2024
 *      Author: MKK
 */

#include "IPNRefundFlow.h"
#include "Framework\AppComponents\AppComponents.h"
#include <unistd.h>
#include <uuid/uuid.h>


namespace RefPayApp {

IPNRefundFlow::IPNRefundFlow() {
	// TODO Auto-generated constructor stub

}

IPNRefundFlow::~IPNRefundFlow() {
	// TODO Auto-generated destructor stub
}

FlowReturn IPNRefundFlow::execute(common::Amount amount) {

	std::string tempString;
	int extendedError;

	IPNCancellationFlow tempFlow;
	if (tempFlow.ProcessPendingCancellation() != FLOW_RET_OK){
		return FLOW_RET_CANCEL;
	}

	if (!processOriginalMerchantRefNum()){
		return FLOW_RET_CANCEL;
	}

	m_FlowContainer.SetDataAmount(TAG_TXN_BASE_AMT, amount.GetValue());
	m_FlowContainer.SetDataString(TAG_TXN_TRN_NAME, "INSTAPAY REFUND");

	m_FlowContainer.SetDataString(TAG_IPN_API_URL, "/api/acceptance/void_refund/refund");
	std::string CIB_MID;
	CIB_MID.clear();
	if ((mConfigProvider->get(config::CONFIG_HOST_MERCHANT_CONFIG_CARD_ACCEPTOR_ID, CIB_MID)==true) && (CIB_MID != "NA")){
		m_FlowContainer.SetDataString(TAG_ACQ_M_MID, CIB_MID);
	}

	m_FlowContainer.SetDataInt(TAG_TXN_TRN_TYPE, common::IPN_REFUND);
	m_FlowContainer.SetDataString(TAG_IPN_amount_cents, amount.GetValue());

	// Mostafa--060524 "Add Total Refunded Amount"
	m_FlowContainer.SetDataAmount(TAG_TXN_TOTAL_AMT, amount.GetValue());


	tempString.clear();
	//	if ((mConfigProvider->get(config::CONFIG_IPN_API_KEY, tempString)==true) && (tempString != "NA")){
	//		m_FlowContainer.SetDataString(TAG_IPN_api_key, tempString);
	//	}

	std::string api_key="";
	if ((mConfigProvider->get(config::CONFIG_IPN_API_KEY_1, tempString)==true) && (tempString != "NA"))
	{
		api_key=tempString;
		tempString.clear();

		if ((mConfigProvider->get(config::CONFIG_IPN_API_KEY_2, tempString)==true) && (tempString != "NA"))
		{
			api_key+=tempString;
			m_FlowContainer.SetDataString(TAG_IPN_api_key, api_key);
		}
	}

	uuid_t uuid;
	char GUID[37];
	uuid_generate_random(uuid);
	uuid_unparse(uuid, GUID);
	std::string merchant_reference = GUID;

	m_FlowContainer.SetDataString(TAG_IPN_merchant_reference, merchant_reference);

	std::string saleID;
	m_FlowContainer.GetDataString(TAG_IPN_transactionId, saleID);

	vfiafc::IPNTransaction refundTransaction(&m_FlowContainer);

	if (! refundTransaction.execute(extendedError)){

		tempString.clear();
		m_FlowContainer.GetDataString(TAG_IPN_transactionId, tempString);
		if (saleID == tempString){ // refund response error so use the second refund request {original_transaction, merchant_reference}
			m_FlowContainer.SetDataString(TAG_IPN_original_transaction, saleID);
			m_FlowContainer.SetDataString(TAG_IPN_transactionId, "");
		}
		else{
			m_FlowContainer.SetDataString(TAG_IPN_merchant_reference, "");
		}


		// send refund inquiry
		m_FlowContainer.SetDataString(TAG_IPN_API_URL, "/api/acceptance/instapay/refund_inquiry");
		std::string CIB_MID;
		CIB_MID.clear();
		if ((mConfigProvider->get(config::CONFIG_HOST_MERCHANT_CONFIG_CARD_ACCEPTOR_ID, CIB_MID)==true) && (CIB_MID != "NA")){
			m_FlowContainer.SetDataString(TAG_ACQ_M_MID, CIB_MID);
		}
		m_FlowContainer.SetDataInt(TAG_TXN_TRN_TYPE, common::IPN_REFUND_INQ);
		vfiafc::IPNTransaction refundTransactionInq(&m_FlowContainer);


		for(int times=0; times<2 ;times++){

			generic::StatusVC::displayWaitingStatus("Please wait","Please wait","Processing now");
			sleep(10);

			if (! refundTransactionInq.execute(extendedError)){

				bool pending = false;
				m_FlowContainer.GetDataBool(TAG_IPN_pending, pending);
				if(pending && times == 0){ // only once
					m_FlowContainer.SetDataBool(TAG_IPN_pending, false);
					continue;
				}

				tempString.clear();
				m_FlowContainer.GetDataString(TAG_IPN_message, tempString);
				generic::AlertMessageViewController::displayError("Instapay","Transaction Failed\n" + tempString);
				refundTransactionInq.PrintMerchantCopy();
				return FLOW_RET_FAIL;
			}
			else{
				break;
			}
		}
	}

	int txnStatus;
	m_FlowContainer.GetDataInt(TAG_TXN_TRN_STATUS, txnStatus);
	if(txnStatus != common::APPROVED){

		tempString.clear();
		m_FlowContainer.GetDataString(TAG_IPN_message, tempString);
		generic::AlertMessageViewController::displayError("Instapay","Transaction Failed\n" + tempString);
		refundTransaction.PrintMerchantCopy();
		return FLOW_RET_FAIL;
	}

	generic::AlertMessageViewController::displayNotification("INSTAPAY REFUND", "Transaction Refunded");

	refundTransaction.commit();
	refundTransaction.PrintMerchantCopy();
	refundTransaction.PrintCustomerCopy();
	return FLOW_RET_OK;
}

FlowReturn IPNRefundFlow::execute() {

	if (!PrepareFlowExecution())
		return FLOW_RET_FAIL;

	if(!GetBaseAmount())
		return FLOW_RET_CANCEL;

	return execute(params.baseAmount);
}

bool IPNRefundFlow::PrepareFlowExecution(){ // to be edited

	IAcquirer* acquirer = AppComponents::getInstance()->getAcquirer();
	//-- the goal is to check the flow allowance and get mandatory terminal configuration data to init the flow container
	LOGF_TRACE("IPNRefundFlow::PrepareFlowExecution");
	std::string lTransactionControl;
	AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_IPN_REFUND_ENABLED), lTransactionControl);
	//-is flow allowed
	if((lTransactionControl.length()==0)||(lTransactionControl[0]=='0'))
	{
		return false;
	}

	if(lTransactionControl[0]=='3')
	{
		std::string password;
		if(!utility::util::checkPassword(common::IPN_REFUND)){
			return false;
		}
		if(password.length()>0)
		{
			if(utility::util::getPassword() != password)
			{
				generic::AlertMessageViewController::displayError("Password Manager", "Invalid Password");
				return false;
			}
		}
	}

	return true;
}

bool IPNRefundFlow::GetBaseAmount() {

	std::string ltrxName;
	AmountEntryViewController avc;
	long lMinAmount=0;
	long lMaxAmount=0;
	//	config::IConfigProvider* lConfigProvider=AppComponents::getInstance()->getConfig();

	m_FlowContainer.GetDataString(TAG_TXN_TRN_NAME, ltrxName);//--HSHM--071117--use container
	//	lMinAmount=lConfigProvider->get(config::CONFIG_TERMINAL_MINAMT, lMinAmount)?lMinAmount:0;
	//	lMaxAmount=lConfigProvider->get(config::CONFIG_TERMINAL_MAXAMT, lMaxAmount)?lMaxAmount:MAX_AMOUNT;
	avc.setMinAmount(1L);
	avc.setMaxAmount(MAX_AMOUNT);

	avc.setTitle(ltrxName);
	avc.setMessage("Enter to continue");
	bool bRet = false;
	do{
		avc.execute();

		bRet = false;

		switch(avc.getReturnType()) {
		case VC_EVT_RET_VALUE: {
			std::string lErrorMsg;
			long lAmountEntered=avc.getAmount();
			//					if((lMinAmount)&&(lAmountEntered<lMinAmount))
			//					{
			//						lErrorMsg=tr(UI_STR_AMOUNT_BELOW_MIN);
			//					}
			//					else if ((lMaxAmount)&&(lAmountEntered>lMaxAmount)){
			//						lErrorMsg=tr(UI_STR_AMOUNT_EXCEEDS_MAX);
			//					}
			//					if(lErrorMsg.length())
			//					{
			//						showError(lErrorMsg);
			//						continue;
			//					}
			setBaseAmount(avc.getAmount());

			bRet = true;
			break;
		}
		case VC_EVT_RET_CANCEL:
		case VC_EVT_RET_TIMEOUT:
		default:
			return bRet;
		}
	}while(!bRet);
	return bRet;
}

bool IPNRefundFlow::processOriginalMerchantRefNum() {
	generic::TextInputViewController SystemRefNoVC;
	std::string lTrxName;
	m_FlowContainer.GetDataString(TAG_TXN_TRN_NAME, lTrxName);//--HSHM--071117--use container

	SystemRefNoVC.setTitle(lTrxName);
	SystemRefNoVC.setHeader("Enter Original Merchant Reference Number");
	SystemRefNoVC.setInputType(presentation::INPUT_NUMBERS);
	//	SystemRefNoVC.setInputMaxlength(10);
	SystemRefNoVC.execute();
	if(SystemRefNoVC.getReturnType() == VC_EVT_RET_YES)
	{
		std::string strCode = SystemRefNoVC.getData();
		m_FlowContainer.SetDataString(TAG_IPN_transactionId, strCode);
		return true;
	}

	return false;
}

} /* namespace RefPayApp */
