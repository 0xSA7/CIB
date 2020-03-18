/*
 * RefPayAppApp.cpp
 *
 */

#include "RefPayAppApp.h"
#include <log/liblog.h>
#include "Presentation/Controllers/IdleLogoViewController.h"
#include "Presentation\Controllers\RefPayAppIdleViewController.h"
#include "Framework\AppComponents\AppComponents.h"
#include "Framework\Presentation\Controllers\StatusVC.h"
#include "Flows\BootFlow.h"

#include "Framework\Presentation\UI\direct.h"
#include "UX300-Sielaff.h"
#include "Presentation/Controllers/UX300IdleViewController.h"
#include "sysinfo/vfisyspm.h"
#include <vficom.h>
#include "Flows\TMSDownload.h"
#include "Framework\AppComponents\Config\keys_config.h"
#include "Framework\Presentation\Controllers\AlertMessageViewController.h"
#include "Framework\Core\Utilities\util.h"
#include "Flows\SettlementFlow.h"
#include "Flows\WorkingKeyFlow.h"

vfiafc::Application *getApplication() {
	static RefPayAppApp *ptr = NULL;
	if (!ptr) {
		ptr = new RefPayAppApp();
	}
	return ptr;
}

RefPayAppApp::RefPayAppApp() :
		vfiafc::Application() {
}

RefPayAppApp::~RefPayAppApp() {
}

vfiafc::AppResult RefPayAppApp::onCreate() {

	//ui::direct::set_resource_dir("I:4/WWW/VX675");
	//generic::StatusVC::displaySplashScreen("Initializing application...", 20);
	return vfiafc::APP_SUCCESS;
}

vfiafc::AppResult RefPayAppApp::onStart(bool firstLaunch) {

	RefPayApp::BootFlow* bootFlow =
			(RefPayApp::BootFlow*) new RefPayApp::BootFlow();
	bootFlow->setDisplayOOB(firstLaunch);

	bootFlow->execute();

	//vfisyspm::vfisyspmError vfisyspmErrorRetval=vfisyspm::sys_CriticalSectionEnter(vfisyspm::PM_CRIT_SUPRESS_STANDBY);
		//	DBGF_TRACE("sys_CriticalSectionEnter retval: %d",vfisyspmErrorRetval);

	delete bootFlow;
	return vfiafc::APP_SUCCESS;
}

vfiafc::AppResult RefPayAppApp::onIdle() {

	DBGF_TRACE("RefPayAppApp::onIdle - Running an IdleVC\n");





	/*config::IConfigProvider* configProvider = AppComponents::getInstance()->getConfig();
	if(configProvider)
	{
		std::string strConfigParam;
		strConfigParam.clear();
		if ((configProvider->get(config::CONFIG_TERMINAL_CHECKUPDATE, strConfigParam)==true))
		{
			//strConfigParam = "1";
		   if(strConfigParam == "1"){
			   RefPayApp::TMSDownloadFlow flow;
			   flow.Process_Params("P");
		   }
		}
	}*/

	std::string wkey ="";
	 AppComponents::getInstance()->getConfig()->get(config::CONFIG_ACQUIRER_WORKING_KEY,wkey);
	 if(wkey =="" || wkey =="NA"){

		 RefPayApp::WorkingKeyFlow Flow(false);
		 Flow.execute();

		 /*IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
		if (acquirer != NULL) {
			AppComponents::getInstance()->getNetworkProfile()->ApplyCurrentProfile();
			DBGF_TRACE("Try to connect");
			transaction::GenericDataContainer dataContainer;
			int result = acquirer->ConnectAsyncWait(dataContainer);
			if (result == common::commSuccess) {
				dataContainer.SetDataInt(TAG_TXN_TRN_STATUS, common::INITIAL);

				//checking working key
				result = acquirer->ProcessRKI(dataContainer);

				acquirer->Disconnect();
			}else{
				//generic::AlertMessageViewController::displayError("Connection","Can't Open Socket");
			}
		}*/
	 }

	 if(utility::util::CheckSettelmentStatus(0)){
		 RefPayApp::SettlementFlow SettlFlow(0) ;
		 SettlFlow.execute();
	 }

	RefPayAppLogo::RefPayAppLogoViewController vc;
	vc.init();
	vc.execute();


//	int rc = ProcessVendingMahchine();

	return vfiafc::APP_SUCCESS;
}

vfiafc::AppResult RefPayAppApp::onStop() {
	return vfiafc::APP_SUCCESS;
}

vfiafc::AppResult RefPayAppApp::onDestroy() {
	return vfiafc::APP_SUCCESS;
}

std::string RefPayAppApp::getAppTitle() {
	return "RefPayApp";
}

std::string RefPayAppApp::getAppVer() {
	return "RefPayApp 1.1.0";
}
