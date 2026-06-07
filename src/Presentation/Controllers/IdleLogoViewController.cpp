/*
 * RefPayAppIdleViewController.cpp
 *
 *  Created on: Apr 8, 2014
 *      Author: gssdev
 */

#ifdef _VRXEVO
#include <svc_net.h>
#endif
#include "RefPayAppIdleViewController.h"
#include "IdleLogoViewController.h"
#include <stdlib.h>
#include <log/liblog.h>
#include <html/gui.h>
#include <html/gui_error.h>
#include "Framework\Presentation\Views\LogoView.h"
#include "Framework\AppComponents\AppComponents.h"
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Presentation\Controllers\AlertYesNoViewController.h"
#include "Framework\Presentation\Controllers\AlertMessageViewController.h"
#include "Framework\Presentation\Controllers\AboutViewController.h"
#include "Framework\Presentation\Controllers\OutOfBoxViewController.h"
#include "Framework\Presentation\Controllers\FlatMenuVC.h"
#include "Framework\Presentation\Controllers\CommsSettingsViewController.h"
#include "Framework\Core\Shared\Common.h"
#include "Flows\PurchaseFlow.h"
#include "Flows\RefundFlow.h"
#include "Flows\UPGGenerateQRFlow.h"
#include "sysinfo/mac.h"
#include "sysinfo/vfisyspm.h"
//#include "Flows\VoidFlow.h"
//#include "Flows\MIGSPayFlow.h"
//#include "Flows\MIGSVoidFlow.h"
#include "OptionsViewContoller.h"
#include "Flows\LogonFlow.h"
#include "Flows\WorkingKeyFlow.h"
#include "Flows\SettlementFlow.h"
#include "Flows\UploadAdviceFlow.h"
#include "Flows\ClearBatchFlow.h"
#include "Flows\TMSDownload.h"
#include "Framework\AppComponents\Journal\VFIJournal.h"
//#include "Flows\KeyManager.h"
//#include "Flows\TMSDownload.h"
#include "Framework\AppComponents\Config\IConfigProvider.h"
#include "RefPayAppApp.h"
#include "MainMenuVC.h"
#include "QrMenu.h"
#include "Framework\AppComponents\FinancialTransactions\ConfigurationReport.h"
#include "Framework\Core\Utilities\util.h"
#include "AppSelectionList.h"
#include "Flows\SettlementFlow.h"
#include "Framework/AppComponents/Network/SerialComm.h"
#include "Framework/AppComponents/Cashier/Cashier.h"
#include "Flows/RMGeolocation.h"
#include "Framework\Presentation\Controllers\SelectOptionsViewController.h"
#include "Framework\Core\Utilities\SystemUtils.h"
#include "Framework\Core\Events\BaseEvents.h"

using namespace RefPayApp;
using namespace netutils;
using namespace cashier;
namespace RefPayAppLogo {
RefPayAppLogoViewController::RefPayAppLogoViewController() {

	std::string cashierOn = "";
	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CASHIERON,cashierOn);
	if(cashierOn == "1"){
		setWaitEventTimeout(5 * 1000);
		SerialComm* serCom = SerialComm::GetInstance();
		std::string isEncrypted = "";
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CASHIERENC,isEncrypted);
		if(isEncrypted == "2"){
			serCom->setACK("05");
		}
		serCom->Connect();
	}

	vfisyspm::vfisyspmError returnCode = vfisyspm::SYS_PM_ERR_OK;
	returnCode = vfisyspm::sys_CriticalSectionExit();
	if(vfisyspm::SYS_PM_ERR_OK==returnCode)
	{
	   LOGF_TRACE("Critical Section ended");
	}
	else
	{
		LOGF_TRACE("Critical Section end failed:%d",returnCode);
	}
	setPeriodicPreoccessing(0);

}

RefPayAppLogoViewController::~RefPayAppLogoViewController() {
	;
}


int RefPayAppLogoViewController::handleUIEvent(int viewRetunValue) {

//	DBGF_TRACE("handleUIEvent: viewRetunValue %d", viewRetunValue);
	presentation::LogoView *view = dynamic_cast<presentation::LogoView *>(getActiveView());
	unsigned long long amount = 0;

	RefPayAppApp *pApp = dynamic_cast<RefPayAppApp *>(getApplication());
	//FlowFactory *pFlowFactory = pApp->getFlowFactory();

	/*
	 * NOTE: DO NOT return in the middle. We're doing resetScreenSaverTimer at the end. If you need
	 * to return before that, please make sure that you reset the screen saver timer before leaving.
	 */
	int ret = ContinueExecution;
	static short Geo_count ;
	if(viewRetunValue != VC_EVT_RET_TIMEOUT)
	{
		Geo_count=0;
	}

	if(viewRetunValue == VC_EVT_RET_TIMEOUT)
		{


		if(utility::util::connectCasheir()){
			setWaitEventTimeout(5 * 1000);
		}
		std::string Geo_On = "";
		Geo_On.clear();
		AppComponents::getInstance()->getConfig()->get(
				config::CONFIG_TERMINAL_GEOLOCATION_ON, Geo_On);
		if (Geo_On == "1") {
			std::string Geo_time = "";
			Geo_time.clear();
			AppComponents::getInstance()->getConfig()->get(
							config::CONFIG_TERMINAL_GEOLOCATION_TIME, Geo_time);
			short Geo_t=stoi(Geo_time);
			Geo_count++;
			if(Geo_t==(Geo_count)/2)
			{
				RM_Geolocation().execute(); //--EMAD--100221-- //adding Geo-location
				Geo_count=0;
			}

		}
		if (utility::util::CheckSettelmentStatus(0)) {
			SettlementFlow SettlFlow(0);
			SettlFlow.execute();
		}
		view->setIdleData();
		BViewController::scheduleRefreshView();
	}
	else if (viewRetunValue == vfigui::UI_ERR_WAIT_TIMEOUT) {

		if (view)
			view->clearData();

		DBGF_TRACE("LogoView TimeOut- Set IDLE DATA");
		view->setIdleData();
	}
	else if (viewRetunValue == LogoViewController::OK) {
		//if(utility::util::checkPassword(common::PURCHASE)){
		std::string defaultTrx="0";
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_DEFTRX,defaultTrx);

		RefPayApp::RefPayAppIdleViewController vc;
		if(defaultTrx =="1")
			vc.init(common::INSTALLMENT);
		else if(defaultTrx =="2")
		{
			std::string data;
			if (AppComponents::getInstance()->getConfig()->get(
					config::CONFIG_TERMINAL_INS + std::to_string(1), data)
					&& data != "NA" && data.length() > 0) {
				vc.init(common::MPGS_INSTALMENT);

			} else {
				vc.init(common::MPGS_PURCHASE);
			}
		}
		else
			vc.init(common::PURCHASE);
		vc.execute();
		//}
		view->setIdleData();
		BViewController::scheduleRefreshView();
	}
	else if(viewRetunValue == LogoViewController::CANCEL){

		generic::SelectOptionsViewController vc;
		vc.setTitle("Power Management");

		vc.addKeyValue("1- ","Restart");
		vc.addKeyValue("2- ", "Shutdown");

		vc.execute();
		int select =0;
		if(vc.getReturnType() == VC_EVT_RET_FORIGN){
			select= 1;
		}
		else if(vc.getReturnType() == VC_EVT_RET_LOCAL){
			select= 2;
		}

		if(select == 1 || select == 2){
			generic::AlertYesNoViewController vc;
			vc.setTitle("Power Management");
			if(select == 1 )
				vc.setHeader("Restart");
			if(select == 2)
				vc.setHeader("Shutdown");
			vc.setMessage("Are You Sure?");
			vc.execute();

			if(vc.getReturnType() == VC_EVT_RET_YES)
			{
				if(select ==1 ){
					generic::StatusVC::displayWaitingStatus(tr(UI_STR_PLEASE_WAIT),tr(UI_STR_PLEASE_WAIT),"Restarting...");
					int returnCode = vfisysinfo::SYS_ERR_OK ;
					returnCode = vfisysinfo::sysReboot();
					if(vfisysinfo::SYS_ERR_OK !=returnCode)
					{
						 generic::AlertMessageViewController::displayError("Restart","Error Restarting Terminal");
					}
				}
				else if(select ==2 ){
					generic::StatusVC::displayWaitingStatus(tr(UI_STR_PLEASE_WAIT),tr(UI_STR_PLEASE_WAIT),"Shutting Down...");
					int returnCode = vfisysinfo::SYS_ERR_OK ;
					returnCode = vfisysinfo::sysShutdown();
					if(vfisysinfo::SYS_ERR_OK !=returnCode)
					{
						 generic::AlertMessageViewController::displayError("Shutdown","Error Shutdown Terminal");
					}
				}

			}
		}



		IdleViewController::BViewController::scheduleRefreshView();
	}
	else if(viewRetunValue == LogoViewController::MENU) {
		MainMenuVC vc;
		vc.init();
		vc.execute();
		view->setIdleData();

		std::string lData;
		 lData.clear();
		 mConfigProvider=AppComponents::getInstance()->getConfig();
		 mConfigProvider->get(std::string(config::CONFIG_ACQUIRER_DISPNAME), lData);
		if(!lData.empty()){
			view->setAppName(lData);
			}
		//--EMAD--131220--
		       std::string upgOn ="";
		     	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_UPGON, upgOn);
		     		if(upgOn == "1")
		     		{

		   		    view->setQrMenuButtonName("QR Menu");
		     		}
		     		else
		     		{
		     			view->setQrMenuButtonName("");
		     		}

	IdleViewController::BViewController::scheduleRefreshView();


	}
	else if(viewRetunValue == LogoViewController::WORKINGKEY) {
		IAcquirer* acquirer =NULL;
		acquirer = AppComponents::getInstance()->getCIBAcquirer();

		DBGF_TRACE("Check acquirer");
		if (acquirer != NULL) {
			WorkingKeyFlow Flow;
			Flow.execute();
		}
		view->setIdleData();
		IdleViewController::BViewController::scheduleRefreshView();
	}
	else if(viewRetunValue == LogoViewController::SELECTAPP) {
		if(getApplication()->getApplicationsCount()>1){
			vfiafc::AppStrct lApp;

			 //ask user to select application
			 vfiafc::AppSelectionList lAppSelectionList;
			 lAppSelectionList.execute();
			if(! lAppSelectionList.getSelectedApp().DispName.empty())
			{
				lApp=lAppSelectionList.getSelectedApp();
				getApplication()->switchApplication(lApp.BaseDir);
				std::string lData;
				 lData.clear();
				 mConfigProvider=AppComponents::getInstance()->getConfig();
				 mConfigProvider->get(std::string(config::CONFIG_ACQUIRER_DISPNAME), lData);
				if(!lData.empty()){
					view->setAppName(lData);
					}
				//--EMAD--131220--
				       std::string upgOn ="";
				     	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_UPGON, upgOn);
				     		if(upgOn == "1")
				     		{

				   		    view->setQrMenuButtonName("QR Menu");
				     		}
				     		else
				     		{
				     			view->setQrMenuButtonName("");
				     		}

				//AppComponents::getInstance()->getNetworkProfile()->comRestart();


					WorkingKeyFlow Flow(false);
					Flow.execute();



				std::string softwareVersion="";
				AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_SW_VER,softwareVersion);
				SettlementFlow SettlFlow(0) ;
				int totalapproved=0;
				SettlFlow.GetApprovedCount(totalapproved);
				if(softwareVersion != SOFTWARE_VERSION){
					if(totalapproved == 0){// no batch, update configuration
						journal::VFIJournal *ljournal = (journal::VFIJournal*) AppComponents::getInstance()->getJournal();
						ljournal->DeleteJournal();
						TMSDownloadFlow flow;
						flow.Execute_PartialDld();
					}else{// do settlement then update TMS
						SettlFlow.execute();
					}
				}
				else if(utility::util::CheckSettelmentStatus(0)){
					SettlFlow.execute();
				}
			}
		}
		IdleViewController::BViewController::scheduleRefreshView();
	}
	else if(viewRetunValue == LogoViewController::CONFIGURATION) {

		/*config::IConfigProvider* configProvider = AppComponents::getInstance()->getConfig();
		if(!configProvider)
		{
			DBGF_TRACE("Instance of configManager is not available");
			ERROR_RETURN(NULL);
		}*/
		transaction::GenericDataContainer dataContainer;
		/*std::string strConfigParam;
		strConfigParam.clear();

		if ((configProvider->get(config::CONFIG_HOST_MERCHANT_CONFIG_CARD_ACCEPTOR_ID, strConfigParam)==true) && (strConfigParam != "NA"))
		{
			dataContainer.SetDataString(TAG_ACQ_M_MID, strConfigParam);
		}

		if ((configProvider->get(config::CONFIG_MERCHANT_MERCHANT_NAME, strConfigParam)==true) && (strConfigParam != "NA"))
		{
			dataContainer.SetDataString(TAG_MER_NAME, strConfigParam);
		}
		if ((configProvider->get(config::CONFIG_MERCHANT_MERCHANT_ADDRESS, strConfigParam)==true) && (strConfigParam != "NA"))
		{
			dataContainer.SetDataString(TAG_MER_ADDRESS, strConfigParam);
		}
		if ((configProvider->get(config::CONFIG_ACQUIRER_TERMINAL_ID, strConfigParam)==true) && (strConfigParam != "NA"))
		{
			dataContainer.SetDataString(TAG_ACQ_M_TID, strConfigParam);
		}
*/
		dataContainer.SetDataString(TAG_TXN_RECEIPT_FOOTER, "PLEASE SIGN BELOW");

		ConfigReport receipt("ConFigurationReport.html",&dataContainer);
		receipt.SetTransactionDataContainer(&dataContainer);
		receipt.execute();
	IdleViewController::BViewController::scheduleRefreshView();
	}
	else if(viewRetunValue == LogoViewController::QR){
			UPG_GenerateQR_Flow lUPG_GenerateQR_Flow;
			lUPG_GenerateQR_Flow.execute();
			IdleViewController::BViewController::scheduleRefreshView();
		}
	else if (viewRetunValue == LogoViewController::QR_MENU) //--EMAD--131220--
	{
		  std::string upgOn ="";
			AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_UPGON, upgOn);

				if(upgOn == "1")
				{
		               QrMenu vc;
						vc.init();
						vc.execute();
						view->setIdleData();

						std::string lData;
						 lData.clear();
						 mConfigProvider=AppComponents::getInstance()->getConfig();
						 mConfigProvider->get(std::string(config::CONFIG_ACQUIRER_DISPNAME), lData);
						if(!lData.empty()){
							view->setAppName(lData);
							}
						//--EMAD--131220--
						       std::string upgOn ="";
						     	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_UPGON, upgOn);
						     		if(upgOn == "1")
						     		{

						   		    view->setQrMenuButtonName("QR Menu");
						     		}
						     		else
						     		{
						     			view->setQrMenuButtonName("");
						     		}

					IdleViewController::BViewController::scheduleRefreshView();
				}

			else
			{
			  view->setSIMData(AppComponents::getInstance()->getNetworkProfile()->GetCurrentSIM());
				BViewController::scheduleRefreshView();
			}

	}
	//--EMAD--170120-- // pressing "8" shows the current IP of the Terminal
	else if(viewRetunValue == LogoViewController::CURRENT_IP){
		enum com_ErrorCodes com_errno;
		struct com_NetworkInterfaceInfo *netinfo = NULL;
		int ret;
		const char* scope;

		ret = com_GetNetworkInterfaceInfo(COM_INTERFACE_GPRS0 , &netinfo, &com_errno);
		if (ret == -1) {
		    LOGF_TRACE("Failed to get the interface Info of ETH0");

		    }
		else if(!netinfo){ //OP-TSK#720 Fix crash
		// print received data
			LOGF_TRACE("Interface status: \t%s", netinfo->status == COM_NETWORK_STATUS_START ? "started" : "stopped");
			LOGF_TRACE("IPV4 Address:\t%s", netinfo->IPV4_Addr);

			std::string IP_AD =netinfo->IPV4_Addr;

			com_NetworkInterfaceInfo_Free(netinfo);
			generic::AlertMessageViewController::displayNotification("POS ID", IP_AD);
			IdleViewController::BViewController::scheduleRefreshView();
		}


	}
	else {
		view->setSIMData(AppComponents::getInstance()->getNetworkProfile()->GetCurrentSIM());
		BViewController::scheduleRefreshView();
	}

	if (view) {
		view->clearData();
		view->setIdleData();

	}
	setPeriodicPreoccessing(0);

	return ret;
}


int RefPayAppLogoViewController::handleCOM1Event()
{
	LOGF_TRACE("handleCOM1Event()");
	mConfigProvider = AppComponents::getInstance()->getConfig();
	if(!mConfigProvider)
	{
		DBGF_TRACE("ConfigProvider is NULL");

		return ContinueExecution;
	}


	std::string cashierOn = "";
	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CASHIERON,cashierOn);
	if(cashierOn != "1"){
		return 0;
	}


	std::string isEncrypted = "";
	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CASHIERENC,isEncrypted);
	if(isEncrypted == "2"){
		SerialComm* lSerCom = SerialComm::GetInstance();
		DBGF_TRACE("CarrefourLog IdleLogo ");
		std::string message = lSerCom->ReceiveResponseCarrefour();

		if(message.size()>2){

			CashierMngr* cashierMgr = CashierMngr::GetInstance();

			int retval = cashierMgr->Execute(message);
		}else if(message.size()>1){
			lSerCom->setACK(message);
		}
	}else{
		static bool bProcessing = false;

			if(bProcessing)
			{
				BViewController::scheduleRefreshView();
				return ContinueExecution;
			}

			SerialComm* lSerCom = SerialComm::GetInstance();

			char szReceivedData[1024];
			memset(szReceivedData, 0, sizeof(szReceivedData));

			int retval =  lSerCom->Receive(szReceivedData,sizeof(szReceivedData));
			if(retval > 0)
			{
				bProcessing = true;
				LOGF_TRACE("received data: [%d] [%s]", retval, szReceivedData);

				CashierMngr* cashierMgr = CashierMngr::GetInstance();
				if(! cashierMgr->Validate(szReceivedData,retval))
				{
					//lSerCom->SendErrorResponse();
					BViewController::scheduleRefreshView();
					bProcessing = false;
					return ContinueExecution;
				}

				std::string isEncryptEnabled = "";
				AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CASHIERENC,isEncryptEnabled);


				if(cashierMgr->DsmRequest(szReceivedData,retval) <= 0)
				{
					if(isEncryptEnabled == "0")
						lSerCom->TrySendNAKResponse();


					lSerCom->SendErrorResponse();

					BViewController::scheduleRefreshView();
					bProcessing = false;
					return ContinueExecution;
				}

				if(isEncryptEnabled == "0")
					lSerCom->TrySendACKResponse();

				retval = cashierMgr->Execute();

			}



			bProcessing = false;

	}





	BViewController::scheduleRefreshView();
	return ContinueExecution;
}
//Abdelazim--031125

void RefPayAppLogoViewController::setPeriodicPreoccessing(long long nearstSttelDateTime){
	 //Abdelazim--080424--application must send update success to TMS if failed retry on idle screen every 10 to 30 seconds
	bool lReportUpdateSuccessNeeded=false;
	uint32_t lSeconds=20;
//abdelazim--100226--call new function for check auto settlement

if(utility::util::CheckSettelmentStatusMultiAPPS())
{
	nearstSttelDateTime=20;
}
	//check for configuration
	startTimers(nearstSttelDateTime);

}

void RefPayAppLogoViewController::startTimers(long long nearstSttelDateTime)
{
	cancelAllTimers();
	uint32_t lSeconds=20;
	std::string lCheckNeeded="0";
//	std::string MAppsState="0";
//	AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_REPORT_MAPPS_STATE),MAppsState);

	int lReportUpdateSuccessNeeded=getApplication()->getReportUpdateSuccessState();
	int lSettelmentNeeded=getApplication()->getLastSettlState();

	if(lReportUpdateSuccessNeeded )
	{
		ReprotUpdateSuccessTimerId = BaseEvents::getInstance()->startTimer(lSeconds * 1000);
		DBGF_TRACE("start timeout %d. handle %ld", lSeconds, ReprotUpdateSuccessTimerId);

	}
	else if (lSettelmentNeeded)
	{
		SettlementTimerId = BaseEvents::getInstance()->startTimer(lSeconds * 1000);
			DBGF_TRACE("start timeout %d. handle %ld", lSeconds, SettlementTimerId);

	}
	else if (nearstSttelDateTime>0)
	{
		if(nearstSttelDateTime<20)
			nearstSttelDateTime=20;
		SettlementTimerId = BaseEvents::getInstance()->startTimer(nearstSttelDateTime * 1000);
		DBGF_TRACE("start timeout %d. handle %ld", nearstSttelDateTime, SettlementTimerId);


	}

}

void RefPayAppLogoViewController::resetPeriodicPreoccessing(){
	 cancelAllTimers();
}
int RefPayAppLogoViewController::cancelAllTimers() {
	if(ReprotUpdateSuccessTimerId >= 0){
		BaseEvents::getInstance()->stopTimer(ReprotUpdateSuccessTimerId);
		ReprotUpdateSuccessTimerId=-1;
	}
	else if(SettlementTimerId >= 0){
		BaseEvents::getInstance()->stopTimer(SettlementTimerId);
		SettlementTimerId=-1;
	}

    return 0;
}

int RefPayAppLogoViewController::handleTimerEvent(long timerId)
{
	int lReprotUpdateSuccessTimerId=ReprotUpdateSuccessTimerId;
	int lnearstSttelDateTime=SettlementTimerId;
	resetPeriodicPreoccessing();
    DBGF_TRACE("received a timer event. handle %ld", timerId);

	if(lReprotUpdateSuccessTimerId==timerId)
    {

			/*AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_TMS_UNLOCK_REQUIRED),lCheckNeeded);

			if(lCheckNeeded=="1")
			{
				if(FLOW_RET_OK==lTMSFlow.TMSUnlockPOS())
				{
				   AppComponents::getInstance()->getConfig()->set(std::string(config::CONFIG_TERMINAL_TMS_UNLOCK_REQUIRED),"0");
				}
			}*/
		//Abdelazim--031125--switch APPS

		int ret =DoReportUpdateSuccess();

		if (ret==SUCCESS){
			getApplication()->setReportUpdateSuccessState(0);
		}
		else
			getApplication()->setReportUpdateSuccessState(1);
//
//		if(utility::util::AutoSettelmentCheck(nearstSttelDateTime))
//		{
//			ret=DoSettlement();
////			if(ret!=SUCCESS)
//			if(utility::util::AutoSettelmentCheck(nearstSttelDateTime))
//				nearstSttelDateTime=20;
//
//		}

    }
	else if(lnearstSttelDateTime==timerId)
	{
		
		int ret =utility::util::DoSettlementMultiApps(0);  //auto settle

		if (ret==SUCCESS){
					getApplication()->setLastSettlState(0);
				}
				else
					getApplication()->setLastSettlState(1);
		//
	}

	setPeriodicPreoccessing(lnearstSttelDateTime);
	BViewController::scheduleRefreshView();

   // BaseEvents::getInstance()->stopTimer(BatchUploadChecktTimerId);
  //  return TerminateExecution;
   return ContinueExecution;
}


int RefPayAppLogoViewController::DoReportUpdateSuccess() {

	int lReportUpdateSuccesslResult_overall=SUCCESS;
    std::string lAppName;
    int lNumberOfApps=getApplication()->getApplicationsCount();
    bool isMultiapps=false;
    int ind=0;

    std::string lCheckNeeded="0";
	std::string reportUpdate ="";

    do{
		if(lNumberOfApps>0)
		{
			vfiafc::AppStrct lApp;
			ind++;
		   if(SUCCESS==getApplication()->getApplicationByIndex(lApp,ind))
		   {
		    getApplication()->switchApplication(lApp.BaseDir);
		    isMultiapps=true;
		   }
		   else{
				lNumberOfApps--;
				continue;
		   }
		}

		TMSDownloadFlow lTMSFlow;

		AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CHECKUPDATE, lCheckNeeded);
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_REPORT_UPDATE_SUCCESS, reportUpdate);

		if((lCheckNeeded == "2")||(reportUpdate=="1"))
		{
			if(false==lTMSFlow.SendConfirmUpdate())
			{
				lReportUpdateSuccesslResult_overall=-1;
			}

		}

		lNumberOfApps--;
      }while(lNumberOfApps>0);
    if(isMultiapps)
    {
    	vfiafc::Application *app=getApplication();
    	//app->setLastSettlState(settlResult_overall);
    	vfiafc::AppStrct lApp;
    	app->getApplicationByFileName(app->getLastActiveApp(),lApp);
		getApplication()->switchApplication(lApp.BaseDir);
    }


	return lReportUpdateSuccesslResult_overall;
}



} //namespace RefPayApp
