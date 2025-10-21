/*
 * IPNMenu.cpp
 *
 *  Created on: 3 Jul 2024
 *      Author: MKK
 */

#include <log/liblog.h>
#include <sysinfo/sysbar.h>
#include <sysinfo/sysinfo.h>

#include "IPNMenu.h"
#include "QrMenu.h"
#include "Framework\Presentation\Controllers\scrollableImageController.h"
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
#include "Flows/IPNSaleFlow.h"
#include "Flows/IPNRefundFlow.h"
#include "Flows/IPNDuplicateFlow.h"


#include "EditConfig.h"
#include "EditConfigParam.h"
extern "C"
{
#include <svc.h>

};
#include "Framework/AppComponents/Cashier/Cashier.h"
//using namespace RefPayApp;
using namespace utility::util;
IPNMenu::IPNMenu() :BViewController(view_controller::vcIPNMenu),IPNMenuId("Qr Payments")
{
	vdefc::ScrollListView *listView = new vdefc::ScrollListView(IPNMenuId);
	m_IPNMenuView = dynamic_cast<BaseView *>(listView);
	std::string val ="";
	int timeout=3000;
	AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_IDLE_TIMEOUT), val);
	if(val != "")
		timeout = std::stoi(val)*1000;
	listView->SetTimeoutInMillisecs(timeout);

	listView->setTitle("Instapay Menu");
	listView->setHeader("Select Item");
	listView->setCancelRetcode(VC_EVT_RET_CANCEL);

	listView->setHtmlVariables(generic::ButtonsViewNS::nextPageButtonRetcodeId, VC_EVT_RET_NEXT_PAGE_BUTTON);
	listView->setHtmlVariables(generic::ButtonsViewNS::prevPageButtonRetcodeId, VC_EVT_RET_PREV_PAGE_BUTTON);

	addView(listView);
	setActiveViewByName(m_IPNMenuView->getID());
}

void IPNMenu::init(){

	vdefc::ScrollListView *view = dynamic_cast<vdefc::ScrollListView *>(getActiveView());
	view->cleanButtonsList();
	view->addButton(generic::Button("Sale",common::IPN_GENERATEPAYORDER));
	view->addButton(generic::Button("Refund",common::IPN_REFUND));
	view->addButton(generic::Button("Print Detailed Report",common::IPN_DETAILS));
	view->addButton(generic::Button("Print Summary Report",common::IPN_SUMMARY));
	view->addButton(generic::Button("Print Duplicate",common::IPN_DUPLICATE));



	BViewController::scheduleRefreshView();
}

int IPNMenu::handleUIEvent(int retcode){

	DBGF_TRACE("IPNMenu %d", retcode);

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

	if(activeView == m_IPNMenuView)
	{
		if(retcode >= 0 && retcode < VC_EVT_RET_VALUE)
		{
			switch(retcode)
			{
			case common::IPN_GENERATEPAYORDER:
			{
				RefPayApp::IPNSaleFlow lIPNSaleFlow;
				lIPNSaleFlow.execute();
				BViewController::scheduleRefreshView();
				break;
			}
			case common::IPN_REFUND:{
				RefPayApp::IPNRefundFlow lIPNRefundFlow;
				lIPNRefundFlow.execute();
				BViewController::scheduleRefreshView();
				break;
			}
			case common::IPN_DETAILS:{
				IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
				acquirer->FetchIPNReport(common::DETAILED_REPORT);
				BViewController::scheduleRefreshView();
				break;
			}
			case common::IPN_SUMMARY:{
				IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
				acquirer->FetchIPNReport(common::SUMMRY_REPORT);
				BViewController::scheduleRefreshView();
				break;
			}
			case common::IPN_DUPLICATE:{
				RefPayApp::IPNDuplicateFlow Flow;
				Flow.execute();
				BViewController::scheduleRefreshView();
				break;
			}

			}//switch
		}//if
		else {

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
	}//if m_IPNMenuView

	setActiveViewByName(IPNMenuId);
	scheduleRefreshView();
	return ContinueExecution;
}
