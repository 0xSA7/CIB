/*
 * MainMenuVC.cpp
 *
 *  Created on: 27 May 2019
 *      Author: Eid
 */



#include <log/liblog.h>
#include "MainMenuVC.h"
#include "Framework\Presentation\Controllers\scrollableImageController.h"
//#include "Framework\Presentation\Controllers\TransactionNoEntryViewController.h"
#include "Framework\AppComponents\Acquirer\CIBAcquirer\AcquirerError.h"
#include "Framework/Presentation/Views/ScrollListView.h"
#include "Framework/Core/Shared/Common.h"
#include "Framework/Presentation/Controllers/AboutViewController.h"
#include "Framework/Presentation/Controllers/AlertYesNoViewController.h"
#include "Framework/Presentation/Controllers/OutOfBoxViewController.h"
#include "Framework/Presentation/Controllers/CommsSettingsViewController.h"
#include "Framework/Presentation/Controllers/PrinterViewController.h"
#include "Framework\Presentation\Controllers\TextInputViewController.h"
#include "Framework\AppComponents\Acquirer\ProtocolError.h"
#include "Framework\AppComponents\FinancialTransactions\ReportReceipt.h"
#include "Framework\AppComponents\FinancialTransactions\SettlementReceipt.h"
#include "Framework\AppComponents\Journal\VFIJournal.h"
#include "Framework\Presentation\Views\IdleView.h"
#include "Flows/VoidFlow.h"
#include "Flows/PreAuthFlow.h"
#include "Flows/DuplicateFlow.h"
#include "Flows/RefundFlow.h"
#include "Flows/SettlementFlow.h"
#include "Flows/ClearBatchFlow.h"
#include "Flows/PurchaseFlow.h"
#include "Flows\SettlementFlow.h"
#include "Flows\UploadAdviceFlow.h"
#include "Flows\ClearBatchFlow.h"
//#include "Flows\KeyManager.h"
//#include "Flows\TMSDownload.h"
#include "RefPayAppIdleViewController.h"
#include "Framework\Presentation\Controllers\StatusVC.h"
#include "Framework\Core\Utilities\util.h"
#include <sysinfo/sysinfo.h>
#include <unistd.h>
#include "Framework/Core/Utilities/string_utils.h"

/*extern "C"
{
#include "Framework\Core\CARD\d3des.h"
}*/
//#include "CommSetting.h"
#include "EditConfig.h"
using namespace RefPayApp;
using namespace utility::util;
MainMenuVC:: MainMenuVC() :BViewController(view_controller::vcMainMenuVC),MainMenuId("MainMenu")
{

}
MainMenuVC::~MainMenuVC()
{

}

void MainMenuVC::init()
{
	vdefc::ScrollListView *listView = new vdefc::ScrollListView(MainMenuId);
	m_MainMenuView = dynamic_cast<BaseView *>(listView);
	//CONFIG_TERMINAL_IDLE_TIMEOUT
	std::string val ="";
	int timeout=3000;
	AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_IDLE_TIMEOUT), val);
	if(val != "")
		timeout = std::stoi(val)*1000;
	listView->SetTimeoutInMillisecs(timeout);

	listView->setTitle("Main Menu");
	listView->setHeader("Select Item");
	listView->setCancelRetcode(VC_EVT_RET_CANCEL);

	listView->setHtmlVariables(generic::ButtonsViewNS::nextPageButtonRetcodeId, VC_EVT_RET_NEXT_PAGE_BUTTON);
	listView->setHtmlVariables(generic::ButtonsViewNS::prevPageButtonRetcodeId, VC_EVT_RET_PREV_PAGE_BUTTON);


	listView->addButton(generic::Button("TRANSACTION", common::TRANSACTIONS_MENU));
	listView->addButton(generic::Button("BATCH", common::BATCH_MENU));
	listView->addButton(generic::Button("REPORTS", common::REPORTS_MENU));
	listView->addButton(generic::Button("FUNCTIONS", common::FUNCTIONS_MENU));

	addView(listView);
	setActiveViewByName(m_MainMenuView->getID());

}

int MainMenuVC::handleUIEvent(int retcode)
{
	DBGF_TRACE("MainMenuVC %d", retcode);

	if(retcode == VC_EVT_RET_CANCEL)
	{
		setReturnType(VC_EVT_RET_CANCEL);
		return TerminateExecution;
	}
	if(retcode == VC_EVT_RET_TIMEOUT)
	{
		setReturnType(VC_EVT_RET_TIMEOUT);
		return TerminateExecution;
	}
	BaseView *activeView = getActiveView();

	DBGF_TRACE("ActiveView %x", (int)activeView);

	if(activeView == m_MainMenuView)
	{
		if(retcode >= 0 && retcode < VC_EVT_RET_VALUE)
		{

			switch(retcode)
			{
			case common::TRANSACTIONS_MENU:
				{
					vdefc::ScrollListView *view = dynamic_cast<vdefc::ScrollListView *>(getActiveView());
					view->cleanButtonsList();

					if(utility::util::isTrxEnabled(common::PURCHASE))
						view->addButton(generic::Button("SALE",common::PURCHASE));
					if(utility::util::isTrxEnabled(common::VOID))
						view->addButton(generic::Button("VOID",common::VOID));
					if(utility::util::isTrxEnabled(common::REFUND))
						view->addButton(generic::Button("REFUND",common::REFUND));
					if(utility::util::isTrxEnabled(common::PRE_AUTH))
						view->addButton(generic::Button("PREAUTH",common::PRE_AUTH));
					if(utility::util::isTrxEnabled(common::PURCHASE_OFFLINE))
						view->addButton(generic::Button("OFFLINE SALE",common::PURCHASE_OFFLINE));
					if(utility::util::isTrxEnabled(common::COMPLETION))
						view->addButton(generic::Button("SALE COMPLETION",common::COMPLETION));
					if(utility::util::isTrxEnabled(common::INSTALLMENT))
						view->addButton(generic::Button("Installment",common::INSTALLMENT));
					BViewController::scheduleRefreshView();
					break;
				}
			case common::PURCHASE:
				{
					if(utility::util::checkPassword(common::PURCHASE)){
						RefPayApp::RefPayAppIdleViewController vc;
						vc.init(common::PURCHASE);
						vc.execute();
					}

					BViewController::scheduleRefreshView();
					break;
				}

			case common::PURCHASE_OFFLINE:
				{
					if(utility::util::checkPassword(common::PURCHASE_OFFLINE)){
						bool bOffline = true;
						PurchaseFlow purchaseFlow(bOffline);

						if(purchaseFlow.ProcessOfflineAmount() == true)
							purchaseFlow.execute();
					}
					BViewController::scheduleRefreshView();
					break;
				}

			case common::VOID:
				{
					if(utility::util::checkPassword(common::VOID)){
						VoidFlow voidFlow ;
						voidFlow.execute();
					}
					BViewController::scheduleRefreshView();
					break;
				}
			case common::PRE_AUTH:
				{
					if(utility::util::checkPassword(common::PRE_AUTH)){
						PreAuthFlow preAuthFlow ;
						preAuthFlow.execute();
					}
					BViewController::scheduleRefreshView();
					break;
				}
			case common::REFUND:
				{
					if(utility::util::checkPassword(common::REFUND)){
						RefPayApp::RefPayAppIdleViewController vc;
						vc.init(common::REFUND);
						vc.execute();
					}
					BViewController::scheduleRefreshView();
					break;
				}
			case common::COMPLETION:
				{
					if(utility::util::checkPassword(common::COMPLETION)){
						RefPayApp::RefPayAppIdleViewController vc;
						vc.init(common::COMPLETION);
						vc.execute();
					}
					BViewController::scheduleRefreshView();
					break;
				}
			case common::INSTALLMENT:
				{
					if(utility::util::checkPassword(common::INSTALLMENT)){
						RefPayApp::RefPayAppIdleViewController vc;
						vc.init(common::INSTALLMENT);
						vc.execute();
					}
					BViewController::scheduleRefreshView();
					break;
				}
			case common::BATCH_MENU:
				{
					vdefc::ScrollListView *view = dynamic_cast<vdefc::ScrollListView *>(getActiveView());
					view->cleanButtonsList();

					view->addButton(generic::Button("Close Batch",common::MANUAL_SETTLEMENT));
					//view->addButton(generic::Button("Duplicate",common::PRINT_DUPLICATE));
					BViewController::scheduleRefreshView();
					break;
				}
			case common::MANUAL_SETTLEMENT:
				{
					if(utility::util::checkPassword(common::MANUAL_SETTLEMENT)){
						SettlementFlow SettlFlow ;// = new SettlementFlow();
						SettlFlow.execute();
					}
					BViewController::scheduleRefreshView();
					break;
				}
			case common::REPORTS_MENU:
				{
					vdefc::ScrollListView *view = dynamic_cast<vdefc::ScrollListView *>(getActiveView());
					view->cleanButtonsList();

					view->addButton(generic::Button("DETAILED REPORT",common::DETAILED_REPORT));
					view->addButton(generic::Button("SUMMRY REPORT",common::SUMMRY_REPORT));
					view->addButton(generic::Button("BATCH HISTORY",common::BATCH_HISTORY));
					view->addButton(generic::Button("Duplicate",common::PRINT_DUPLICATE));
					BViewController::scheduleRefreshView();
					break;
				}
			case common::FUNCTIONS_MENU:
				{
					if(utility::util::checkPassword(common::FUNCTIONS_MENU)){
						vdefc::ScrollListView *view = dynamic_cast<vdefc::ScrollListView *>(getActiveView());
						view->cleanButtonsList();

						view->addButton(generic::Button("GET WORKING KEY",common::RKI));
						view->addButton(generic::Button("CLEAR BATCH",common::CLEAR_BATCH));
						view->addButton(generic::Button("CLEAR REVERSAL",common::CLEAR_REVERSAL));
						view->addButton(generic::Button("TEL-DATE",common::COMMS_SETTINGS));
						//view->addButton(generic::Button("Manage Keys",common::KEY_MANAGER));
						//view->addButton(generic::Button("TMS DOWNLOAD",common::TMS_DOWNLOAD));
						view->addButton(generic::Button("Edit Cofnig",common::EDIT_CONFIG));
					}
					BViewController::scheduleRefreshView();
					break;
				}
			case common::COMMS_SETTINGS:
				{
					EditConfig editConfig;
					editConfig.setIsComm(1);
					std::vector<std::string>menu  = editConfig.readTree("com",true);
					editConfig.displayCommTree(menu);
					editConfig.execute();
					BViewController::scheduleRefreshView();
					break;
				}
			case common::EDIT_CONFIG:
				{
					EditConfig editConfig;
					editConfig.setIsComm(0);
					editConfig.displayTables();
					editConfig.execute();
					//BViewController::scheduleRefreshView();
					break;
				}
			case common::CLEAR_REVERSAL:
				{
					//generic::AlertMessageViewController::displayNotification("Clear Reversal", "Clear Reversal");
					IAcquirer* acquirer =NULL;
					acquirer = AppComponents::getInstance()->getCIBAcquirer();
					if(acquirer == NULL)
						generic::AlertMessageViewController::displayError("Clear Reversal", "Failed to get Acquirer");
					else{
					//	generic::AlertMessageViewController::displayNotification("Clear Reversal", "Acquirer");
						int result = -1;
						result = acquirer->ClearReversal();
						if(result == CLEAR_REVERSAL_ERROR)
							generic::AlertMessageViewController::displayNotification("Clear Reversal", "There are no reversal");
						else if (result == SUCCESS)
							generic::AlertMessageViewController::displayNotification("Clear Reversal", "Reversal Cleared Successfully");
						else
							generic::AlertMessageViewController::displayError("Clear Reversal", "Failed to Clear Reversal");
					}

					BViewController::scheduleRefreshView();
					break;
				}
			case common::CLEAR_BATCH:
				{
					BaseFlow *Flow = new ClearBatchFlow();
					if(Flow)
					{
						Flow->execute();
					}
					BViewController::scheduleRefreshView();
					break;
				}
			case common::DETAILED_REPORT:
				{
					IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
					acquirer->FetchReport(common::DETAILED_REPORT);

					BViewController::scheduleRefreshView();
					break;
				}
			case common::SUMMRY_REPORT:
				{
					IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
					acquirer->FetchReport(common::SUMMRY_REPORT);

					BViewController::scheduleRefreshView();
					break;
				}
			case common::BATCH_HISTORY:
				{
					if ( access("/mnt/flash/logs/share/BatchHistory.png", F_OK) == -1)
					{
						DBGF_TRACE("Failed to copy Batch History");
						generic::AlertMessageViewController::displayError("Batch History", "No Batch History");
					}else{
						generic::scrollableImageController rv("/mnt/flash/logs/share/BatchHistory.png","BatchHistory");
						rv.execute();

						PrinterViewController vc;
						vc.PrintPNGReceipt("/mnt/flash/logs/share/BatchHistory.png","BatchHistory.html");
					}
					BViewController::scheduleRefreshView();
					break;
				}
			case common::PRINT_DUPLICATE:
				{
					DuplicateFlow Flow;
					Flow.execute();

					BViewController::scheduleRefreshView();
					break;
				}
			case common::RKI:
				{
					generic::StatusVC::displayWaitingStatus("Working Key",tr(UI_STR_PLEASE_WAIT),tr(UI_STR_PROCESSING_MESSAGE));

					 /*generic::StatusVC statusMsg;
					    statusMsg.setStyle(generic::WAIT_STYLE);
					    statusMsg.setTitle(tr(UI_STR_TRANSACTION_LOGON));
					    statusMsg.setHeader(tr(UI_STR_PLEASE_WAIT));
					    statusMsg.setMessage(tr(UI_STR_PROCESSING_MESSAGE));
					    statusMsg.executeAsMessage();*/
					int workingKeyResult =-1;
					workingKeyResult = CheckWorkingKey();
					if(workingKeyResult ==  SUCCESS)
						generic::AlertMessageViewController::displayNotification("Working Key", "Success To Download Working Key");
					else
						generic::AlertMessageViewController::displayError("Working Key", "Failed To Download Working Key");

					BViewController::scheduleRefreshView();
					break;
				}
				/*
			case common::AUDIT_REPORT:
				{
					IAcquirer* acquirer = AppComponents::getInstance()->getAcquirer();
					acquirer->FetchReport(common::AUDIT_REPORT);

					BViewController::scheduleRefreshView();
					break;
				}
			case common::SUMMRY_REPORT:
				{
					IAcquirer* acquirer = AppComponents::getInstance()->getAcquirer();
					acquirer->FetchReport(common::SUMMRY_REPORT);

					BViewController::scheduleRefreshView();
					break;
				}
			case common::BATCH_HISTORY:
				{
					if ( access("/mnt/flash/logs/share/BatchHistory.png", F_OK) == -1)
					{
						DBGF_TRACE("Failed to copy Batch History");
						generic::AlertMessageViewController::displayError("Batch History", "No Batch Hoistory");
					}else{
						generic::scrollableImageController rv("/mnt/flash/logs/share/BatchHistory.png","BatchHistory");
						rv.execute();

						PrinterViewController vc;
						vc.PrintPNGReceipt("/mnt/flash/logs/share/BatchHistory.png","BatchHistory.html");
					}
					BViewController::scheduleRefreshView();
					break;
				}
			case common::PRINT_DUPLICATE:
				{
					BaseFlow *Flow = new DuplicateFlow();
					if(Flow)
					{
						Flow->execute();
					}
					BViewController::scheduleRefreshView();
					break;
				}



			case common::TEST:
				{
					 generic::StatusVC statusMsg;
					    statusMsg.setStyle(generic::WAIT_STYLE);
					    statusMsg.setTitle(tr(UI_STR_TRANSACTION_LOGON));
					    statusMsg.setHeader(tr(UI_STR_PLEASE_WAIT));
					    statusMsg.setMessage(tr(UI_STR_PROCESSING_MESSAGE));
					    statusMsg.executeAsMessage();
					int workingKeyResult =-1;
					workingKeyResult = CheckWorkingKey();
					if(workingKeyResult ==  SUCCESS)
						generic::AlertMessageViewController::displayNotification("Working Key", "Success To Download Working Key");
					else
						generic::AlertMessageViewController::displayError("Working Key", "Failed To Download Working Key");

					BViewController::scheduleRefreshView();
					break;
				}
			case common::CONFIGURATION_MENU:
				{
					vdefc::ScrollListView *view = dynamic_cast<vdefc::ScrollListView *>(getActiveView());
					view->cleanButtonsList();

					view->addButton(generic::Button("CLR JOURNAL",common::CLEAR_BATCH));
					view->addButton(generic::Button("CLEAR REVERSAL",common::CLEAR_REVERSAL));
					view->addButton(generic::Button("TEL-DATE",common::COMMS_SETTINGS));
					view->addButton(generic::Button("Manage Keys",common::KEY_MANAGER));
					view->addButton(generic::Button("TMS DOWNLOAD",common::TMS_DOWNLOAD));
					view->addButton(generic::Button("Edit Cofnig",common::EDIT_CONFIG));
					view->addButton(generic::Button("Edit Date/Time",common::EDIT_DATETIME));
					BViewController::scheduleRefreshView();
					break;
				}


			case common::CLEAR_BATCH:
				{
					BaseFlow *Flow = new ClearBatchFlow();
					if(Flow)
					{
						Flow->execute();
					}
					BViewController::scheduleRefreshView();
					break;
				}
			case common::CLEAR_REVERSAL:
				{
					IAcquirer* acquirer = AppComponents::getInstance()->getAcquirer();
					int result = -1;
					result = acquirer->ClearReversal();
					if(result == QNB_NO_REVERSAL_EXIST)
						generic::AlertMessageViewController::displayNotification("Clear Reversal", "There are no reversal");
					else if (result == SUCCESS)
						generic::AlertMessageViewController::displayNotification("Clear Reversal", "Reversal Cleared Successfully");
					else
						generic::AlertMessageViewController::displayError("Clear Reversal", "Failed to Clear Reversal");
					BViewController::scheduleRefreshView();
					break;
				}


			case common::KEY_MANAGER:
				{
					vdefc::ScrollListView *view = dynamic_cast<vdefc::ScrollListView *>(getActiveView());
					view->cleanButtonsList();

					view->addButton(generic::Button("Download Key",common::DOWNLOAD_KEY));
					view->addButton(generic::Button("ZMK_KCV",common::ZMK_KCV));
					view->addButton(generic::Button("MK_KCV",common::MK_KCV));

					BViewController::scheduleRefreshView();

					break;
				}
			case common::DOWNLOAD_KEY:
				{
					BaseFlow *Flow = new KeyManagerFlow();
					if(Flow)
					{
						Flow->execute();
					}
					BViewController::scheduleRefreshView();
					break;
				}
			case common::ZMK_KCV:
				{
					doCheckValue(0);
					BViewController::scheduleRefreshView();
					break;
				}
			case common::MK_KCV:
				{
					doCheckValue(1);
					BViewController::scheduleRefreshView();
					break;
				}
			case common::TMS_DOWNLOAD:
				{
					BaseFlow *Flow = new TMSDownloadFlow();
					if(Flow)
					{
						Flow->execute();
					}
					BViewController::scheduleRefreshView();
					break;
				}

			case common::EDIT_DATETIME:
				{
					vdefc::ScrollListView *view = dynamic_cast<vdefc::ScrollListView *>(getActiveView());
					view->cleanButtonsList();

					view->addButton(generic::Button("Edit Year",common::EDIT_YEAR));
					view->addButton(generic::Button("Edit Month",common::EDIT_MONTH));
					view->addButton(generic::Button("Edit Day",common::EDIT_DAY));
					view->addButton(generic::Button("Edit Hour",common::EDIT_HOUR));
					view->addButton(generic::Button("Edit Minute",common::EDIT_MINUTE));

					BViewController::scheduleRefreshView();

					break;
				}
			case common::EDIT_YEAR:
				{
					std::string dateTime = "";
					char date[20];
					memset(date,0,sizeof(date));
					char year[5];
					memset(year,0,sizeof(year));
					vfisysinfo::sysGetPropertyString(vfisysinfo::SYS_PROP_RTC ,date,sizeof(date));

					memcpy(year,date,4);
					dateTime =  getDateTime(std::string(year),"Year");
					if((dateTime.size() != 4 || std::stoi(dateTime) <=0) && dateTime == "")
					{
						generic::AlertMessageViewController::displayError("Date Time", "Invalid Year");
					}else{

						memcpy(date,dateTime.c_str(),4);
						vfisysinfo::sysSetPropertyString(vfisysinfo::SYS_PROP_RTC ,date);
					}

					BViewController::scheduleRefreshView();
					break;
				}
			case common::EDIT_MONTH:
				{
					std::string dateTime = "";
					char date[20];
					memset(date,0,sizeof(date));
					char month[3];
					memset(month,0,sizeof(month));
					vfisysinfo::sysGetPropertyString(vfisysinfo::SYS_PROP_RTC ,date,sizeof(date));
					memcpy(month,date+4,2);

					dateTime =  getDateTime(std::string(month),"Month");

					if((dateTime.size() != 2 || std::stoi(dateTime) <=0) && dateTime == "")
					{
						generic::AlertMessageViewController::displayError("Date Time", "Invalid Month");
					}else{

						memcpy(date+4,dateTime.c_str(),2);
						vfisysinfo::sysSetPropertyString(vfisysinfo::SYS_PROP_RTC ,date);
					}

					BViewController::scheduleRefreshView();
					break;
				}
			case common::EDIT_DAY:
				{
					std::string dateTime = "";
					char date[20];
					memset(date,0,sizeof(date));
					char day[3];
					memset(day,0,sizeof(day));
					vfisysinfo::sysGetPropertyString(vfisysinfo::SYS_PROP_RTC ,date,sizeof(date));
					memcpy(day,date+6,2);
					dateTime =  getDateTime(std::string(day),"Day");
					if((dateTime.size() != 2 || std::stoi(dateTime) <=0) && dateTime == "")
					{
						generic::AlertMessageViewController::displayError("Date Time", "Invalid Day");
					}else{

						memcpy(date+6,dateTime.c_str(),2);
						vfisysinfo::sysSetPropertyString(vfisysinfo::SYS_PROP_RTC ,date);
					}

					BViewController::scheduleRefreshView();
					break;
				}
			case common::EDIT_HOUR:
				{
					std::string dateTime = "";
					char date[20];
					memset(date,0,sizeof(date));
					char hour[3];
					memset(hour,0,sizeof(hour));
					vfisysinfo::sysGetPropertyString(vfisysinfo::SYS_PROP_RTC ,date,sizeof(date));
					memcpy(hour,date+8,2);
					dateTime =  getDateTime(std::string(hour),"Hour");
					if((dateTime.size() != 2 || std::stoi(dateTime) <=0) && dateTime == "")
					{
						generic::AlertMessageViewController::displayError("Date Time", "Invalid Hour");
					}else{

						memcpy(date+8,dateTime.c_str(),2);
						vfisysinfo::sysSetPropertyString(vfisysinfo::SYS_PROP_RTC ,date);
					}

					BViewController::scheduleRefreshView();
					break;
				}
			case common::EDIT_MINUTE:
				{
					std::string dateTime = "";
					char date[20];
					memset(date,0,sizeof(date));
					char minute[3];
					memset(minute,0,sizeof(minute));
					vfisysinfo::sysGetPropertyString(vfisysinfo::SYS_PROP_RTC ,date,sizeof(date));
					memcpy(minute,date+10,2);
					dateTime =  getDateTime(std::string(minute),"Minute");
					if((dateTime.size() != 2 || std::stoi(dateTime) <=0) && dateTime == "")
					{
						generic::AlertMessageViewController::displayError("Date Time", "Invalid Minute");
					}else{

						memcpy(date+10,dateTime.c_str(),2);
						vfisysinfo::sysSetPropertyString(vfisysinfo::SYS_PROP_RTC ,date);
					}

					BViewController::scheduleRefreshView();
					break;
				}
				*/
			}//switch

		}//if
		else
		{

			if(retcode == VC_EVT_RET_NEXT_PAGE_BUTTON)
			{
				DBGF_TRACE("VC_EVT_RET_NEXT_PAGE_BUTTON");
				vdefc::ScrollListView *view = dynamic_cast<vdefc::ScrollListView *>(getActiveView());
				view->switchToNextPage();
			}
			else if(retcode == VC_EVT_RET_PREV_PAGE_BUTTON)
			{
				DBGF_TRACE("VC_EVT_RET_PREV_PAGE_BUTTON");
				vdefc::ScrollListView *view = dynamic_cast<vdefc::ScrollListView *>(getActiveView());
				view->switchToPrevPage();
			}

		}

	}//if m_MainMenuView

	setActiveViewByName(MainMenuId);
	scheduleRefreshView();
	return ContinueExecution;
}

int MainMenuVC::CheckWorkingKey()
{
	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	journal::IJournal* journal = AppComponents::getInstance()->getJournal();


	DBGF_TRACE("Check acquirer");
	if (acquirer == NULL) {
		DBGF_TRACE("Acquirer is not setup");
		return -1;
	}



	/*if(STATE_KEY_EXCHANGE_REQUIRED != acquirer->GetWorkingKeyState())
		return SUCCESS;*/

		// Connect and process payment.
		// TODO: Handle errors properly

	transaction::GenericDataContainer *m_pTxnDC = new transaction::GenericDataContainer();
	AppComponents::getInstance()->getNetworkProfile()->ApplyCurrentProfile();
	/*int result = acquirer->ConnectAsync(*m_pTxnDC);

	result = acquirer->ConnectWait(*m_pTxnDC);
	DBGF_TRACE("ConnectWait %d", result);


	if (result != common::commSuccess) {
		delete m_pTxnDC;
		return HOST_COMM_CONNECT_ERROR;
	}*/

	DBGF_TRACE("Try to connect");
	int result = acquirer->ConnectAsyncWait(*m_pTxnDC);
	if (result != common::commSuccess) {
	//	extendedError = -1;
		return HOST_COMM_CONNECT_ERROR;
	}

	m_pTxnDC->SetDataInt(TAG_TXN_TRN_STATUS, common::INITIAL);


	//checking working key
	result = acquirer->ProcessRKI(*m_pTxnDC);

	acquirer->Disconnect();

	delete m_pTxnDC;
	return result;
}


std::string MainMenuVC::getDateTime( std::string value,std::string header)
{
	generic::TextInputViewController config;
	//config.setInputType(presentation::INPUT_NUMBERS);
	config.setHeader(header);
	//config.setData(value);
	config.execute();
	if(config.getReturnType() == VC_EVT_RET_YES)
	{
		return config.getData();

	}
	return "";
}
