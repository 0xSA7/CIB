/*
 * RefPayAppApplication.cpp
 *
 *  Created on: Feb 3, 2015
 *      Author: John K Gummadi
 */

#include "vfiapplication.h"
#include "Framework\AppComponents\AppComponents.h"
// #include "Framework\AppComponents\Acquirer\SPSAcquirer\SPSAcquirer.h"
#include "Framework/AppComponents/Acquirer/CIBAcquirer/Acquirer.h"
#include "Framework\AppComponents\Config\ConfigSQLite\ConfigManager.h"
#include "Framework\AppComponents\MessagePacker\DefaultMessagePackerFactory.h"
#include "Framework\AppComponents\Journal\BaseJournal.h"
#include "Framework\AppComponents\Journal\VFIJournal.h"
#include "Framework\AppComponents\Journal\UPGJournal.h"
#include "Framework\AppComponents\Journal\IPNJournal.h"
#include "Framework/Presentation/Controllers/AlertMessageViewController.h"
#include <log/liblog.h>
#include <com/libcom.h>
#include "Framework\Core\PlatformSpecific\PlatformDependencyOwner.h"
#include <html/gui.h>
#include <sysinfo/sysbar.h>
#include <sysinfo/sysbeep.h>
#include <sysinfo/leds.h>
#include "Framework\Core\Utilities\util.h"
#include "Framework\Core\Utilities\SystemUtils.h"
#include "Framework\AppComponents\Config\keys_comms.h"

// for emv
#include "Framework/Core/Card/emv/DemoForConfig.h"
#include "Framework/Core/Card/EMVCTCardTransaction.h"
#include "Framework/Core/Card/EMVCTLSCardTransaction.h"
#include "Framework/AppComponents/Config/ConfigINI/ConfigINI.h"
#include "version.h"
#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\UI\UIDefines.h"
#include "html/jsproc.h"
#include "html/scriptproc.h"
#include "ipc/notify.h"
#ifdef _VRXEVO
#include <svc.h>
#else
#include <svc.h>
#include <svcInfoAPI.h>
#include "platforminfo_api.h"
#include <msr/msr.h>
#endif
#include "Framework\AppComponents\Config\IConfigProvider.h"
#include "Framework/Core/TMS/DBParams.h"
#include "Flows\TMSDownload.h"
#include "Framework/AppComponents/Config/ConfigINI/ConfigINI.h"
#include "sysinfo/syspm.h"
#include "sysinfo/vfisyspm.h"
#include "Framework\Core\Utilities\util.h"
#include <algorithm>
#include <vector>
#include <iterator>
#include <fstream>

#define MAx_APPS 20
#define APPS_BASEDIR "flash/APPS/"
#define APPS_BASEFILENAME "APP"
namespace vfiafc
{

// error code for emv init
#define EMV_INIT_ERR_NONE 0x00
#define EMV_INIT_ERR_GET_MEM 0x010000
#define EMV_INIT_ERR_INIT_KERNEL 0x020000
#define EMV_INIT_ERR_INIT_PP_COMM_BUF 0x030000
#define EMV_INIT_ERR_PP_IDENT 0x040000
#define EMV_INIT_ERR_SET_TERM_DATA 0x050000
#define EMV_INIT_ERR_SET_APPLI_DATA 0x060000
#define EMV_INIT_ERR_SET_CAP_KEY 0x070000
#define EMV_INIT_ERR_APPLY_CFG 0x080000

	Application::Application() /*: mConfigProvider(NULL)*/
	{
		initPM();
		scanApps();
	}

	Application::~Application()
	{
		;
	}

	int Application::switchApplication(std::string aBaseDir)
	{
		if (aBaseDir.empty())
			return -1;

		AppComponents *appComponents = AppComponents::getInstance();
		if (!appComponents)
			return -1;
		// reset journal
		if (SUCCESS != journal::VFIJournal::DestroyJournalInstance())
		{
			return -1;
		}
		AppComponents::getInstance()->resetJournal();

		if (SUCCESS != journal::UPGJournal::DestroyJournalInstance())
		{
			return -1;
		}
		AppComponents::getInstance()->resetUPGJournal();

		if (SUCCESS != journal::IPNJournal::DestroyJournalInstance())
		{
			return -1;
		}
		AppComponents::getInstance()->resetIPNJournal();

		// reset configuration
		if (SUCCESS != config::ConfigManager::DestroyConfigInstance())
		{
			return -1;
		}
		AppComponents::getInstance()->resetConfig();

		// reset Acquirer
		Acquirer::DestroyInstance();

		AppComponents::getInstance()->resetCIBAcquirer();

		/*generic::StatusVC::displayWaitingStatus(tr(UI_STR_PLEASE_WAIT),
				tr(UI_STR_PLEASE_WAIT),
				tr(UI_STR_PROCESSING_MESSAGE));*/
		AppComponents::destroyInstance();
		// register

		initAppComponents(aBaseDir);

		mBaseDir = aBaseDir;

		return SUCCESS;
	}
	void Application::initAppComponents(std::string aBaseDir)
	{
		//	AppComponents* appComponents = AppComponents::getInstance();

		// config and journal have to be initialized prior to Acquirer
		if (AppComponents::getInstance()->getConfig() == NULL)
			AppComponents::getInstance()->registerConfigProvider(config::ConfigManager::getInstance(aBaseDir));

		if (AppComponents::getInstance()->getJournal() == NULL)
		{
			AppComponents::getInstance()->registerJournal(journal::VFIJournal::GetVFIJournalInstance(aBaseDir));
		}
		// TODO check if UPG supported
		if (AppComponents::getInstance()->getUPGJournal() == NULL)
		{
			AppComponents::getInstance()->registerUPGJournal(journal::UPGJournal::GetUPGJournalInstance(aBaseDir));
		}
		if (AppComponents::getInstance()->getIPNJournal() == NULL)
		{
			AppComponents::getInstance()->registerIPNJournal(journal::IPNJournal::GetIPNJournalInstance(aBaseDir));
		}

		//	if (appComponents->getAcquirer() == NULL)
		//	{
		//		// Acquirer
		//		SPSAcquirerConfigParams params;
		//		appComponents->registerAcquirer(SPSAcquirer::getInstance(new DefaultMessagePackerFactory(), params));
		//	}
		if (AppComponents::getInstance()->getCIBAcquirer() == NULL)
		{
			// Acquirer
			AcquirerConfigParams params;
			params.FetchAcquirerConfigParams(); //--HSHM--190418--
			AppComponents::getInstance()->registerCIBAcquirer(Acquirer::getInstance(new DefaultMessagePackerFactory(), params));

			config::IConfigProvider *configProvider = AppComponents::getInstance()->getConfig();
			if (configProvider)
			{
			}
		}

		// platform::PlatformDependencyOwner::getStub().sleep(20000);

		// std::string conn = appComponents->getNetworkProfile()->ApplyCurrentProfile();
		// transaction::GenericDataContainer TxnDataContainer;

		// generic::AlertMessageViewController::displayNotification("Con", conn);
		// appComponents->getCIBAcquirer()->ConnectAsyncWait(TxnDataContainer);
	}

	void Application::initApps()
	{

		std::string check = "";
		std::string reportUpdate = "";
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CHECKUPDATE, check);
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_REPORT_UPDATE_SUCCESS, reportUpdate);

		if ((check == "2") || (reportUpdate == "1"))
		{

			RefPayApp::TMSDownloadFlow flow(mAppsList[0].BaseDir);
			bool confirm = flow.SendConfirmUpdate();
			if (confirm)
			{
				AppComponents::getInstance()->getConfig()->set(config::CONFIG_TERMINAL_REPORT_UPDATE_SUCCESS, "0");
				AppComponents::getInstance()->getConfig()->set(config::CONFIG_TERMINAL_CHECKUPDATE, "0");
				std::string disName = "";
				AppComponents::getInstance()->getConfig()->get(config::CONFIG_ACQUIRER_DISPNAME, disName);

				generic::AlertMessageViewController::displayNotification("TMS", "Success to update configurations " + disName);
				// return FLOW_RET_OK;
			}
			else
			{
				generic::AlertMessageViewController::displayError("TMS", "Failed to send Confirm Update");
				// return FLOW_RET_FAIL;
			}
		}

		int appsCount = 0;
		appsCount = getApplicationsCount();
		if (appsCount > 1)
		{
			// std::vector<AppStrct> aAppsList;
			// getScannedApplications(aAppsList);
			for (int i = 1; i < appsCount; i++)
			{
				switchApplication(mAppsList[i].BaseDir);

				//			AppComponents* appComponents = AppComponents::getInstance();
				std::string init = "";
				std::string check = "";
				std::string reportUpdate = "";
				AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CHECKUPDATE, check);
				AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_REPORT_UPDATE_SUCCESS, reportUpdate);
				AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_INIT, init);
				if (init != "1")
				{
					RefPayApp::TMSDownloadFlow flow(mAppsList[i].BaseDir);
					flow.Process_Params("F");

					std::string lDispName = "";
					AppComponents::getInstance()->getConfig()->get(config::CONFIG_ACQUIRER_DISPNAME, lDispName);
					mAppsList[i].DispName = lDispName;
					mAppsList[i].ismApp = 1;
				}
				else if ((check == "2") || (reportUpdate == "1"))
				{
					RefPayApp::TMSDownloadFlow flow(mAppsList[i].BaseDir);
					bool confirm = flow.SendConfirmUpdate();
					if (confirm)
					{
						AppComponents::getInstance()->getConfig()->set(config::CONFIG_TERMINAL_REPORT_UPDATE_SUCCESS, "0");
						AppComponents::getInstance()->getConfig()->set(config::CONFIG_TERMINAL_CHECKUPDATE, "0");
						std::string disName = "";
						AppComponents::getInstance()->getConfig()->get(config::CONFIG_ACQUIRER_DISPNAME, disName);

						generic::AlertMessageViewController::displayNotification("TMS", "Success to update configurations " + disName);
						// return FLOW_RET_OK;
					}
					else
					{
						generic::AlertMessageViewController::displayError("TMS", "Failed to send Confirm Update");
						// return FLOW_RET_FAIL;
					}
				}
			}

			switchApplication(mAppsList[0].BaseDir);
			setLastActiveApp(mAppsList[0].FileName);
		}
	}
	void Application::initADK()
	{
		vfihtml::htmlSetScriptProcessor("js", js::jsProcessorExt, 0);
		js::jsSetHttpProxy("http://localhost:12345");

		/*generic::StatusVC::displayWaitingStatus(tr(UI_STR_PLEASE_WAIT),
													tr(UI_STR_PLEASE_WAIT),
													tr(UI_STR_STARTING_NETWORK));*/

		/*generic::StatusVC::displayWaitingStatus(tr(UI_STR_PLEASE_WAIT),
														tr(UI_STR_PLEASE_WAIT),
														tr(UI_STR_INIT_EMV));*/
		DBGF_TRACE("Application: initEMV...");
		generic::StatusVC::displaySplashScreen("Initializing EMV...", 50);
		initEMV();

		DBGF_TRACE("Application: initEMVCTLS...");
		generic::StatusVC::displaySplashScreen("Initializing CTLS...", 70);
		initEMVCTLS();

		DBGF_TRACE("Application: initComDaemon...");
		initComDaemon(20);

		//	DBGF_TRACE("MSR_SetOptions: MSR_UX_ENHANCEMENTS");
		//	unsigned char msr_options[] = { MSR_UX_ENHANCEMENTS };
		//	MSR_SetOptions(msr_options, sizeof(msr_options));
	}
	void netw_cb(enum com_NetworkEvent event, enum com_NetworkType type, const void *data, void *priv, enum com_ErrorCodes com_errno)
	{
		DBGF_TRACE("inside netw_cb");
		if (event == COM_EVENT_NETWORK_SIGNAL_EXT)
		{
			DBGF_TRACE("inside netw_cb COM_EVENT_NETWORK_SIGNAL_EXT");

			utility::BinFile bFile;
			if (bFile.Open("flash/signal.dat", false))
			{
				int bytesWritten = bFile.Write(data, 1000);
				bFile.Close();
			}
		}
		else if (event == COM_EVENT_REG_STATUS_CHANGE)
		{
			DBGF_TRACE("inside netw_cb COM_EVENT_REG_STATUS_CHANGE");
			utility::BinFile bFile;
			if (bFile.Open("flash/change.dat", false))
			{
				int bytesWritten = bFile.Write(data, 1000);
				bFile.Close();
			}
		}
		else
		{
			DBGF_TRACE("inside netw_cb event %d", event);
		}
		// do your callback actions here
	}
	/*bool Application::initComDaemon(int retries)
	{
		int attempt = 0,hsAttempt=0;
		com_ErrorCodes errorCode = COM_ERR_NONE,com_errno =COM_ERR_NONE;

		int retVal = -1;
		AppComponents* appComponents = AppComponents::getInstance();
		std::string hs ="";
		appComponents->getConfig()->get(config::CONFIG_TERMINAL_HS,hs);
		DBGF_TRACE("SIM HS %s ",hs.c_str());
		do{
			if(hs == "2"){
				retVal = com_SetDevicePropertyInt(COM_PROP_RADIO_ACCESS_TECH ,COM_RADIO_ACCESS_TECHNOLOGY_2G,&com_errno);
			}else if(hs == "3"){
				retVal = com_SetDevicePropertyInt(COM_PROP_RADIO_ACCESS_TECH ,COM_RADIO_ACCESS_TECHNOLOGY_3G,&com_errno);
			}else if(hs == "4"){
				retVal = com_SetDevicePropertyInt(COM_PROP_RADIO_ACCESS_TECH ,COM_RADIO_ACCESS_TECHNOLOGY_4G,&com_errno);
			}else{
				retVal = com_SetDevicePropertyInt(COM_PROP_RADIO_ACCESS_TECH ,COM_RADIO_ACCESS_TECHNOLOGY_AUTO,&com_errno);
			}
			DBGF_TRACE("SIM TECH %d, error %d",retVal,com_errno);
			if (com_errno == COM_ERR_NONE)
				break;
			platform::PlatformDependencyOwner::getStub().sleep(2000);
			hsAttempt++;
		}while(hsAttempt<10);

		do
		{
			int ret = com_Init(&errorCode);
			LOGF_ERROR("Application::initComDaemon - com_Init returned %d, and errorCode = %d", ret, errorCode);

			int supportedCommsInterfaces = 0;
			ret = 0;//com_GetDevicePropertyInt(COM_PROP_SUPP_INTERFACES, &supportedCommsInterfaces, &errorCode);
			LOGF_ERROR("Application::initComDaemon - com_GetDevicePropertyInt(COM_PROP_SUPP_INTERFACES) returned %d, and errorCode = %d", ret, errorCode);

			attempt++;

			// Sleep only if com_Init() failed.
			if (errorCode != COM_ERR_NONE)
				platform::PlatformDependencyOwner::getStub().sleep(2000);

		} while (errorCode==COM_ERR_DAEMON_COM && attempt<retries);


		/*retVal = -1;
		com_errno =COM_ERR_NONE;
		retVal = com_NetworkAddCallback(netw_cb, NULL, 0,NULL,&com_errno);
		DBGF_TRACE("com_NetworkSetCallback %d",retVal);

	//return (errorCode == COM_ERR_NONE);
	}*/

	bool Application::initComDaemon(int retries)
	{
		int attempt = 0, hsAttempt = 0;
		com_ErrorCodes errorCode = COM_ERR_NONE, com_errno = COM_ERR_NONE;

		int retVal = -1;

		int lTech = 0;
		//    AppComponents* appComponents = AppComponents::getInstance();
		std::string hs = "";

		do
		{
			int ret = com_Init(&errorCode); // 0;//
			LOGF_ERROR("Application::initComDaemon - com_Init returned %d, and errorCode = %s", ret, com_GetErrorString(errorCode));

			int supportedCommsInterfaces = 0;
			// ret = com_GetDevicePropertyInt(COM_PROP_SUPP_INTERFACES, &supportedCommsInterfaces, &errorCode);
			LOGF_ERROR("Application::initComDaemon - com_GetDevicePropertyInt(COM_PROP_SUPP_INTERFACES) returned %d, and errorCode = %s", ret, com_GetErrorString(errorCode));

			if (COM_ERR_ALREADY_INIT == errorCode)
			{
				LOGF_ERROR("Application::initComDaemon - com_Destroy returned %d, and errorCode = %s", com_Destroy(&errorCode), com_GetErrorString(errorCode));
				errorCode = COM_ERR_ALREADY_INIT;
				continue;
			}
			attempt++;
			// Sleep only if com_Init() failed.
			if (errorCode != COM_ERR_NONE)
				platform::PlatformDependencyOwner::getStub().sleep(2000);

		} while ((errorCode != COM_ERR_NONE) /*==COM_ERR_DAEMON_COM */ && attempt < retries);

		AppComponents::getInstance()->getCIBAcquirer()->AttachAvailableNetworkInterfaces();

		return (errorCode == COM_ERR_NONE);
	}
	bool Application::initEMV()
	{
		DBGF_TRACE("%s...", __FUNCTION__);

		int display_width = 0;
		vfigui::uiGetPropertyInt(vfigui::UI_DEVICE_WIDTH, &display_width);

		unsigned long r = EMV_INIT_ERR_NONE;
		unsigned char trace_onoff = 1;

		DBGF_ERROR("EMV_InitEMV");
		r = EMV_InitEMV(0, trace_onoff, 1, display_width);
		DBGF_ERROR("EMV_InitEMV done");

		if (r != EMV_INIT_ERR_NONE)
		{
			DBGF_ERROR("EMV init failed: 0x%x", r);
			return false;
		}
		else
		{
		}

		return true;
	}

	bool Application::initEMVCTLS()
	{
		platform::PlatformDependencyOwner::getStub().sleep(500);
		return true;
	}

	int Application::initPM()
	{

		vfisysinfo::sysSetPropertyInt(vfisysinfo::SYS_PROP_KEYBOARD_BEEP, 1);
		vfisysinfo::sysSetPropertyInt(vfisysinfo::SYS_PROP_KEYB_BACKLIGHT, 1);

		// exit critical section
		// set to active state

		// get application id from the manifest
		vfiipc::ipcSetAppID("CIB_APP"); //
		vfisyspm::vfisyspmError err = vfisyspm::SYS_PM_ERR_OK;
		do
		{
			err = vfisyspm::sys_Init();
			if (err)
			{

				DBGF_TRACE("sys_Init returned %d", err);
				return -1;
			}
			DBGF_TRACE("sys_Init returned vfisyspm::SYS_PM_ERR_OK");
		} while (err == vfisyspm::SYS_PM_ERR_NOT_RUNNING);

		//	err=vfisyspm::sys_CriticalSectionEnter();
		DBGF_TRACE("initPM enter critical section ret:%d", err);
		return SUCCESS;
	}
	struct TID_APP
	{
		std::string TID;
		std::string APPName;
	};
	void getSupportedApps(std::map<int, TID_APP> &aSupportedAPPs)
	{

		//	AppComponents* appComponents = AppComponents::getInstance();
		// get terminal ids and appnames from master application
		// APPID:TID:APP

		TID_APP mTID_APP;
		std::string masterData = "";
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_ACQUIRER_TERMINAL_ID, masterData);
		mTID_APP.TID = masterData;
		masterData = "";
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_ACQUIRER_APP_NAME, masterData);
		mTID_APP.APPName = masterData;
		aSupportedAPPs[1] = mTID_APP;

		for (int i = 1; i <= MAx_APPS; i++)
		{
			std::string lMAPPs;
			if (AppComponents::getInstance()->getConfig()->get(config::CONFIG_ACQUIRER_MAPPS + std::to_string(i), lMAPPs) && lMAPPs.length())
			{
				if (lMAPPs.find(':') != std::string::npos)
				{
					std::vector<std::string> lAPPData;
					DBParams().tokenize(lMAPPs, ':', lAPPData);
					uint64_t lAPPID = 0LL;
					if (utility::strtoull(lAPPData[0].c_str(), &lAPPID, 10) && (lAPPID <= MAx_APPS))
					{
						TID_APP lTID_APP;
						lTID_APP.TID = lAPPData[1];
						lTID_APP.APPName = lAPPData[2];
						aSupportedAPPs[lAPPID] = lTID_APP;
					}
				}
				lMAPPs.clear();
			}
		}
	}
	int Application::scanApps()
	{

		generic::StatusVC::displaySplashScreen("Initializing Apps...", 20);
		std::vector<AppStrct> lAppsList;
		if ((SUCCESS != getApplications(lAppsList)) || (lAppsList.size() == 0))
		{
			return -1;
		}
		// loop applications for initializing appcomponents

		//	AppComponents* appComponents = AppComponents::getInstance();

		std::map<int, TID_APP> lSupportedAPPs;

		int lInitialized = 1;
		int reportUpdateSuccessNeeded = 0;

		for (std::vector<AppStrct>::iterator it = lAppsList.begin(); it != lAppsList.end(); it++)
		{

			if ((*it).BaseDir.empty())
				continue;

			switchApplication((*it).BaseDir);
			if (it == lAppsList.begin())
			{
				RefPayApp::TMSDownloadFlow((*it).BaseDir).ApplyNewConfigIfExist();

				getSupportedApps(lSupportedAPPs);
			}
			int lismApp = 0;
			std::string lDispName;
			//		if(appComponents->getConfig()->get(config::CONFIG_ACQUIRER_ISMAPP,lismApp)&&lismApp)
			//		{

			if (lSupportedAPPs.find((*it).ID) != lSupportedAPPs.end())
			{
				lismApp = 1;
				std::string lAppInitialized;
				std::string lDBAppName;
				std::string lDBTID;
				std::map<int, TID_APP>::iterator lTID_APP;

				// Abdelazim--061125
				if (it != lAppsList.begin())
				{
					RefPayApp::TMSDownloadFlow((*it).BaseDir).ApplyNewConfigIfExist();
				}

				lTID_APP = lSupportedAPPs.find((*it).ID);
				(*it).TMS_APPName = (*lTID_APP).second.APPName;
				(*it).TMS_TID = (*lTID_APP).second.TID;
				// if appname or tid is not as those in master terminal then initialization is needed
				AppComponents::getInstance()->getConfig()->get(config::CONFIG_ACQUIRER_TERMINAL_ID, lDBTID);
				AppComponents::getInstance()->getConfig()->get(config::CONFIG_ACQUIRER_APP_NAME, lDBAppName);
				if ((lDBAppName != (*it).TMS_APPName) || (lDBTID != (*it).TMS_TID))
				{
					AppComponents::getInstance()->getConfig()->set(config::CONFIG_TERMINAL_INIT, "0");
					AppComponents::getInstance()->getConfig()->set(std::string(config::CONFIG_ACQUIRER_TERMINAL_ID), (*it).TMS_TID);
					AppComponents::getInstance()->getConfig()->set(std::string(config::CONFIG_ACQUIRER_APP_NAME), (*it).TMS_APPName);
				}

				std::string reportUpdate = "";
				AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_REPORT_UPDATE_SUCCESS, reportUpdate);
				if (reportUpdate == "1")
				{
					reportUpdateSuccessNeeded = 1;
				}
			}
			else
			{
				lismApp = 0;
			}
			(*it).ismApp = lismApp;
			if (AppComponents::getInstance()->getConfig()->get(config::CONFIG_ACQUIRER_DISPNAME, lDispName) && lismApp)
			{

				(*it).DispName = lDispName;
			}
			if (lismApp)
			{
				AppStrct lAppStrct = (*it);
				mAppsList.push_back(lAppStrct);
			}
		}
		if ((mAppsList.size() == 0))
		{
			return -1;
		}
		if (mAppsList.size() == 1)
		{
			mAppsList[0].ismApp = 1;
		}
		if (mAppsList.size() > 0)
		{
			setLastTMSINITState(lInitialized);
			setReportUpdateSuccessState(reportUpdateSuccessNeeded);
		}
		return SUCCESS;
	}

	int Application::getApplicationByIndex(AppStrct &aSelectedApp, int aPref)
	{
		// get list of available apps
		if (mAppsList.size() == 0)
			return -1;
		if (aPref <= 0)
		{
			// if aPref is zero select the last active application
			std::string lLastActiveApp_filename = getLastActiveApp();
			AppStrct lLastActiveApp;
			if (!lLastActiveApp_filename.empty())
			{
				if (SUCCESS != getApplicationByFileName(lLastActiveApp_filename, lLastActiveApp))
				{
					AppStrct lTempApp = lLastActiveApp;
					lTempApp.FileName = lLastActiveApp_filename;
					lTempApp.ismApp = 1;
					if (mAppsList.end() != std::find(mAppsList.begin(), mAppsList.end(), lTempApp))
					{
						aSelectedApp = lLastActiveApp;
						return SUCCESS;
					}
				}
				setLastActiveApp(mAppsList[0].FileName);
				aSelectedApp = mAppsList[0];
				return SUCCESS;
			}

			return -1;
		}
		else
		{
			// else search for preferred application
			if (aPref <= mAppsList.size())
			{
				aSelectedApp = mAppsList[aPref - 1];
			}
			else
			{
				// else return false
				return -1;
			}
		}
		return SUCCESS;
	}

	int Application::getApplications(std::vector<AppStrct> &aAppsList)
	{

		for (int i = 1; i <= MAx_APPS; i++)
		{
			AppStrct lApp;
			if (SUCCESS == getApplicationByFileName(APPS_BASEFILENAME + utility::inttostr(i), lApp))
			{
				lApp.FileName = APPS_BASEFILENAME + utility::inttostr(i);
				lApp.ID = i;
				aAppsList.push_back(lApp);
			}
		}
		return SUCCESS;
	}

	int Application::getApplicationByFileName(std::string aApp_FileName, AppStrct &aApp)
	{
		std::string lAppFileName = std::string(APPS_BASEDIR) + aApp_FileName + ".ini";
		if (platform::PlatformDependencyOwner::getStub().fileExists((lAppFileName).c_str()))
		{
			AppStrct lApp;
			std::string lData;
			ConfigINI iniFile(lAppFileName.c_str());
			iniFile.get("BASEFLASHDIR", lData);
			if (!lData.empty())
			{
				lApp.BaseDir = lData;
				//				lData.clear();
				//				iniFile.get("DISPNAME",lData);
				//				if(!lData.empty())
				//				{
				//					lApp.DispName=lData;
				aApp = lApp;
				return SUCCESS;
				//				}
			}
		}
		return -1;
	}

	int Application::getReportUpdateSuccessState()
	{
		int l_ReportUpdateSuccessState = 0;
		std::string lAppFileName = std::string(APPS_BASEDIR) + APPS_BASEFILENAME + ".ini";
		if (platform::PlatformDependencyOwner::getStub().fileExists((lAppFileName).c_str()))
		{
			ConfigINI iniFile(lAppFileName.c_str());
			iniFile.get("ReportUpdateSuccessSTATE", l_ReportUpdateSuccessState);
		}
		return l_ReportUpdateSuccessState;
	}
	std::string Application::getLastActiveApp()
	{
		std::string l_LastActiveApp;
		std::string lAppFileName = std::string(APPS_BASEDIR) + APPS_BASEFILENAME + ".ini";
		if (platform::PlatformDependencyOwner::getStub().fileExists((lAppFileName).c_str()))
		{
			ConfigINI iniFile(lAppFileName.c_str());
			iniFile.get("LASTACTIVEAPP", l_LastActiveApp);
		}
		return l_LastActiveApp;
	}
	// Abdelazim--041125
	void Application::setReportUpdateSuccessState(int aState)
	{
		std::string lAppFileName = std::string(APPS_BASEDIR) + APPS_BASEFILENAME + ".ini";
		ConfigINI iniFile(lAppFileName.c_str());
		iniFile.set("ReportUpdateSuccessSTATE", aState);
		return;
	}
	void Application::setLastActiveApp(std::string aApp)
	{
		std::string lAppFileName = std::string(APPS_BASEDIR) + APPS_BASEFILENAME + ".ini";
		ConfigINI iniFile(lAppFileName.c_str());
		iniFile.set("LASTACTIVEAPP", aApp);
		return;
	}
	void Application::setLastWKState(int aState)
	{
		std::string lAppFileName = std::string(APPS_BASEDIR) + APPS_BASEFILENAME + ".ini";
		ConfigINI iniFile(lAppFileName.c_str());
		iniFile.set("LASTWKSTATE", aState);
		return;
	}
	void Application::setLastTMSPartState(int aState)
	{
		std::string lAppFileName = std::string(APPS_BASEDIR) + APPS_BASEFILENAME + ".ini";
		ConfigINI iniFile(lAppFileName.c_str());
		iniFile.set("LASTTMSPARTSTATE", aState);
		return;
	}
	void Application::setLastTMSINITState(int aState)
	{
		std::string lAppFileName = std::string(APPS_BASEDIR) + APPS_BASEFILENAME + ".ini";
		ConfigINI iniFile(lAppFileName.c_str());
		iniFile.set("LASTTMSINITSTATE", aState);
		return;
	}
	int Application::getLastTMSINITState()
	{
		int l_LastTMSINITState = 0;
		std::string lAppFileName = std::string(APPS_BASEDIR) + APPS_BASEFILENAME + ".ini";
		if (platform::PlatformDependencyOwner::getStub().fileExists((lAppFileName).c_str()))
		{
			ConfigINI iniFile(lAppFileName.c_str());
			iniFile.get("LASTTMSINITSTATE", l_LastTMSINITState);
		}
		return l_LastTMSINITState;
	}
	void Application::setLastSettlState(int aState)
	{
		std::string lAppFileName = std::string(APPS_BASEDIR) + APPS_BASEFILENAME + ".ini";
		ConfigINI iniFile(lAppFileName.c_str());
		iniFile.set("LASTSETTLSTATE", aState);
		return;
	}
	int Application::getLastSettlState()
	{

		int l_LastSETTState = 1; // 1 settled 0 failed to settle
		std::string lAppFileName = std::string(APPS_BASEDIR) + APPS_BASEFILENAME + ".ini";
		if (platform::PlatformDependencyOwner::getStub().fileExists((lAppFileName).c_str()))
		{
			ConfigINI iniFile(lAppFileName.c_str());
			iniFile.get("LASTSETTLSTATE", l_LastSETTState);
		}
		return l_LastSETTState;
	}
} // namespace vfiafc
