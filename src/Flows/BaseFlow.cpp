

#include "BaseFlow.h"
#include "Framework\Presentation\Controllers\AlertMessageViewController.h"
#include "Framework\Presentation\Controllers\AlertYesNoViewController.h"
#include "Framework\Presentation\Controllers\TextInputViewController.h"
#include "Framework/AppComponents/Config/keys_config.h"
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\UI\UIDefines.h"
#include "Framework\Core\Card\CardTags.h"
#include <sysinfo/sysinfo.h>
#include "Framework\Presentation\Controllers\AmountEntryViewController.h"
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
		do{
			generic::TextInputViewController authCodeVC;
			authCodeVC.setInputMinlength(3);
			authCodeVC.setHeader("Auth ID");
			//authCodeVC.setInputType(presentation::INPUT_NUMBERS);
			authCodeVC.execute();
			if(authCodeVC.getReturnType() == VC_EVT_RET_YES)
			{
				strCode = authCodeVC.getData();
				return true;
			}
		}while(strCode.length()<=0);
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

bool BaseFlow::CheckSIMandBATBar(){
	std::string strConfigParam;
	strConfigParam.clear();
	if ((this->mConfigProvider->get(config::CONFIG_TERMINAL_SIGBAR, strConfigParam)==true))
	{
		int Signal =0;
		Signal = AppComponents::getInstance()->getNetworkProfile()->GetIntSIMSignal();

		int SigBar =0;
		SigBar = atoi(strConfigParam.c_str());
		if(Signal <= SigBar){
			generic::AlertMessageViewController::displayDetailedWarning("Signal Alert", "Weak Signal Strength","Can't Start Transaction");
			return true;
		}
	}

	int isBatteryCharging = 0;
	vfisysinfo::sysGetPropertyInt(vfisysinfo::SYS_PROP_BATTERY_CHARGING ,&isBatteryCharging);
	if(isBatteryCharging == 1)
		return false;

	int isBatteryAvailable = 0;
	vfisysinfo::sysGetPropertyInt(vfisysinfo::SYS_PROP_BATTERY_AVAILABLE ,&isBatteryAvailable);
	if(isBatteryAvailable == 0)
		return false;


	strConfigParam.clear();
	if ((this->mConfigProvider->get(config::CONFIG_TERMINAL_BATBAR, strConfigParam)==true))
	{
		int isBatteryLevel = 0;
		vfisysinfo::sysGetPropertyInt(vfisysinfo::SYS_PROP_BATTERY_CHARGE_LEVEL ,&isBatteryLevel);

		int BatBar =0;
		BatBar = atoi(strConfigParam.c_str());
		if(isBatteryLevel <= BatBar){
			generic::AlertMessageViewController::displayDetailedWarning("Battery Alert", "Low Battery","Can't Start Transaction");
			return true;
		}
	}

	return false;
}
bool BaseFlow::CheckTMSStatus(){
	std::string strConfigParam;
	strConfigParam.clear();
	if ((this->mConfigProvider->get(config::CONFIG_TERMINAL_CHECKUPDATE, strConfigParam)==true))
	{
		if(strConfigParam == "1"){
			generic::AlertMessageViewController::displayDetailedWarning("TMS", "Check For Update First.","need to update parapmeters");
			return true;
		}
	}
	return false;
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
bool BaseFlow::GetBaseAmount() {

	AmountEntryViewController avc;

	avc.setMinAmount(1L);
	avc.setMaxAmount(MAX_AMOUNT);
	avc.setTitle(params.name);

	avc.execute();

	bool bRet = false;

	switch(avc.getReturnType()) {
	case VC_EVT_RET_VALUE: {
			setBaseAmount(avc.getAmount());
			bRet = true;
		}
	case VC_EVT_RET_CANCEL:
	case VC_EVT_RET_TIMEOUT:
	default:
		break;
	}

	return bRet;
}
} // namespace RefPayApp

