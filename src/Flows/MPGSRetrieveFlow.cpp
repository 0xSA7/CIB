/*
 * MPGSRetrieveFlow.cpp
 *
 *  Created on: Nov 08, 2022
 *      Author: Emad Hamdy
 */

#include "MPGSRetrieveFlow.h"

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

using namespace cashier;
namespace RefPayApp {

MPGSRetrieveFlow::MPGSRetrieveFlow(bool bOffline) : BaseFlow(), allowedCashback(false), allowedTips(false) {
	// TODO Auto-generated constructor stub
	m_ptr_MPGSRetrieve=NULL;
	mTransaction_result=false;//--HSHM--200518--
	mCardResult=false;//--HSHM--200518--
#ifndef SEE_UX
	mVendingResult=true;//--HSHM--200518--
#else
	mVendingResult=false;
#endif
	std::string strConfigParam ="";



		params.type = common::MPGS_RETRIEVE;
	    m_FlowContainer.SetDataInt(TAG_TXN_TRN_TYPE,common::MPGS_RETRIEVE);//--HSHM--071117--use container
	    params.name = "Retrieve";
	    m_bOffline = false;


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

MPGSRetrieveFlow::~MPGSRetrieveFlow() {
	// TODO Auto-generated destructor stub
	if(m_ptr_MPGSRetrieve)
	{
		delete m_ptr_MPGSRetrieve;
		m_ptr_MPGSRetrieve=NULL;
	}
}

FlowReturn MPGSRetrieveFlow::execute() {

	if(CheckBATBar()){
		return FLOW_RET_CANCEL;
	}

	if(CheckTMSStatus()){
		return FLOW_RET_CANCEL;
	}

	if(utility::util::CheckSettelmentStatus()){
		return FLOW_RET_CANCEL;
	}

	m_FlowContainer.SetDataInt(TAG_TXN_CARREFOUR, 0);
//--EMAD--081122--
	//no need to check if it's allowed or not yet
/*	if(false==PrepareFlowExecution())
	{
		DBGF_ERROR("void not allowed");
		return FLOW_RET_CANCEL;
	}*/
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
	//---
	showProgress();
	FlowReturn flowResult = FLOW_RET_FAIL;
	int extendedError = 0;
	bool result = false;
	int cardresult = FLOW_RET_FAIL;

	m_FlowContainer.SetDataString(TAG_ACQ_MPGS_OrderId,  params.OrderId);
	m_FlowContainer.SetDataString(TAG_ACQ_MPGS_TRXID,  params.TransactionId);


	DBGF_TRACE("Initiating Retrieve");
	m_ptr_MPGSRetrieve=new vfiafc::MPGSRetrieve(params,&m_FlowContainer);//--HSHM--071117--


		result = m_ptr_MPGSRetrieve->execute(extendedError);//purchase.execute(extendedError);
		mTransaction_result=result;//--HSHM--200518--

		//--EMAD--020523-- check host decision only
		int hostDecision=-1;
		m_FlowContainer.GetDataInt(TAG_TXN_HOST_DECISION, hostDecision); //Success

		if (hostDecision!=common::APPROVED)//should be considered failed if card decision failed or the flow result is failure
		{
			DBGF_TRACE("MPGS Retrieve failed, error = %d", extendedError);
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



	return flowResult;
}

void MPGSRetrieveFlow::doCommit()//--HSHM--200518--
{
	if(NULL==m_ptr_MPGSRetrieve)
			return;

	    DBGF_TRACE("DisplayProcessing...");
	    generic::StatusVC::displayWaitingStatus(params.name,tr(UI_STR_PLEASE_WAIT),tr(UI_STR_PROCESSING_MESSAGE));

	    generic::StatusVC statusMsg;
	    statusMsg.setStyle(generic::WAIT_STYLE);
	    statusMsg.setTitle(tr(UI_STR_TRANSACTION_LOGON));
	    statusMsg.setHeader(tr(UI_STR_PLEASE_WAIT));
	    statusMsg.setMessage(tr(UI_STR_PROCESSING_MESSAGE));
	    statusMsg.executeAsMessage();
	    m_ptr_MPGSRetrieve->Commit(mTransaction_result,mCardResult,mVendingResult);//--HSHM--190418-- update transaction record and send reversal if needed
//		if(mTransaction_result&&mCardResult&&mVendingResult)//--HSHM--190418--
//		{
//
//			   LOGF_TRACE("check if update Batch open time needed");
//			   std:string batchOpenTime;
//			   std::string currTime;
//				mConfigProvider->get(config::CONFIG_ACQUIRER_BATCH_OPEN_TIME, batchOpenTime);
//
//				long long ll_batchOpenTime=0L;
//
//				if(  batchOpenTime.empty()||
//					 (false==utility::strtoll(batchOpenTime.c_str(),ll_batchOpenTime,10)) ||
//					 (ll_batchOpenTime==0L))
//				{
//					LOGF_TRACE("need to update Batch open time: %s",batchOpenTime.c_str());
//
//					//utility::getCurrentDateTime(utility::YYYYMMDD,batchOpenTime);
//
//					utility::getCurrentDateTime(utility::YYYYMMDD,batchOpenTime);
//					utility::getCurrentDateTime(utility::HHMMSS, currTime);
//					batchOpenTime=batchOpenTime+currTime;
//					if (false==mConfigProvider->set(config::CONFIG_ACQUIRER_BATCH_OPEN_TIME, batchOpenTime))
//					{
//						LOGF_TRACE("Failed to set  Batch open time: %s",batchOpenTime.c_str());
//					}
//				}
//				else
//				{
//					LOGF_TRACE("no need to update Batch open time: %s",batchOpenTime.c_str());
//
//				}
//
//		}
}



bool MPGSRetrieveFlow::PrepareFlowExecution()//--HSHM--071117--
{
	//-- the goal is to check the flow allowance and get mandatory terminal configuration data to init the flow container
	LOGF_TRACE("Begin : MPGSRetrieveFlow::PrepareFlowExecution");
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
	/*if(service ==2 || service == 4){
		 params.type = common::PURCHASE_OFFLINE;
		 m_FlowContainer.SetDataInt(TAG_TXN_TRN_TYPE,common::PURCHASE_OFFLINE);
		 params.name = "Offline Sale";
		 m_bOffline = true;
	}*/


	if(service =='3' || service == '4'){
		if(!utility::util::checkPassword(common::VOID))
			return false;
	}
return true;
}

bool MPGSRetrieveFlow::GetTrxnData() {

	bool ret=false;
	std::string orderId,trxId;
	generic::LogInViewController logIn;
	logIn.setTitle(params.name);
	logIn.setValues("Enter Order ID","Enter Trx ID",tr("right"));
	logIn.setInputType(presentationLogin::INPUT_NUMBERS);
	logIn.setInputType_2(presentationLogin::INPUT_NUMBERS);

	AppComponents::getInstance()->getConfig()->get(config::CONFIG_ACQUIRER_MPGS_ORDER_ID,orderId);
	AppComponents::getInstance()->getConfig()->get(config::CONFIG_ACQUIRER_MPGS_TRANSACTION_ID,trxId);
#ifdef _DEBUG

	if (orderId.length()>=20 && trxId.length()>=20)
	{
		logIn.setData(orderId);
		logIn.setData_2(trxId);

	}
#endif
	logIn.execute();


	switch(logIn.getReturnType())
	{
	case VC_EVT_RET_YES:
	{
		orderId = logIn.getData();
		trxId = logIn.getData_2();
		if(orderId.length()<=0){
			generic::AlertMessageViewController::displayError(params.name, "Invalid input!!");
			return false;
		}
		if(trxId.length()<=0){
			generic::AlertMessageViewController::displayError(params.name, "Invalid input!!");
			return false;
		}
		params.OrderId=orderId;
		params.TransactionId=trxId;

		DBGF_TRACE("OrderID  %s",params.OrderId.c_str());
		DBGF_TRACE("TransactionID  %s",params.TransactionId.c_str());

		ret=true;
	}
	break;
	case VC_EVT_RET_CANCEL:
	case VC_EVT_RET_TIMEOUT:
	case VC_EVT_RET_NO:
	default:
	break;
	}

	return ret;}

} /* namespace RefPayApp */
