/*
 * UPGRefundFlow.cpp
 *
 *  Created on: Sep 15, 2019
 *      Author: Lenovo
 */

#include "UPGRefundFlow.h"
#include "Framework\Presentation\Controllers\StatusVC.h"
#include "Framework\Presentation\Controllers\IdleViewController.h"
#include <log/liblog.h>
#include "Framework\Presentation\Controllers\PresentCardViewController.h"
#include "Framework\Presentation\Controllers\QRImageController.h"
#include "Framework\AppComponents\Card\MerchantTags.h"
#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\UI\UIDefines.h"

#include "Framework\Core\Utilities\bcd_utils.h"//--HSHM--071117--
#include "Framework\Core\Utilities\string_utils.h"//--HSHM--190418--
#include "Framework\AppComponents\Acquirer\UPG_Tags.h"
#include "Framework\AppComponents\Config\keys.h"//--HSHM--071117--

#include "Framework\AppComponents\Acquirer\IAcquirer.h"

#include "Framework\AppComponents\UPGTransactions\UPGRefund.h"

#include "Framework\Presentation\Controllers\TextInputViewController.h"

namespace RefPayApp {

UPGRefundFlow::UPGRefundFlow(): BaseFlow() {
	//	m_ptr_GenerateQR=NULL;
	    m_FlowContainer.SetDataInt(TAG_TXN_TRN_TYPE,common::UPG_REFUND);//--HSHM--071117--use container

	    config::IConfigProvider* mConfigProvider=AppComponents::getInstance()->getConfig();
	    std::string strConfigParam;
		if ((mConfigProvider->get(config::CONFIG_MERCHANT_MERCHANT_NAME, strConfigParam)==true) && (strConfigParam != "NA"))
		{

			m_FlowContainer.SetDataString(TAG_MER_NAME, strConfigParam);
			// CONFIG_MERCHANT_MERCHANT_NAME = "Dr Max Payne"

		}
		strConfigParam.clear();
		if ((mConfigProvider->get(config::CONFIG_MERCHANT_MERCHANT_ADDRESS, strConfigParam)==true) && (strConfigParam != "NA"))
		{

			m_FlowContainer.SetDataString(TAG_MER_ADDRESS,strConfigParam); // CONFIG_MERCHANT_MERCHANT_NAME = "Dr Max Payne"

		}

	    m_FlowContainer.SetDataString(TAG_TXN_RECEIPT_FOOTER, tr(UI_STR_RECEIPTFOOTER));

	    m_FlowContainer.SetDataString(TAG_TXN_TRN_NAME, tr(UI_STR_TRANSACTION_UPG_REFUND));//--HSHM--071117--use container
	    params.name=tr(UI_STR_TRANSACTION_UPG_REFUND);

}

UPGRefundFlow::~UPGRefundFlow() {
	// TODO Auto-generated destructor stub
}

FlowReturn UPGRefundFlow::execute(){
	//--HSHM--071117-- add check if the flow is allowed and get terminal configuration
	if(false==PrepareFlowExecution())
	{
		showError("Failed to start Transaction");
		return FLOW_RET_FAIL;
	}


	//get refrence number
	std::string lQR_TRX_SystemReference;

	if(!processSystemRefNo(lQR_TRX_SystemReference))
		return FLOW_RET_FAIL;
	if(!GetBaseAmount())
	{
		return FLOW_RET_FAIL;
	}
	m_FlowContainer.SetDataString(TAG_UPG_SystemReference,lQR_TRX_SystemReference);
	m_FlowContainer.SetDataString(TAG_UPG_QR_TXN_Orginal_SysRef,lQR_TRX_SystemReference); //--EMAD--181220--
	m_FlowContainer.SetDataString(TAG_UPG_AmountTrxn, params.baseAmount.GetValue());
	m_FlowContainer.SetDataString(TAG_UPG_Currency, "818");
	m_FlowContainer.SetDataString(TAG_UPG_NetworkReference,"null");

	m_FlowContainer.SetDataAmount(TAG_TXN_BASE_AMT, params.baseAmount);
	m_FlowContainer.SetDataAmount(TAG_TXN_TOTAL_AMT, params.baseAmount);
	showProgress();

	FlowReturn flowResult = FLOW_RET_FAIL;

	DBGF_TRACE("Initiating UPGRefundFlow");

	//m_ptr_GenerateQR=new vfiafc::GenerateQR(&m_FlowContainer);////--HSHM--200518--
	vfiafc::UPGRefund lUPGRefund(&m_FlowContainer);
 	int extendedError = 0;
	bool result = lUPGRefund.execute(extendedError);//purchase.execute(extendedError); //TODO handle prepare transaction failure
	//
	if (!result)//should be considered failed if card decision failed or the flow result is failure
	{
		DBGF_TRACE("UPGRefundFlow failed, error = %d", extendedError);
		std::string statusAdditionalText;
		m_FlowContainer.GetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT, statusAdditionalText);
		showError("Failed\n"+statusAdditionalText);
		flowResult = FLOW_RET_FAIL;
	}
	else
	{
		//show QR
		std::string lSuccess;
		if(transaction::TAG_NOTFOUND==m_FlowContainer.GetDataString(TAG_UPG_Success,lSuccess)||(lSuccess!="true")){
			std::string lMsg;
			m_FlowContainer.GetDataString(TAG_UPG_Message,lMsg);
			if("false"==lSuccess){
			showError(std::string("Failed!")+"\n"+((lMsg=="null")?"":lMsg));
			}
			flowResult = FLOW_RET_FAIL;
		}
		else
		{
			std::string lMsg;
			m_FlowContainer.GetDataString(TAG_UPG_Message,lMsg);
			if(lSuccess=="true"){
//				common::Amount lAmount;
//				std::string lstrAmount;
//				m_FlowContainer.GetDataString(TAG_UPG_AmountTrxn, lstrAmount);
//				if(lstrAmount.length()>0){
//					lAmount.SetValue(lstrAmount);
//				m_FlowContainer.SetDataAmount(TAG_TXN_BASE_AMT, lAmount);
//				m_FlowContainer.SetDataAmount(TAG_TXN_TOTAL_AMT, lAmount);
//					}
				showSuccessMessage(std::string("Refunded")+"\n"+((lMsg=="null")?"":lMsg));
//				//Add receipt printing
//				lUPGRefund.PrintCopy();
				lUPGRefund.commit();
				flowResult = FLOW_RET_OK;
			}
			else{
				showError(std::string("Failed!")+"\n"+(lMsg=="null"?"":lMsg));
				 flowResult = FLOW_RET_OK;
			}
		  }
		}
	return flowResult;

}
bool UPGRefundFlow::PrepareFlowExecution()//--HSHM--071117--
{
	return true;
}
bool UPGRefundFlow::processSystemRefNo(std::string &strCode) {
	generic::TextInputViewController SystemRefNoVC;

	SystemRefNoVC.setHeader("Enter reference number");
	SystemRefNoVC.setInputType(presentation::INPUT_NUMBERS);
	SystemRefNoVC.setInputMaxlength(10);
	SystemRefNoVC.execute();
	if(SystemRefNoVC.getReturnType() == VC_EVT_RET_YES)
	{
		strCode = SystemRefNoVC.getData();

		return true;
	}

	return false;
}
} /* namespace RefPayApp */
