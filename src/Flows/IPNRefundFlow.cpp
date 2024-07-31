/*
 * IPNRefundFlow.cpp
 *
 *  Created on: 23 May 2024
 *      Author: MKK
 */

#include "IPNRefundFlow.h"
#include "Framework\AppComponents\AppComponents.h"


namespace RefPayApp {

IPNRefundFlow::IPNRefundFlow() {
	// TODO Auto-generated constructor stub

}

IPNRefundFlow::~IPNRefundFlow() {
	// TODO Auto-generated destructor stub
}

FlowReturn IPNRefundFlow::execute(common::Amount amount) {
/*
	if(!processOriginalMerchantRefNum())
		return FLOW_RET_FAIL;

	uuid_t uuid;
	char GUID[37];
	std::string notficationResult;
	long txnInfo = 0L;

	m_FlowContainer.SetDataString(TAG_IPN_refundAmount, amount.GetFormattedValue(common::Amount::PREFIX_NONE));
	m_FlowContainer.SetDataAmount(TAG_TXN_BASE_AMT, amount);

	m_FlowContainer.SetDataString(TAG_TXN_TRN_NAME, "INSTAPAY REFUND");
	m_FlowContainer.SetDataInt(TAG_TXN_TRN_TYPE, common::IPN_REFUND);

	uuid_generate_random(uuid);
	uuid_unparse(uuid, GUID);
	std::string  ReqRefNum = GUID;
	m_FlowContainer.SetDataString(TAG_IPN_reqRefNum, ReqRefNum);
	m_FlowContainer.SetDataString(TAG_IPN_API_URL, "/CollectPlusAPI/01/RefundReq?ReqRefNum="+ReqRefNum);

	// refundRefNum instead of merRefNum (the merRefNum is like the STAN but the refundRefNum is GUID)

	uuid_generate_random(uuid);
	uuid_unparse(uuid, GUID);
	std::string  refundRefNum = GUID;
	m_FlowContainer.SetDataString(TAG_IPN_refundRefNum, refundRefNum);
	m_FlowContainer.SetDataString(TAG_IPN_merchantRefNum, refundRefNum); // for printing

	m_FlowContainer.SetDataString(TAG_IPN_refundType, "0");

	showProgress();

	vfiafc::IPNTransaction refundTransaction(&m_FlowContainer);
	int extendedError;
	if (! refundTransaction.execute(extendedError)){

		// if the request timed out send cancel
		m_FlowContainer.GetDataString(TAG_IPN_notficationResult, notficationResult);
		if (notficationResult == "TimeOut"){

			transaction::GenericDataContainer additional_FlowContainer(common::IPN_ORDERCANCEL);
			uuid_generate_random(uuid);
			uuid_unparse(uuid, GUID);
			ReqRefNum = GUID;
			additional_FlowContainer.SetDataString(TAG_IPN_reqRefNum, ReqRefNum);
			additional_FlowContainer.SetDataString(TAG_IPN_API_URL, "/CollectPlusAPI/01/CancelOrderReq?ReqRefNum="+ReqRefNum);
			additional_FlowContainer.SetDataString(TAG_IPN_merchantRefNum, refundRefNum);

			vfiafc::IPNTransaction cancelTransaction(&additional_FlowContainer);

			if (! cancelTransaction.execute(extendedError)){

				// if the cancel timed out set reversal flag
				additional_FlowContainer.GetDataString(TAG_IPN_notficationResult, notficationResult);
				if (notficationResult == "TimeOut"){
					// set the reversal flag to 1
					m_FlowContainer.GetDataLong(TAG_TXN_INFO, txnInfo);
					txnInfo |= TXN_INFO_REVERSAL;
					m_FlowContainer.SetDataLong(TAG_TXN_INFO, txnInfo);
				}
			}
			generic::AlertMessageViewController::displayError("Instapay","Transaction Failed\nTime Out Error" );
			if (notficationResult == "TimeOut"){
				refundTransaction.commit();
			}
			return FLOW_RET_FAIL;
		}

		std::string temp;
		m_FlowContainer.GetDataString(TAG_IPN_responseDesc, temp);
		if(temp != ""){
			generic::AlertMessageViewController::displayError("Instapay","Transaction Failed\n" + temp);
		}
		else{
			generic::AlertMessageViewController::displayError("Instapay","Transaction Failed\nwith error No: " + std::to_string(extendedError));
		}
		return FLOW_RET_FAIL;
	}


//	std:: string temp, temp2;
//	temp.clear();
//	temp2.clear();
//	m_FlowContainer.GetDataString(TAG_IPN_refundAmount, temp);
//	m_FlowContainer.GetDataString(TAG_IPN_refundedAmount, temp2);
//	if (temp2 != temp){
//		m_FlowContainer.SetDataAmount(TAG_TXN_BASE_AMT, common::Amount(long (std::stod(temp)*100) ));
//	}

	refundTransaction.commit();
	refundTransaction.PrintCustomerCopy();
	
*/
	return FLOW_RET_OK;
}

FlowReturn IPNRefundFlow::execute() {

	IPNCancellationFlow tempFlow;
	if (tempFlow.ProcessPendingCancellation() != FLOW_RET_OK){
		return FLOW_RET_FAIL;
	}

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
	SystemRefNoVC.setHeader("Enter the Transaction ID");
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
