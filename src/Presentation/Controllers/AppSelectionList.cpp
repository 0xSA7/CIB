/*
 * AppSelectionList.cpp
 *
 *  Created on: Nov 20, 2019
 *      Author: Lenovo
 */

#include "AppSelectionList.h"

#include "RefPayAppApp.h"

#include <log/liblog.h>

#include "Framework/Presentation/Views/ScrollListView.h"

#include <string.h>
namespace vfiafc {

AppSelectionList::AppSelectionList() :BViewController(view_controller::vcAppSelectionList),AppSelectionListId("AppSelectionList"){
  m_AppSelectionListView=NULL;
  mAvailableApps.clear();

}

AppSelectionList::~AppSelectionList() {
	// TODO Auto-generated destructor stub
}
AppStrct AppSelectionList::getSelectedApp(){
	return mSelecctedApp;
}


 int AppSelectionList::handleUIEvent(int retcode)
 {
	 DBGF_TRACE("AppSelectionList %d", retcode);

	 	if(retcode == VC_EVT_RET_CANCEL)
	 	{
	 		setReturnType(VC_EVT_RET_CANCEL);
	 		return TerminateExecution;
	 	}
	 	BaseView *activeView = getActiveView();
	 	DBGF_TRACE("ActiveView %x", (int)activeView);
	 	if(activeView == m_AppSelectionListView)
	 	{
	 		if(retcode >= 0 && retcode < VC_EVT_RET_VALUE)
	 		{
	 			mSelecctedApp=mAvailableApps[retcode];
	 			vfiafc::Application *app = getApplication();
	 			if(app)
	 			{
	 				app->setLastActiveApp(mSelecctedApp.FileName);
	 			}
		 		return TerminateExecution;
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
	 	}//if m_AppSelectionListView
	 	setActiveViewByName(AppSelectionListId);
	 	scheduleRefreshView();
	 	return ContinueExecution;
 }
 void AppSelectionList::preExecute(){
		vfiafc::Application *app = getApplication();
		if (app == NULL) {
			DBGF_ERROR("getApplication returned NULL\n");
			exit(1);
		}

		std::vector<AppStrct> lAvailableApps;
		app->getScannedApplications(lAvailableApps);
		vdefc::ScrollListView *listView = new vdefc::ScrollListView(AppSelectionListId);
		m_AppSelectionListView = dynamic_cast<BaseView *>(listView);
    	listView->SetTimeoutInMillisecs(-1);

		listView->setTitle("Application selection");
		listView->setHeader("Select App");
		listView->setCancelRetcode(VC_EVT_RET_CANCEL);

		listView->setHtmlVariables(generic::ButtonsViewNS::nextPageButtonRetcodeId, VC_EVT_RET_NEXT_PAGE_BUTTON);
		listView->setHtmlVariables(generic::ButtonsViewNS::prevPageButtonRetcodeId, VC_EVT_RET_PREV_PAGE_BUTTON);

		int i=0;
		for(std::vector<AppStrct>::iterator it = lAvailableApps.begin();it != lAvailableApps.end();++it,i++)
		{
			if((*it).ismApp)
			{
			listView->addButton(generic::Button((*it).DispName,i));
			mAvailableApps.push_back(*it);
			}
		}
		addView(listView);
		setActiveViewByName(m_AppSelectionListView->getID());

 }
} /* namespace vfiafc */
