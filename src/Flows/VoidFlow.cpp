/*
 * VoidFlow.cpp
 *
 *  Created on: Sep 22, 2018
 *      Author: Hisham Zaher
 */

#include "Flows/VoidFlow.h"

#include <log/liblog.h>
#include "Framework/AppComponents/Config/keys.h"//--HSHM--071117--

#include "Framework/AppComponents/Config/keys.h"//--HSHM--071117--
#include "Framework/AppComponents/FinancialTransactions/Refund.h"
#include "Framework/Core/Utilities/string_utils.h"//--HSHM--190418--
#include "Framework/Presentation/Controllers/IdleViewController.h"
#include "Framework/Presentation/Controllers/PresentCardViewController.h"
#include "Framework/Presentation/Controllers/StatusVC.h"
#include "Framework/Presentation/Controllers/TransactionNoEntryViewController.h"
#include "Framework/Presentation/UI/Translation.h"
#include "Framework/Presentation/UI/Translation.h"
#include "Framework/Presentation/UI/UIDefines.h"
#include "Framework\Core\Utilities\util.h"
#include "Framework/AppComponents/Cashier/Cashier.h"
using namespace cashier;
namespace RefPayApp {

VoidFlow::VoidFlow() : BaseFlow() {
	params.type = common::VOID;
	params.name = "Void";
	m_ptr_void=NULL;
	mTransaction_result=false;//--HSHM--200518--
	m_bOffline= false;
	mCardResult=false;//--HSHM--200518--
#ifndef SEE_UX
	mVendingResult=true;//--HSHM--200518--
#else
	mVendingResult=false;
#endif

    m_FlowContainer.SetDataInt(TAG_TXN_TRN_TYPE,params.type);//--HSHM--071117--use container

    std::string strConfigParam;
	if ((mConfigProvider->get(config::CONFIG_MERCHANT_MERCHANT_NAME, strConfigParam)==true) && (strConfigParam != "NA"))
	{

	    params.merchantName=strConfigParam; // CONFIG_MERCHANT_MERCHANT_NAME = "Dr Max Payne"

	}
	strConfigParam.clear();
	if ((mConfigProvider->get(config::CONFIG_MERCHANT_MERCHANT_ADDRESS, strConfigParam)==true) && (strConfigParam != "NA"))
	{

	    params.merchantAddress=strConfigParam; // CONFIG_MERCHANT_MERCHANT_NAME = "Dr Max Payne"

	}
	strConfigParam.clear();
	if ((mConfigProvider->get(config::CONFIG_MERCHANT_CITY, strConfigParam)==true) && (strConfigParam != "NA"))
	{

		params.merchantCity=strConfigParam; // CONFIG_MERCHANT_MERCHANT_NAME = "Dr Max Payne"

	}

	strConfigParam.clear();
	if ((mConfigProvider->get(config::CONFIG_MERCHANT_COUNTRY_AMEX, strConfigParam)==true) && (strConfigParam != "NA"))
	{

		params.merchantCountry=strConfigParam; // CONFIG_MERCHANT_MERCHANT_NAME = "Dr Max Payne"

	}
/*	strConfigParam.clear();
	if ((mConfigProvider->get(config::CONFIG_TERMINAL_VOID_ENABLED, strConfigParam)==true) && (strConfigParam != "NA"))
	{

	    voidEnabled=std::stoi(strConfigParam);

	}*/
    params.name = "Void";
   // params.txnReceiptFooter=tr(UI_STR_RECEIPTFOOTER);

    m_FlowContainer.SetDataString(TAG_TXN_TRN_NAME, tr(UI_STR_TRANSACTION_VOID));//--HSHM--071117--use container
}



VoidFlow::~VoidFlow() {
	if(m_ptr_void)
	{
		delete m_ptr_void;
		m_ptr_void=NULL;
	}
}

FlowReturn VoidFlow::execute() {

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
		DBGF_ERROR("Failed to start Void");
		showError("Failed to start Void");
		return FLOW_RET_FAIL;
	}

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
			if(!GetTrxnNo())
				return FLOW_RET_CANCEL;
		}
	}
	else{
		if(!GetTrxnNo())
			return FLOW_RET_CANCEL;
	}

/*	if(!GetTrxnNo())
		return FLOW_RET_CANCEL;*/

	showProgress();


	FlowReturn flowResult = FLOW_RET_FAIL;

	DBGF_TRACE("Initiating void");

	m_ptr_void=new vfiafc::Void(params,&m_FlowContainer);////--HSHM--200518--
	int extendedError = 0;


	bool result = false;
	result  = m_ptr_void->GetTrx(extendedError);

	if(!result){
		DBGF_TRACE("Void failed, error = %d", extendedError);
		std::string statusAdditionalText;
		m_FlowContainer.GetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT, statusAdditionalText);
		showError("Failed\n"+statusAdditionalText);
		flowResult = FLOW_RET_FAIL;
	}else{

		long txnInfo = 0;
		m_FlowContainer.GetDataLong(TAG_TXN_PARENT_TRX_INFO, txnInfo);

		if(false==PrepareCardFlowExecution())
			{
				DBGF_ERROR("Failed to start VOID");
				showError("Failed to start VOID");
				return FLOW_RET_FAIL;
			}

		if (m_bOffline || (txnInfo & TXN_INFO_COMPLETED_OFFLINE) ){
			m_FlowContainer.SetDataInt(TAG_TXN_TRN_TYPE, common::VOID);
			if(processOffline(*m_ptr_void))
			{
				mCardResult = true;
				flowResult = FLOW_RET_OK;

				mTransaction_result=true;
			}
			else
			{
		//		showError("Failed");
				flowResult = FLOW_RET_FAIL;
			}
		}else{
			result = m_ptr_void->execute(extendedError);
			mTransaction_result=result;//--HSHM--200518--

			mCardResult=result;//(cardresult==CARD_SUCCESS);//--HSHM--200518--
			//
			if (!mCardResult)//should be considered failed if card decision failed or the flow result is failure
			{
				DBGF_TRACE("Void failed, error = %d", extendedError);
				std::string statusAdditionalText;
				m_FlowContainer.GetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT, statusAdditionalText);
				//showError("Failed\n"+statusAdditionalText);
				flowResult = FLOW_RET_FAIL;
			}else{
				//showSuccessMessage("Approved");
				flowResult = FLOW_RET_OK;
			}
			//--HSHM--200518--
			#ifndef SEE_UX
				doCommit();//--HSHM--190418-- update transaction record and send reversal if needed
			#endif

		}
	}
	return flowResult;
}
void VoidFlow::doCommit()//--HSHM--200518--
{
	if(NULL==m_ptr_void)
		return;
    DBGF_TRACE("DisplayProcessing...");

    generic::StatusVC::displayWaitingStatus(params.name,tr(UI_STR_PLEASE_WAIT),tr(UI_STR_PROCESSING_MESSAGE));

    /*generic::StatusVC statusMsg;
    statusMsg.setStyle(generic::WAIT_STYLE);
    statusMsg.setTitle(tr(UI_STR_TRANSACTION_LOGON));
    statusMsg.setHeader(tr(UI_STR_PLEASE_WAIT));
    statusMsg.setMessage(tr(UI_STR_PROCESSING_MESSAGE));
    statusMsg.executeAsMessage();*/
	m_ptr_void->Commit(mTransaction_result,mCardResult,mVendingResult);//--HSHM--190418-- update transaction record and send reversal if needed
	if(mTransaction_result&&mCardResult&&mVendingResult)//--HSHM--190418--
	{

		   LOGF_TRACE("check if update Batch open time needed");
		   std:string batchOpenTime;
		   std::string currTime;
			mConfigProvider->get(config::CONFIG_ACQUIRER_BATCH_OPEN_TIME, batchOpenTime);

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
bool VoidFlow::GetTrxnNo() {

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


bool VoidFlow::processOffline(vfiafc::Void &txn) {

	std::string strAuthCode = "";
//	if(!processAuthCode(strAuthCode))
	//	return false;

	m_FlowContainer.GetDataString(TAG_ACQ_M_AUTH_CODE, strAuthCode);
	showProgress();

	DBGF_TRACE("processOffline");

	if(!txn.registerOffline()) {
		DBGF_TRACE("ContinueOffline failed");
		return false;
	}
	return true;
}
bool VoidFlow::PrepareFlowExecution()//--HSHM--071117--
{
	//-- the goal is to check the flow allowance and get mandatory terminal configuration data to init the flow container
	LOGF_TRACE("Begin : VoidFlow::PrepareFlowExecution");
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

bool VoidFlow::PrepareCardFlowExecution()//--HSHM--071117--
{
	LOGF_TRACE("Begin : VoidFlow::PrepareCardFlowExecution");


	std::string allowedServices ="";

	this->mConfigProvider->get(config::CONFIG_CARD_GLOBAL_SERVICES,allowedServices);

	char cardService='0';

	if(allowedServices.size() >common::VoidService)
		cardService = allowedServices[common::VoidService];

	if(cardService == '0')
		return false;

	if(cardService =='2' || cardService =='4'){

		m_bOffline = true;
	}

	if(cardService =='3' || cardService == '4'){
		if(!utility::util::checkPassword(common::VOID))
			return false;
	}

	/*if(allowedServices.size() >common::ConsecutiveService +1)
		cardService = allowedServices[common::ConsecutiveService];

	std::string terminalAllowedServices ="";

	AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_GLOBAL_SERVICES), terminalAllowedServices);
	char service='0';
	if(terminalAllowedServices.size() >common::ConsecutiveService +1)
		service = terminalAllowedServices[common::ConsecutiveService];
	if(service =='1' && cardService =='1')
	{
	string lastPan;
	lastPan.clear();
	 this->mConfigProvider->get(config::CONFIG_TERMINAL_LAST_PAN,lastPan);
	 if(lastPan.compare(params.cardPAN)== 0)
	 {
		 //consecutive transaction
		 DBGF_TRACE("Purchase failed, Consecutive Transaction");
		showError("Consecutive Transaction");

		return false;
	 }
	}
*/
return true;
}
} /* namespace vfiafc */
