/*
 * ButtonsViewController.cpp
 *
 *  Created on: Jun 17, 2014
 *      Author: Alex Paniutin
 */
#include "ButtonsViewController.h"

#include <log/liblog.h>
#include <html/gui_error.h>
#include "Framework\Core\Utilities\string_utils.h"

#include <html/gui.h>

namespace generic {

ButtonsViewController::ButtonsViewController() :
    BViewController(view_controller::vcIDButtonsViewController) {
    selectedItem = 0;
    init();
}

ButtonsViewController::~ButtonsViewController() {
    while (!buttonsList.empty()) {
        Button *button = buttonsList.back();
        buttonsList.pop_back();
        delete button;
    }
}

void ButtonsViewController::init() {
	ButtonsView *view = new ButtonsView();

    view->setBackRetcode(VC_EVT_RET_BACK_BUTTON);
    view->setCancelRetcode(VC_EVT_RET_CANCEL);
    view->setNextPageRetcode(VC_EVT_RET_NEXT_PAGE_BUTTON);
    view->setPrevPageRetcode(VC_EVT_RET_PREV_PAGE_BUTTON);
    view->setExtraButtonRetcode(VC_EVT_RET_CANCEL);
    view->setFacing(BViewController::getFacingType());

    // add view to something
    addView("main", view);
    // set it as active
    setActiveViewByName("main");
}

void ButtonsViewController::addButton(const Button &button) {
    Button *pButton = new Button(button);
    buttonsList.push_back(pButton);

    ButtonsView *view  = getCurrentView();
    view->addButton(button);
}

void ButtonsViewController::addButton(const ImageButton &button) {
    Button *pButton = new ImageButton(button);
    buttonsList.push_back(pButton);

    ButtonsView *view  = getCurrentView();
    view->addButton(button);
}

int ButtonsViewController::handleUIEvent(int returnCode) {
    DBGF_TRACE("handleUIEvent: handling retcode %d", returnCode);
    switch (returnCode) {
    // System values
    case VC_EVT_RET_WAIT_TIMEOUT:
        DBGF_TRACE("handleUIEvent: skip this event")
        ;
        break;
    case VC_EVT_RET_TIMEOUT: {
        setReturnType(VC_EVT_RET_TIMEOUT);
        return TerminateExecution;
    }
    case VC_EVT_RET_BACK_BUTTON:
        setReturnType(VC_EVT_RET_BACK_BUTTON);
        return TerminateExecution;
    case VC_EVT_RET_CANCEL:
        setReturnType(VC_EVT_RET_CANCEL);
        return TerminateExecution;
    case VC_EVT_RET_NEXT_PAGE_BUTTON:
        scheduleNextPageView();
        break;
    case VC_EVT_RET_PREV_PAGE_BUTTON:
        schedulePrevPageView();
        break;
    case VC_EVT_RET_INVALID:
        scheduleRefreshView();
        break;
    default: {
        DBGF_TRACE("handleUIEvent: received not a system retcode %d", returnCode);

        // try to find a selected button
        bool itemFound = checkSelectedButton(returnCode);

        if (itemFound) {
            setReturnType(VC_EVT_RET_VALUE);
            return TerminateExecution;

        }
        else {
            DBGF_TRACE("handleUIEvent: the return value is unexpected");
            scheduleRefreshView();
        }
        break;
    }
    }
    return ContinueExecution;
}

int ButtonsViewController::handleTimerEvent(long timerHandle) {
    DBGF_TRACE("handleTimerEvent: empty handler for %d timer", timerHandle);
    return ContinueExecution ;
}


int ButtonsViewController::handleMiscEvent(int eventMask) {
    return ContinueExecution;
}

bool ButtonsViewController::checkSelectedButton(int returnCode) {
    // try to find a selected button
    bool itemFound = false;
    std::vector<Button *>::iterator it = buttonsList.begin();
    while (it != buttonsList.end()) {
        Button *item = *it;
        if (item->Retcode == returnCode) {
            selectedItem = item;
            DBGF_TRACE("Item selected = %s, %d", item->Caption.c_str(), item->Retcode);

            setReturnType(VC_EVT_RET_VALUE);

            itemFound = true;
            break;
        }

        ++it;
    }

    return itemFound;
}

Button ButtonsViewController::getSelectedButton() const {
    if (selectedItem == NULL) {
        return Button("", 0);
    }
    else {
        return *selectedItem;
    }
}

void ButtonsViewController::setTitle(const std::string &title) {
    ButtonsView *view  = getCurrentView();
    view->setTitle(title);
}

void ButtonsViewController::setHeader(const std::string &header) {
    ButtonsView *view  = getCurrentView();
    view->setHeader(header);
}

void ButtonsViewController::setMessage(const std::string &message) {
    ButtonsView *view  = getCurrentView();
    view->setMessage(message);
}

void ButtonsViewController::setExtraButton(const Button &button, ButtonStyle buttonStyle) {
    ButtonsView *view  = getCurrentView();
    view->setExtraButtonRetcode(button.Retcode);
    view->setExtraButtonCaption(button.Caption);
    view->setExtraButtonStyle(buttonStyle);

}

ButtonsView* ButtonsViewController::getCurrentView() {
	BaseView *view = getView("main");
    return (dynamic_cast<ButtonsView*> (view));
}

}
