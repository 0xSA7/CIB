/*
 * FilteredButtonsVC.cpp
 *
 *  Created on: Jul 22, 2014
 *      Author: Alex Paniutin
 */

#include "FilteredButtonsVC.h"
#include <log/liblog.h>
#include <html/gui.h>
#include <html/gui_error.h>
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Core\Events\BaseEvents.h"
#include "Framework\Core\PlatformSpecific\PlatformDependencyOwner.h"

#include "Framework\Core\Utilities\Performance.h"

#define USE_TIMER 0

namespace generic
{

using namespace filterButtonsVCNS;

FilteredButtonsVC::FilteredButtonsVC() :
	updateEventTimerId(0)
{
    init();
}

FilteredButtonsVC::~FilteredButtonsVC()
{
    delete searchPart;
    delete resultPart;

    stopSearchTimer();
    isTimerRunning = false;
}

void FilteredButtonsVC::stopSearchTimer()
{
    DBGF_TRACE("Stop timer");
	if (updateEventTimerId != 0)
	{
	    DBGF_TRACE("timer id is %d", updateEventTimerId);
		BaseEvents::getInstance()->stopTimer(updateEventTimerId);
	}
	updateEventTimerId = 0;
	isTimerRunning = false;
}

void FilteredButtonsVC::startSearchTimer()
{
    DBGF_TRACE("Start timer");
	stopSearchTimer();
	updateEventTimerId = BaseEvents::getInstance()->startTimer(updateEventTimeoutMs);
	DBGF_TRACE("new timer id is %d", updateEventTimerId);
	isTimerRunning = true;
}

void FilteredButtonsVC::setTitle(const std::string &title)
{
    searchPart->setTitle(title);
}

void FilteredButtonsVC::setHeader(const std::string &header)
{
    resultPart->setHeader(header);
}

void FilteredButtonsVC::setMessage(const std::string &message)
{
    resultPart->setMessage(message);
}

void FilteredButtonsVC::addButton(FlatMenuButton *pButton)
{
    if (menuButtonsList.size() == 0)
    {
        pButton->setFocus(true);
        lastFocusedButton = pButton;
    }
    menuButtonsList.push_back(pButton);
    resultPart->addUIButtonToList(pButton);
}

void FilteredButtonsVC::clearButtons()
{
    while(!menuButtonsList.empty())
    {
        FlatMenuButton *button = menuButtonsList.back();
        menuButtonsList.pop_back();
        delete button;
    }
}

void FilteredButtonsVC::preExecute()
{
    vfigui::uiSetPropertyInt(vfigui::UI_PROP_UPDATE_EVENTS, 1);
}

void FilteredButtonsVC::postExecute()
{
    vfigui::uiSetPropertyInt(vfigui::UI_PROP_UPDATE_EVENTS, 0);
}
#if USE_TIMER
int FilteredButtonsVC::handleUIEvent(int returnCode)
{
   // DBGF_TRACE("===================================================");
   // DBGF_TRACE("========================= %3d =====================\n", returnCode);
    DBGF_TRACE("handleUIEvent: handling retcode %d", returnCode);


    int returnInstruction = ContinueExecution;

    switch (returnCode)
    {
    case vfigui::UI_ERR_WAIT_TIMEOUT:
    {
        DBGF_TRACE("handleUIEvent: skip this event");
    }
        break;
    case vfigui::UI_ERR_TIMEOUT:
    {
        DBGF_TRACE("timeout");
        setReturnType(VC_EVT_RET_TIMEOUT);
        returnInstruction = TerminateExecution;
    }
        break;
    case VC_EVT_RET_CANCEL:
    {
        DBGF_TRACE("cancel button has been pressed");
        setReturnType(VC_EVT_RET_CANCEL);
        returnInstruction = TerminateExecution;
    }
        break;
#if 0 // TODO: Quick search broken, event moved to callback
    case vfigui::UI_ERR_UPDATE_EVENT:
    {
        DBGF_TRACE("RECEIVED an update event. start timer...");
        startSearchTimer();
    }
        break;
#endif
    case enterOnInput:
    {
        DBGF_TRACE("Enter key has been pressed");
        /*
         * this action is before timer fires. we need to do filter
         */
        if (isTimerRunning)
        {
            DBGF_TRACE("Timer is still running. we need to perform a filter.");
            stopSearchTimer();
            processFilteringButtons();
            if (lastFocusedButton)
            {
                DBGF_TRACE("We have a focused item");
                selectedUIButton = lastFocusedButton;

                setReturnType(VC_EVT_RET_VALUE);
                returnInstruction = TerminateExecution;
                break;
            }
            else
            {
                DBGF_TRACE("There is no focused item. Refresh");
                searchPart->show();
                resultPart->show();
                break;
            }
        }
        else
        {
            // consider move this logic into a separate function.
            // its alredy complicated and hard to support
            /*
             * this action is when timer already fired, we did a search and user maybe was surfing through the pages
             */
            DBGF_TRACE("Update timer already fired.");
            std::list<FlatMenuButton*> visibleButtons = resultPart->getVisibleUIButtons();

            bool isFocusedPresent = false;
            std::list<FlatMenuButton*>::iterator it = visibleButtons.begin();
            while (it != visibleButtons.end())
            {
                FlatMenuButton *button = *it;
                DBGF_TRACE("Checking if button %s is focused", button->getCaption().c_str());
                if (button->isFocused())
                {
                    DBGF_TRACE("First focused button is %s", button->getCaption().c_str());
                    selectedUIButton = button;

                    setReturnType(VC_EVT_RET_VALUE);
                    returnInstruction = TerminateExecution;
                    isFocusedPresent = true;
                    break;
                }

                ++it;
            }

            if (!isFocusedPresent)
            {
                DBGF_TRACE("No focused button has been found on the page. Refresh");
                searchPart->show();
                // not sure if we need to refresh the bottom part. enter comes from input
            }
        }
    }
        break;
    case prevPageRetcode:
    {
        DBGF_TRACE("PrevPage selected. Refresh");
        resultPart->switchToPrevPage();
        resultPart->show();
    }
        break;
    case VC_EVT_RET_NEXT_PAGE_BUTTON:
    {
        DBGF_TRACE("NextPage selected. Refresh");
        resultPart->switchToNextPage();
        resultPart->show();
    }
        break;
    default:
    {
        // in case user pressed button via touch screen
        DBGF_TRACE("handleUIEvent: received not a system retcode %d. Check if it is a butotn", returnCode);
        bool itemFound = checkSelectedUIButton(returnCode);

        if (itemFound)
        {
            DBGF_TRACE("handleUIEvent: button is selected %s", selectedUIButton->getCaption().c_str());
            setReturnType(VC_EVT_RET_VALUE);
            returnInstruction = TerminateExecution;

        }
        else
        {
            // just refresh the screen
            DBGF_TRACE("handleUIEvent: the return value is unexpected. Refresh");
            // if we have a requestId we can identify what part needs to be refreshed
            searchPart->show();
            resultPart->show();
        }
    }
        break;
    }

    return returnInstruction;
}
#else
int FilteredButtonsVC::handleUIEvent(int returnCode)
{
    DBGF_TRACE("===================================================");
    DBGF_TRACE("========================= %3d =====================", returnCode);
    DBGF_TRACE("handleUIEvent: handling retcode %d", returnCode);

    int returnInstruction = ContinueExecution;

    switch (returnCode)
    {
    case VC_EVT_RET_WAIT_TIMEOUT:
    {
        DBGF_TRACE("handleUIEvent: skip this event");
    }
        break;
    case VC_EVT_RET_TIMEOUT:
    {
        DBGF_TRACE("timeout");
        setReturnType(VC_EVT_RET_TIMEOUT);
        returnInstruction = TerminateExecution;
    }
        break;
    case VC_EVT_RET_CANCEL:
    {
        DBGF_TRACE("cancel button has been pressed");
        setReturnType(VC_EVT_RET_CANCEL);
        returnInstruction = TerminateExecution;
    }
        break;
    case VC_EVT_RET_CLEAR:
    {
    	singleCharClear();
    }
    case VC_EVT_RET_UPDATE_EVT:
    {
        DBGF_TRACE("RECEIVED an update event. Filter and Refresh");
        processFilteringButtons();
        resultPart->show();
    }
        break;

    case enterOnInput:
    {
        DBGF_TRACE("Enter key has been pressed");
        std::list<FlatMenuButton*> visibleButtons = resultPart->getVisibleUIButtons();

        bool isFocusedPresent = false;
        std::list<FlatMenuButton*>::iterator it = visibleButtons.begin();
        while (it != visibleButtons.end())
        {
            FlatMenuButton *button = *it;
            DBGF_TRACE("Checking if button %s is focused", button->getCaption().c_str());
            if (button->isFocused())
            {
                DBGF_TRACE("First focused button is %s", button->getCaption().c_str());
                selectedUIButton = button;

                setReturnType(VC_EVT_RET_VALUE);
                returnInstruction = TerminateExecution;
                isFocusedPresent = true;
                break;
            }

            ++it;
        }

        if (!isFocusedPresent)
        {
            DBGF_TRACE("No focused button has been found on the page. Refresh");
            searchPart->show();
            // not sure if we need to refresh the bottom part. enter comes from input
        }
    }
        break;
    case VC_EVT_RET_PREV_PAGE_BUTTON:
    {
        DBGF_TRACE("PrevPage selected. Refresh");
        resultPart->switchToPrevPage();
        resultPart->show();
    }
        break;
    case VC_EVT_RET_NEXT_PAGE_BUTTON:
    {
        DBGF_TRACE("NextPage selected. Refresh");
        resultPart->switchToNextPage();
        resultPart->show();
    }
        break;
    default:
    {
        // in case user pressed button via touch screen
        DBGF_TRACE("handleUIEvent: received not a system retcode %d. Check if it is a butotn", returnCode);
        bool itemFound = checkSelectedUIButton(returnCode);

        if (itemFound)
        {
            DBGF_TRACE("handleUIEvent: button is selected %s", selectedUIButton->getCaption().c_str());
            setReturnType(VC_EVT_RET_VALUE);
            returnInstruction = TerminateExecution;
        }
        else
        {
            // just refresh the screen
            DBGF_TRACE("handleUIEvent: the return value is unexpected. Refresh");
            // if we have a requestId we can identify what part needs to be refreshed
            searchPart->show();
            resultPart->show();
        }
    }
        break;
    }

    return returnInstruction;
}
#endif

int FilteredButtonsVC::handleTimerEvent(long timerId)
{
    DBGF_TRACE("Received a timer event %ld", timerId);

    if (timerId == updateEventTimerId)
    {
        isTimerRunning = false;
        updateEventTimerId = 0;
        processFilteringButtons();
        DBGF_TRACE("handleTimerEvent: Buttons have been filtered. Refresh");
        resultPart->show();
    }

    return ContinueExecution;
}

void FilteredButtonsVC::displayView()
{
    DBGF_TRACE("display both views / Refresh");
    searchPart->show();
    resultPart->show();
}

bool FilteredButtonsVC::checkSelectedUIButton(int returnCode)
{
    DBGF_TRACE("FilteredButtonsVC::checkSelectedUIButton...");
    // try to find a selected button
    bool itemFound = false;
    std::vector<FlatMenuButton *>::iterator it = menuButtonsList.begin();
    while (it != menuButtonsList.end())
    {
        FlatMenuButton *item = *it;
        if (item->getRetCode() == returnCode)
        {
            selectedUIButton = item;
            DBGF_TRACE("Item selected = %s, %d", item->getCaption().c_str(), item->getRetCode());

            setReturnType(VC_EVT_RET_VALUE);

            itemFound = true;
            break;
        }

        ++it;
    }

    return itemFound;
}

FlatMenuButton* FilteredButtonsVC::getSelectedUIButton() const
{
    return selectedUIButton;
}

int FilteredButtonsVC::getActiveViewRetcode(int regionId)
{
    DBGF_TRACE("Getting a retcode from search part. regionId %d", regionId);
    int retcode = undefinedRegion;

    if (regionId == searchPart->getRegion())
    {
        retcode = searchPart->getReturnValue();
        DBGF_TRACE("The region is a searchBox. retcode is %d", retcode);
        /*
        int tmpRetCode =
        DBGF_TRACE("The region is a searchBox. retcode is %d", tmpRetCode);

        // Here we ignore multiple update events since gui will return the filter sting from the past. we need the latest
        int prevRetCode = tmpRetCode;
#if 0
        while (tmpRetCode == vfigui::UI_ERR_UPDATE_EVENT)
        {
            int prevRetCode = tmpRetCode;
            tmpRetCode = searchPart->getReturnValue();
            DBGF_TRACE("getting multiple updateEvents. current retcode %d, last was %d", tmpRetCode, prevRetCode);
        }
#endif

        // if we get an action (not a timeout) code right after update. we need to process the action code.
        if (tmpRetCode == vfigui::UI_ERR_WAIT_TIMEOUT)
        {
            retcode = prevRetCode;
            DBGF_TRACE("current retcode is timeout. use previous %d", retcode);
        }
        else
        {
            retcode = tmpRetCode;
            DBGF_TRACE("current retcode is not a timeout. use current %d", retcode);
            // here we may need to check for some other events
        }
        */
    }
    else if (regionId == resultPart->getRegion())
    {
        retcode = resultPart->getReturnValue();
        DBGF_TRACE("The region is a listBox. retcode is %d", retcode);
    }
    else
    {
        DBGF_TRACE("the return code is for unexpected region %d", regionId);
    }

    return retcode;
}

void FilteredButtonsVC::init()
{
    DBGF_TRACE("init...");
    setVCLayout(bviewControllerNS::filteringLayout);

    searchPart = new vdefc::SearchView("filter_buttons_search");
    searchPart->setRegion(searchRegionId);

   // resultPart = new ButtonsView("filter_buttons_result");
	resultPart = new vdefc::SearchResultView("filter_buttons_result");
    resultPart->setRegion(resultRegionId);

    /* Init Search Part */
    // setup inputs
    searchPart->setHtmlVariables(enterOnInputRetcodeId, enterOnInput);
    searchPart->setHtmlVariables(filterTypeId, filterTypeTextValue);
    searchPart->setHtmlVariables(filterNameId, filterNameValue);
    searchPart->setHtmlVariables(filterSizeId, filterSizeValue);
    searchPart->setHtmlVariables(filterMaxLengthId, filterMaxLengthValue);
    searchPart->setHtmlVariables(filterAllowCharsId, filterAllowCharsValue);
    searchPart->setHtmlVariables(filterPrecisionId, filterPrecisionValue);
    searchPart->setHtmlVariables(filterMaskId, filterMaskValue);
    searchPart->setHtmlVariables(filterPlaceholderId, "Search");

    // setup buttons
    searchPart->setCancelRetcode(VC_EVT_RET_CANCEL);
    searchPart->setHtmlVariables(clearButtonRetcodeId, VC_EVT_RET_CLEAR);

    /* Init Result Part */
    resultPart->setHtmlVariables(nextPageButtonRetcodeId, VC_EVT_RET_NEXT_PAGE_BUTTON);
    resultPart->setHtmlVariables(prevPageButtonRetcodeId, VC_EVT_RET_PREV_PAGE_BUTTON);

    searchPart->SetTimeoutInMillisecs(60000);
    resultPart->SetTimeoutInMillisecs(60000);

    lastFocusedButton = NULL;
    isTimerRunning = false;
}

void FilteredButtonsVC::processFilteringButtons() {
    //std::string filterString = searchPart->getHtmlVariables(filterNameValue);
	std::string filterString = searchPart->getHtmlReturnValues(filterNameValue);
/*
	 * WORKAROUND!!!
	 *
	 * gui defect - sends an update (-107) event when it is unexpected
	 * Steps to reproduce:
	 *  - Enter flatmenu
	 *  - Press "Next Page" (#) button
	 * Result:
	 *    The next page is displayed but right after it goes to the first page
	 * Expected result:
	 *    The next page is displayed.
	 *
	 * NOTE: it happens only you press next page right in the beginning.
	 *       if you press 2 and then next page no defects.
	 */
	if (lastFilterString.empty() && filterString.empty())
	{
		DBGF_TRACE("WORKAROUND!!! We skipp current update event since it is unexpected behavior from gui server");
		return;
	}

	lastFilterString = filterString;

	// use json packer to setup needed buttons
	DBGF_TRACE("processFilteringButtons. Filter %s", filterString.c_str());

	// clean the previous list
	resultPart->clearUIButtonsList();

	// clear last focus
	if (lastFocusedButton)
	{
		lastFocusedButton->setFocus(false);
		lastFocusedButton = NULL;
	}

	bool first = true;
	std::vector<FlatMenuButton *>::iterator it = menuButtonsList.begin();
	if (filterString.empty())
	{
		DBGF_TRACE("processFilteringButtons: filter is empty. add all the buttons");
		while (it != menuButtonsList.end())
		{
			FlatMenuButton *bttn = *it;
			if (first)
			{
			   bttn->setFocus(true);
			   lastFocusedButton = bttn;
			   first = false;
			}

			resultPart->addUIButtonToList(bttn);
			++it;
		}
	}
	else
	{

		while (it != menuButtonsList.end())
		{
			FlatMenuButton *bttn = *it;
			if (bttn->getItemCode().compare(0, filterString.length(), filterString) == 0)
			{
				if (first)
				{
				   bttn->setFocus(true);
				   lastFocusedButton = bttn;
				   first = false;
				}

				DBGF_TRACE("ADDED button %s", bttn->getItemCode().c_str());
				resultPart->addUIButtonToList(bttn);
			}
			++it;
		}
	}

	if (lastFocusedButton)
	{
		DBGF_TRACE("The focused button is %d %s", lastFocusedButton->getRetCode(), lastFocusedButton->getCaption().c_str());
	}
}

void FilteredButtonsVC::singleCharClear() {
	DBGF_TRACE("soft key clear is pressed");
	std::string str = searchPart->getHtmlReturnValues(filterNameValue);
	DBGF_TRACE("processFilteringButtons. Filter %s", str.c_str());
	str = utility::stripLastChar(str);
	searchPart->setHtmlVariables(filterValueId, str);
	searchPart->setHtmlReturnValues(filterNameValue, str);
	scheduleRefreshView();
}

}
