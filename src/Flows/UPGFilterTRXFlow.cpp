/*
 * UPGFilterTRXFlow.cpp
 *
 *  Created on: Jan	31, 2021
 *      Author: Emad
 */

#include "UPGFilterTRXFlow.h"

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

#include "Framework\AppComponents\UPGTransactions\UPGFilter.h"

#include "Framework\Presentation\Controllers\TextInputViewController.h"

namespace RefPayApp {

UPGFilterTRXFlow::UPGFilterTRXFlow(): BaseFlow() {
	//	m_ptr_GenerateQR=NULL;
	    m_FlowContainer.SetDataInt(TAG_TXN_TRN_TYPE,common::UPG_FILTER_TRX);//--HSHM--071117--use container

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

	    m_FlowContainer.SetDataString(TAG_TXN_TRN_NAME, tr(UI_STR_TRANSACTION_UPG_DETAILS));//--HSHM--071117--use container
	    params.name=tr(UI_STR_TRANSACTION_UPG_DETAILS);

}

UPGFilterTRXFlow::~UPGFilterTRXFlow() {
	// TODO Auto-generated destructor stub
}

FlowReturn UPGFilterTRXFlow::execute(){
	//--HSHM--071117-- add check if the flow is allowed and get terminal configuration
	if(false==PrepareFlowExecution())
	{
		showError("Failed to start Transaction");
		return FLOW_RET_FAIL;
	}

	showProgress();

	FlowReturn flowResult = FLOW_RET_FAIL;

	DBGF_TRACE("Initiating UPGFilterTRXFlow");

	//m_ptr_GenerateQR=new vfiafc::GenerateQR(&m_FlowContainer);////--HSHM--200518--
	vfiafc::UPGFilter lUPGFilter(&m_FlowContainer);
 	int extendedError = 0;
	bool result = lUPGFilter.execute(extendedError);//purchase.execute(extendedError); //TODO handle prepare transaction failure
	//
	std::string statusAdditionalText;
	m_FlowContainer.GetDataString(TAG_UPG_Message, statusAdditionalText);

	if(statusAdditionalText.compare("Transaction not found") == 0)
	{
		showError("Transaction not found");

	}

	if (!result)//should be considered failed if card decision failed or the flow result is failure
	{
		DBGF_TRACE("UPGFilterFlow failed, error = %d", extendedError);
		m_FlowContainer.GetDataString(TAG_UPG_FAILED_MSG, statusAdditionalText);
		showError("Failed\n"+statusAdditionalText);
		flowResult = FLOW_RET_FAIL;
	}
	else
	{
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
				lUPGFilter.commit();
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

bool UPGFilterTRXFlow::PrepareFlowExecution()//--HSHM--071117--
{
	return true;
}
}

