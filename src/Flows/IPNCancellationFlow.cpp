/*
 * IPNCancellationFlow.cpp
 *
 *  Created on: 16 July 2024
 *      Author: MKK
 */

#include "IPNCancellationFlow.h"

namespace RefPayApp {

IPNCancellationFlow::IPNCancellationFlow() {
	IPNjournal = AppComponents::getInstance()->getIPNJournal();
}

int IPNCancellationFlow::ClearPendingCancellation(){

	DBGF_TRACE("ClearPendingCancellation");

	int result = -1;
	map<std::string,std::string> searchContext;
	std::string txnID = "";

	reversalTxnData.GetDataString(TAG_TXN_ID, txnID);
	searchContext[TAG_TXN_ID]=txnID;

	if(SUCCESS!=(result= IPNjournal->DeleteTxn(searchContext,reversalTxnData)))
		ERROR_RETURN(result);


	return SUCCESS;
}

int IPNCancellationFlow::FetchPendingCancellation(bool &reversalAvailable){

	int result = -1, totalCount = 0;
	reversalAvailable = false;

	result = IPNjournal->Query(TXN_INFO_REVERSAL | TXN_INFO_REPEAT_REVERSAL, reversalTxnData, totalCount);
	if(result != SUCCESS){

		// Check for close tab also before returning from here...!
		reversalTxnData.SetDataInt(TAG_TXN_JOURNAL_TYPE, journal::Open_Tab);
		result = IPNjournal->Query(TXN_INFO_REVERSAL | TXN_INFO_REPEAT_REVERSAL, reversalTxnData, totalCount);
		if(result != SUCCESS){

			if((result == JOURNAL_NO_MATCHING_RECORD_FOUND) || (result == VFI_JOURNAL_BATCH_EMPTY_ERROR)){
				return SUCCESS;
			}

			ERROR_RETURN(result);
		}
	}

	reversalAvailable = true;
	return SUCCESS;
}

FlowReturn IPNCancellationFlow::ProcessPendingCancellation(){

	int result = -1;
	DBGF_TRACE("In ProcessPendingCancellation");

	bool reversalAvailable = false;
	if((result = FetchPendingCancellation(reversalAvailable)) != SUCCESS){
		return FLOW_RET_FAIL;
	}
	if(!reversalAvailable)
		return FLOW_RET_OK;


	std::string transactionId, payment_token;
	reversalTxnData.GetDataString(TAG_IPN_transactionId, transactionId);
	reversalTxnData.GetDataString(TAG_IPN_payment_token, payment_token);

	transaction::GenericDataContainer additional_FlowContainer(common::IPN_ORDERCANCEL);
	
	additional_FlowContainer.SetDataInt(TAG_TXN_TRN_TYPE, common::IPN_ORDERCANCEL);
	additional_FlowContainer.SetDataString(TAG_IPN_transactionId, transactionId);
	additional_FlowContainer.SetDataString(TAG_IPN_API_URL, "/api/acceptance/instapay/cancel");
	additional_FlowContainer.SetDataString(TAG_IPN_payment_token, payment_token);

	std::string api_key="";
	std::string api_key_2="";

//	if ((AppComponents::getInstance()->getConfig()->get(config::CONFIG_IPN_API_KEY, api_key)==true) && (api_key != "NA")){
//		additional_FlowContainer.SetDataString(TAG_IPN_api_key, api_key);
//	}


		if ((AppComponents::getInstance()->getConfig()->get(config::CONFIG_IPN_API_KEY_1, api_key)==true) && (api_key != "NA"))
		{
			if ((AppComponents::getInstance()->getConfig()->get(config::CONFIG_IPN_API_KEY_2, api_key_2)==true) && (api_key_2 != "NA"))
				{
				api_key+=api_key_2;
				additional_FlowContainer.SetDataString(TAG_IPN_api_key, api_key);
				}
		}

	std::string CIB_MID;
	CIB_MID.clear();
	if ((AppComponents::getInstance()->getConfig()->get(config::CONFIG_HOST_MERCHANT_CONFIG_CARD_ACCEPTOR_ID, CIB_MID)==true) && (CIB_MID != "NA")){
		additional_FlowContainer.SetDataString(TAG_ACQ_M_MID, CIB_MID);
	}

	vfiafc::IPNTransaction cancelTransaction(&additional_FlowContainer);

	if (! cancelTransaction.execute(result)){
		generic::AlertMessageViewController::displayError("Instapay","Failed to cancel transaction " + transactionId);
		return FLOW_RET_FAIL;
	}
	else{
		ClearPendingCancellation();
	}

	return FLOW_RET_OK;
}

} /* namespace RefPayApp */
