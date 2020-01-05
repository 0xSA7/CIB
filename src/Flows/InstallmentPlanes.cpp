/*
 * InstallmentPlanes.cpp
 *
 *  Created on: 21 Dec 2019
 *      Author: Eid
 */



#include <log/liblog.h>
#include "InstallmentPlanes.h"
#include "Framework\AppComponents\Acquirer\CIBAcquirer\AcquirerError.h"
#include "Framework/Core/Shared/Common.h"
#include "Framework\Core\Utilities\util.h"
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
#include "Flows\TMSDownload.h"
#include "Framework\Presentation\Controllers\StatusVC.h"
#include "Framework\Core\Utilities\util.h"
#include <sysinfo/sysinfo.h>
#include <unistd.h>
#include "Framework/Core/Utilities/string_utils.h"
#include "Framework\AppComponents\FinancialTransactions\PasswordsReport.h"
extern "C"
{
#include <svc.h>
};

#include "Framework/Core/TMS/DBParams.h"

#define MAX_INSTALLMENT 20
using namespace RefPayApp;
using namespace utility::util;
InstallmentPlanes::InstallmentPlanes() :BViewController(view_controller::vcInstallment),InstallmentId("InstallmentMenu")
{
	vdefc::ScrollListView *listView = new vdefc::ScrollListView(InstallmentId);
	m_InstallmentView = dynamic_cast<BaseView *>(listView);

	listView->setTitle("Installment");
	listView->setHeader("Select Item");
	listView->setCancelRetcode(VC_EVT_RET_CANCEL);

	listView->setHtmlVariables(generic::ButtonsViewNS::nextPageButtonRetcodeId, VC_EVT_RET_NEXT_PAGE_BUTTON);
	listView->setHtmlVariables(generic::ButtonsViewNS::prevPageButtonRetcodeId, VC_EVT_RET_PREV_PAGE_BUTTON);

	mSeclectedPlan =-1;
	addView(listView);
	setActiveViewByName(m_InstallmentView->getID());

}
InstallmentPlanes::~InstallmentPlanes(){
}

void InstallmentPlanes::init(){
	vdefc::ScrollListView *view = dynamic_cast<vdefc::ScrollListView *>(getActiveView());
	view->cleanButtonsList();


	for (int i = 1;i<MAX_INSTALLMENT;i++){
		std::string data="";
		if(AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_INS+std::to_string(i),data) && data!= "NA" && data.length()>0){
			std::vector<std::string> tokens;
			DBParams().tokenize(data,',',tokens);
			InstallmentData tempInsData;
			tempInsData.name = tokens[0];
			tempInsData.fees = tokens[1];
			tempInsData.plan = tokens[2];
			tempInsData.beneficiry = tokens[3];
			insData.push_back(tempInsData);
			data.clear();
		}else{
			break;
		}
	}
	for(int i=0;i <insData.size();i++ ){
		view->addButton(generic::Button(insData[i].name, i));
	}

	BViewController::scheduleRefreshView();
}

int InstallmentPlanes::handleUIEvent(int retcode)
{

	DBGF_TRACE("InstallmentPlanes %d", retcode);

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

	if(activeView == m_InstallmentView)
	{
		if(retcode >= 0 && retcode < VC_EVT_RET_VALUE){
			mSeclectedPlan = retcode;

			return TerminateExecution;
		}//if
		else{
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
	}//if m_InstallmentView
	setActiveViewByName(m_InstallmentView->getID());
	scheduleRefreshView();
	return ContinueExecution;
}

int InstallmentPlanes::getSelectedPlan(){
	return mSeclectedPlan;
}
