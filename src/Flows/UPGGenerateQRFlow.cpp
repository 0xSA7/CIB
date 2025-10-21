/*
 * UPGGenerateQRFlow.cpp
 *
 *  Created on: Sep 8, 2019
 *      Author: Lenovo
 */

#include "UPGGenerateQRFlow.h"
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
#include "Framework\AppComponents\UPGTransactions\Request2Pay.h"
//#include "Framework\AppComponents\UPGTransactions\UPGTransactionReceipt.h"
#include "Framework\AppComponents\UPGTransactions\CheckPayment.h"
#include "Framework\Presentation\Controllers\TextInputViewController.h"
#include "Framework\Core\Utilities\SystemUtils.h"
namespace RefPayApp {

/*UPG_GenerateQR_Flow::UPG_GenerateQR_Flow() : BaseFlow() {
//	m_ptr_GenerateQR=NULL;
    m_FlowContainer.SetDataInt(TAG_TXN_TRN_TYPE,common::UPG_GEN_QR);//--HSHM--071117--use container
    isReq2Pay = false;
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

    m_FlowContainer.SetDataString(TAG_TXN_TRN_NAME, tr(UI_STR_TRANSACTION_UPG_GEN_QR));//--HSHM--071117--use container
    params.name=tr(UI_STR_TRANSACTION_UPG_GEN_QR);



}*/
UPG_GenerateQR_Flow::UPG_GenerateQR_Flow(bool _isReq2Pay) : BaseFlow() {
//	m_ptr_GenerateQR=NULL;
    m_FlowContainer.SetDataInt(TAG_TXN_TRN_TYPE,common::UPG_GEN_QR);//--HSHM--071117--use container
    isReq2Pay = _isReq2Pay;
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

    m_FlowContainer.SetDataString(TAG_TXN_TRN_NAME, tr(UI_STR_TRANSACTION_UPG_GEN_QR));//--HSHM--071117--use container
    params.name=tr(UI_STR_TRANSACTION_UPG_GEN_QR);
}
UPG_GenerateQR_Flow::~UPG_GenerateQR_Flow() {
//	if(m_ptr_GenerateQR)
//	{
//		delete m_ptr_GenerateQR;
//		m_ptr_GenerateQR=NULL;
//	}
}
FlowReturn UPG_GenerateQR_Flow::execute() {

	//--HSHM--071117-- add check if the flow is allowed and get terminal configuration
	if(false==PrepareFlowExecution())
	{

		showError("Failed to start Transaction");
		return FLOW_RET_FAIL;
	}


	if(isReq2Pay){
		//get Mobile Number
		std::string mobileNum;
		if(!processMobileNumber(mobileNum))
			return FLOW_RET_FAIL;


		m_FlowContainer.SetDataString(TAG_UPG_MobileNumber, mobileNum);
	}

	if(!GetBaseAmount())
		return FLOW_RET_CANCEL;
	m_FlowContainer.SetDataString(TAG_UPG_AmountTrxn, params.baseAmount.GetValue());
	m_FlowContainer.SetDataString(TAG_UPG_Currency, "818");

	showProgress();


	FlowReturn flowResult = FLOW_RET_FAIL;

	DBGF_TRACE("Initiating UPG_GenerateQR");

	//m_ptr_GenerateQR=new vfiafc::GenerateQR(&m_FlowContainer);////--HSHM--200518--
	vfiafc::GenerateQR lGenerateQR(&m_FlowContainer);
 	int extendedError = 0;
	bool result = lGenerateQR.execute(extendedError);//purchase.execute(extendedError); //TODO handle prepare transaction failure


	//
	if (!result)//should be considered failed if card decision failed or the flow result is failure
	{
		DBGF_TRACE("UPG_GenerateQR failed, error = %d", extendedError);
		std::string statusAdditionalText;
		m_FlowContainer.GetDataString(TAG_UPG_FAILED_MSG, statusAdditionalText);
		showError("Failed\n"+statusAdditionalText);
		flowResult = FLOW_RET_FAIL;

	}
	else
	{

			//show QR
		std::string lQRISO;
		std::string lMerchant;
		std::string lSuccess;
		if(     (transaction::TAG_NOTFOUND==m_FlowContainer.GetDataString(TAG_UPG_Success,lSuccess)||(lSuccess!="true"))||
				(transaction::TAG_NOTFOUND==m_FlowContainer.GetDataString(TAG_UPG_ISOQR,lQRISO)||(lQRISO.length()==0))
				)
			flowResult = FLOW_RET_FAIL;
		else
		{

			m_FlowContainer.GetDataString(TAG_UPG_MName,lMerchant);
			std::string lData;
			lData.clear();


			if(isReq2Pay){
				//send Req2Pay
				vfiafc::Request2Pay lRequest2Pay(&m_FlowContainer);
				int extendedError = 0;
				bool result = lRequest2Pay.execute(extendedError);//purchase.execute(extendedError); //TODO handle prepare transaction failure
				if (!result)//should be considered failed if card decision failed or the flow result is failure
				{
					DBGF_TRACE("UPG_GenerateQR failed, error = %d", extendedError);
					std::string statusAdditionalText;
					m_FlowContainer.GetDataString(TAG_UPG_FAILED_MSG, statusAdditionalText);
					showError("Failed\n"+statusAdditionalText);
					//flowResult = FLOW_RET_FAIL;

				}
			}
			int l_QR_INQ_INTEVAL_int=5;
			std::string l_QR_INQ_INTERVAL;
			l_QR_INQ_INTERVAL.clear();
			lData.clear();
			AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_UPG_QR_IDLE_TIME_OUT), lData);
			 int l_QR_IDLE_TIME_OUT_int=30;
			 if(lData.length()>0 && (std::atoi(lData.c_str())!=30))
			 {
				 l_QR_IDLE_TIME_OUT_int=std::atoi(lData.c_str());
			 }
			AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_UPG_QR_INQ_INTERVAL), l_QR_INQ_INTERVAL);
			if(l_QR_INQ_INTERVAL.length()>0 && std::atoi(l_QR_INQ_INTERVAL.c_str())!=5)
			{
				l_QR_INQ_INTEVAL_int=std::atoi(l_QR_INQ_INTERVAL.c_str());
			}

			uint64_t QRStartTime_t = utility::SystemUtils::GetUTCInMillisecs();
			generic::QRImageController lQRImageController(lQRISO,lMerchant);
			lQRImageController.setTimeout(/*l_QR_IDLE_TIME_OUT_int*/l_QR_INQ_INTEVAL_int);
			lQRImageController.execute();
		 	if(lQRImageController.getReturnType()==VC_EVT_RET_NO || lQRImageController.getReturnType()==VC_EVT_RET_TIMEOUT)
		 		return FLOW_RET_FAIL;
			 transaction::GenericDataContainer lCheckPaymentFlowContainer;

			 std::string lQR_TRX_SystemReference;
			 std::string lQR_TRX_MerchantId;

			 if((transaction::TAG_NOTFOUND==m_FlowContainer.GetDataString(TAG_UPG_MerchantId,lQR_TRX_MerchantId))||
					 (transaction::TAG_NOTFOUND==m_FlowContainer.GetDataString(TAG_UPG_SystemReference,lQR_TRX_SystemReference))||
					 (lQR_TRX_SystemReference.length()==0)||
					 (lQR_TRX_MerchantId.length()==0))
			 {
				 flowResult = FLOW_RET_FAIL;
			 }
			 else
			 {
				 std::string lisPaid;
				 std::string lMsg;
				 do{
					 //saving last Trx Ref ID in this parameter to use it for last Trx inquiry
				 AppComponents::getInstance()->getConfig()->set(config::CONFIG_TERMINAL_UPG_QR_LAST_REF_ID, lQR_TRX_SystemReference); //EMAD--131220--
				 lCheckPaymentFlowContainer.Reset();
				 lCheckPaymentFlowContainer.SetDataString(TAG_UPG_SystemReference,lQR_TRX_SystemReference);
				 lCheckPaymentFlowContainer.SetDataString(TAG_UPG_QR_TXN_SystemReference,lQR_TRX_SystemReference);
				 vfiafc::CheckPayment lCheckPayment(&lCheckPaymentFlowContainer);
				 lCheckPayment.execute(extendedError);
				 lCheckPaymentFlowContainer.GetDataString(TAG_UPG_IsPaid,lisPaid);
				 lCheckPaymentFlowContainer.GetDataString(TAG_UPG_Message,lMsg);
				 if( transaction::TAG_NOTFOUND==lCheckPaymentFlowContainer.GetDataString(TAG_UPG_Success,lSuccess)||(lSuccess!="true"))
					{
					 showError("Invalid response");
					 flowResult = FLOW_RET_FAIL;
					}
					else
					{
						if(lisPaid=="true"){
//							common::Amount lAmount;
//							std::string lstrAmount;
//							lCheckPaymentFlowContainer.GetDataString(TAG_UPG_AmountTrxn, lstrAmount);
//							if(lstrAmount.length()>0){
//								lAmount.SetValue(lstrAmount);
//								lCheckPaymentFlowContainer.SetDataAmount(TAG_TXN_BASE_AMT, lAmount);
//							lCheckPaymentFlowContainer.SetDataAmount(TAG_TXN_TOTAL_AMT, lAmount);
//								}
//						 	journal::IJournal* journal = AppComponents::getInstance()->getUPGJournal();
//						 	//check if the transaction is already saved
//
//						 	//then update
//						 	journal->Update(lCheckPaymentFlowContainer);
   					         showSuccessMessage(std::string("Paid")+((lMsg=="null")?"":lMsg));
//						    lCheckPayment.PrintCopy();
							lCheckPayment.commit();
						    break;
						}
						else{
							showError(std::string("Not Paid!")+((lMsg=="null")?"":lMsg));
						}
						flowResult = FLOW_RET_OK;
					}

				 uint64_t QREndTime_t = utility::SystemUtils::GetUTCInMillisecs();
				 uint64_t seconds = (QREndTime_t - QRStartTime_t)/1000;
				 std::string m_QRTime = utility::ulltostr(seconds);
				 DBGF_TRACE("QRTtime Out, time : %s",m_QRTime.c_str());
				 if(seconds > l_QR_IDLE_TIME_OUT_int){
					 showError("QR Timeout");
					//  lCheckPayment.PrintCopy(); //--EMAD--180321-- for printing RCPT in case of timeout or connection failed
					 return FLOW_RET_CANCEL;
				 }
				    lQRImageController.setTimeout(l_QR_INQ_INTEVAL_int);
				 	lQRImageController.execute();
				 	if(lQRImageController.getReturnType()==VC_EVT_RET_NO)
				 		break;
				 }while(lisPaid!="true");
			 }


		}
	}

	return flowResult;
}
bool UPG_GenerateQR_Flow::PrepareFlowExecution()//--HSHM--071117--
{

	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	//-- the goal is to check the flow allowance and get mandatory terminal configuration data to init the flow container
	LOGF_TRACE("Begin : UPG_GenerateQR_Flow::PrepareFlowExecution");
	std::string lTransactionControl;
	AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_UPGON), lTransactionControl);
	//-is flow allowed
	if(lTransactionControl != "1")
	{
		return false;
	}

return true;
}
bool UPG_GenerateQR_Flow::processMobileNumber(std::string &strCode) {
	generic::TextInputViewController SystemRefNoVC;

	SystemRefNoVC.setHeader("Enter mobile number");
	SystemRefNoVC.setInputType(presentation::INPUT_NUMBERS);
	//SystemRefNoVC.setInputMaxlength(11);
	SystemRefNoVC.execute();
	if(SystemRefNoVC.getReturnType() == VC_EVT_RET_YES)
	{
		strCode = SystemRefNoVC.getData();

		return true;
	}

	return false;
}
} /* namespace RefPayApp */
