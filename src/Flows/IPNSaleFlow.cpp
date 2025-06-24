/*
 * IPNSaleFlow.cpp
 *
 *  Created on: 21 May 2024
 *      Author: MKK
 */

#include "IPNSaleFlow.h"

namespace RefPayApp {

IPNSaleFlow::IPNSaleFlow() {
	theTransaction = NULL;
}

IPNSaleFlow::~IPNSaleFlow() {
}

FlowReturn IPNSaleFlow::execute(common::Amount amount) {

	IPNCancellationFlow tempFlow;
	if (tempFlow.ProcessPendingCancellation() != FLOW_RET_OK){
		return FLOW_RET_CANCEL;
	}

	vfiafc::IPNTransaction saleTransaction(&m_FlowContainer);
	theTransaction = &saleTransaction; // must be used before execute ends

	int validity = 0;
	params.baseAmount = amount;
	Acquirer* acquirer = dynamic_cast<Acquirer*>  (AppComponents::getInstance()->getCIBAcquirer());

	m_FlowContainer.SetDataString(TAG_TXN_TRN_NAME, "INSTAPAY SALE");
	m_FlowContainer.SetDataAmount(TAG_TXN_BASE_AMT, amount.GetValue());


	if (createKey() != FLOW_RET_OK)
		return FLOW_RET_FAIL;

	additional_FlowContainer.Reset();

	if (createQR() != FLOW_RET_OK)
		return FLOW_RET_FAIL;

	// m_FlowContainer.SetDataString(TAG_IPN_amount_cents, amount.GetValue());
	// m_FlowContainer.SetDataAmount(TAG_TXN_BASE_AMT, amount);

	m_FlowContainer.GetDataInt(TAG_IPN_data_validity,validity);
	additional_FlowContainer.SetDataInt(TAG_IPN_data_validity,validity);

	additional_FlowContainer.SetDataString(TAG_IPN_payment_token, payment_token);
	additional_FlowContainer.SetDataString(TAG_IPN_transactionId, transactionId);

	// send notification
	additional_FlowContainer.SetDataInt(TAG_TXN_TRN_TYPE, common::IPN_PAYORDERNOTFICATION);
	additional_FlowContainer.SetDataString(TAG_IPN_API_URL, "/api/acceptance/instapay/inquiry");

	std::string CIB_MID;
	CIB_MID.clear();
	if ((mConfigProvider->get(config::CONFIG_HOST_MERCHANT_CONFIG_CARD_ACCEPTOR_ID, CIB_MID)==true) && (CIB_MID != "NA")){
		additional_FlowContainer.SetDataString(TAG_ACQ_M_MID, CIB_MID);
	}

	vfiafc::IPNTransaction inquiryTransaction(&additional_FlowContainer);

	if (! inquiryTransaction.execute(extendedError)){
		displayError(true);
		return FLOW_RET_FAIL;
	}


	// store as reversal just in case
	m_FlowContainer.GetDataLong(TAG_TXN_INFO, txnInfo);
	txnInfo |= TXN_INFO_REVERSAL;
	m_FlowContainer.SetDataLong(TAG_TXN_INFO, txnInfo);
	theTransaction->commit();

	m_FlowContainer.SetDataString(TAG_IPN_message, "");

	//show QR
	std::string lQR;
	m_FlowContainer.GetDataString(TAG_IPN_qr_code, lQR);
	generic::QRImageController lQRImageController(lQR,"");

	bool finishedFlow = false;
	for (int i=0;i<validity && !finishedFlow;i++){

		// get the remaining time
		int remainingTime = validity -i;
		std::stringstream stream;
		stream<<"Remaining time "<<std::setfill('0')<<std::setw(2)<<remainingTime /60<<":";
		stream<<std::setfill('0')<<std::setw(2)<<(remainingTime%60);

		lQRImageController.setTimeout(1);
		lQRImageController.executeIPN(amount.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE), std::string(stream.str()));

		acquirer->curlMCode = curl_multi_perform(acquirer->curlm, &acquirer->curlIsRunning);
		if(acquirer->curlIsRunning == 0){
			int msgq = 0;
			struct CURLMsg *msg;
			msg = curl_multi_info_read(acquirer->curlm, &msgq);

			if (CURLE_OPERATION_TIMEDOUT == msg->data.result || acquirer->ParseAndAnalyse(additional_FlowContainer) != SUCCESS){
				additional_FlowContainer.Reset();
				if (TFC() != FLOW_RET_OK)
					return FLOW_RET_FAIL;
			}

			updateFlowContainer();
			finishedFlow = true;
			break;

		}

		if(lQRImageController.getReturnType()==VC_EVT_RET_NO){

			curl_global_cleanup();

			additional_FlowContainer.Reset();

			m_FlowContainer.SetDataBool(TAG_IPN_cancelled_by_merchant, true);

			Cancel();
			return FLOW_RET_FAIL;
		}
	}

	if(!finishedFlow){

		additional_FlowContainer.Reset();
		if (TFC() != FLOW_RET_OK)
			return FLOW_RET_FAIL;
		updateFlowContainer();
	}

	// set the reversal flag to 0
	m_FlowContainer.GetDataLong(TAG_TXN_INFO, txnInfo);
	txnInfo &= ~TXN_INFO_REVERSAL;
	m_FlowContainer.SetDataLong(TAG_TXN_INFO, txnInfo);

	if (txnStatus != common::APPROVED){

		displayError(true);

		m_FlowContainer.SetDataInt(TAG_TXN_TRN_STATUS, txnStatus);
		theTransaction->commit();
		theTransaction->PrintMerchantCopy();

		return FLOW_RET_FAIL;
	}


	// showing the amount and the tips

	std::string strMessage = "Amount:"+ amount.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE);

	bool tempBool = false;
	m_FlowContainer.GetDataBool(TAG_IPN_data_tip, tempBool);
	if (tempBool){
		tempString.clear();
		m_FlowContainer.GetDataString(TAG_IPN_data_paid_tip,tempString);
		strMessage += "\nTips:"+tempString;
	}

	generic::AlertMessageViewController::displayNotification("INSTAPAY SALE", strMessage);

	theTransaction->commit();
	theTransaction->PrintMerchantCopy();
	theTransaction->PrintCustomerCopy();
	return FLOW_RET_OK;
}


FlowReturn IPNSaleFlow::execute() {

	if(!GetBaseAmount())
		return FLOW_RET_CANCEL;

	return execute(params.baseAmount);
}

bool IPNSaleFlow::GetBaseAmount() {

	std::string ltrxName;
	AmountEntryViewController avc;
	long lMinAmount=0;
	long lMaxAmount=0;
	config::IConfigProvider* lConfigProvider=AppComponents::getInstance()->getConfig();

	m_FlowContainer.GetDataString(TAG_TXN_TRN_NAME, ltrxName);//--HSHM--071117--use container
	// lMinAmount=lConfigProvider->get(config::CONFIG_TERMINAL_MINAMT, lMinAmount)?lMinAmount:0;
	// lMaxAmount=lConfigProvider->get(config::CONFIG_TERMINAL_MAXAMT, lMaxAmount)?lMaxAmount:MAX_AMOUNT;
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
			//				if((lMinAmount)&&(lAmountEntered<lMinAmount)){
			//					lErrorMsg=tr(UI_STR_AMOUNT_BELOW_MIN);
			//				}
			//				else if ((lMaxAmount)&&(lAmountEntered>lMaxAmount)){
			//					lErrorMsg=tr(UI_STR_AMOUNT_EXCEEDS_MAX);
			//				}
			//				if(lErrorMsg.length()){
			//					showError(lErrorMsg);
			//					continue;
			//				}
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


int IPNSaleFlow::TFC(){

	additional_FlowContainer.SetDataString(TAG_IPN_payment_token, payment_token);
	additional_FlowContainer.SetDataString(TAG_IPN_transactionId, transactionId);

	additional_FlowContainer.SetDataInt(TAG_TXN_TRN_TYPE, common::IPN_FORCECLOSURE);
	additional_FlowContainer.SetDataString(TAG_IPN_API_URL, "/api/acceptance/instapay/force_closure");

	std::string CIB_MID;
	CIB_MID.clear();
	if ((mConfigProvider->get(config::CONFIG_HOST_MERCHANT_CONFIG_CARD_ACCEPTOR_ID, CIB_MID)==true) && (CIB_MID != "NA")){
		additional_FlowContainer.SetDataString(TAG_ACQ_M_MID, CIB_MID);
	}

	vfiafc::IPNTransaction TFCTransaction(&additional_FlowContainer);

	if (! TFCTransaction.execute(extendedError)){

		additional_FlowContainer.Reset();
		Cancel();
		return FLOW_RET_CANCEL;
	}

	return FLOW_RET_OK;

}

int IPNSaleFlow::Cancel(){

	m_FlowContainer.SetDataInt(TAG_TXN_TRN_STATUS, common::CANCELLED);

	additional_FlowContainer.SetDataInt(TAG_TXN_TRN_TYPE, common::IPN_ORDERCANCEL);
	additional_FlowContainer.SetDataString(TAG_IPN_API_URL, "/api/acceptance/instapay/cancel");

	additional_FlowContainer.SetDataString(TAG_IPN_payment_token, payment_token);
	additional_FlowContainer.SetDataString(TAG_IPN_transactionId, transactionId);

	std::string api_key="";

		if ((mConfigProvider->get(config::CONFIG_IPN_API_KEY_1, tempString)==true) && (tempString != "NA"))
		{
			api_key=tempString;
			tempString.clear();

			if ((mConfigProvider->get(config::CONFIG_IPN_API_KEY_2, tempString)==true) && (tempString != "NA"))
				{
				api_key+=tempString;
				additional_FlowContainer.SetDataString(TAG_IPN_api_key, api_key);
				}
		}

	std::string CIB_MID;
	CIB_MID.clear();
	if ((mConfigProvider->get(config::CONFIG_HOST_MERCHANT_CONFIG_CARD_ACCEPTOR_ID, CIB_MID)==true) && (CIB_MID != "NA")){
		additional_FlowContainer.SetDataString(TAG_ACQ_M_MID, CIB_MID);
	}

	vfiafc::IPNTransaction cancelTransaction(&additional_FlowContainer);

	if (cancelTransaction.execute(extendedError)){
		m_FlowContainer.GetDataLong(TAG_TXN_INFO, txnInfo);
		txnInfo &= ~TXN_INFO_REVERSAL;
		m_FlowContainer.SetDataLong(TAG_TXN_INFO, txnInfo);
		theTransaction->commit();
	}

	bool cancelled_by_merchant;
	additional_FlowContainer.GetDataBool(TAG_IPN_cancelled_by_merchant, cancelled_by_merchant);
	tempString.clear();
	if (cancelled_by_merchant)
		tempString = "\nBy Merchant";

	generic::AlertMessageViewController::displayStatus("Transaction Cancelled"+tempString,"");

	theTransaction->PrintMerchantCopy();

}

int IPNSaleFlow::updateFlowContainer(){

	additional_FlowContainer.GetDataInt(TAG_TXN_TRN_STATUS,txnStatus);

	std::string temp, temp2;
	bool tempBool;

	temp.clear();
	additional_FlowContainer.GetDataString(TAG_IPN_data_payer_address, temp);
	m_FlowContainer.SetDataString(TAG_IPN_data_payer_address, temp);

	temp.clear();
	additional_FlowContainer.GetDataString(TAG_IPN_data_customer_ref_num, temp);
	m_FlowContainer.SetDataString(TAG_IPN_data_customer_ref_num, temp);

	temp.clear();
	additional_FlowContainer.GetDataString(TAG_IPN_data_merchant_ref_number, temp);
	m_FlowContainer.SetDataString(TAG_IPN_data_merchant_ref_number, temp);

	temp.clear();
	additional_FlowContainer.GetDataString(TAG_IPN_merchant_id, temp);
	if (temp != "")
		m_FlowContainer.SetDataString(TAG_IPN_merchant_id, temp);

	temp.clear();
	additional_FlowContainer.GetDataString(TAG_IPN_message, temp);
	if (temp != "")
		m_FlowContainer.SetDataString(TAG_IPN_message, temp);

	tempBool = false;
	additional_FlowContainer.GetDataBool(TAG_IPN_data_tip, tempBool);
	m_FlowContainer.SetDataBool(TAG_IPN_data_tip, tempBool);

	if (tempBool){
		temp.clear();
		additional_FlowContainer.GetDataString(TAG_IPN_data_paid_tip, temp);
		if (temp.find(".") == -1)
			temp += ".00";
		m_FlowContainer.SetDataString(TAG_IPN_data_paid_tip, "EGP"+ temp);
		try{
			m_FlowContainer.SetDataAmount(TAG_TXN_TOTAL_AMT, common::Amount(long (std::stod(temp)*100)) + params.baseAmount);
		}catch (std::exception& e) {}
	}
}

int IPNSaleFlow::createKey(){

	// create the payment key

	additional_FlowContainer.SetDataString(TAG_IPN_API_URL, "/api/acceptance/pos-payment-key");
	additional_FlowContainer.SetDataInt(TAG_TXN_TRN_TYPE, common::IPN_CREATEKEY);
	additional_FlowContainer.SetDataString(TAG_IPN_amount_cents, params.baseAmount.GetValue());
	additional_FlowContainer.SetDataString(TAG_IPN_currency, "EGP");
	additional_FlowContainer.SetDataString(TAG_IPN_gateway_type, "INSTAPAY");
	additional_FlowContainer.SetDataString(TAG_IPN_integration_type, "in_store");
	additional_FlowContainer.SetDataString(TAG_IPN_terminal_integration, "true");

	tempString.clear();
	if ((mConfigProvider->get(config::CONFIG_IPN_TID, tempString)==true) && (tempString != "NA")){
		additional_FlowContainer.SetDataString(TAG_IPN_terminal_id, tempString);
	}
	tempString.clear();
	if ((mConfigProvider->get(config::CONFIG_IPN_MID, tempString)==true) && (tempString != "NA")){
		additional_FlowContainer.SetDataString(TAG_IPN_merchant_id, tempString);
	}
	tempString.clear();
	std::string api_key="";

	if ((mConfigProvider->get(config::CONFIG_IPN_API_KEY_1, tempString)==true) && (tempString != "NA"))
	{
		api_key=tempString;
		tempString.clear();

		if ((mConfigProvider->get(config::CONFIG_IPN_API_KEY_2, tempString)==true) && (tempString != "NA"))
			{
			api_key+=tempString;
			additional_FlowContainer.SetDataString(TAG_IPN_api_key, api_key);
			}
	}

	std::string CIB_MID;
	CIB_MID.clear();
	if ((mConfigProvider->get(config::CONFIG_HOST_MERCHANT_CONFIG_CARD_ACCEPTOR_ID, CIB_MID)==true) && (CIB_MID != "NA")){
		additional_FlowContainer.SetDataString(TAG_ACQ_M_MID, CIB_MID);
	}

	showProgress();

	vfiafc::IPNTransaction createKeyTransaction(&additional_FlowContainer);
	if (! createKeyTransaction.execute(extendedError)){

		displayError(true);

		return FLOW_RET_FAIL;
	}

	additional_FlowContainer.GetDataString(TAG_IPN_payment_token, payment_token);
	m_FlowContainer.SetDataString(TAG_IPN_payment_token, payment_token);

	return FLOW_RET_OK;
}

int IPNSaleFlow::createQR(){

	m_FlowContainer.SetDataInt(TAG_TXN_TRN_TYPE, common::IPN_GENERATEPAYORDER);
	std::string CIB_MID;
	CIB_MID.clear();
	if ((mConfigProvider->get(config::CONFIG_HOST_MERCHANT_CONFIG_CARD_ACCEPTOR_ID, CIB_MID)==true) && (CIB_MID != "NA")){
		m_FlowContainer.SetDataString(TAG_ACQ_M_MID, CIB_MID);
	}
	m_FlowContainer.SetDataString(TAG_IPN_API_URL, "/api/acceptance/payments/pay");
	m_FlowContainer.SetDataString(TAG_IPN_source, "{\"identifier\": \"qrcode\", \"is_qrcode\": true, \"subtype\": \"INSTAPAY_INSTORE\"}");

	showProgress();

	if (! theTransaction->execute(extendedError)){

		displayError(false);
		return FLOW_RET_FAIL;
	}

	m_FlowContainer.GetDataString(TAG_IPN_transactionId, transactionId);

	return FLOW_RET_OK;
}

void IPNSaleFlow::displayError(bool additionalFC){
	tempString.clear();
	if(additionalFC)
		additional_FlowContainer.GetDataString(TAG_IPN_message, tempString);
	else
		m_FlowContainer.GetDataString(TAG_IPN_message, tempString);

	generic::AlertMessageViewController::displayError("Instapay","Transaction Failed\n" + tempString);
}

} /* namespace RefPayApp */
