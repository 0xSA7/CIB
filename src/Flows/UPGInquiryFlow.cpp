/*
 * UPGInquiryFlow.cpp
 *
 *  Created on: Sep 14, 2019
 *      Author: Lenovo
 */

#include "UPGInquiryFlow.h"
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

#include "Framework\AppComponents\UPGTransactions\GenerateQR.h"

#include "Framework\AppComponents\UPGTransactions\CheckPayment.h"

#include "Framework\Presentation\Controllers\TextInputViewController.h"
namespace RefPayApp {

UPGInquiryFlow::UPGInquiryFlow(bool IslastTrx): BaseFlow() {
	//	m_ptr_GenerateQR=NULL;
	    m_FlowContainer.SetDataInt(TAG_TXN_TRN_TYPE,common::UPG_CHCKPAYMENT);//--HSHM--071117--use container
        _IslastTrx=IslastTrx;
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

	    m_FlowContainer.SetDataString(TAG_TXN_TRN_NAME, tr(UI_STR_TRANSACTION_UPG_CHCK_PAYMENT));//--HSHM--071117--use container
	    params.name=tr(UI_STR_TRANSACTION_UPG_CHCK_PAYMENT);

}

UPGInquiryFlow::~UPGInquiryFlow() {

}
FlowReturn UPGInquiryFlow::execute() {
	//--HSHM--071117-- add check if the flow is allowed and get terminal configuration
	if(false==PrepareFlowExecution())
	{
		showError("Failed to start Transaction");
		return FLOW_RET_FAIL;
	}

	std::string lQR_TRX_SystemReference;
	if(_IslastTrx) //--EMAD--131220--
	{

		AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_UPG_QR_LAST_REF_ID,lQR_TRX_SystemReference);
		if(lQR_TRX_SystemReference == "0")
		{
			showError("There's No Transactions");
			return FLOW_RET_FAIL;
		}
	}
	else
	{
	//get refrence number
	if(!processSystemRefNo(lQR_TRX_SystemReference))
		return FLOW_RET_FAIL;
	}
	m_FlowContainer.SetDataString(TAG_UPG_SystemReference,lQR_TRX_SystemReference);
	m_FlowContainer.SetDataString(TAG_UPG_QR_TXN_SystemReference,lQR_TRX_SystemReference);
	showProgress();

	FlowReturn flowResult = FLOW_RET_FAIL;

	DBGF_TRACE("Initiating UPGInquiryFlow");

	//m_ptr_GenerateQR=new vfiafc::GenerateQR(&m_FlowContainer);////--HSHM--200518--
	vfiafc::CheckPayment lCheckPayment(&m_FlowContainer);
 	int extendedError = 0;
	bool result = lCheckPayment.execute(extendedError);//purchase.execute(extendedError); //TODO handle prepare transaction failure
	//
	if (!result)//should be considered failed if card decision failed or the flow result is failure
	{
		DBGF_TRACE("UPGInquiryFlow failed, error = %d", extendedError);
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
			 std::string lisPaid;
			 std::string lMsg;
			 m_FlowContainer.GetDataString(TAG_UPG_IsPaid,lisPaid);
			 m_FlowContainer.GetDataString(TAG_UPG_Message,lMsg);
			if(lisPaid=="true"){
				showSuccessMessage("Paid"+((lMsg=="null")?"":lMsg));
//				//Add receipt printing
				lCheckPayment.PrintCopy();
				lCheckPayment.PrintCCopy();
				//lCheckPayment.commit();
				flowResult = FLOW_RET_OK;
			}
			else{
				showError(std::string("Not Paid!")+"\n"+((lMsg=="null")?"":lMsg));
				 flowResult = FLOW_RET_OK;
			}
		  }
		}
	return flowResult;
}
bool UPGInquiryFlow::PrepareFlowExecution()//--HSHM--071117--
{
	return true;
}
bool UPGInquiryFlow::processSystemRefNo(std::string &strCode) {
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
