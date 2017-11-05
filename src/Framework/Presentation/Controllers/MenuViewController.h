/*
 * MenuViewController.h
 *
 *  Created on: Apr 8, 2014
 *      Author: Alex Paniutin
 */

#ifndef MENUVIEWCONTROLLER_H_
#define MENUVIEWCONTROLLER_H_

#include <string>
#include "Framework\Core\Utilities\string_utils.h"
#include <list>
#include <map>
#include <stack>
#include "BViewController.h"



class ViewLink
{
friend class MenuViewController ;
public:

	//TOCLEAN: need to research more on this
	inline std::string getString()
	{
		std::string str = sourceViewId.c_str() ;
		str.append(" ") ;
		str.append(utility::inttostr(sourceButtonRetCode));
		str.append(" ") ;

		if (isReturning)
			str += "return back" ;
		else
			str += destinationViewId.c_str() ;

		return str ;
	}
private:
    std::string sourceViewId;
    int sourceButtonRetCode;
    std::string destinationViewId;
    bool isReturning;
};

/**
 * The Menu View Controller class provides user interface functionality for the App's screen using Menu View
 * This class is derived from BViewController
 */
class MenuViewController: public BViewController
{
public:

	/**
	 * class constructor
	 */
    MenuViewController();

	/**
	 * class constructor
	 * @param[in] VCID _id
	 */
    MenuViewController(view_controller::VCID _id);

	/**
	 * The destructor of the VC class, made virtual so that if any specific
     * cleanup operations that need to be performed can be overridden.
	 */
    virtual ~MenuViewController();

    /**
     * use for Debug.  log the list of Navigation links
     */
    void traceNavigationLinks() ;


protected:

    /**
     * is called from execute when any event is returned from getEvent
     * @param[in] event id started with EVENT_. The single event is passed
     */
    int handleUIEvent(int returnCode);

    /**
     * is called from execute when any event is returned from getEvent
     * @param[in] event id started with EVENT_. The single event is passed
     */
    virtual int handleMenuEvent(int returnCode) { return ContinueExecution ; }

    void addNavigation(std::string sourceViewId, int sourceButtonRetCode, std::string destinationViewId);
    void addBackNavigation(std::string sourceViewId, int sourceButtonRetCode) ;

    virtual void beforeNavigation(const std::string &sourceViewId, const std::string &destinatinoViewId);
    virtual void afterNavigation(const std::string &sourceViewId, const std::string &destinatinoViewId);

private:
    std::stack<std::string> viewsStack;
    std::list<ViewLink *> viewsNavigation;

    ViewLink *findNavigation(std::string viewId, int returnCode);
    void navigate(ViewLink *link);
    void goToView(std::string subViewId);

};

#endif /* MENUVIEWCONTROLLER_H_ */
