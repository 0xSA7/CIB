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
#include <stdlib.h>
#include <log/liblog.h>
#include <html/gui.h>
#include <html/gui_error.h>
#include "Framework\Presentation\Views\IdleView.h"
#include "Framework\AppComponents\AppComponents.h"
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Presentation\Controllers\AlertYesNoViewController.h"
#include "Framework\Presentation\Controllers\AboutViewController.h"
#include "Framework\Presentation\Controllers\OutOfBoxViewController.h"
#include "Framework\Presentation\Controllers\FlatMenuVC.h"
#include "Framework\Presentation\Controllers\CommsSettingsViewController.h"
#include "Framework/Presentation/Controllers/AlertMessageViewController.h"
#include "Framework\AppComponents\Config\iConfigProvider.h"
#include "Framework\AppComponents\Config\keys_config.h"
#include "Framework\Core\Shared\Common.h"
#include "Flows\PurchaseFlow.h"
#include "Flows\RefundFlow.h"
#include "OptionsViewContoller.h"
#include "Flows\LogonFlow.h"
#include "Flows\SettlementFlow.h"
#include "Flows\UploadAdviceFlow.h"
#include "Flows\ClearBatchFlow.h"
#include "Flows\SaleCompletionFlow.h"
#include "Flows\InstallmentFlow.h"
#include "Flows\MPGSPurchaseFlow.h"
#include "Flows\MPGSRefundFlow.h"
#include "Flows\MPGSInstallmentFlow.h"
#include "Flows\MPGSSaleCompletionFlow.h"
#include "Flows/IPNSaleFlow.h"


#include "RefPayAppApp.h"


namespace RefPayApp {
RefPayAppIdleViewController::RefPayAppIdleViewController() {
	;
}

RefPayAppIdleViewController::~RefPayAppIdleViewController() {
	;
}


int RefPayAppIdleViewController::handleUIEvent(int viewRetunValue) {

//	DBGF_TRACE("handleUIEvent: viewRetunValue %d", viewRetunValue);
	presentation::IdleView *view = dynamic_cast<presentation::IdleView *>(getActiveView());
	unsigned long long amount = 0;
	unsigned long long minAmount = 0;

	RefPayAppApp *pApp = dynamic_cast<RefPayAppApp *>(getApplication());
	//FlowFactory *pFlowFactory = pApp->getFlowFactory();

	/*
	 * NOTE: DO NOT return in the middle. We're doing resetScreenSaverTimer at the end. If you need
	 * to return before that, please make sure that you reset the screen saver timer before leaving.
	 */
	int ret = ContinueExecution;
	 if (viewRetunValue == vfigui::UI_ERR_WAIT_TIMEOUT) {
		if (view)
			view->clearData();
	}
	else if(viewRetunValue == IdleViewController::OK) {
		amount = IdleViewController::getAmount();

		std::string strConfigParam;

		strConfigParam.clear();
		if ((AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_MINAMT, strConfigParam)==true) )
		{
			minAmount = std::stoull(strConfigParam);
		}
		if (amount >= minAmount) {
			common::TransactionType type = IdleViewController::getTrxType();
			if(type == common::PURCHASE){
				if(utility::util::isTrxEnabled(common::PURCHASE)){
					PurchaseFlow purchaseFlow(false, true); // online, instapay allowed
					purchaseFlow.setBaseAmount(amount);
					purchaseFlow.execute();
				}
			}else if(type == common::PURCHASE_OFFLINE){
				bool bOffline = true;
				PurchaseFlow purchaseFlow(bOffline, false); // offline, instapay not allowed

				purchaseFlow.setBaseAmount(amount);
				purchaseFlow.execute();
			}
			else if(type == common::REFUND){
				RefundFlow refundFlow ;
				refundFlow.setBaseAmount(amount);
				refundFlow.execute();
			}
			else if(type == common::COMPLETION){
				SaleCompletionFlow saleCompletionFlow ;
				saleCompletionFlow.setBaseAmount(amount);
				saleCompletionFlow.execute();
			}
			else if(type == common::INSTALLMENT){
				InstallmentFlow installmentFlow ;
				installmentFlow.setBaseAmount(amount);
				installmentFlow.execute();
			}
			else if(type ==common::MPGS_PURCHASE)
			{
				MPGSPurchaseFlow MPGSPurchaseFlow;
				MPGSPurchaseFlow.setBaseAmount(amount);
				MPGSPurchaseFlow.execute();
			}
			else if (type == common::MPGS_REFUND)
			{
				MPGSRefundFlow MPGSRefundFlow;
				MPGSRefundFlow.setBaseAmount(amount);
				MPGSRefundFlow.execute();
			}
			else if(type == common::MPGS_INSTALMENT){
				MPGSInstallmentFlow mpgsinstallmentFlow ;
				mpgsinstallmentFlow.setBaseAmount(amount);
				mpgsinstallmentFlow.execute();
			}
			else if(type == common::MPGS_COMPLETION){
				MPGSSaleCompletionFlow mpgssaleCompletionFlow ;
				mpgssaleCompletionFlow.setBaseAmount(amount);
				mpgssaleCompletionFlow.execute();
			}


			return  TerminateExecution;
			//IdleViewController::BViewController::scheduleRefreshView();
		}
		else{
				common::Amount amt(strConfigParam);

				generic::AlertMessageViewController::displayError("Invalid Amount", "Amount must be greater than "+ amt.GetFormattedValue());
				return  TerminateExecution;
			}
		IdleViewController::BViewController::scheduleRefreshView();
	}
	else if(viewRetunValue ==IdleViewController::CANCEL){
			return  TerminateExecution;
	}
	/*else if(viewRetunValue == IdleViewController::SETTINGS) {
		BViewController::scheduleRefreshView();
	}
	else if(viewRetunValue == IdleViewController::TRANSACTION) {
		OptionsViewContoller vc;
		vc.execute();
		if (vc.getReturnType() == VC_EVT_RET_VALUE) {
			common::TransactionType type = vc.getTransactionType();
			switch(type) {
			case common::ABOUT: {
				AboutViewController aboutVC;
				aboutVC.execute();
				BViewController::scheduleRefreshView();
			}
			break;

			case common::RESET_TERMINAL: {

				generic::AlertYesNoViewController vc;
				vc.setTitle("Reset Terminal");
				vc.setHeader("Reset Terminal");
				vc.setMessage("All the Terminal info will be deleted. Do you wish to continue?");
				vc.execute();

				if(vc.getReturnType() == VC_EVT_RET_YES) {

					OutOfBoxViewController oob;
					oob.init();
					oob.ResetTerminal();
					oob.execute();
					BViewController::scheduleRefreshView();
				}

				else if(vc.getReturnType() == VC_EVT_RET_NO){
					BViewController::scheduleRefreshView();
				}
			}
			break;

			case common::COMMS_SETTINGS: {
				CommsSettingsViewController commsVC;
				commsVC.init();
				commsVC.execute();
				BViewController::scheduleRefreshView();
			}
			break;

			case common::REFUND: {

				//BaseFlow *refundFlow = pFlowFactory->getFlow(FLOW_REFUND);
				BaseFlow *refundFlow = new RefundFlow();
				refundFlow->execute();

				BViewController::scheduleRefreshView();
			}
			break;

			case common::LOGON:
			{
			    //BaseFlow *logonFlow = pFlowFactory->getFlow(FLOW_LOGON);
			    BaseFlow *logonFlow = new LogonFlow();
			    logonFlow->execute();
			    BViewController::scheduleRefreshView();
			}
			break;

			case common::UPLOAD_ADVICE: {

			    //BaseFlow *Flow = pFlowFactory->getFlow(FLOW_UPLOAD_ADVICE);
			    BaseFlow *Flow = new UploadAdviceFlow();
				if(Flow)
				{
					Flow->execute();
				}

				BViewController::scheduleRefreshView();
			}
			break;

			case common::MANUAL_SETTLEMENT: {

				//BaseFlow *Flow = pFlowFactory->getFlow(FLOW_SETTLEMENT);
				BaseFlow *Flow = new SettlementFlow();
				if(Flow)
				{
					Flow->execute();
				}

				BViewController::scheduleRefreshView();
			}
			break;

			case common::CLEAR_BATCH: {

			    //BaseFlow *Flow = pFlowFactory->getFlow(FLOW_CLEAR_BATCH);
			    BaseFlow *Flow = new ClearBatchFlow();
				if(Flow)
				{
					Flow->execute();
				}

				BViewController::scheduleRefreshView();
			}
			break;

			default: {
				BViewController::scheduleRefreshView();
			}
			} //SWITCH
		}
		scheduleRefreshView();
	}*/
	else {
		BViewController::scheduleRefreshView();
	}

	if (view) {
		view->clearData();
	}
	return ret;
}
void RefPayAppIdleViewController::SetIdleTimeOut(BaseView *bview,int aTimeoutSec){


	std::string val;
	if(!bview)
		return;
	long long lTimeOut=-1LL;
	if(aTimeoutSec>0)
	{
		lTimeOut=aTimeoutSec;
	}
	else{
		AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_IDLE_TIMEOUT), val);
		if(val != ""){

		   utility::strtoll(val.c_str(),lTimeOut,10);

		}
	}
	if(lTimeOut>0){
	bview->SetTimeoutInMillisecs(lTimeOut*1000);
	   }

}

} //namespace RefPayApp
