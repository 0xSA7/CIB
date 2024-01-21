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
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Core\PlatformSpecific\PlatformDependencyOwner.h"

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
#include <sysinfo/sysinfo.h>
#include <sysinfo/sysbar.h>
#include "version.h"
#include "Flows/RMGeolocation.h"
#include "Framework\AppComponents\Config\ConfigINI\ConfigINI.h"
#include "Framework/Core/Shared/PrepareDUKPTkey.h"
#include <fstream>
#include "Flows\SettlementFlow.h"
#include "Flows\TMSDownload.h"
#include "Framework\AppComponents\Journal\VFIJournal.h"
#include "Framework\Core\Shared\Common.h"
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

	vfisysinfo::sysRefreshStatusBar(1);
	DBGF_TRACE("RefPayAppApp::onIdle - Running an IdleVC\n");

	//20-09-2020 AELSHAL don't connect if we didn't init
	AppComponents* appComponents = AppComponents::getInstance();
	std::string tid="";
	appComponents->getConfig()->get(config::CONFIG_ACQUIRER_TERMINAL_ID,tid);
	if(SOFTWARE_VERSION != "0.00.00.00" && tid != "00000000")
	{
		std::string wkey ="";
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_ACQUIRER_WORKING_KEY,wkey);
		 if(wkey =="" || wkey =="NA"){

			 RefPayApp::WorkingKeyFlow Flow(false);
			 Flow.execute();
		 }

		 if(utility::util::CheckSettelmentStatus(0)){
			 RefPayApp::SettlementFlow SettlFlow(0) ;
			 SettlFlow.execute();
		 }else{
			std::ifstream inFile("./flash/ver.txt");
			std::string fileVersion ="";
			if(inFile.is_open()){
				inFile>> fileVersion;
				inFile.close();
				std::remove("./flash/ver.txt");
			}


			std::string softwareVersion="";
			AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_SW_VER,softwareVersion);
			RefPayApp::SettlementFlow SettlFlow(0) ;
			int totalapproved=0;
			SettlFlow.GetApprovedCount(totalapproved);
			if(softwareVersion != SOFTWARE_VERSION || (fileVersion != "" && fileVersion != SOFTWARE_VERSION)){

				AppComponents::getInstance()->getConfig()->set(config::CONFIG_TERMINAL_CHECKUPDATE,"1");
				if(totalapproved == 0){// no batch, update configuration
					journal::VFIJournal *ljournal = (journal::VFIJournal*) AppComponents::getInstance()->getJournal();
					ljournal->DeleteJournal();
					RefPayApp::TMSDownloadFlow flow;
					flow.Execute_PartialDld();
				}else{// do settlement then update TMS
					SettlFlow.execute();
				}
			}

		 }
	}

	//--EMAD--011123--
	//Check for update if the batch is empty
	int totalapproved=0;
	RefPayApp::SettlementFlow SettlFlow(0) ;
	SettlFlow.GetApprovedCount(totalapproved);
	std::string tmsOn ="";
	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_TMSON, tmsOn);
	if(totalapproved==0&&tmsOn == "1"){
		journal::VFIJournal *ljournal = (journal::VFIJournal*) AppComponents::getInstance()->getJournal();
		ljournal->DeleteJournal();
		RefPayApp::TMSDownloadFlow flow;
		flow.Execute_PartialDld();

	}

	////////////////////////////////////////////////////
	//--EMAD--
	std::string Geo_On = "";
	Geo_On.clear();
	AppComponents::getInstance()->getConfig()->get(
			config::CONFIG_TERMINAL_GEOLOCATION_ON, Geo_On);
	if (Geo_On == "1") {
	RefPayApp::RM_Geolocation Geo;
	Geo.execute(); // executing Geo location every settlement
	}
	std::string Deftrx;
	AppComponents::getInstance()->getConfig()->get(
			config::CONFIG_TERMINAL_DEFTRX, Deftrx);
	if (Deftrx == "2") {
		//--EMAD-041223-- Check if the Forced SIM selection is selected
		int result=-1;
		int selectedSIM =-1;
		com_ErrorCodes com_errno;

		result = com_GetDevicePropertyInt(COM_PROP_SELECT_SIM_SLOT ,&selectedSIM,&com_errno);
		DBGF_TRACE("Current SIM %d, %d",selectedSIM,com_errno);
		std::string forceSIM = "";
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_FORCE_SIM, forceSIM);
	/*	std::string media;
		InitConnectParamsDynamic(media,common::ActiveMediaModes::MPGS);
		*/
		if(utility::inttostr(selectedSIM)!=forceSIM){
			std::string profile ="";
			profile = AppComponents::getInstance()->getNetworkProfile()->ApplyProfile(common::ActiveMediaModes::MPGS);

			if(!AppComponents::getInstance()->getNetworkProfile()->SwitchSIM(profile,selectedSIM)){
										DBGF_TRACE("Failed to Switch");
									}
			vfisysinfo::sysRefreshStatusBar(1);
				platform::PlatformDependencyOwner::getStub().sleep(3000);
					profile = AppComponents::getInstance()->getNetworkProfile()->ApplyProfile(common::ActiveMediaModes::MPGS);

					AppComponents::getInstance()->getNetworkProfile()->WaitForSIMState();

					com_AttachNetwork(AppComponents::getInstance()->getNetworkProfile()->gitProfileProp(profile,common::ProfileProps::NETWORK).c_str(),&com_errno);

					vfisysinfo::sysRefreshStatusBar(1);
					platform::PlatformDependencyOwner::getStub().sleep(3000);
					transaction::GenericDataContainer dataContainer;
					IAcquirer *acquirer = AppComponents::getInstance()->getCIBAcquirer();
					if (acquirer != NULL) {
						transaction::GenericDataContainer dataContainer;
						acquirer->ConnectAsync(dataContainer);
						DBGF_TRACE("Try to connect wait");
						result =acquirer-> ConnectWait(dataContainer);
					}



		}
		//--EMAD--061223--
		if(SOFTWARE_VERSION == "0.00.00.00"&& tid == "00000000"){
			int ret=-1;
			ret=PrepareDUKPTkey::execute_00();
			if(ret==SUCCESS){
			generic::AlertMessageViewController::displayNotification("MPGS KEY", "Success !!");
			}
			else
			generic::AlertMessageViewController::displayError("MPGS KEY", "Failed !!");


		}
		/////////////////////////////////////////////////////////////////////////////////////////////
		//--EMAD--130322-- Load TR31
		/*std::string TR31 = "";
		AppComponents::getInstance()->getConfig()->get(
				config::CONFIG_ACQUIRER_TR31, TR31);
		if (TR31.length()) {
			ConfigINI TRfile("TR31.ini", true);
			short ret = TRfile.set("TR31", TR31);
			std::string ZK = "";
			ConfigINI lZfile("ZK.ini", true);
			if (ret && ZK.length() != 0) {
				AppComponents::getInstance()->getConfig()->set(
						config::CONFIG_ACQUIRER_TR31, "");

			} else
				DBGF_TRACE("Failed to Inject TR31");

			PrepareDUKPTkey prepare();
			ret = prepare.CheckDUKPUTkeystatus();
			 LOGF_TRACE("CHECK KEY VAL =%d",ret);

			if (ret != SUCCESS) {
			 LOGF_TRACE("CHECK KEY VAL =%d",ret);
			ret=prepare.execute();
			//--EMAD--0612--
			if(ret==SUCCESS){
				AppComponents::getInstance()->getConfig()->set(
										config::CONFIG_ACQUIRER_TR31, "");

			}


			}
		}*/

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
