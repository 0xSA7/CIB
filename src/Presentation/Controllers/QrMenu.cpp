/*
 * QrMenu.cpp
 *
 *  Created on: 14 Dec 2020
 *      Author: Emad
 */



#include <log/liblog.h>
#include <sysinfo/sysbar.h>
#include <sysinfo/sysinfo.h>

#include "QrMenu.h"
#include "Framework\Presentation\Controllers\scrollableImageController.h"
//#include "Framework\Presentation\Controllers\TransactionNoEntryViewController.h"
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

#include "Framework\Presentation\Controllers\StatusVC.h"
#include "Framework\Core\Utilities\util.h"
#include <sysinfo/sysinfo.h>
#include <unistd.h>
#include "Framework/Core/Utilities/string_utils.h"
#include "Flows\UPGGenerateQRFlow.h"
#include "Flows\UPGRefundFlow.h"
#include "Flows\UPGInquiryFlow.h"
#include "Flows\UPGDetails.h"
#include "Flows\UPGFilterTRXFlow.h"
/*extern "C"
{
#include "Framework\Core\CARD\d3des.h"
}*/
//#include "CommSetting.h"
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
QrMenu:: QrMenu() :BViewController(view_controller::vcQrMenu),QrMenuId("Qr Payments")
{
	vdefc::ScrollListView *listView = new vdefc::ScrollListView(QrMenuId);
	m_QrMenuView = dynamic_cast<BaseView *>(listView);
	std::string val ="";
	int timeout=3000;
	AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_IDLE_TIMEOUT), val);
	if(val != "")
		timeout = std::stoi(val)*1000;
	listView->SetTimeoutInMillisecs(timeout);

	  std::string MenuTitle ="";

	  AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_UPGMENU), MenuTitle);

	listView->setTitle(MenuTitle);
	listView->setHeader("Select Item");
	listView->setCancelRetcode(VC_EVT_RET_CANCEL);

	listView->setHtmlVariables(generic::ButtonsViewNS::nextPageButtonRetcodeId, VC_EVT_RET_NEXT_PAGE_BUTTON);
	listView->setHtmlVariables(generic::ButtonsViewNS::prevPageButtonRetcodeId, VC_EVT_RET_PREV_PAGE_BUTTON);

	addView(listView);
	setActiveViewByName(m_QrMenuView->getID());
}
QrMenu::~QrMenu()
{

}

void QrMenu::init()
{

	vdefc::ScrollListView *view = dynamic_cast<vdefc::ScrollListView *>(getActiveView());
	view->cleanButtonsList();
	view->addButton(generic::Button("Sale by QR",common::UPG_GEN_QR));
	view->addButton(generic::Button("Request to Pay",common::UPG_R2PAY));
	view->addButton(generic::Button("Refund",common::UPG_REFUND));
	view->addButton(generic::Button("Last Trx Inquiry",common::UPG_LAST_TRX_INQ));
	view->addButton(generic::Button("Search for TRX",common::UPG_CHCKPAYMENT));
	view->addButton(generic::Button("Get Last 10 TRXs",common::UPG_FILTER_TRX));
	view->addButton(generic::Button("Print Detailed Report",common::UPG_DETAILS));
	view->addButton(generic::Button("Print Summary Report",common::UPG_SUMMARY));


	BViewController::scheduleRefreshView();
}

int QrMenu::handleUIEvent(int retcode)
{

	DBGF_TRACE("QrMenu %d", retcode);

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

	if(activeView == m_QrMenuView)
	{
		if(retcode >= 0 && retcode < VC_EVT_RET_VALUE)
		{

			switch(retcode)
			{


			case common::UPG_GEN_QR:
			{

				UPG_GenerateQR_Flow lUPG_GenerateQR_Flow;
				lUPG_GenerateQR_Flow.execute();

				BViewController::scheduleRefreshView();
				break;
			}
			case common::UPG_R2PAY:
			{

				UPG_GenerateQR_Flow lUPG_GenerateQR_Flow(true);
				lUPG_GenerateQR_Flow.execute();

				BViewController::scheduleRefreshView();
				break;
			}

			case common::UPG_CHCKPAYMENT:{
				UPGInquiryFlow lUPGInquiryFlow;
				lUPGInquiryFlow.execute();
				BViewController::scheduleRefreshView();
								break;
			}
			case common::UPG_REFUND:{
				UPGRefundFlow lUPGRefundFlow;
				lUPGRefundFlow.execute();
				BViewController::scheduleRefreshView();
				break;
			}

			case common::UPG_LAST_TRX_INQ:{
			   UPGInquiryFlow lUPGInquiryFlow(true);
			   lUPGInquiryFlow.execute();
			   BViewController::scheduleRefreshView();
			   break;
			}
			case common::UPG_DETAILS:{
				UPGDetails lUPGDetailsFlow;
				lUPGDetailsFlow.execute();
				BViewController::scheduleRefreshView();
				break;
			}
			case common::UPG_SUMMARY:{
				IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
				acquirer->FetchUPGReport(common::SUMMRY_REPORT);
				BViewController::scheduleRefreshView();
								break;
			}
			case common::UPG_FILTER_TRX:{
				UPGFilterTRXFlow lUPGFilterTRXFlow;

				lUPGFilterTRXFlow.execute();
				BViewController::scheduleRefreshView();
				 break;
			}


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

	}//if m_QrMenuView

	setActiveViewByName(QrMenuId);
	scheduleRefreshView();
	return ContinueExecution;
}
