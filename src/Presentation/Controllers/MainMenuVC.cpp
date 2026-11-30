/*
 * MainMenuVC.cpp
 *
 *  Created on: 27 May 2019
 *      Author: Eid
 */

#include <log/liblog.h>
#include <sysinfo/sysbar.h>
#include <sysinfo/sysinfo.h>

#include "MainMenuVC.h"
#include "Framework\Presentation\Controllers\scrollableImageController.h"
// #include "Framework\Presentation\Controllers\TransactionNoEntryViewController.h"
#include "Framework\AppComponents\Acquirer\CIBAcquirer\AcquirerError.h"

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
#include "Flows/MPGSPreAuthFlow.h"
#include "Flows/DuplicateFlow.h"
#include "Flows/LastTrxFlow.h"
#include "Flows/RefundFlow.h"
#include "Flows/SettlementFlow.h"
#include "Flows/ClearBatchFlow.h"
#include "Flows/PurchaseFlow.h"
#include "Flows\SettlementFlow.h"
#include "Flows\UploadAdviceFlow.h"
#include "Flows\ClearBatchFlow.h"
#include "Flows\WorkingKeyFlow.h"
#include "Flows\MPGSPurchaseFlow.h"
#include "Flows\MPGSVoidFlow.h"
#include "Flows\KeyManager.h"
#include "Flows\MPGSRetrieveFlow.h"

// #include "Flows\KeyManager.h"
#include "Flows\TMSDownload.h"
#include "QrMenu.h"
#include "AppSelectionList.h"
#include "RefPayAppIdleViewController.h"
#include "Framework\Presentation\Controllers\StatusVC.h"
#include "Framework\Core\Utilities\util.h"
#include <sysinfo/sysinfo.h>
#include <unistd.h>
#include "Framework/Core/Utilities/string_utils.h"
#include "Framework\AppComponents\FinancialTransactions\PasswordsReport.h"
#include "Framework\AppComponents\FinancialTransactions\CommunicationsReport.h"
#include "Framework\AppComponents\FinancialTransactions\ConfigurationReport.h"
#include "Flows\UPGGenerateQRFlow.h"
#include "Flows\UPGRefundFlow.h"
#include "Flows\UPGInquiryFlow.h"
#include "Flows\UPGDetails.h"
#include "Framework/AppComponents/Network/SerialComm.h"
#include "Framework/AppComponents/Cashier/Cashier.h"
#include "Presentation/Controllers/IPNMenu.h"
/*extern "C"
 {
 #include "Framework\Core\CARD\d3des.h"
 }*/
// #include "CommSetting.h"
#include "EditConfig.h"
#include "EditConfigParam.h"
extern "C"
{
#include <svc.h>

	//	#include "configIni/configIni.h"
};
#include "Framework/AppComponents/Cashier/Cashier.h"
using namespace RefPayApp;
using namespace utility::util;
MainMenuVC::MainMenuVC() : BViewController(view_controller::vcMainMenuVC), MainMenuId("MainMenu")
{
	vdefc::ScrollListView *listView = new vdefc::ScrollListView(MainMenuId);
	backTrx = -1;
	m_MainMenuView = dynamic_cast<BaseView *>(listView);
	std::string val = "";
	int timeout = 3000;
	AppComponents::getInstance()->getConfig()->get(
		std::string(config::CONFIG_TERMINAL_IDLE_TIMEOUT), val);
	if (val != "")
		timeout = std::stoi(val) * 1000;
	listView->SetTimeoutInMillisecs(timeout);

	listView->setTitle("Main Menu");
	listView->setHeader("Select Item");
	listView->setCancelRetcode(VC_EVT_RET_CANCEL);

	listView->setHtmlVariables(generic::ButtonsViewNS::nextPageButtonRetcodeId,
							   VC_EVT_RET_NEXT_PAGE_BUTTON);
	listView->setHtmlVariables(generic::ButtonsViewNS::prevPageButtonRetcodeId,
							   VC_EVT_RET_PREV_PAGE_BUTTON);

	addView(listView);
	setActiveViewByName(m_MainMenuView->getID());
}
MainMenuVC::~MainMenuVC()
{
}

void MainMenuVC::init()
{
	backTrx = -1;

	vdefc::ScrollListView *view =
		dynamic_cast<vdefc::ScrollListView *>(getActiveView());
	view->cleanButtonsList();
	// view->addButton(generic::Button("TEST", common::TEST));
	if (getApplication()->getApplicationsCount() > 1)
	{
		view->addButton(
			generic::Button("Select Application", common::SELECTAPP));
	}
	view->addButton(generic::Button("TRANSACTION", common::TRANSACTIONS_MENU));
	view->addButton(generic::Button("BATCH", common::BATCH_MENU));
	view->addButton(generic::Button("REPORTS", common::REPORTS_MENU));
	view->addButton(generic::Button("FUNCTIONS", common::FUNCTIONS_MENU));
	view->addButton(generic::Button("Switch Sim", common::SWITCH_SIM));

	std::string upgOn = "";
	if (AppComponents::getInstance()->getConfig()->get(
			config::CONFIG_TERMINAL_UPGON, upgOn))
	{
		if (upgOn == "1")
		{
			std::string upgmenu = "";
			AppComponents::getInstance()->getConfig()->get(
				config::CONFIG_TERMINAL_UPGMENU, upgmenu);

			view->addButton(generic::Button(upgmenu, common::UPG_MENU));
		}
	}

	std::string IPNOn = "";
	if (AppComponents::getInstance()->getConfig()->get(config::CONFIG_IPN_ENABLED, IPNOn))
	{
		if (IPNOn == "1")
		{
			view->addButton(generic::Button("Instapay Menu", common::IPN_MENU));
		}
	}

	BViewController::scheduleRefreshView();
}

int MainMenuVC::handleUIEvent(int retcode)
{

	DBGF_TRACE("MainMenuVC %d", retcode);

	if (retcode == VC_EVT_RET_CANCEL)
	{
		if (backTrx == common::UNDEFINED)
		{
			init();
		}
		else if (backTrx != -1)
		{
			retcode = backTrx;
		}
		else
		{
			setReturnType(VC_EVT_RET_CANCEL);
			return TerminateExecution;
		}
	}
	if (retcode == VC_EVT_RET_TIMEOUT)
	{
		setReturnType(VC_EVT_RET_TIMEOUT);
		return TerminateExecution;
	}
	BaseView *activeView = getActiveView();

	DBGF_TRACE("ActiveView %x", (int)activeView);

	if (activeView == m_MainMenuView)
	{
		if (retcode >= 0 && retcode < VC_EVT_RET_VALUE)
		{

			switch (retcode)
			{
			/*case common::TEST:
			 {
			 for(int i=0;i <=100;i+=10){
			 generic::StatusVC::displaySplashScreen("PLEASE WAIT .." , i);
			 platform::PlatformDependencyOwner::getStub().sleep(2000);
			 }
			 BViewController::scheduleRefreshView();
			 break;
			 }*/
			case common::UPG_MENU:
			{

				backTrx = common::UNDEFINED;
				QrMenu vc;
				vc.init();
				vc.execute();
				IdleViewController::BViewController::scheduleRefreshView();
				backTrx = common::UNDEFINED;
				break;
			}
			case common::IPN_MENU:
			{
				backTrx = common::UNDEFINED;
				IPNMenu vc;
				vc.init();
				vc.execute();
				IdleViewController::BViewController::scheduleRefreshView();
				backTrx = common::UNDEFINED;
				break;
			}
			case common::TRANSACTIONS_MENU:
			{
				//	svcRestart();
				backTrx = common::UNDEFINED;
				vdefc::ScrollListView *view =
					dynamic_cast<vdefc::ScrollListView *>(getActiveView());
				view->cleanButtonsList();

				// if(utility::util::isTrxEnabled(common::PURCHASE))
				// view->addButton(generic::Button("SALE",common::PURCHASE));
				// if(utility::util::isTrxEnabled(common::VOID))
				view->addButton(generic::Button("VOID", common::VOID));
				// if(utility::util::isTrxEnabled(common::REFUND))
				view->addButton(generic::Button("REFUND", common::REFUND));
				// if(utility::util::isTrxEnabled(common::PRE_AUTH))
				view->addButton(generic::Button("PREAUTH", common::PRE_AUTH));
				// if(utility::util::isTrxEnabled(common::PURCHASE_OFFLINE))
				view->addButton(
					generic::Button("OFFLINE SALE",
									common::PURCHASE_OFFLINE));
				// if(utility::util::isTrxEnabled(common::COMPLETION))
				view->addButton(
					generic::Button("SALE COMPLETION", common::COMPLETION));
				// if(utility::util::isTrxEnabled(common::INSTALLMENT))
				view->addButton(
					generic::Button("Installment", common::INSTALLMENT));

				std::string defaultTrx = "0";
				AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_DEFTRX, defaultTrx);
				if (defaultTrx == "2")
				{
					/*view->addButton(
						generic::Button("MPGS RETRIEVE", common::MPGS_RETRIEVE));*/
				}
				else //--EMAD--020523 no need to show get working key in MPGS
				{
					view->addButton(
						generic::Button("GET WORKING KEY", common::RKI));
				}

				BViewController::scheduleRefreshView();
				backTrx = common::UNDEFINED;
				break;
			}

			case common::PURCHASE_OFFLINE:
			{
				backTrx = common::UNDEFINED;
				if (utility::util::isTrxEnabled(common::PURCHASE_OFFLINE))
				{

					RefPayApp::RefPayAppIdleViewController vc;
					vc.init(common::PURCHASE_OFFLINE);
					vc.execute();
				}
				else
				{
					generic::AlertMessageViewController::displayError(
						"Unsupported", "Unsupported Transaction");
				}

				BViewController::scheduleRefreshView();
				break;
			}

			case common::VOID:
			{
				backTrx = common::UNDEFINED;

				if (utility::util::isTrxEnabled(common::VOID))
				{
					std::string cashierOn = "";
					AppComponents::getInstance()->getConfig()->get(
						config::CONFIG_TERMINAL_CASHIERON, cashierOn);
					if (cashierOn == "1")
					{
						cashier::CashierMngr *cashierMgr =
							cashier::CashierMngr::GetInstance();
						cashierMgr->setCashiertxnFalse();
					}
					std::string defaultTrx = "0";
					AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_DEFTRX, defaultTrx);
					if (defaultTrx == "2")
					{
						MPGSVoidFlow MPGSVoidFLow;
						MPGSVoidFLow.execute();
					}
					else
					{
						VoidFlow voidFlow;
						voidFlow.execute();
					}
				}
				else
				{
					generic::AlertMessageViewController::displayError(
						"Unsupported", "Unsupported Transaction");
				}
				BViewController::scheduleRefreshView();
				break;
			}
			case common::PRE_AUTH:
			{
				backTrx = common::UNDEFINED;
				if (utility::util::isTrxEnabled(common::PRE_AUTH))
				{
					std::string defaultTrx = "0"; //--EMAD--240822--
					AppComponents::getInstance()->getConfig()->get(
						config::CONFIG_TERMINAL_DEFTRX, defaultTrx);
					if (defaultTrx == "2")
					{
						MPGSPreAuthFlow mpgspreauthflow;
						mpgspreauthflow.execute();
					}
					else
					{
						PreAuthFlow preAuthFlow;
						preAuthFlow.execute();
					}
				}
				else
				{
					generic::AlertMessageViewController::displayError(
						"Unsupported", "Unsupported Transaction");
				}
				BViewController::scheduleRefreshView();
				break;
			}
			case common::REFUND:
			{
				backTrx = common::UNDEFINED;
				if (utility::util::isTrxEnabled(common::REFUND))
				{
					RefPayApp::RefPayAppIdleViewController vc;
					std::string defaultTrx = "0";
					AppComponents::getInstance()->getConfig()->get(
						config::CONFIG_TERMINAL_DEFTRX, defaultTrx);
					if (defaultTrx == "2")
					{
						vc.init(common::MPGS_REFUND);
						vc.execute();
					}
					else
					{
						vc.init(common::REFUND);
						vc.execute();
					}
				}
				else
				{
					generic::AlertMessageViewController::displayError(
						"Unsupported", "Unsupported Transaction");
				}
				BViewController::scheduleRefreshView();
				break;
			}
			case common::COMPLETION:
			{
				backTrx = common::UNDEFINED;
				if (utility::util::isTrxEnabled(common::COMPLETION))
				{
					RefPayApp::RefPayAppIdleViewController vc;
					std::string defaultTrx = "0";
					AppComponents::getInstance()->getConfig()->get(
						config::CONFIG_TERMINAL_DEFTRX, defaultTrx);
					if (defaultTrx == "2")
					{
						vc.init(common::MPGS_COMPLETION);
						vc.execute();
					}
					else
					{
						RefPayApp::RefPayAppIdleViewController vc;
						vc.init(common::COMPLETION);
						vc.execute();
					}
				}
				else
				{
					generic::AlertMessageViewController::displayError(
						"Unsupported", "Unsupported Transaction");
				}
				BViewController::scheduleRefreshView();
				break;
			}
			case common::INSTALLMENT:
			{
				backTrx = common::UNDEFINED;
				if (utility::util::isTrxEnabled(common::INSTALLMENT))
				{
					RefPayApp::RefPayAppIdleViewController vc;
					std::string defaultTrx = "0";
					AppComponents::getInstance()->getConfig()->get(
						config::CONFIG_TERMINAL_DEFTRX, defaultTrx);
					if (defaultTrx == "2")
					{
						vc.init(common::MPGS_INSTALMENT);
						vc.execute();
					}
					else
					{
						vc.init(common::INSTALLMENT);
						vc.execute();
					}
				}
				else
				{
					generic::AlertMessageViewController::displayError(
						"Unsupported", "Unsupported Transaction");
				}
				BViewController::scheduleRefreshView();
				break;
			}
			case common::BATCH_MENU:
			{
				backTrx = common::UNDEFINED;
				vdefc::ScrollListView *view =
					dynamic_cast<vdefc::ScrollListView *>(getActiveView());
				view->cleanButtonsList();

				view->addButton(
					generic::Button("Close Batch",
									common::MANUAL_SETTLEMENT));
				// view->addButton(generic::Button("Duplicate",common::PRINT_DUPLICATE));
				BViewController::scheduleRefreshView();
				break;
			}
			case common::MANUAL_SETTLEMENT:
			{
				backTrx = common::UNDEFINED;
				if (utility::util::checkPassword(common::MANUAL_SETTLEMENT))
				{
					SettlementFlow SettlFlow; // = new SettlementFlow();
											  //					SettlFlow.execute();      --Seif220226--
											  //					SettlFlow.autoExecute();
											  //					SettlFlow.DoSettlementMultiApps(1); //manual settle

					int ret = utility::util::DoSettlementMultiApps(1);

					if (ret == SUCCESS)
					{
						getApplication()->setLastSettlState(0);
					}
					else
						getApplication()->setLastSettlState(1);
				}
				BViewController::scheduleRefreshView();
				break;
			}
			case common::REPORTS_MENU:
			{
				backTrx = common::UNDEFINED;
				vdefc::ScrollListView *view =
					dynamic_cast<vdefc::ScrollListView *>(getActiveView());
				view->cleanButtonsList();

				view->addButton(
					generic::Button("DETAILED REPORT",
									common::DETAILED_REPORT));
				view->addButton(
					generic::Button("SUMMRY REPORT",
									common::SUMMRY_REPORT));
				view->addButton(
					generic::Button("BATCH HISTORY",
									common::BATCH_HISTORY));
				view->addButton(
					generic::Button("Duplicate", common::PRINT_DUPLICATE));
				BViewController::scheduleRefreshView();

				//--Mirna--280222 //--EMAD--070722--
				view->addButton(
					generic::Button("PRINT LAST TRX", common::PRINT_LAST_TRX));
				BViewController::scheduleRefreshView();
				break;
			}
			case common::FUNCTIONS_MENU:
			{
				backTrx = common::UNDEFINED;
				if (utility::util::checkPassword(common::FUNCTIONS_MENU))
				{
					vdefc::ScrollListView *view =
						dynamic_cast<vdefc::ScrollListView *>(getActiveView());
					view->cleanButtonsList();

					view->addButton(
						generic::Button("CLEAR REVERSAL",
										common::CLEAR_REVERSAL));
					view->addButton(
						generic::Button("TMS Download", common::TMS_MENU));
					view->addButton(
						generic::Button("Edit Config",
										common::EDIT_CONFIG));
					view->addButton(
						generic::Button("Edit Date/Time",
										common::EDIT_DATETIME));

					view->addButton(
						generic::Button("EDIT TERMINAL ID",
										common::EDIT_TERMID_MENU));
					view->addButton(
						generic::Button("EDIT APP NAME",
										common::EDIT_APPNAME_MENU));
					view->addButton(
						generic::Button("Manager",
										common::REPORTS_MANAGER));
					view->addButton(
						generic::Button("CLEAR BATCH",
										common::CLEAR_BATCH));
					std::string defaultTrx = "0";
					AppComponents::getInstance()->getConfig()->get(
						config::CONFIG_TERMINAL_DEFTRX, defaultTrx);
					if (defaultTrx == "2")
					{
						view->addButton(
							generic::Button("GET ZMK ",
											common::KEY_MANAGER));
					}
				}
				BViewController::scheduleRefreshView();
				break;
			}
			case common::REPORTS_MANAGER:
			{
				backTrx = common::UNDEFINED;
				//		if(utility::util::checkPassword(common::FUNCTIONS_MENU)){
				vdefc::ScrollListView *view =
					dynamic_cast<vdefc::ScrollListView *>(getActiveView());
				view->cleanButtonsList();
				view->addButton(
					generic::Button("Passwords Report",
									common::PASSWORD_REPORT));
				view->addButton(
					generic::Button("Communications Report",
									common::COMM_REPORT));
				view->addButton(
					generic::Button("Configuration Report",
									common::CONFIG_REPORT));
				view->addButton(
					generic::Button("VERICENTER",
									common::TMS_SWITCH_VERICENTER));
				// view->addButton(generic::Button("VERICENTERADK",common::TMS_SWITCH_ADK));
				view->addButton(
					generic::Button("SIM Technology", common::SELECT_TECH));
				std::string cashierOn = "";
				AppComponents::getInstance()->getConfig()->get(
					config::CONFIG_TERMINAL_CASHIERON, cashierOn);
				if (cashierOn == "1")
				{
					view->addButton(
						generic::Button("Cashier Menu",
										common::CASHIER_MENU));
				}

				//}
				BViewController::scheduleRefreshView();
				break;
			}
			case common::PASSWORD_REPORT:
			{
				transaction::GenericDataContainer dataContainer;
				PasswordsReport receipt("PasswordReport.html", &dataContainer);
				receipt.SetTransactionDataContainer(&dataContainer);
				receipt.execute();
				BViewController::scheduleRefreshView();
				break;
			}
			case common::CONFIG_REPORT:
			{
				transaction::GenericDataContainer dataContainer;
				dataContainer.SetDataString(TAG_TXN_RECEIPT_FOOTER,
											"PLEASE SIGN BELOW");
				ConfigReport receipt("ConFigurationReport.html",
									 &dataContainer);
				receipt.SetTransactionDataContainer(&dataContainer);
				receipt.execute();
				BViewController::scheduleRefreshView();
				break;
			}
			case common::COMM_REPORT:
			{
				std::string PWD = "";
				bool ret = false;
				if (AppComponents::getInstance()->getConfig()->get(
						config::CONFIG_TERMINAL_MANAGE_PWD, PWD))
				{
					std::string trxPassword = utility::util::getPassword();
					if (trxPassword == PWD)
					{
						transaction::GenericDataContainer dataContainer;
						CommReport receipt("CommReport.html", &dataContainer);
						receipt.SetTransactionDataContainer(&dataContainer);
						receipt.execute();
					}
					else
					{
						generic::AlertMessageViewController::displayError(
							"Comm Report", "Invalid Password");
					}
				}
				BViewController::scheduleRefreshView();
				break;
			}
			case common::TMS_MENU:
			{
				backTrx = common::UNDEFINED;
				// if(utility::util::checkPassword(common::FUNCTIONS_MENU)){
				vdefc::ScrollListView *view =
					dynamic_cast<vdefc::ScrollListView *>(getActiveView());
				view->cleanButtonsList();

				view->addButton(
					generic::Button("CHECK FOR UPDATES", common::TMS_PART));

				// std::string init="";
				// AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_INIT,init);
				// if(init == "0")
#ifdef _DEBUG
				view->addButton(generic::Button("INITIALIZE", common::TMS_INIT));
#endif
				// view->addButton(generic::Button("FULL",common::TMS_FULL));
				// }
				BViewController::scheduleRefreshView();
				break;
			}
			case common::TMS_PART:
			{
				journal::VFIJournal *ljournal =
					(journal::VFIJournal *)AppComponents::getInstance()->getJournal();
				int isSuccess = -1;
				transaction::GenericDataContainer tempDataContainer;
				isSuccess = ljournal->GetFirstTxn(tempDataContainer);
				if (isSuccess != SUCCESS)
				{
					ljournal->DeleteJournal(); //--EMAD--200122--
					AppComponents::getInstance()->getConfig()->set(
						std::string(config::CONFIG_TERMINAL_LAST_PAN), "2");
					TMSDownloadFlow flow;
					flow.Execute_PartialDld();
				}
				else
				{
					generic::AlertMessageViewController::displayError(
						"TMS Update", "Close Batch First");
				}
				BViewController::scheduleRefreshView();
				break;
			}
			case common::TMS_INIT:
			{
				AppComponents::getInstance()->getConfig()->set(
					std::string(config::CONFIG_TERMINAL_LAST_PAN), "2");
				TMSDownloadFlow flow;
				// flow.Init_App();
				flow.Init();
				BViewController::scheduleRefreshView();
				break;
			}
			case common::TMS_FULL:
			{

				journal::VFIJournal *ljournal =
					(journal::VFIJournal *)AppComponents::getInstance()->getJournal();
				int isSuccess = -1;
				transaction::GenericDataContainer tempDataContainer;
				isSuccess = ljournal->GetFirstTxn(tempDataContainer);
				if (isSuccess != SUCCESS)
				{
					TMSDownloadFlow flow;
					flow.Execute_FullDld();
				}
				else
				{
					generic::AlertMessageViewController::displayError(
						"TMS Update", "Close Batch First");
				}

				BViewController::scheduleRefreshView();
				break;
			}
			case common::COMMS_SETTINGS:
			{
				backTrx = common::UNDEFINED;
				EditConfig editConfig;
				editConfig.setIsComm(1);
				std::vector<std::string> menu = editConfig.readTree("com",
																	true);
				editConfig.displayCommTree(menu);
				editConfig.execute();
				BViewController::scheduleRefreshView();
				break;
			}
			case common::EDIT_CONFIG:
			{
				backTrx = common::UNDEFINED;

				// vfiafc::EditConfigParam editConfig;
				// editConfig.execute();

				vfiafc::EditConfigParamList editConfiglist;
				editConfiglist.execute();
				// BViewController::scheduleRefreshView();
				break;
			}

				// Alhassan_271119
			case common::EDIT_TERMID_MENU:
			{
				backTrx = common::UNDEFINED;
				std::string sVal = "", PWD = "";
				bool ret = false;
				if (AppComponents::getInstance()->getConfig()->get(
						config::CONFIG_TERMINAL_MANAGE_PWD, PWD))
				{
					std::string trxPassword = utility::util::getPassword();
					if (trxPassword == PWD)
					{

						AppComponents::getInstance()->getConfig()->get(
							config::CONFIG_ACQUIRER_TERMINAL_ID, sVal);
						generic::TextInputViewController config;
						config.setHeader("EDIT TERMINAL ID");
						config.setInputType(presentation::INPUT_NUMBERS);
						config.setData(sVal);
						config.execute();
						if (config.getReturnType() == VC_EVT_RET_YES)
						{
							AppComponents::getInstance()->getConfig()->set(
								config::CONFIG_ACQUIRER_TERMINAL_ID,
								config.getData());
						}
					}
					else
					{
						generic::AlertMessageViewController::displayError(
							"EIDT", "Invalid Password");
					}
				}

				break;
			}

				// Alhassan_271119
			case common::EDIT_APPNAME_MENU:
			{
				backTrx = common::UNDEFINED;

				std::string sVal = "", PWD = "";
				bool ret = false;
				if (AppComponents::getInstance()->getConfig()->get(
						config::CONFIG_TERMINAL_MANAGE_PWD, PWD))
				{
					std::string trxPassword = utility::util::getPassword();
					if (trxPassword == PWD)
					{
						AppComponents::getInstance()->getConfig()->get(
							config::CONFIG_ACQUIRER_APP_NAME, sVal);
						generic::TextInputViewController config;
						config.setHeader("EDIT APPLICATION NAME");
						config.setInputType(presentation::INPUT_ALL);
						config.setData(sVal);
						config.execute();
						if (config.getReturnType() == VC_EVT_RET_YES)
						{
							AppComponents::getInstance()->getConfig()->set(
								config::CONFIG_ACQUIRER_APP_NAME,
								config.getData());
						}
					}
					else
					{
						generic::AlertMessageViewController::displayError(
							"EIDT", "Invalid Password");
					}
				}
				break;
			}
			case common::CLEAR_REVERSAL:
			{
				backTrx = common::UNDEFINED;

				std::string sVal = "", PWD = "";
				bool ret = false;
				if (AppComponents::getInstance()->getConfig()->get(
						config::CONFIG_TERMINAL_MANAGE_PWD, PWD))
				{
					std::string trxPassword = utility::util::getPassword();
					if (trxPassword == PWD)
					{
						IAcquirer *acquirer = NULL;
						acquirer =
							AppComponents::getInstance()->getCIBAcquirer();
						if (acquirer == NULL)
							generic::AlertMessageViewController::displayError(
								"Clear Reversal", "Failed to get Acquirer");
						else
						{
							//	generic::AlertMessageViewController::displayNotification("Clear Reversal", "Acquirer");
							int result = -1;
							generic::StatusVC::displayWaitingStatus(
								"Clearing Reversal", tr(UI_STR_PLEASE_WAIT),
								tr(UI_STR_PROCESSING_MESSAGE));
							result = acquirer->ClearReversal();
							if (result == CLEAR_REVERSAL_ERROR)
								generic::AlertMessageViewController::displayNotification(
									"Clear Reversal",
									"There are no reversal");
							else if (result == SUCCESS)
								generic::AlertMessageViewController::displayNotification(
									"Clear Reversal",
									"Reversal Cleared Successfully");
							else
								generic::AlertMessageViewController::displayError(
									"Clear Reversal",
									"Failed to Clear Reversal");
						}
					}
					else
					{
						generic::AlertMessageViewController::displayError(
							"Clear Reversal", "Invalid Password");
					}
				}
				BViewController::scheduleRefreshView();
				break;
			}
			case common::CLEAR_BATCH:
			{
				backTrx = common::UNDEFINED;
				std::string sVal = "", PWD = "";
				bool ret = false;
				if (AppComponents::getInstance()->getConfig()->get(
						config::CONFIG_TERMINAL_MANAGE_PWD, PWD))
				{
					std::string trxPassword = utility::util::getPassword();
					if (trxPassword == PWD)
					{
						ClearBatchFlow Flow;
						Flow.execute();
					}
					else
					{
						generic::AlertMessageViewController::displayError(
							"Clear Batch", "Invalid Password");
					}
				}
				BViewController::scheduleRefreshView();
				break;
			}

			case common::TMS_SWITCH_ADK:
			{
				backTrx = common::UNDEFINED;
				std::string sVal = "", PWD = "";
				bool ret = false;
				if (AppComponents::getInstance()->getConfig()->get(
						config::CONFIG_TERMINAL_MANAGE_PWD, PWD))
				{
					std::string trxPassword = utility::util::getPassword();
					if (trxPassword == PWD)
					{
						TMSDownloadFlow Flow;
						Flow.SwitchtoVeriCenterADK();
					}
					else
					{
						generic::AlertMessageViewController::displayError(
							"Switch Vericenter", "Invalid Password");
					}
				}
				BViewController::scheduleRefreshView();
				break;
			}

			case common::TMS_SWITCH_VERICENTER:
			{
				backTrx = common::UNDEFINED;
				std::string sVal = "", PWD = "";
				bool ret = false;
				if (AppComponents::getInstance()->getConfig()->get(
						config::CONFIG_TERMINAL_MANAGE_PWD, PWD))
				{
					std::string trxPassword = utility::util::getPassword();
					if (trxPassword == PWD)
					{
						TMSDownloadFlow Flow;
						Flow.SwitchtoVeriCenter();
					}
					else
					{
						generic::AlertMessageViewController::displayError(
							"Switch Vericenter", "Invalid Password");
					}
				}
				BViewController::scheduleRefreshView();
				break;
			}
			case common::DETAILED_REPORT:
			{
				backTrx = common::UNDEFINED;
				IAcquirer *acquirer =
					AppComponents::getInstance()->getCIBAcquirer();
				acquirer->FetchReport(common::DETAILED_REPORT);

				BViewController::scheduleRefreshView();
				break;
			}
			case common::SUMMRY_REPORT:
			{
				backTrx = common::UNDEFINED;
				IAcquirer *acquirer =
					AppComponents::getInstance()->getCIBAcquirer();
				acquirer->FetchReport(common::SUMMRY_REPORT);

				BViewController::scheduleRefreshView();
				break;
			}
			case common::BATCH_HISTORY:
			{
				backTrx = common::UNDEFINED;
				std::string batchHistoryLoc =
					utility::util::getBatchHistoryLocation();
				if (access(
						/*"/mnt/flash/logs/share/BatchHistory.png"*/ batchHistoryLoc.c_str(),
						F_OK) == -1)
				{
					DBGF_TRACE("Failed to copy Batch History");
					generic::AlertMessageViewController::displayError(
						"Batch History", "No Batch History");
				}
				else
				{
					// generic::scrollableImageController rv("/mnt/flash/logs/share/BatchHistory.png","BatchHistory");
					// rv.execute();

					PrinterViewController vc;
					vc.PrintPNGReceipt(
						/*"/mnt/flash/logs/share/BatchHistory.png"*/ batchHistoryLoc.c_str(),
						"BatchHistory.html");
				}
				BViewController::scheduleRefreshView();
				break;
			}
			case common::PRINT_DUPLICATE:
			{
				backTrx = common::UNDEFINED;
				DuplicateFlow Flow;
				Flow.execute();

				BViewController::scheduleRefreshView();
				break;
			}
			//--EMAD--070722--
			case common::PRINT_LAST_TRX:
			{
				backTrx = common::UNDEFINED;
				LastTrxFlow Flow;
				Flow.execute();

				BViewController::scheduleRefreshView();
				break;
			}
			case common::RKI:
			{
				backTrx = common::UNDEFINED;

				WorkingKeyFlow Flow;
				Flow.execute();
				/*generic::StatusVC::displayWaitingStatus("Working Key",tr(UI_STR_PLEASE_WAIT),tr(UI_STR_PROCESSING_MESSAGE));

				 int workingKeyResult =-1;
				 workingKeyResult = CheckWorkingKey();
				 if(workingKeyResult ==  SUCCESS)
				 generic::AlertMessageViewController::displayNotification("Working Key", "Success To Download Working Key");
				 else
				 generic::AlertMessageViewController::displayError("Working Key", "Failed To Download Working Key");
				 */
				BViewController::scheduleRefreshView();
				break;
			}
			//--EMAD--241022--
			case common::MPGS_RETRIEVE:
			{
				backTrx = common::UNDEFINED;

				MPGSRetrieveFlow Flow;
				Flow.execute();
				BViewController::scheduleRefreshView();
				break;
			}
			//--EMAD--240222--
			case common::KEY_MANAGER:
			{
				backTrx = common::UNDEFINED;

				KeyManagerFlow Flow;
				Flow.execute();
				BViewController::scheduleRefreshView();
				break;
			}
			case common::EDIT_DATETIME:
			{
				backTrx = common::UNDEFINED;

				vdefc::ScrollListView *view =
					dynamic_cast<vdefc::ScrollListView *>(getActiveView());
				view->cleanButtonsList();

				view->addButton(
					generic::Button("Edit Date", common::EDIT_DATE));
				view->addButton(
					generic::Button("Edit Time", common::EDIT_TIME));

				/*					view->addButton(
				 generic::Button("Edit Year", common::EDIT_YEAR));
				 view->addButton(
				 generic::Button("Edit Month", common::EDIT_MONTH));
				 view->addButton(generic::Button("Edit Day", common::EDIT_DAY));
				 view->addButton(
				 generic::Button("Edit Hour", common::EDIT_HOUR));
				 view->addButton(
				 generic::Button("Edit Minute", common::EDIT_MINUTE));*/

				BViewController::scheduleRefreshView();

				break;
			}
			case common::EDIT_DATE:
			{
				backTrx = common::UNDEFINED;

				generic::TextInputViewController l_DateInputView;
				l_DateInputView.setTitle("Edit Date");
				l_DateInputView.setHeader("Terminal Date");
				// l_DateInputView.setMessage("Enter Date");
				l_DateInputView.setInputType(presentation::INPUT_NUMBERS);
				l_DateInputView.setInputMaxlength(10);
				l_DateInputView.setInputMinlength(10);
				l_DateInputView.setInputFormat("NNNN/NN/NN");
				l_DateInputView.setInputMaxVal("2099/12/31");
				l_DateInputView.setInputMinVal("2000/01/01");
				char currDateTime[15]; // yyyymmddhhmmss
				vfisysinfo::sysGetPropertyString(vfisysinfo::SYS_PROP_RTC,
												 currDateTime, sizeof(currDateTime));
				currDateTime[14] = 0;

				std::string datefmt = std::string(currDateTime);

				l_DateInputView.setData(
					datefmt.substr(0, 4) + "/" + datefmt.substr(4, 2) + "/" + datefmt.substr(6, 2));

				l_DateInputView.execute();
				if ((l_DateInputView.getReturnType() == VC_EVT_RET_YES) && (l_DateInputView.getData().length() == 8))
				{
					std::string lDate;
					lDate = l_DateInputView.getData();
					if (utility::util::ValidateDate(lDate) == true)
					{
						memcpy(currDateTime, (char *)lDate.c_str(), 8);
						vfisysinfo::sysSetPropertyString(
							vfisysinfo::SYS_PROP_RTC, currDateTime);
						vfisysinfo::sysRefreshStatusBar(1);
						generic::AlertMessageViewController::displayNotification(
							"Date", "Date has been updated");
					}
					else
					{
						generic::AlertMessageViewController::displayError(
							"Error", "Invalid Date");
					}
				}

				BViewController::scheduleRefreshView();
				break;
			}
			case common::EDIT_MONTH:
			{
				backTrx = common::UNDEFINED;
				std::string dateTime = "";
				char date[20];
				memset(date, 0, sizeof(date));
				char month[3];
				memset(month, 0, sizeof(month));
				vfisysinfo::sysGetPropertyString(vfisysinfo::SYS_PROP_RTC, date,
												 sizeof(date));
				memcpy(month, date + 4, 2);

				dateTime = getDateTime(std::string(month), "Month");

				if ((dateTime.size() != 2 || std::stoi(dateTime) <= 0) && dateTime == "")
				{
					generic::AlertMessageViewController::displayError(
						"Date Time", "Invalid Month");
				}
				else
				{

					memcpy(date + 4, dateTime.c_str(), 2);
					vfisysinfo::sysSetPropertyString(vfisysinfo::SYS_PROP_RTC,
													 date);
				}

				BViewController::scheduleRefreshView();
				break;
			}
			case common::EDIT_DAY:
			{
				backTrx = common::UNDEFINED;
				std::string dateTime = "";
				char date[20];
				memset(date, 0, sizeof(date));
				char day[3];
				memset(day, 0, sizeof(day));
				vfisysinfo::sysGetPropertyString(vfisysinfo::SYS_PROP_RTC, date,
												 sizeof(date));
				memcpy(day, date + 6, 2);
				dateTime = getDateTime(std::string(day), "Day");
				if ((dateTime.size() != 2 || std::stoi(dateTime) <= 0) && dateTime == "")
				{
					generic::AlertMessageViewController::displayError(
						"Date Time", "Invalid Day");
				}
				else
				{

					memcpy(date + 6, dateTime.c_str(), 2);
					vfisysinfo::sysSetPropertyString(vfisysinfo::SYS_PROP_RTC,
													 date);
				}

				BViewController::scheduleRefreshView();
				break;
			}
			case common::EDIT_TIME:
			{
				backTrx = common::UNDEFINED;

				generic::TextInputViewController l_TimeInputView;
				l_TimeInputView.setTitle("Edit Time");
				l_TimeInputView.setHeader("Terminal Time");
				// l_TimeInputView.setMessage("Enter Date");
				l_TimeInputView.setInputType(presentation::INPUT_NUMBERS);
				l_TimeInputView.setInputMaxlength(8);
				l_TimeInputView.setInputMinlength(8);
				l_TimeInputView.setInputFormat("NN:NN:NN");
				l_TimeInputView.setInputMaxVal("24:59:59");
				l_TimeInputView.setInputMinVal("01:00:00");

				char currDateTime[15]; // yyyymmddhhmmss
				vfisysinfo::sysGetPropertyString(vfisysinfo::SYS_PROP_RTC,
												 currDateTime, sizeof(currDateTime));
				currDateTime[14] = 0;

				std::string timefmt = std::string(currDateTime);

				l_TimeInputView.setData(
					timefmt.substr(8, 2) + ":" + timefmt.substr(10, 2) + ":" + timefmt.substr(12, 2));

				l_TimeInputView.execute();
				if ((l_TimeInputView.getReturnType() == VC_EVT_RET_YES) && (l_TimeInputView.getData().length() == 6))
				{
					std::string lTime;
					lTime = l_TimeInputView.getData();
					if (utility::util::ValidateTime(lTime) == true)
					{
						memcpy(currDateTime + 8, (char *)lTime.c_str(), 6);
						vfisysinfo::sysSetPropertyString(
							vfisysinfo::SYS_PROP_RTC, currDateTime);
						vfisysinfo::sysRefreshStatusBar(1);
						generic::AlertMessageViewController::displayNotification(
							"Time", "Time has been updated");
					}
					else
					{
						generic::AlertMessageViewController::displayError(
							"Error", "Invalid Time");
					}
				}

				BViewController::scheduleRefreshView();
				break;
			}
			case common::EDIT_MINUTE:
			{
				backTrx = common::UNDEFINED;
				std::string dateTime = "";
				char date[20];
				memset(date, 0, sizeof(date));
				char minute[3];
				memset(minute, 0, sizeof(minute));
				vfisysinfo::sysGetPropertyString(vfisysinfo::SYS_PROP_RTC, date,
												 sizeof(date));
				memcpy(minute, date + 10, 2);
				dateTime = getDateTime(std::string(minute), "Minute");
				if ((dateTime.size() != 2 || std::stoi(dateTime) <= 0) && dateTime == "")
				{
					generic::AlertMessageViewController::displayError(
						"Date Time", "Invalid Minute");
				}
				else
				{

					memcpy(date + 10, dateTime.c_str(), 2);
					vfisysinfo::sysSetPropertyString(vfisysinfo::SYS_PROP_RTC,
													 date);
				}

				BViewController::scheduleRefreshView();
				break;
			}
			case common::SELECTAPP:
			{
				vfiafc::AppStrct lApp;

				// ask user to select application
				vfiafc::AppSelectionList lAppSelectionList;
				lAppSelectionList.execute();
				if (!lAppSelectionList.getSelectedApp().DispName.empty())
				{
					lApp = lAppSelectionList.getSelectedApp();
					getApplication()->switchApplication(lApp.BaseDir);

					//					std::string wkey = "";
					//					AppComponents::getInstance()->getConfig()->get(
					//							config::CONFIG_ACQUIRER_WORKING_KEY, wkey);
					//					if (wkey == "" || wkey == "NA") {
					WorkingKeyFlow Flow(false);
					Flow.execute();
					//	}

					std::string softwareVersion = "";
					AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_SW_VER, softwareVersion);
					SettlementFlow SettlFlow(0);
					int totalapproved = 0;
					SettlFlow.GetApprovedCount(totalapproved);
					if (softwareVersion != SOFTWARE_VERSION)
					{
						if (totalapproved == 0)
						{ // no batch, update configuration
							journal::VFIJournal *ljournal = (journal::VFIJournal *)AppComponents::getInstance()->getJournal();
							ljournal->DeleteJournal();
							TMSDownloadFlow flow;
							flow.Execute_PartialDld();
						}
						else
						{ // do settlement then update TMS
							SettlFlow.execute();
						}
					}
					else if (utility::util::CheckSettelmentStatus(0))
					{
						SettlFlow.execute();
					}
					//					if (utility::util::CheckSettelmentStatus(0)) {
					//						SettlementFlow SettlFlow(0);
					//						SettlFlow.execute();
					//					}
				}

				BViewController::scheduleRefreshView();
				break;
			}
				// Seif --050426--
			case common::SWITCH_SIM:
			{
				int selectedSIM = -1;
				std::string profile = "";
				int result = -1;

				profile = AppComponents::getInstance()->getNetworkProfile()->ApplyCurrentProfile();
				com_ErrorCodes com_errno;

				result = com_GetDevicePropertyInt(COM_PROP_SELECT_SIM_SLOT, &selectedSIM,
												  &com_errno);
				DBGF_TRACE("Current SIM %d, %d", selectedSIM, com_errno);

				if (!AppComponents::getInstance()->getNetworkProfile()->SwitchSIM(
						profile, selectedSIM))
				{
					DBGF_TRACE("Failed to Switch");
					generic::AlertMessageViewController::displayError("Switch SIM", "Error Switching SIM");
				}
				else
					generic::AlertMessageViewController::displayNotification("Switch SIM", "SIM SWITCHED");

				break;
			}

			case common::SELECT_TECH:
			{
				backTrx = common::UNDEFINED;
				vdefc::ScrollListView *view =
					dynamic_cast<vdefc::ScrollListView *>(getActiveView());
				view->cleanButtonsList();

				view->addButton(
					generic::Button("Automatic", common::TECK_AUTO));
				view->addButton(generic::Button("2G", common::TECK_2G));
				view->addButton(generic::Button("3G", common::TECK_3G));
				// view->addButton(generic::Button("4G",common::TECK_4G));
				BViewController::scheduleRefreshView();
				break;
			}
			case common::TECK_AUTO:
			{
				backTrx = common::UNDEFINED;

				utility::util::setComTech(0);
				BViewController::scheduleRefreshView();
				break;
			}
			case common::TECK_2G:
			{
				backTrx = common::UNDEFINED;

				utility::util::setComTech(2);
				BViewController::scheduleRefreshView();
				break;
			}
			case common::TECK_3G:
			{
				backTrx = common::UNDEFINED;

				utility::util::setComTech(3);
				BViewController::scheduleRefreshView();
				break;
			}
			case common::TECK_4G:
			{
				backTrx = common::UNDEFINED;

				utility::util::setComTech(4);
				BViewController::scheduleRefreshView();
				break;
			}
			case common::CASHIER_MENU:
			{
				backTrx = common::UNDEFINED;
				vdefc::ScrollListView *view =
					dynamic_cast<vdefc::ScrollListView *>(getActiveView());
				view->cleanButtonsList();

				view->setTitle("Cashier Menu");
				view->addButton(
					generic::Button("Status", common::CASHIER_STATUS));
				view->addButton(
					generic::Button("Start", common::CASHIER_START));
				view->addButton(generic::Button("End", common::CASHIER_STOP));

				BViewController::scheduleRefreshView();
				break;
			}
			case common::CASHIER_STATUS:
			{
				netutils::SerialComm *serCom =
					netutils::SerialComm::GetInstance();
				// setWaitEventTimeout(60 * 1000);
				if (serCom->isConnected())
					generic::AlertMessageViewController::displayNotification(
						"Cashier", "Connected");
				else
					generic::AlertMessageViewController::displayError("Cashier",
																	  "Not Connected");
			}
			break;
			case common::CASHIER_START:
			{
				netutils::SerialComm *serCom =
					netutils::SerialComm::GetInstance();
				if (serCom->Connect() == 0)
				{
					generic::AlertMessageViewController::displayNotification(
						"Cashier", "Started Successfully..");
					// setWaitEventTimeout(60 * 1000);
				}
				else
					generic::AlertMessageViewController::displayError("Cashier",
																	  "Failed To Start!");
			}
			break;
			case common::CASHIER_STOP:
			{

				netutils::SerialComm *serCom =
					netutils::SerialComm::GetInstance();
				if (serCom->Close() == 0)
				{
					generic::AlertMessageViewController::displayNotification(
						"Cashier", "Stopped Successfully..");
					setWaitEventTimeout(-1);
				}
				else
					generic::AlertMessageViewController::displayError("Cashier",
																	  "Failed to Stop!");
			}
			break;

			} // switch
		} // if
		else
		{

			if (retcode == VC_EVT_RET_NEXT_PAGE_BUTTON)
			{
				DBGF_TRACE("VC_EVT_RET_NEXT_PAGE_BUTTON");
				vdefc::ScrollListView *view =
					dynamic_cast<vdefc::ScrollListView *>(getActiveView());
				view->switchToNextPage();
			}
			else if (retcode == VC_EVT_RET_PREV_PAGE_BUTTON)
			{
				DBGF_TRACE("VC_EVT_RET_PREV_PAGE_BUTTON");
				vdefc::ScrollListView *view =
					dynamic_cast<vdefc::ScrollListView *>(getActiveView());
				view->switchToPrevPage();
			}
		}

	} // if m_MainMenuView

	setActiveViewByName(MainMenuId);
	scheduleRefreshView();
	return ContinueExecution;
}

int MainMenuVC::CheckWorkingKey()
{
	IAcquirer *acquirer = AppComponents::getInstance()->getCIBAcquirer();
	journal::IJournal *journal = AppComponents::getInstance()->getJournal();

	DBGF_TRACE("Check acquirer");
	if (acquirer == NULL)
	{
		DBGF_TRACE("Acquirer is not setup");
		return -1;
	}

	/*if(STATE_KEY_EXCHANGE_REQUIRED != acquirer->GetWorkingKeyState())
	 return SUCCESS;*/

	// Connect and process payment.
	// TODO: Handle errors properly
	transaction::GenericDataContainer m_pTxnDC; // = new transaction::GenericDataContainer();
	AppComponents::getInstance()->getNetworkProfile()->ApplyCurrentProfile();
	/*int result = acquirer->ConnectAsync(*m_pTxnDC);

	 result = acquirer->ConnectWait(*m_pTxnDC);
	 DBGF_TRACE("ConnectWait %d", result);


	 if (result != common::commSuccess) {
	 delete m_pTxnDC;
	 return HOST_COMM_CONNECT_ERROR;
	 }*/

	DBGF_TRACE("Try to connect");
	int result = acquirer->ConnectAsyncWait(m_pTxnDC);

	if (result != common::commSuccess)
	{
		// Conn TEST //generic::AlertMessageViewController::displayError("Connection","Can't Open Socket");
		//	extendedError = -1;
		return HOST_COMM_CONNECT_ERROR;
	}

	m_pTxnDC.SetDataInt(TAG_TXN_TRN_STATUS, common::INITIAL);

	// checking working key
	result = acquirer->ProcessRKI(m_pTxnDC);

	acquirer->Disconnect();

	// delete m_pTxnDC;
	return result;
}

std::string MainMenuVC::getDateTime(std::string value, std::string header)
{
	generic::TextInputViewController config;
	// config.setInputType(presentation::INPUT_NUMBERS);
	config.setHeader(header);
	// config.setData(value);
	config.execute();
	if (config.getReturnType() == VC_EVT_RET_YES)
	{
		return config.getData();
	}
	return "";
}
