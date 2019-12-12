

#include "BaseFlow.h"
#include "Framework\Presentation\Controllers\AlertMessageViewController.h"
#include "Framework\Presentation\Controllers\AlertYesNoViewController.h"
#include "Framework\Presentation\Controllers\TextInputViewController.h"
#include "Framework/AppComponents/Config/keys_config.h"
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\UI\UIDefines.h"
#include "Framework\Core\Card\CardTags.h"

namespace RefPayApp {

    void BaseFlow::showProgress(const std::string &strHeader, const std::string &strMessage)
    {

    	generic::StatusVC::displayWaitingStatus(params.name,strHeader,strMessage);

/*        generic::StatusVC statusMsg;

        statusMsg.setStyle(generic::WAIT_STYLE);
        statusMsg.setTitle(params.name);
        statusMsg.setHeader(strHeader);
        statusMsg.setMessage(strMessage);
        statusMsg.executeAsMessage();*/
    }

    void BaseFlow::showSuccessMessage(const std::string &strMessage)
    {
        generic::AlertMessageViewController::displayNotification(params.name, strMessage);
    }

    void BaseFlow::showError(const std::string &strError)
    {
        generic::AlertMessageViewController::displayError(params.name, strError);
    }

    void BaseFlow::setBaseAmount(unsigned long long amt) {
        params.baseAmount = amt;
        params.totalAmount += params.baseAmount;
    }

	bool BaseFlow::confirmContinueOffline()
	{
		generic::AlertYesNoViewController vc;
		vc.setTitle(params.name);
		vc.setHeader("Continue Offline");
		vc.setMessage("The transaction cannot be completed online. Do you wish to continue offline?");
		vc.execute();

		if(vc.getReturnType() == VC_EVT_RET_YES)
		{
			return true;
		}
		return false;
	}

	bool BaseFlow::processAuthCode(std::string &strCode) {
		generic::TextInputViewController authCodeVC;

		authCodeVC.setHeader("Auth ID");
		//authCodeVC.setInputType(presentation::INPUT_NUMBERS);
		authCodeVC.execute();
		if(authCodeVC.getReturnType() == VC_EVT_RET_YES)
		{
			strCode = authCodeVC.getData();
			return true;
		}

		return false;
	}

	bool BaseFlow::processSignature(vfiafc::Transaction *txn) {
		
		if(!txn->RequiresSignature()) {
			return true;
		}

		generic::AlertYesNoViewController vc;
		vc.setTitle(params.name);
		vc.setHeader("Approved With Signature?");
		vc.execute();

		if(vc.getReturnType() == VC_EVT_RET_YES)
		{
			return true;
		}

		return false;
	}
bool BaseFlow::CheckSettelmentStatus(){

	std::string strConfigParam;
	strConfigParam.clear();
	if ((this->mConfigProvider->get(config::CONFIG_TERMINAL_CHECKUPDATE, strConfigParam)==true))
	{
		if(strConfigParam == "1"){
//			RefPayApp::TMSDownloadFlow flow;
//			flow.ApplyConfigtoDB();
			generic::AlertMessageViewController::displayDetailedWarning("TMS", "Check For Update First.","need to update parapmeters");
			return true;
		}
	}



//check
	long lConfigParam = 0L ;
	if ((this->mConfigProvider->get( config::CONFIG_MERCHANT_LAST_SETTLEMENT_INFO, lConfigParam)==true)){
		if(lConfigParam & TXN_SETTLEMENT_INFO_REPEAT_SETTLEMENT  ){ //UI
			generic::AlertMessageViewController::displayDetailedWarning("Settlement Failed", "The transaction cannot be completed","terminal need to complete settlement.");
			return true;
		}
	}

	////--HSHM-- get batch open time YYYYMMDDHHMM after each settlement it should be set to 000000000000
	//if current date >
	std::string currTime;
    std::string batchOpenTime;
    long long ll_batchOpenTime=0L;
    std:string currentDateTime;
	if ((this->mConfigProvider->get(config::CONFIG_ACQUIRER_BATCH_OPEN_TIME, batchOpenTime)==false) ||
			batchOpenTime.empty()||("00000000000000"==batchOpenTime))
    {
		LOGF_TRACE("Failed to get  Batch open time: %s",batchOpenTime.c_str());
		return false;
    }

	LOGF_TRACE("Get Batch open time: %s",batchOpenTime.c_str());
	utility::getCurrentDateTime(utility::YYYYMMDD,currentDateTime);
	utility::getCurrentDateTime(utility::HHMMSS, currTime);
	currentDateTime=currentDateTime+currTime;
	long long ll_currentDateTime=0L;

	LOGF_TRACE("currentDateTime:%s , batchOpenTime:%s",currentDateTime.c_str(),batchOpenTime.c_str());
	if(currentDateTime.compare(batchOpenTime)<0)
    {
		LOGF_TRACE("currentDateTime < batchOpenTime");
		return false;
    }

//	if((!utility::strtoll(batchOpenTime.c_str(),ll_batchOpenTime,10))||(0L==ll_batchOpenTime))
//	{
//		LOGF_TRACE("failed to get batch open time long or no batch exists");
//		ERROR_RETURN(NULL);
//	}
//	if(!utility::strtoll(currentDateTime.c_str(),ll_currentDateTime,10))
//	{
//		LOGF_TRACE("failed to get batch current time long");
//		ERROR_RETURN(NULL);
//	}

	/*if(
		  (
				  (!strtoll(batchOpenTime.c_str(),ll_batchOpenTime,10))||
				  (0L==ll_batchOpenTime)
		   )||
		   (
				   0==(ll_batchOpenTime=utility::getTimeinSecs(batchOpenTime))
		   )
	   )
	{
		LOGF_TRACE("failed to get batch open time long or no batch exists");
		return false;
	}*/

	if(0==(ll_batchOpenTime=utility::getTimeinSecs(batchOpenTime)))
	{
		LOGF_TRACE("failed to get batch open time long or no batch exists");
		return false;
	}
	if(0==(ll_currentDateTime=utility::getTimeinSecs(currentDateTime)))
	{
		LOGF_TRACE("failed to get batch current time long");
		return false;
	}


	if(/*1000000L*/(24*60*60)>(ll_currentDateTime-ll_batchOpenTime))//will fail for last day in month or last day in year so we use seconds instead
	{
		//diff is less than one day
		LOGF_TRACE("diff is less than one day: %d",(ll_currentDateTime-ll_batchOpenTime));


		std::string settleDateTime=batchOpenTime.substr(0,8);

		long long ll_SettlDateTime=0L;

	   std::string settelTime = GetSettelTime();

		if(settelTime.empty())
		{
			LOGF_TRACE("Failed to get Batch open time");
			return false;
		}
		settleDateTime=settleDateTime+settelTime;
		ll_SettlDateTime=utility::getTimeinSecs(settleDateTime);
		if(ll_batchOpenTime>=ll_SettlDateTime){
			//batch was opened after settlement time
			ll_SettlDateTime+=(24*60*60);
		}

		if(ll_currentDateTime>=ll_SettlDateTime)
		{

			generic::AlertMessageViewController::displayDetailedWarning("Auto Settlement", "The transaction cannot be completed","Close Batch First");
			return true;
		}
		else
		    return false;

	}
	else{
		generic::AlertMessageViewController::displayDetailedWarning("Auto Settlement", "The transaction cannot be completed","Close Batch First");
		return true;
	}
   //return false;
}
std::string BaseFlow::GetSettelTime()
{
	config::IConfigProvider* configProvider = AppComponents::getInstance()->getConfig();
	if(!configProvider)
	{
		DBGF_TRACE("Instance of configManager is not available");
		ERROR_RETURN(NULL);
	}

   std::string settelTime;
   if ((configProvider->get(config::CONFIG_TERMINAL_AUTO_SETTLE_TIME, settelTime)==false) || (settelTime == "NA"))
   {
	LOGF_TRACE("Failed to get if purchase enabled");
	// ERROR_RETURN(NULL);
	return "";
   }

  // if(!utility::util::ValidateTime(settelTime))
//   ERROR_RETURN(NULL);

   return settelTime;
}

bool BaseFlow::isConsecutive(std::string pan){
	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();

	if (acquirer == NULL) {
		DBGF_TRACE("Acquirer is not setup");
		return false;
	}
	int result=0;
	int TotalApprvoedTxns = 0;
	TotalApprvoedTxns = acquirer->GetApprovedTransactionCount();
	transaction::GenericDataContainer approvedTxnData;
	bool formFirst= true;
	long txnInfo = 0;
	int panCount =0;
	std::string sPanCount ="2";
	AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_PANCOUNT), sPanCount);
	panCount = std::stoi(sPanCount);
	while(TotalApprvoedTxns--)
	{
		 approvedTxnData.Reset();
		 txnInfo = 0;
		 bool adviceAvailable = false;
		 if((result = acquirer->FetchApprovedTxn(approvedTxnData, adviceAvailable,formFirst)) != SUCCESS)
			 return false;

		 if(!adviceAvailable)
			 return false;

		 //--HSHM--190418-- need to check if the trx is reversed if yes skip
		 approvedTxnData.GetDataLong(TAG_TXN_INFO, txnInfo);
		 if((txnInfo & TXN_INFO_REVERSAL)||(txnInfo & TXN_INFO_REPEAT_REVERSAL) /*|| (txnInfo & TXN_INFO_VOIDED) /*|| (txnInfo & TXN_INFO_COMPLETED_OFFLINE)*/)
			   continue;

		 int trxType = common::UNDEFINED;
		 approvedTxnData.GetDataInt(TAG_TXN_TRN_TYPE, trxType);
		 if(trxType == common::VOID || trxType == common::PRE_AUTH)
			 continue;

		 std::string cardPan ="";
		 approvedTxnData.GetDataString(TAG_CARD_PAN, cardPan);

		 if(pan == cardPan){
			 panCount--;
			 if(panCount <=0)
				 return true;
		 }
	}

	return false;
}
} // namespace RefPayApp

