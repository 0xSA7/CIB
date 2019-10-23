

#include "BaseFlow.h"
#include "Framework\Presentation\Controllers\AlertMessageViewController.h"
#include "Framework\Presentation\Controllers\AlertYesNoViewController.h"
#include "Framework\Presentation\Controllers\TextInputViewController.h"
#include "Framework/AppComponents/Config/keys_config.h"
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
//check
	long lConfigParam = 0L ;
	if ((this->mConfigProvider->get( config::CONFIG_MERCHANT_LAST_SETTLEMENT_INFO, lConfigParam)==true)){
		if(lConfigParam & TXN_SETTLEMENT_INFO_REPEAT_SETTLEMENT  ){ //UI
			generic::AlertMessageViewController::displayDetailedWarning("Settlement Failed", "The transaction cannot be completed","terminal need to complete settlement.");
			return true;
		}
	}
   return false;
}

} // namespace RefPayApp

