/*
 * File: InputViewController.cpp
 * Creation Date: 06/18/2014
 * Author: Manoj Gupta
 *
 * Description: This VC is for handling the input entry transactions on the
 *              terminal.
 */

#include <log/liblog.h>
#include <html/gui.h>

#include "InputViewController.h"
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\UI\UIDefines.h"

namespace generic
{
    //REGISTER_VC2(InputViewController, view_controller::vcIDInput)

    InputViewController::InputViewController() :
        viewID("genericIDInput"), BViewController(view_controller::vcIDInput)
    {
        this->_val = "";
        init();
    }

    void InputViewController::init()
    {
        DBGF_TRACE("InputViewController::init. Create a view object");
        generic::InputView *inpView = new generic::InputView(viewID);

        inpView->setPositiveButtonRetcode(VC_EVT_RET_VALUE);
        inpView->setBackButtonRetcode(VC_EVT_RET_BACK_BUTTON);
        inpView->setCancelButtonRetcode(VC_EVT_RET_CANCEL);
        inpView->setClearButtonRetcode(VC_EVT_RET_CLEAR);

        addView(inpView->getID(), inpView);
        setActiveView(inpView);
    }

    InputViewController::~InputViewController()
    {
    }

    int InputViewController::handleUIEvent(int returnCode)
    {
        int returnValue = ContinueExecution;

        DBGF_TRACE("returnCode: %d", returnCode);
        switch (returnCode)
        {
            case VC_EVT_RET_WAIT_TIMEOUT:
            {
                DBGF_TRACE("InputVC::handleEvent getting return code is timed out.");
                break;
            }
            case VC_EVT_RET_TIMEOUT:
            {
                returnValue = TerminateExecution;
                setReturnType(VC_EVT_RET_TIMEOUT);
                break;
            }

            case VC_EVT_RET_BACK_BUTTON:
            {
                DBGF_TRACE("Do some stuff when Back key has been pressed");
                returnValue = TerminateExecution;
                setReturnType(VC_EVT_RET_BACK_BUTTON);
                break;
            }

            case VC_EVT_RET_CANCEL:
            {
                DBGF_TRACE("Do some stuff when Cancel key has been pressed");
                returnValue = TerminateExecution;
                setReturnType(VC_EVT_RET_CANCEL);
                break;
            }

            case VC_EVT_RET_CLEAR:
            {
                scheduleRefreshView();
                break;
            }

            case VC_EVT_RET_VALUE:
            {
                DBGF_TRACE("Do some stuff when Enter key has been pressed");

                // Get the value from the view
                generic::InputView *inpView = getCurrentView();
                this->_val = inpView->getDataStr();
                returnValue = TerminateExecution;
                setReturnType(VC_EVT_RET_VALUE);
                break;
            }

            default:
            {
                DBGF_TRACE("Do some stuff when Other key has been pressed");
                returnValue = TerminateExecution;
                setReturnType(VC_EVT_RET_INVALID);
                break;
            }
        }

        return returnValue;
    }

    void InputViewController::setTitle(const std::string &title)
    {
        generic::InputView *inpView = getCurrentView();
        inpView->setTitle(title);
    }

    void InputViewController::setHeader(const std::string &header)
    {
        generic::InputView *inpView = getCurrentView();
        inpView->setHeader(header);
    }

    void InputViewController::setMessage(const std::string &message)
    {
        generic::InputView *inpView = getCurrentView();
        inpView->setMessage(message);
    }

    void InputViewController::setPositiveButtonCaption(const std::string &caption)
    {
        generic::InputView *inpView = getCurrentView();
        inpView->setPositiveButtonCaption(caption);
    }

    void InputViewController::setNegativeButtonCaption(const std::string &caption)
    {
        generic::InputView *inpView = getCurrentView();
        inpView->setNegativeButtonCaption(caption);
    }

    void InputViewController::setInputDataType(INPUT_ALLOWED_DATA_TYPES type)
    {
        generic::InputView *inpView = getCurrentView();
        inpView->setInputDataType(type);
    }

    void InputViewController::setMaxSize(int inputSize)
    {
        generic::InputView *inpView = getCurrentView();
        inpView->setMaxSize(inputSize);
    }

    std::string InputViewController::getData()
    {
        return this->_val;
    }

    InputView* InputViewController::getCurrentView()
    {
        BaseView *view = getView(viewID);

        return (dynamic_cast<generic::InputView*> (view));
    }

    void InputViewController::addKeyValue(const std::string &key,
                                          const std::string &value)
    {
        InputView* view = getCurrentView();
        //view->addKeyValue(key, value);
    }

    void InputViewController::setPlaceholder(const std::string &placeholder)
    {
        generic::InputView *pView = getCurrentView();
        pView->setPlaceholder(placeholder);
    }

}
