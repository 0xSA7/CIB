/*
 * MenuViewController.cpp
 *
 *  Created on: Apr 8, 2014
 *      Author: Alex Paniutin
 */
#include "MenuViewController.h"

#include <log/liblog.h>
#include <html/gui.h>
//#include "UI/direct.h"
//#include "UI/ui.h"
#include "Framework\Core\PlatformSpecific\EventNames.h"



//REGISTER_VC2(MenuViewController, view_controller::vcIDMenu)


MenuViewController::MenuViewController() :
    BViewController(view_controller::vcIDMenu)
{

}

MenuViewController::MenuViewController(view_controller::VCID id) :
    BViewController(id)
{

}

MenuViewController::~MenuViewController()
{
    std::list<ViewLink *>::const_iterator it = viewsNavigation.begin();
    while(it!=viewsNavigation.end())
    {
        delete *it;
        it++;
    }
}

void MenuViewController::addNavigation(std::string sourceViewId, int sourceButtonRetCode,
        std::string destinationViewId)
{
    ViewLink *link = new ViewLink();
    link->sourceViewId = sourceViewId;
    link->sourceButtonRetCode = sourceButtonRetCode;
    link->destinationViewId = destinationViewId;
    link->isReturning = false ;
    viewsNavigation.push_back(link);
}

void MenuViewController::addBackNavigation(std::string sourceViewId, int sourceButtonRetCode)
{
    ViewLink *link = new ViewLink();
    link->sourceViewId = sourceViewId;
    link->sourceButtonRetCode = sourceButtonRetCode;
//    link->destinationViewId 							// no need to initialise destinationViewId
    link->isReturning = true ;
    viewsNavigation.push_back(link);
}

void MenuViewController::beforeNavigation(const std::string &sourceViewId, const std::string &destinatinoViewId)
{

}

void MenuViewController::afterNavigation(const std::string &sourceViewId, const std::string &destinatinoViewId)
{

}

// activity of the MenuViewController
int MenuViewController::handleUIEvent(int returnCode)
{
    DBGF_TRACE("MenuVC::handleUIEvent its a EVENT_USER. return code is %d", returnCode);

    BaseView *view = getActiveView() ;
    if (view==NULL)
    {
    	LOGF_ERROR("MenuVC::handleUIEvent no Active View") ;
    	return TerminateExecution ;
    }

    ViewLink *link = findNavigation(view->getID(), returnCode);
    if (link != NULL)
    {
        navigate(link);
    }
    else
    {
        DBGF_TRACE("MenuVC::handleUIEvent cannot find a navigation");
        if (handleMenuEvent(returnCode) == TerminateExecution)
        	return TerminateExecution ;
    }

	return ContinueExecution ;
}

ViewLink * MenuViewController::findNavigation(std::string viewId, int returnCode)
{
    DBGF_TRACE("MenuVC::findNavigation screen %s retcode %d", viewId.c_str(), returnCode);
    std::list<ViewLink *>::iterator it = viewsNavigation.begin();
    ViewLink *foundLink = NULL;
    while (it != viewsNavigation.end())
    {
        ViewLink *link = *it;
        if (link->sourceViewId == viewId && link->sourceButtonRetCode == returnCode)
        {
            foundLink = link;
            break;
        }
        it++;
    }

    return foundLink;
}

void MenuViewController::navigate(ViewLink *link)
{
    beforeNavigation(link->sourceViewId, link->destinationViewId);
    if (link->isReturning)
    {
    	if (viewsStack.empty())
    	{
    	    DBGF_TRACE("MenuVC::navigate can't go back, already on top");
    		return ;
    	}

    	std::string viewName = viewsStack.top() ;
    	DBGF_TRACE("MenuVC::navigate up to %s", viewName.c_str());
    	viewsStack.pop() ;
    	goToView(viewName) ;
    }
    else
    {
        DBGF_TRACE("MenuVC::navigate down to %s", getActiveView()->getID().c_str());
    	// we're going deeper so stack currently active view name and go tp destination.
    	viewsStack.push(getActiveView()->getID()) ;
    	goToView(link->destinationViewId) ;
    }

    afterNavigation(link->sourceViewId, link->destinationViewId);

    DBGF_TRACE("MenuVC::navigate to %s view", getActiveView()->getID().c_str());
}

void MenuViewController::goToView(std::string subViewId)
{
    DBGF_TRACE("MenuVC::goToView going deeper to %s", subViewId.c_str());
    BaseView *view = getView(subViewId);
    if (view == NULL)
    {
    	LOGF_ERROR("MenuVC::goToView can't find %s", subViewId.c_str()) ;
    	return ;
    }

    // change the active view, will automatically showed and refreshed on the next execute cycle
    this->setActiveViewByName(subViewId) ;
}

void MenuViewController::traceNavigationLinks()
{
	DBGF_TRACE("trace navigation");
	std::list<ViewLink *>::iterator itx = viewsNavigation.begin();
	while (itx != viewsNavigation.end())
	{
		ViewLink *link = *itx;
		DBGF_TRACE(link->getString().c_str()) ;
		itx++;
	}
}
