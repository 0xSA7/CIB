/*
 * RefPayAppApplication.cpp
 *
 *  Created on: Feb 3, 2015
 *      Author: John K Gummadi
 */


#include "vfiapplication.h"
#include "Framework\AppComponents\AppComponents.h"
//#include "Framework\AppComponents\Acquirer\SPSAcquirer\SPSAcquirer.h"
#include "Framework/AppComponents/Acquirer/CIBAcquirer/Acquirer.h"
#include "Framework\AppComponents\Config\ConfigSQLite\ConfigManager.h"
#include "Framework\AppComponents\MessagePacker\DefaultMessagePackerFactory.h"
#include "Framework\AppComponents\Journal\BaseJournal.h"
#include "Framework\AppComponents\Journal\VFIJournal.h"
#include "Framework/Presentation/Controllers/AlertMessageViewController.h"
#include <log/liblog.h>
#include <com/libcom.h>
#include "Framework\Core\PlatformSpecific\PlatformDependencyOwner.h"
#include <html/gui.h>
#include <sysinfo/sysbar.h>
#include "Framework\Core\Utilities\util.h"
#include "Framework\AppComponents\Config\keys_comms.h"

// for emv
#include "Framework/Core/Card/emv/DemoForConfig.h"
#include "Framework/Core/Card/EMVCTCardTransaction.h"
#include "Framework/Core/Card/EMVCTLSCardTransaction.h"
#include "Framework/AppComponents/Config/ConfigINI/ConfigINI.h"
#include "Framework\AppComponents\FinancialTransactions\Version.h"
#include "html/jsproc.h"
#include "html/scriptproc.h"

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
namespace vfiafc {

//error code for emv init
#define EMV_INIT_ERR_NONE             0x00
#define EMV_INIT_ERR_GET_MEM          0x010000
#define EMV_INIT_ERR_INIT_KERNEL      0x020000
#define EMV_INIT_ERR_INIT_PP_COMM_BUF 0x030000
#define EMV_INIT_ERR_PP_IDENT         0x040000
#define EMV_INIT_ERR_SET_TERM_DATA    0x050000
#define EMV_INIT_ERR_SET_APPLI_DATA   0x060000
#define EMV_INIT_ERR_SET_CAP_KEY      0x070000
#define EMV_INIT_ERR_APPLY_CFG        0x080000

Application::Application() : mConfigProvider(NULL) {
	;
}

Application::~Application() {
	;
}

void Application::initAppComponents() {
	AppComponents* appComponents = AppComponents::getInstance();

//config and journal have to be initialized prior to Acquirer
	if (appComponents->getConfig() == NULL)
		appComponents->registerConfigProvider(config::ConfigManager::getInstance());

	if (appComponents->getJournal() == NULL)
	{
		appComponents->registerJournal(journal::VFIJournal::GetVFIJournalInstance());
	}

//	if (appComponents->getAcquirer() == NULL)
//	{
//		// Acquirer
//		SPSAcquirerConfigParams params;
//		appComponents->registerAcquirer(SPSAcquirer::getInstance(new DefaultMessagePackerFactory(), params));
//	}
	if (appComponents->getCIBAcquirer() == NULL)
		{
			// Acquirer
			AcquirerConfigParams params;
			params.FetchAcquirerConfigParams();//--HSHM--190418--
			appComponents->registerCIBAcquirer(Acquirer::getInstance(new DefaultMessagePackerFactory(), params));


			config::IConfigProvider* configProvider = AppComponents::getInstance()->getConfig();
			if(configProvider)
			{
/*
				//fix old Versions
				std::string tempValue ="";
				if ((configProvider->get(config::CONFIG_TERMINAL_EGPBIN, tempValue)==false)){
					if(DBParams().AddNewConfig(config::CONFIG_TERMINAL_EGPBIN)){
						configProvider->set(config::CONFIG_TERMINAL_EGPBIN, "0");
					}
				}

				tempValue="";
				if ((configProvider->get(config::CONFIG_TERMINAL_CTLSCVM, tempValue)==false)){
					if(DBParams().AddNewConfig(config::CONFIG_TERMINAL_CTLSCVM)){
						configProvider->set(config::CONFIG_TERMINAL_CTLSCVM, "30000");
					}
				}

				configProvider->set(config::CONFIG_ACQUIRER_APP_NAME, "CIBV200T");

				////////////////
*/

				std::string strConfigParam;
				strConfigParam.clear();
				if ((configProvider->get(config::CONFIG_TERMINAL_CHECKUPDATE, strConfigParam)==true))
				{
					//strConfigParam = "1";
				   if(strConfigParam == "1"){
					   char* pfil = "params.ini";
					   ConfigINI config(pfil,true);
					   config.SelectSection("reg",false);

					   std::string ver ="";
					   bool ret = false;
					   ret = config.get("1.TER.31.1",ver);
					   if(ret){
						   if(ver == VERSION){
							   RefPayApp::TMSDownloadFlow flow;
							   int retVal = -1;
							   retVal  = flow.ApplyConfigtoDB();
							   if(retVal >=0)
								   AppComponents::getInstance()->getConfig()->set(std::string(config::CONFIG_TERMINAL_CHECKUPDATE), "0");
						   }else{
							   generic::AlertMessageViewController::displayError("TMS Update", "Failed to Update Application, Try Again");
						   }
					   }


				   }
				}
			}



		}
	
	//platform::PlatformDependencyOwner::getStub().sleep(20000);

	//std::string conn = appComponents->getNetworkProfile()->ApplyCurrentProfile();
	//transaction::GenericDataContainer TxnDataContainer;

	//generic::AlertMessageViewController::displayNotification("Con", conn);
	//appComponents->getCIBAcquirer()->ConnectAsyncWait(TxnDataContainer);

}

void Application::initADK()
{
	vfihtml::htmlSetScriptProcessor("js",js::jsProcessorExt,0);
	js::jsSetHttpProxy("http://localhost:12345");

	DBGF_TRACE("Application: initComDaemon...");
	initComDaemon(4);

	DBGF_TRACE("Application: initEMV...");
	initEMV();

	DBGF_TRACE("Application: initEMVCTLS...");
	initEMVCTLS();

//	DBGF_TRACE("MSR_SetOptions: MSR_UX_ENHANCEMENTS");
//	unsigned char msr_options[] = { MSR_UX_ENHANCEMENTS };
//	MSR_SetOptions(msr_options, sizeof(msr_options));
}

bool Application::initComDaemon(int retries)
{
	int attempt = 0;
	com_ErrorCodes errorCode = COM_ERR_NONE;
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

    if(r != EMV_INIT_ERR_NONE)
    {
      DBGF_ERROR("EMV init failed: 0x%x", r);
      return false;
    }
    else
    {
//        DBGF_TRACE("Dont run the transaction now. use the transaction instead");
//        Demo_StartTransaction(5000, true);

//        DBGF_TRACE("Try to call EMV_CT_SmartDetect");
//        unsigned int counter = 0;
//        unsigned char ret = 0;
//        while (true)
//        {
//            DBGF_TRACE("EMV_CT_SmartDetect...");
//            platform::PlatformDependencyOwner::getStub().sleep(100);
//            ret = EMV_CT_SmartDetect(0);
//            DBGF_TRACE("%d EMV_CT_SmartDetect returned %d", counter, ret);
//
//            if (ret == EMV_ADK_SMART_STATUS_OK)
//                break;
//
//            ++counter;
//        }
//
//        DBGF_TRACE("Try to use EMVCTCardTransaction");
//        card::EMVCTCardTransaction *pCtCard = new card::EMVCTCardTransaction();
//
//        pCtCard->setTransacitonType(common::PURCHASE, "Purchase");
//        common::Amount ttlAmount(long(500));
//        common::Amount othAmount(long(0));
//        pCtCard->setTransactionAmount(ttlAmount, othAmount);
//
//        DBGF_TRACE("wait while CT is inserted");
//        platform::PlatformDependencyOwner::getStub().sleep(100);
//        pCtCard->waitForCardPresent();
//
//        DBGF_TRACE("init session");
//        platform::PlatformDependencyOwner::getStub().sleep(100);
//        pCtCard->InitSession();
//        DBGF_TRACE("init session done");
//
//        DBGF_TRACE("init StartCardTransaction");
//        platform::PlatformDependencyOwner::getStub().sleep(100);
//        int cardResult = pCtCard->StartCardTransaction();
//        DBGF_TRACE("StartCardTransaction returned %d", cardResult);
//
//        pCtCard->demoPinParams();
//
//        DBGF_TRACE("init ContinueCardTransaction");
//        cardResult = pCtCard->ContinueCardTransaction();
//        DBGF_TRACE("ContinueCardTransaction returned %d", cardResult);


//        DBGF_TRACE("Try to use EMVCTLSCardTransaction");
//        card::EMVCTLSCardTransaction *pCtlsCard = new card::EMVCTLSCardTransaction();
//
//        pCtlsCard->setTransacitonType(common::PURCHASE, "Purchase");
//        common::Amount ttlAmount(long(500));
//        common::Amount othAmount(long(0));
//        pCtlsCard->setTransactionAmount(ttlAmount, othAmount);
//
//        DBGF_TRACE("wait while CTLS is inserted");
//        platform::PlatformDependencyOwner::getStub().sleep(100);
////        pCtlsCard->waitForCardPresent();
//
//        DBGF_TRACE("init session");
//        platform::PlatformDependencyOwner::getStub().sleep(100);
//        pCtlsCard->InitSession();
//        DBGF_TRACE("init session done");
//
//        DBGF_TRACE("init StartCardTransaction");
//        platform::PlatformDependencyOwner::getStub().sleep(100);
//        int cardResult = pCtlsCard->StartCardTransaction();
//        DBGF_TRACE("StartCardTransaction returned %d", cardResult);
//
//        pCtlsCard->demoPinParams();
//
//        DBGF_TRACE("init ContinueCardTransaction");
//        cardResult = pCtlsCard->ContinueCardTransaction();
//        DBGF_TRACE("ContinueCardTransaction returned %d", cardResult);
    }

    return true;
}

bool Application::initEMVCTLS()
{
	platform::PlatformDependencyOwner::getStub().sleep(500);
	return true;
}

} //namespace vfiafc
