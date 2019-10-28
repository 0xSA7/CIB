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
#include "Framework\Presentation\Controllers\AboutViewController.h"
#include "Framework\Presentation\Controllers\OutOfBoxViewController.h"
#include "Framework\Presentation\Controllers\FlatMenuVC.h"
#include "Framework\Presentation\Controllers\CommsSettingsViewController.h"
#include "Framework\Core\Shared\Common.h"
#include "Flows\PurchaseFlow.h"
#include "Flows\RefundFlow.h"
//#include "Flows\VoidFlow.h"
//#include "Flows\MIGSPayFlow.h"
//#include "Flows\MIGSVoidFlow.h"
#include "OptionsViewContoller.h"
#include "Flows\LogonFlow.h"
#include "Flows\SettlementFlow.h"
#include "Flows\UploadAdviceFlow.h"
#include "Flows\ClearBatchFlow.h"
//#include "Flows\KeyManager.h"
//#include "Flows\TMSDownload.h"
#include "RefPayAppApp.h"
#include "MainMenuVC.h"
using namespace RefPayApp;
namespace RefPayAppLogo {
RefPayAppLogoViewController::RefPayAppLogoViewController() {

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

	if(viewRetunValue == VC_EVT_RET_TIMEOUT)
		{
		//AppComponents::getInstance()->getNetworkProfile()->Ping();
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
		if(utility::util::checkPassword(common::PURCHASE)){
			RefPayApp::RefPayAppIdleViewController vc;
			vc.init(common::PURCHASE);
			vc.execute();
		}
		view->setIdleData();
		BViewController::scheduleRefreshView();
	}
	else if(viewRetunValue == LogoViewController::MENU) {
		MainMenuVC vc;
		vc.init();
		vc.execute();
		view->setIdleData();
	IdleViewController::BViewController::scheduleRefreshView();
	}
	else if(viewRetunValue == LogoViewController::CONFIGURATION) {

	IdleViewController::BViewController::scheduleRefreshView();
	}
	else {
		view->setSIMData(AppComponents::getInstance()->getNetworkProfile()->GetCurrentSIM());
		BViewController::scheduleRefreshView();
	}

	if (view) {
		view->clearData();
		view->setIdleData();

	}
	return ret;
}
} //namespace RefPayApp
