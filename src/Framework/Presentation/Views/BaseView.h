/*
 * This class defines Base view functionality, which will be used by the VCs to
 * display relevant HTML pages.
 */

#ifndef _BASEVIEW_H_
#define _BASEVIEW_H_

//#include "IHtmlModifier.h"
//#include "UserOption.h"
#include "Framework\Presentation\UI\ui.h"
#include <html/gui.h>

#include <vector>
#include "Framework\Core\Events\IEvents.h"
#include "Common4Views.h"

const std::string title = "title_body";
const std::string message = "message_body";
const std::string button_ok = "bttn_ok";
const std::string button_back = "bttn_back";
const std::string button_clear = "bttn_clear";
const std::string button_enter = "bttn_enter";
const std::string button_cancel = "bttn_cancel";
const std::string button_yes = "bttn_yes";
const std::string button_no = "bttn_no";
const std::string button_up = "bttn_up";
const std::string button_down = "bttn_down";

const std::string button_next_page_id = "bttn_next_page_enability";
const std::string button_prev_page_id = "bttn_prev_page_enability";

const std::string img_path_key="img_path";
const std::string img_path_value="";

const int defaultRegion = 0;

class BaseView
{
public:
    BaseView(std::string id, std::string title, std::string message,
                std::string htmlSourceFileName);
    BaseView(std::string id, std::string htmlSourceFileName);

    BaseView();
    virtual ~BaseView();

    static void enableKeyboardEvents(bool enable);
    static void enableUpdateEvents(bool enable);
    static void redrawOnRender(bool enable);

    std::string getID();

    void setRegion(int regionId);
    int getRegion();
    int getRequestId();

    void setHtmlSourceFileName(std::string fileName);
    std::string getHtmlSourceFileName();

//    virtual void addUserOption(UserOption *userOption);
//    void clearUserOptions();

    virtual void show(); // REWORK: This should only be virtual temporarily. Once we get rid of style switching in child views, we do NOT want this to be overridden.
    void cancel();

    /*
     * this function is only for debuging
     * When we showed it once using uiInvokeAsync
     * we can handle the return value only once
     *
     */
    virtual void refresh();

//    virtual void setHtmlModifier(IHtmlModifier *htmlModifier);

    int getReturnValue();
    void setReturnValue(int retVal) { mResult = retVal; }
    int getReturnValue(int timeout);  //100 = MAGIC number

    void setReturnValues(const vfihtml::stringmap &newValues) { recievedValues = newValues; }

    std::string getHtmlReturnValues(std::string htmlVar);
    void setHtmlReturnValues(const std::string htmlVar, std::string variableValue);

    void setPageSize(int pageSize);
    /*
     * REWORK:
     * These two functions should be removed from the base view once all the
     * VCs are derived from the BVC instead of BaseVC.
     */
    virtual void showNextPage();
    virtual void showPrevPage();

    virtual bool isNextPageAvailable();
    virtual bool isPrevPageAvailable();

    void switchToPrevPage();
    void switchToNextPage();

    void setHtmlVariables(const std::string &variableName,
                                    const std::string &variableValue);
    void setHtmlVariables(const std::string &variableName, int variableValue);
    std::string getHtmlVariables(const std::string &variableName);

    void showHtmlValues();

    virtual void setBackButtonStatus(generic::ButtonStatus status);

    static generic::FacingType getGlobalFacing();
    static void setGlobalFacing(generic::FacingType facing);

    virtual void setTitle(const std::string &title);
    virtual void setHeader(const std::string &header);
    virtual void setMessage(const std::string &message);

    virtual void setDisclaimer(const std::string &disclaimer);

    virtual void setBackRetcode(int retcode);
    virtual void setCancelRetcode(int retcode);
    virtual void setEnterRetcode(int retcode);
    virtual void setEnterIPNRetcode(int retcode);
    virtual void setIPNShow(bool show);

    void SetTimeoutInMillisecs(int value);

protected:
    /* REWORK: showPage - Why is this protected? It should be private, we don't want to let the children
     * call this directly, nor override, as we call uiInvokeURLAsync in this function.
     */
    virtual void showPage();

    virtual void preparePage();
    virtual void adjustNavigation(unsigned int itemCnt);
    void traceValues();

    generic::FacingType getAppFacing();

    static generic::FacingType globalFacing;

    int regionId;
    //ui::FormValues values;
    vfihtml::stringmap values;
    // values that we are receiving from gui
    vfihtml::stringmap recievedValues;
    std::string viewID;
    std::string htmlSourceFileName;
//    std::vector<UserOption *> userOptionList;
//    IHtmlModifier *htmlModifier;
    int uiRequestId;


    // pagination support
    unsigned int offset;
    unsigned int pageSize;

    // Set the screen timeout
    int timeoutInMilliSecs;

private:
    void init();
    static void uiAsyncCallbackImpl(void *data, int request_id);
    static void uiAsyncCallbackImpl2(void *data, vfigui::UICBType type, vfigui::UICBData &uidata);
	
	/**
	 * Sets Image Path variable ("img_path") that all HTMLs expect.
	 * This is implemented in HTMMLs for E355, and will eventually be 
	 * implemented in all HTMLs)
	 */
	void setImagePath();

private:
    int mResult;

};

#endif /* _BASEVIEW_H_ */
