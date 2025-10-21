#ifdef _VRXEVO
#include <svc_net.h>
#endif
#include <sstream>

#include "Framework\Core\Events\BaseEvents.h"
#include <html/gui.h>
#include "Framework\Presentation\UI\ui.h"
#include <log/liblog.h>
#include "Framework\Core\Utilities\string_utils.h"
#include <sstream>
#include "BaseView.h"
#include "Framework\AppComponents\Config\IConfigProvider.h"
#include "Framework\Core\PlatformSpecific\EventNames.h"
#include "Common4Views.h"

generic::FacingType BaseView::globalFacing = generic::MERCHANT_FACING;

BaseView::BaseView(std::string id, std::string htmlSourceFileName)
{
    this->viewID = id;
    this->htmlSourceFileName = htmlSourceFileName;
    //DBGF_TRACE("constructor of BaseView");
    init();
}

BaseView::BaseView()
{
    init();
}

BaseView::~BaseView()
{
//    clearUserOptions();
}

void BaseView::enableKeyboardEvents(bool enable)
{
#ifdef _VRXEVO
//	int task_id = get_task_id();
//	//DBGF_TRACE("BaseEvents::enableKeyboardEvents(%s): Set notifications for task_id: %d", enable?"true":"False", task_id);
//	vfigui::uiSetVerixNotification(task_id, enable? (EVENT_USER|EVENT_KBD) : EVENT_USER);
#endif
}

void BaseView::enableUpdateEvents(bool enable)
{
    vfigui::uiSetPropertyInt(vfigui::UI_PROP_UPDATE_EVENTS, (enable ? 1 : 0));
}

void BaseView::redrawOnRender(bool enable)
{
    // TODO: this causes crash on E355 when work with quick search
    // http://jira.verifone.com:8080/browse/ADKGUI-489
	//vfigui::uiSetPropertyInt(vfigui::UI_PROP_KEEP_DISPLAY, enable? 0 : 1);
}


std::string BaseView::getID()
{
    return this->viewID;
}

void BaseView::setRegion(int regionId)
{
    this->regionId = regionId;
}

int BaseView::getRegion()
{
    return regionId;
}

int BaseView::getRequestId()
{
    return uiRequestId;
}

/*void BaseView::addUserOption(UserOption *userOption)
{
    if (!userOption)
    {
        // Error the pointer is null
        return;
    }

    // Add the option to the list
    userOptionList.push_back(userOption);
}

void BaseView::clearUserOptions()
{
    while (!userOptionList.empty())
    {
        UserOption* obj = userOptionList.back();
        userOptionList.pop_back();
        delete obj;
    }

    offset = 0;
}*/

void BaseView::show()
{
    //DBGF_TRACE("show: request to show");
    // Invoke the method to display the HTML
    /*if (htmlModifier != NULL)
    {
        std::vector<UserOption *>::iterator it;
        it = userOptionList.begin();
        while (it != userOptionList.end())
        {
            UserOption *userOption = *it;

            bool isEnabled = htmlModifier->checkElementEnabled(this->getID(),
                    userOption->getElementId());
            userOption->setIsEnabled(isEnabled);
            bool isVisible = htmlModifier->checkElementVisible(this->getID(),
                    userOption->getElementId());
            userOption->setIsVisible(isVisible);

            it++;
        }
    }*/

    showPage();
}

/*void BaseView::setHtmlModifier(IHtmlModifier *htmlModifier)
{
    this->htmlModifier = htmlModifier;
}*/

void BaseView::setHtmlSourceFileName(std::string fileName)
{
    this->htmlSourceFileName = fileName;
}

std::string BaseView::getHtmlSourceFileName()
{
    return this->htmlSourceFileName;
}

void BaseView::refresh()
{
    showPage();
}


/* This is a virtual function, that can be overridden in Child class
 *
 */
void BaseView::preparePage()
{
//	// build list of buttons
//	std::vector<UserOption *>::iterator it;
//	ui::SelectItemArray buttons;
//	std::vector<UserOption *> dynamicButtons;
//
//	// process not dynamic buttons
//	it = userOptionList.begin();
//
//	//DBGF_TRACE("BaseView::preparePage: user options count %d", userOptionList.size());
//
//	while (it != userOptionList.end())
//	{
//		UserOption *userOption = *it;
//
//		if (!userOption->getIsDynamic())
//		{
//			std::ostringstream ostream;
//			ostream << userOption->getReturnCode();
//			values[userOption->getElementId() + "_retcode"] = ostream.str();
//		}
//		it++;
//	}
//
//	// pick only dynamic buttons
//	it = userOptionList.begin();
//	while (it != userOptionList.end())
//	{
//		UserOption *userOption = *it;
//
//		if (userOption->getIsDynamic())
//		{
//			dynamicButtons.push_back(userOption);
//		}
//		it++;
//	}
//
//	//DBGF_TRACE("BaseView::preparePage - dynamicButtons size %d", dynamicButtons.size());
//	// if we need a pagination
//	it = dynamicButtons.begin();
//	if (dynamicButtons.size() > pageSize)
//	{
//		it += offset;
//		////DBGF_TRACE("offset is %d", offset);
//	}
//
//	//DBGF_TRACE("Adding buttons to the list");
//	while (it != dynamicButtons.end())
//	{
//		UserOption *userOption = *it;
//		ui::SelectItem item = ui::SelectItem(userOption->getLabel(),
//				userOption->getKey(),
//				userOption->getReturnCode(),
//				userOption->getIsEnabled());
//		item.m_image = userOption->getImage();
//		buttons.push_back(item);
//		//DBGF_TRACE("BaseView::preparePage - Button added %s", userOption->getLabel().c_str());
//		it++;
//
//		if (buttons.size() >= pageSize)
//		{
//			break;
//		}
//	}
//
//	//DBGF_TRACE("before adjust navigation. buttons size %d", buttons.size());
//	adjustNavigation(dynamicButtons.size());
//
//	//DBGF_TRACE("BaseView::preparePage - bttn_prev_page_enability %s", values[button_prev_page_id].c_str());
//	//DBGF_TRACE("BaseView::preparePage - bttn_next_page_enability %s", values[button_next_page_id].c_str());
//
//	ui::direct::fill_selection_values(values, buttons, NULL, "", "", 0);
}

void BaseView::init()
{
	mResult = vfigui::UI_ERR_INVALID;
    offset = 0;
    regionId = defaultRegion;
    // default page size in case we have a buttons list
    pageSize = 4;
    uiRequestId = 0;
//    this->htmlModifier = NULL;
    setBackButtonStatus(generic::DISABLE_BUTTON);

    // Set the timeout for the page display
    int timeoutInSecs = 0;
    this->timeoutInMilliSecs = 0;
	setImagePath();
}

void BaseView::setImagePath() 
{
	setHtmlVariables(img_path_key, img_path_value);
}

void BaseView::adjustNavigation(unsigned int itemCnt)
{
    if (isPrevPageAvailable())
    {
        values[button_prev_page_id] = generic::constEnabled;
    }
    else
    {
        values[button_prev_page_id] = generic::constDisabled;
    }

    if (isNextPageAvailable())
    {
        values[button_next_page_id] = generic::constEnabled;
    }
    else
    {
        values[button_next_page_id] = generic::constDisabled;
    }

    /*
    // modify navigation buttons
    if (offset == 0)
    {
        values[button_prev_page_id] = generic::constDisabled;
    }
    else
    {
        values[button_prev_page_id] = generic::constEnabled;
    }

    if ((offset + pageSize) >= itemCnt)
    {
        values[button_next_page_id] = generic::constDisabled;
    }
    else
    {
        values[button_next_page_id] = generic::constEnabled;
    }
    */
}

void BaseView::showPage()
{
	if(this->timeoutInMilliSecs > 0)
		vfigui::uiSetPropertyInt(vfigui::UI_PROP_TIMEOUT, this->timeoutInMilliSecs);
	else
	{
		vfigui::uiSetPropertyInt(vfigui::UI_PROP_TIMEOUT, -1);
	}

    // Invoke cancel to clear the previous handle.
    cancel();

    //DBGF_TRACE("showPage: id %s request to show page %s", getID().c_str(), htmlSourceFileName.c_str());
    std::string fileName = htmlSourceFileName;

    /* The preparePage function prepares "values" (FormValues) that can be passed on to uiInvokeURLAsync.
     * This can be overridden by the children to give customized values based on its own view.
     */
    //DBGF_TRACE("Prepare page before showing");
    preparePage();

    int regionWidth=0;
    int regionheight=0;
    vfigui::uiGetRegionSize 	( 	regionId,
    		regionWidth,
			regionheight
    	) ;

     values["regionwidth"]=utility::inttostr(regionWidth);
     values["regionheight"]=utility::inttostr(regionheight);
    traceValues();
//    DBGF_TRACE("showPage uiInvokeURLAsync %d %s (html = %s)", regionId, getID().c_str(), fileName.c_str());
    uiRequestId = vfigui::uiInvokeURLAsync(regionId, values, fileName, BaseView::uiAsyncCallbackImpl2, this);
    if (uiRequestId < 0)
    {
        DBGF_ERROR("uiInvokeURLAsync returned an error %d", uiRequestId);
    }
//    DBGF_TRACE("RequestId %d", uiRequestId);
}

void BaseView::uiAsyncCallbackImpl(void *data, int request_id)
{
    // just a test
    BaseView *view = (BaseView *) data;
	BaseEvents* pEvents = BaseEvents::getInstance();
    if (view)
    {
        //DBGF_TRACE("uiAsyncCallbackImpl regionId %d, requestId %d", view->getRegion(), request_id);
        pEvents->signalUIEvent(view->getRegion());
}
    else
    {
        //DBGF_TRACE("uiAsyncCallbackImpl view is null %x", view);
        pEvents->signalUIEvent(0);
    }
}

void BaseView::uiAsyncCallbackImpl2(void *data, vfigui::UICBType type, vfigui::UICBData &uidata)
{
	//DBGF_TRACE("=== Result for output data ======");
	//DBGF_TRACE("Callback type = [%d]", type);
	DBGF_TRACE("type = %d, uidata.result() = [%d]", (int)type, uidata.result());

	//DBGF_TRACE("uidata.txn_id() = [%d]", uidata.txn_id());
	//DBGF_TRACE("For map uidata.value() = [%d]", uidata.value().size());
	vfigui::stringmap::iterator itr;
	for(itr = uidata.value().begin(); itr != uidata.value().end(); itr++)
	{
		//DBGF_TRACE("key = [%s], value = [%s]", itr->first.c_str(), itr->second.c_str());
	}
	//DBGF_TRACE("For map uidata.error() = [%d]", uidata.error().size());
	int cnt = 0;
	while (cnt++ < uidata.error().size())
	{
		//DBGF_TRACE("type = [%d], name = [%s]", uidata.error()[cnt].type, uidata.error()[cnt].name.c_str());
	}
	//DBGF_TRACE("=== End Result for output data ======");

	if (uidata.result() == vfigui::UI_ERR_CANCELLED)
    {
        DBGF_ERROR("Some view has been canceled for trx_id %d. ignore it as for now", uidata.txn_id());
        return;
    }

	if(type == vfigui::UI_CB_ERROR_LIST)
	{
		DBGF_ERROR("Error LIST");
		std::vector<vfigui::UIErrorEntry> &vecErrors = uidata.error();

		for(std::vector<vfigui::UIErrorEntry>::iterator itr = vecErrors.begin(); itr != vecErrors.end(); itr++)
		{
			DBGF_TRACE("type = [%d], name = [%s]", itr->type, itr->name.c_str());
		}

		return;
	}

	BaseView *view = (BaseView *) data;
	BaseEvents* pEvents = BaseEvents::getInstance();
	if (view)
	{
		if (type == vfigui::UI_CB_UPDATE)
		{
			view->setReturnValue(VC_EVT_RET_UPDATE_EVT);
		}
		else
		{
			view->setReturnValue(uidata.result());
		}
		view->setReturnValues(uidata.value());
		//DBGF_TRACE("uiAsyncCallbackImpl regionId %d, result %d", view->getRegion(), view->getReturnValue());
		pEvents->signalUIEvent(view->getRegion());
	}
	else
	{
		DBGF_ERROR("Programming error(?): uiAsyncCallbackImpl view is null %x", view);
		pEvents->signalUIEvent(0);
	}
}

/*
 * The flow needs to be able to cancel the dialog when we don't need the dialog anymore.
 * Otherwise it leaks memory (See comments for uiInvokeCancel in gui.h).
 * So this function allows the flow to cancel the View when it doesn't need anymore (eg: Splash Screen)
 */
void BaseView::cancel()
{
	//DBGF_TRACE("BaseView::cancel() view %s with req.id %d", getID().c_str(), uiRequestId);
	if (uiRequestId > 0)
    {
        vfigui::uiInvokeCancel(uiRequestId);
        uiRequestId = 0;
    }
	else
		//DBGF_TRACE("BaseView::cancel() - uiRequestId is invalid (%d)", uiRequestId);

	mResult = vfigui::UI_ERR_INVALID;
}


void BaseView::showNextPage()
{
    switchToNextPage();
    showPage();
}

void BaseView::showPrevPage()
{
    switchToPrevPage();
    showPage();
}

bool BaseView::isNextPageAvailable()
{
    // return false by default. override in derived class if needed
    return false;
}

bool BaseView::isPrevPageAvailable()
{
    // return false by default. override in derived class if needed
    return false;
}

void BaseView::switchToNextPage()
{
    if (isNextPageAvailable())
    {
        offset += pageSize;
    }
}

void BaseView::switchToPrevPage()
{
    if (isPrevPageAvailable())
    {
        offset -= pageSize;
    }
}

int BaseView::getReturnValue()
{
    return getReturnValue(100);
}

int BaseView::getReturnValue(int timeout)
{
	return mResult;
}

void BaseView::setPageSize(int pageSize)
{
    this->pageSize = pageSize;
}

void BaseView::traceValues()
{
    DBGF_TRACE("List of values %x", &values);
    ui::FormValues::iterator it = values.begin();
    while (it != values.end())
    {
        DBGF_TRACE("[%s] - %s", it->first.c_str(), it->second.c_str());
        it++;
    }
}

void BaseView::showHtmlValues()
{
    traceValues();
}

void BaseView::setBackButtonStatus(generic::ButtonStatus status)
{
    if (status == generic::ENABLE_BUTTON)
    {
        values.erase(generic::backButtonEnableId);
    }
    else if (status == generic::DISABLE_BUTTON)
    {
        setHtmlVariables(generic::backButtonEnableId, generic::constDisabled);
    }
}

generic::FacingType BaseView::getGlobalFacing()
{
    return globalFacing;
}

void BaseView::setGlobalFacing(generic::FacingType newFacing)
{
    globalFacing = newFacing;
}

void BaseView::setTitle(const std::string &title)
{
    setHtmlVariables(generic::titleId, title);
}

void BaseView::setHeader(const std::string &header)
{
    setHtmlVariables(generic::headerId, header);
}

void BaseView::setDisclaimer(const std::string &disclaimer)
{
    setHtmlVariables(generic::disclaimerId, disclaimer);
}

void BaseView::setMessage(const std::string &message)
{
    setHtmlVariables(generic::messageId, message);
}

void BaseView::setBackRetcode(int retcode)
{
    setHtmlVariables(generic::backButtonRetcodeId, retcode);
}

void BaseView::setCancelRetcode(int retcode)
{
    setHtmlVariables(generic::cancelButtonRetcodeId, retcode);
}

void BaseView::setEnterRetcode(int retcode)
{
    setHtmlVariables(generic::enterButtonRetcode, retcode);
}

void BaseView::setEnterIPNRetcode(int retcode){
    setHtmlVariables(generic::enterButtonInstapayRetcode, retcode);
}

void BaseView::setIPNShow(bool show){
	if (show)
		setHtmlVariables(generic::showButtonInstapay, "block");
	else
		setHtmlVariables(generic::showButtonInstapay, "hidden");
}

generic::FacingType BaseView::getAppFacing()
{
    return generic::MERCHANT_FACING;
}

void BaseView::setHtmlVariables(const std::string &variableName,
                                const std::string &variableValue)
{
    values[variableName] = variableValue;
}

void BaseView::setHtmlVariables(const std::string &variableName, int variableValue)
{
    values[variableName] = utility::inttostr(variableValue);
}

void BaseView::SetTimeoutInMillisecs(int value)
{
    timeoutInMilliSecs = value;
}

std::string BaseView::getHtmlVariables(const std::string &variableName)
{
    return values[variableName];
}

void BaseView::setHtmlReturnValues(const std::string htmlVar, std::string variableValue) {
	recievedValues[htmlVar] = variableValue;

}

std::string BaseView::getHtmlReturnValues(std::string htmlVar) {
	if ( recievedValues.find(htmlVar) == recievedValues.end() ) {
		return "";
	}

	return recievedValues[htmlVar];
}
