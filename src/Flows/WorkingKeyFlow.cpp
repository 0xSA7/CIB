
#include "WorkingKeyFlow.h"

#include <log/liblog.h>

#include "Framework\AppComponents\FinancialTransactions\UploadAdvice.h"
#include "Framework\Presentation\Controllers\AlertYesNoViewController.h"
#include "Framework\Presentation\Controllers\AlertMessageViewController.h"
#include "Framework\AppComponents\Config\IConfigProvider.h"//--HSHM--071117--
#include "Framework/AppComponents/Config/keys_config.h"
#include "Framework\Presentation\UI\UIDefines.h"
#include "Framework\Presentation\UI\Translation.h"
namespace RefPayApp {

WorkingKeyFlow::WorkingKeyFlow()  : BaseFlow() {
	params.type = common::WORKING_KEY;
	params.name = "Working Key";
	display = true;
}
WorkingKeyFlow::WorkingKeyFlow(bool displayError)  : BaseFlow() {
	params.type = common::WORKING_KEY;
	params.name = "Working Key";
	display = displayError;
}
WorkingKeyFlow::~WorkingKeyFlow() {
	// TODO Auto-generated destructor stub
}

FlowReturn WorkingKeyFlow::execute() {

	if(CheckBATBar()){
		return FLOW_RET_FAIL;
	}

	std::string defaultTrx;
	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_DEFTRX,defaultTrx);
	if(defaultTrx =="2")
		return FLOW_RET_FAIL;

	generic::StatusVC::displayWaitingStatus("Working Key",tr(UI_STR_PLEASE_WAIT),tr(UI_STR_PROCESSING_MESSAGE));

	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();

	DBGF_TRACE("Check acquirer");
	if (acquirer == NULL) {
		DBGF_TRACE("Acquirer is not setup");
		return FLOW_RET_FAIL;
	}

	transaction::GenericDataContainer m_pTxnDC;
	AppComponents::getInstance()->getNetworkProfile()->ApplyProfile(common::ActiveMediaModes::AUTH);

	DBGF_TRACE("Try to connect");
	int result = acquirer->ConnectAsyncWait(m_pTxnDC);
	if(result != common::commSuccess){
		/*if(display)
			generic::AlertMessageViewController::displayError("Connection","Can't Open Socket");*/
		return FLOW_RET_FAIL;
	}

	result = acquirer->ProcessRKI(m_pTxnDC);

	acquirer->Disconnect();


	if(result ==  SUCCESS)
		generic::AlertMessageViewController::displayNotification("Working Key", "Success To Download Working Key");
	else{
		std::string response ="";
		m_pTxnDC.GetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT, response);
		generic::AlertMessageViewController::displayError("Working Key", "Failed To Download Working Key\n"+response);
	}
	return FLOW_RET_OK;
}
} /* namespace RefPayApp */
