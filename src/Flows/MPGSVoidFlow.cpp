/*
 * MPGSVoidFlowFlow.cpp
 *
 *  Created on: Feb 10, 2015
 *      Author: Alex Paniutin
 */

#include "MPGSVoidFlow.h"

#include "Framework\Presentation\Controllers\AmountEntryViewController.h"
#include "Framework\Presentation\Controllers\AlertMessageViewController.h"
#include "Framework\Presentation\Controllers\StatusVC.h"
#include "Framework\Presentation\Controllers\IdleViewController.h"
#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\UI\UIDefines.h"
#include <log/liblog.h>
#include "Framework\Core\Utilities\bcd_utils.h"//--HSHM--071117--
#include "Framework\Presentation\Controllers\LogInViewController.h"

#include "Framework\AppComponents\Config\keys.h"//--HSHM--071117--
#include "Framework/Core/Communication/FTP_Com_Util.h"
#include "Framework/AppComponents/Config/keys_config.h"
#include "Framework\Core\Utilities\string_utils.h"//--HSHM--190418--
#include "Framework/AppComponents/Acquirer/CIBAcquirer/AcquirerError.h"
#include "Framework\Core\Card\CardTags.h"
#include "Framework\Core\Utilities\util.h"
#include "Framework/AppComponents/Network/SerialComm.h"
#include "Framework/AppComponents/Cashier/Cashier.h"
#include "Framework\AppComponents\Config\IConfigProvider.h"
#include "Framework\Presentation\Controllers\TextInputViewController.h"
#include "Framework/Presentation/Controllers/TransactionNoEntryViewController.h"


using namespace cashier;
namespace RefPayApp {

MPGSVoidFlow::MPGSVoidFlow(bool bOffline) : BaseFlow(), allowedCashback(false), allowedTips(false) {
	// TODO Auto-generated constructor stub
	m_ptr_MPGSVoid=NULL;
	mTransaction_result=false;//--HSHM--200518--
	mCardResult=false;//--HSHM--200518--
#ifndef SEE_UX
	mVendingResult=true;//--HSHM--200518--
#else
	mVendingResult=false;
#endif
	std::string strConfigParam ="";



	params.type = common::MPGS_VOID;
	m_FlowContainer.SetDataInt(TAG_TXN_TRN_TYPE,common::MPGS_VOID);//--HSHM--071117--use container
	params.name = "Void";


	strConfigParam.clear();

	if ((AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_MERCHANT_NAME, strConfigParam)==true) && (strConfigParam != "NA"))
	{
	    params.merchantName=strConfigParam; // CONFIG_MERCHANT_MERCHANT_NAME = "Dr Max Payne"
	}
	strConfigParam.clear();
	if ((AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_MERCHANT_ADDRESS, strConfigParam)==true) && (strConfigParam != "NA"))
	{

	    params.merchantAddress=strConfigParam; // CONFIG_MERCHANT_MERCHANT_NAME = "Dr Max Payne"

	}
	strConfigParam.clear();
	if ((AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_CITY, strConfigParam)==true) && (strConfigParam != "NA"))
	{

		params.merchantCity=strConfigParam; // CONFIG_MERCHANT_MERCHANT_NAME = "Dr Max Payne"

	}
	strConfigParam.clear();
	if ((AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_COUNTRY_AMEX, strConfigParam)==true) && (strConfigParam != "NA"))
	{

		params.merchantCountry=strConfigParam; // CONFIG_MERCHANT_MERCHANT_NAME = "Dr Max Payne"

	}
   // params.txnReceiptFooter=tr(UI_STR_RECEIPTFOOTER);
    m_FlowContainer.SetDataString(TAG_TXN_TRN_NAME, params.name);//--HSHM--071117--use container
}

MPGSVoidFlow::~MPGSVoidFlow() {
	// TODO Auto-generated destructor stub
	if(m_ptr_MPGSVoid)
	{
		delete m_ptr_MPGSVoid;
		m_ptr_MPGSVoid=NULL;
	}
}

FlowReturn MPGSVoidFlow::execute() {
	m_FlowContainer.SetDataLong(TAG_TXN_INFO,  0L);

	if(CheckBATBar()){
		return FLOW_RET_FAIL;
	}

	if(CheckTMSStatus()){
		return FLOW_RET_FAIL;
	}

	if(utility::util::CheckSettelmentStatus()){
		return FLOW_RET_FAIL;
	}

	if(false==PrepareFlowExecution())
	{
		DBGF_ERROR("Void not allowed");
	//	showError("Void Not Allowed for the Terminal");
		return FLOW_RET_FAIL;
	}
	m_FlowContainer.SetDataInt(TAG_TXN_CARREFOUR, 0);
	std::string cashierOn = "";
	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CASHIERON,cashierOn);
	if(cashierOn == "1"){
		CashierMngr* cashierMgr = CashierMngr::GetInstance();
		if(cashierMgr->isCashierTxn()){
			std::string receiptNo = "";
			receiptNo = cashierMgr->GetCashierData(CASHIER_DATA_RECEIPTNO);
			uint64_t ltxnNumber=0;
			utility::strtoull(receiptNo.c_str(),&ltxnNumber,10);
			params.txnNumber=ltxnNumber;
		}else{
			if(!GetTrxnData())
				return FLOW_RET_CANCEL;
		}
	}
	else{
		if(!GetTrxnData())
			return FLOW_RET_CANCEL;
	}



	showProgress();


	FlowReturn flowResult = FLOW_RET_FAIL;

	DBGF_TRACE("Initiating void");

	m_ptr_MPGSVoid=new vfiafc::MPGSVoid(params,&m_FlowContainer);////--HSHM--200518--
	int extendedError = 0;


	bool result = false;
	result  = m_ptr_MPGSVoid->GetTrx(extendedError);

	if(!result){
		DBGF_TRACE("Void failed, error = %d", extendedError);
		std::string statusAdditionalText;
		m_FlowContainer.GetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT, statusAdditionalText);
		showError(statusAdditionalText);
		flowResult = FLOW_RET_FAIL;
	}else{

		long txnInfo = 0;
		m_FlowContainer.GetDataLong(TAG_TXN_PARENT_TRX_INFO, txnInfo);

		if(false==PrepareCardFlowExecution())
			{
				DBGF_ERROR("Void not allowed");
				//showError("Void Not Allowed for this Card");
				return FLOW_RET_FAIL;
			}

			result = m_ptr_MPGSVoid->execute(extendedError);
			mTransaction_result=result;//--HSHM--200518--

			mCardResult=result;//(cardresult==CARD_SUCCESS);//--HSHM--200518--
			//
			if (!mCardResult)//should be considered failed if card decision failed or the flow result is failure
			{
				DBGF_TRACE("Void failed, error = %d", extendedError);
				std::string statusAdditionalText;
				m_FlowContainer.GetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT, statusAdditionalText);
				showError(statusAdditionalText);
				flowResult = FLOW_RET_FAIL;
			}else{
				showSuccessMessage("Approved");
				flowResult = FLOW_RET_OK;
			}
			//--HSHM--200518--
			#ifndef SEE_UX
				doCommit();//--HSHM--190418-- update transaction record and send reversal if needed
			#endif


	}
	return flowResult;
}

void MPGSVoidFlow::doCommit()//--HSHM--200518--
{
	if(NULL==m_ptr_MPGSVoid)
			return;

	    DBGF_TRACE("DisplayProcessing...");
	    generic::StatusVC::displayWaitingStatus(params.name,tr(UI_STR_PLEASE_WAIT),tr(UI_STR_PROCESSING_MESSAGE));

	    /*generic::StatusVC statusMsg;
	    statusMsg.setStyle(generic::WAIT_STYLE);
	    statusMsg.setTitle(tr(UI_STR_TRANSACTION_LOGON));
	    statusMsg.setHeader(tr(UI_STR_PLEASE_WAIT));
	    statusMsg.setMessage(tr(UI_STR_PROCESSING_MESSAGE));
	    statusMsg.executeAsMessage();*/
	    m_ptr_MPGSVoid->Commit(mTransaction_result,mCardResult,mVendingResult);//--HSHM--190418-- update transaction record and send reversal if needed
		if(mTransaction_result&&mCardResult&&mVendingResult)//--HSHM--190418--
		{

			   LOGF_TRACE("check if update Batch open time needed");
			   std:string batchOpenTime;
			   std::string currTime;
			   AppComponents::getInstance()->getConfig()->get(config::CONFIG_ACQUIRER_BATCH_OPEN_TIME, batchOpenTime);

				long long ll_batchOpenTime=0L;

				if(  batchOpenTime.empty()||
					 (false==utility::strtoll(batchOpenTime.c_str(),ll_batchOpenTime,10)) ||
					 (ll_batchOpenTime==0L))
				{
					LOGF_TRACE("need to update Batch open time: %s",batchOpenTime.c_str());

					//utility::getCurrentDateTime(utility::YYYYMMDD,batchOpenTime);

					utility::getCurrentDateTime(utility::YYYYMMDD,batchOpenTime);
					utility::getCurrentDateTime(utility::HHMMSS, currTime);
					batchOpenTime=batchOpenTime+currTime;
					if (false==mConfigProvider->set(config::CONFIG_ACQUIRER_BATCH_OPEN_TIME, batchOpenTime))
					{
						LOGF_TRACE("Failed to set  Batch open time: %s",batchOpenTime.c_str());
					}
				}
				else
				{
					LOGF_TRACE("no need to update Batch open time: %s",batchOpenTime.c_str());

				}

		}

}


bool MPGSVoidFlow::PrepareFlowExecution()//--HSHM--071117--
{
	//-- the goal is to check the flow allowance and get mandatory terminal configuration data to init the flow container
	LOGF_TRACE("Begin : MPGSVoidFlow::PrepareFlowExecution");
//-is flow allowed
	/*std::string str;
	unsigned char ch_hex=0;
    str.clear();
    std::string hexValue;
    if ((mConfigProvider->get(config::CONFIG_TERMINAL_PURCHASE_ENABLED, str)==false) || (str == "NA"))
    {
    	LOGF_TRACE("Failed to get if purchase enabled");
    	return false;

    }
    if((utility::bcd::ascii_to_hex(str.at(0),ch_hex)==false) || (ch_hex==0))
    {
    	LOGF_TRACE("Failed to get if purchase disabled");
    	return false;
    }*/
//- check if password entry needed
//- get terminal supported interfaces
//- get flow supported interfaces
//- set supported interfaces in the container
//-


	std::string allowedServices ="";

	AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_GLOBAL_SERVICES), allowedServices);
	char service='0';

	if(allowedServices.size() >common::VoidService)
		service = allowedServices[common::VoidService];

	if(service == '0'){
		std::string message = params.name + " Not Allowed for the Terminal";
		showError(message);
		return false;
	}



	if(service =='3' || service == '4'){
		if(!utility::util::checkPassword(common::VOID))
			return false;
	}
return true;
}

bool MPGSVoidFlow::GetTrxnData() {

	long Stan = 0;
	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	if (acquirer == NULL) {
		DBGF_TRACE("Acquirer is not setup");
		return false;
	}
	acquirer->GetStan(Stan);

	m_FlowContainer.SetDataInt(TAG_TXN_TRN_TYPE, common::VOID);
	TransactionNoEntryViewController TrxIDvc;

	TrxIDvc.setTitle(params.name);
	TrxIDvc.setHeader("Transaction Number");
	TrxIDvc.setMessage("Enter Transaction Number");
	TrxIDvc.setTransactionNo(Stan-1);
	TrxIDvc.execute();

	bool bRet = false;

	switch(TrxIDvc.getReturnType()) {
	case VC_EVT_RET_VALUE: {
		uint64_t ltxnNumber=0;
		utility::strtoull(TrxIDvc.getTransactionNo().c_str(),&ltxnNumber,10);
		params.txnNumber=ltxnNumber;

			bRet = true;
		}
	break;
	case VC_EVT_RET_CANCEL:
	case VC_EVT_RET_TIMEOUT:
	default:
		break;
	}

	return bRet;
}
bool MPGSVoidFlow::PrepareCardFlowExecution()//--HSHM--071117--
{
	LOGF_TRACE("Begin : VoidFlow::PrepareCardFlowExecution");


	std::string allowedServices ="";

	AppComponents::getInstance()->getConfig()->get(config::CONFIG_CARD_GLOBAL_SERVICES,allowedServices);

	char cardService='0';

	if(allowedServices.size() >common::VoidService)
		cardService = allowedServices[common::VoidService];

	if(cardService == '0'){
		std::string message = params.name + " Not Allowed for This Card";
		showError(message);
		return false;
	}


	if(cardService =='3' || cardService == '4'){
		if(!utility::util::checkPassword(common::VOID))
			return false;
	}

	return true;
}
} /* namespace RefPayApp */
