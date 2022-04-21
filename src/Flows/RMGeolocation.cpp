/*
 * RMGeolocation.cpp
 *
 *  Created on: Oct 25, 2020
 *      Author: EMAD
 */

#include <Flows/RMGeolocation.h>

#include "Framework\Presentation\Controllers\AlertYesNoViewController.h"

#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Core\Utilities\bcd_utils.h"

#include "Framework\AppComponents\Config\ConfigSQLite\ConfigManager.h"

#include "Framework\AppComponents\Config\keys_config.h"
#include "Framework/Presentation/Controllers/AlertMessageViewController.h"
#include "html/gui.h"
#include "html/jsobject.h"

#include "unistd.h"
#include "stdio.h"
#include <html/prt.h>
#include "Framework/Presentation/UI/Translation.h"
#include "Framework/Presentation/UI/UIDefines.h"
namespace RefPayApp {

RM_Geolocation::RM_Geolocation() :BaseFlow(){
	params.type = common::RM_GEO;
	params.name = tr(UI_STR_TRANSACTION_RKI);


}

RM_Geolocation::~RM_Geolocation() {
	// TODO Auto-generated destructor stub
}
FlowReturn RM_Geolocation::execute() {

	DBGF_TRACE("Geo location execution");
	generic::StatusVC::displayWaitingStatus("Geo Location",tr(UI_STR_PLEASE_WAIT),tr(UI_STR_PROCESSING_MESSAGE));
	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();

		DBGF_TRACE("Check acquirer");
		if (acquirer == NULL) {
			DBGF_TRACE("Acquirer is not setup");
			return FLOW_RET_FAIL;
		}

		transaction::GenericDataContainer m_pTxnDC;
		m_pTxnDC.SetDataInt(TAG_TXN_TRN_TYPE, common::RM_GEO);
		m_pTxnDC.SetDataString(TAG_TXN_TRN_NAME, tr(UI_STR_TRANSACTION_RKI));

		AppComponents::getInstance()->getNetworkProfile()->ApplyProfile(common::ActiveMediaModes::RM);

		DBGF_TRACE("Try to connect");

	    int result = acquirer->ConnectAsyncWait(m_pTxnDC,common::ActiveMediaModes::RM);
		if(result != common::commSuccess){
			/*if(display)
				generic::AlertMessageViewController::displayError("Connection","Can't Open Socket");*/
			return FLOW_RET_FAIL;
	}

		 result = acquirer->ProcessRM(m_pTxnDC);

		acquirer->Disconnect();


		if(result ==  SUCCESS)
			generic::AlertMessageViewController::displayNotification("Geo Location", "Success !!");
		else{
			std::string response ="";
			m_pTxnDC.GetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT, response);
			generic::AlertMessageViewController::displayError("Geo Location", "Failed !!\n"+response);
		}
		return FLOW_RET_OK;
}

} /* namespace RefPayApp */
