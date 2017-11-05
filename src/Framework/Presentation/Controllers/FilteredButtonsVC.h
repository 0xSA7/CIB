/*
 * FilteredButtonsVC.h
 *
 *  Created on: Jul 22, 2014
 *      Author: Alex Paniutin
 */

#ifndef FILTEREDBUTTONSVC_H_
#define FILTEREDBUTTONSVC_H_

#include "ButtonsVC.h"
#include "Framework\Presentation\Views\SearchResultView.h"
#include "Framework\Presentation\Views\SearchView.h"
#include <vector>

namespace generic
{

enum FilterButtonsVCState
{
    FILTERED_BUTTONS_VC_RESULT_STATE = 1,
    FILTERED_BUTTONS_VC_QUERY_STATE
};

enum FilteredButtonsVCStyle
{
    FILTERED_LIST_STYLE = 1,            // 13-14
    FILTERED_TILE_STYLE                // 16-17
};

namespace filterButtonsVCNS
{

    // Consider using CAPS when you use consts
    // Seems like we need to move that to a separate view.
    //const std::string enteringFilterRetcodeId = "filter_retcode";
    const std::string enterOnInputRetcodeId = "input_retcode";
    //const std::string cancelingFilterRetcodeId = "bttn_cancel_filter_retcode";
    const std::string filterInactiveTextId = "filter_text";

    const std::string filterTypeId = "input_type";
    const std::string filterTypeTextValue = "text";
    const std::string filterTypeNumberValue = "number";
    const std::string filterNameId = "input_name";
    const std::string filterNameValue = "filter_input";
    const std::string filterSizeId = "input_size";
    const std::string filterSizeValue = "10";
    const std::string filterMaxLengthId = "input_maxlength";
    const std::string filterMaxLengthValue = "10";
    const std::string filterAllowCharsId = "input_allowed_chars";
    const std::string filterAllowCharsValue = "0123456789";
    const std::string filterPrecisionId = "input_precision";
    const std::string filterPrecisionValue = "0";
    const std::string filterMaskId = "input_mask";
    const std::string filterMaskValue = "";
    //const std::string enteringFilterAccessKeyId = "filter_num_key";
    //const std::string enteringFilterAccessKeyValue = "0";
    // this value has to be taken from catalog
    const std::string filterPlaceholderId = "input_placeholder";
    // this is what we will show in the input once we switched to enter mode
    const std::string filterValueId = "input_value";
    const std::string clearButtonRetcodeId = "bttn_clear_retcode";
    const std::string nextPageButtonRetcodeId = "bttn_down_retcode";
    const std::string prevPageButtonRetcodeId = "bttn_up_retcode";

    const std::string ScrTopPart =          "FlatMenuTop.html";       // top
    const std::string ScrBottomPart =       "FlatMenuBottom.html";    // bottom

    //const int filteringAccessKey = 0;
    //const int enteringFilterRetcode = -20;
    //const int leavingFilterRetcode = -21;
    const int enterOnInput = -21;
    const int undefinedRegion = -27;

    const int searchRegionId = 0;
    const int resultRegionId = 2;

    const long updateEventTimeoutMs = 650;
}

/**
 * This class is responsible to add Filtering feature to generic ButtonsVC.
 * Current VC is covering screens 13-14 and 16-17. it does not uses HTMLs directly but
 * view with appropriate style instead
 */
class FilteredButtonsVC: public generic::ButtonsVC
{
public:

	/**
	 * class constructor
	 * Constructor calls the init()
	 */
    FilteredButtonsVC();

	/**
	 * class destructor
	 */
    virtual ~FilteredButtonsVC();

    /**
     *      Sets the title in the HTML
     *      @param[in] title as string
     */
    void setTitle(const std::string &title);

    /**
     *      Sets the header in the HTML
     *      @param[in] header as string
     */
    void setHeader(const std::string &header);

    /**
     *      Sets the body message in the HTML
     *      @param[in] message as string
     */
    void setMessage(const std::string &message);

    // TOCLEAN: all those addButton has to be changed to addUIControl
    //void addButton(const Button &button);
    //void addButton(const ImageButton &button);
    //void addButton(const KeyValueButton &button);
    void addButton(FlatMenuButton *pButton);

    void clearButtons();

    FlatMenuButton* getSelectedUIButton() const;

protected:
    virtual void preExecute();
    virtual void postExecute();

    /**
     * This function handles view events appropriately
     * called whenever EVENT_USER is received. the return code is taken from getCurrentViewRetcode.
     * @param[in]  takes a retcode which is taken from current view by calling getCurrentViewRetcode
     * @param[out] returns a code from current view
     * @return returns ContinueExecution in case of continuing execution
     * 		   returns TerminateExecution in case of terminating execution
     * 		   returns returns a code from current view (list of common return codes defined in Common4Views.h)
     */
    virtual int handleUIEvent(int returnCode);

    /**
     * funtcion is called whenever EVENT_TIMER is received and the timer is for this object.
     * @param[in] takes a timer handler as a timer identifier
     */
    virtual int handleTimerEvent(long timerId);

    virtual void displayView();
    bool checkSelectedUIButton(int returnCode);

    /**
     * this function has to call currentView->getReturnCode. Since every VC may have different view(s)
     * its their responsibility to provide a return code of the current visible view.
     * @param[out] returns a code from current view
     */
    virtual int getActiveViewRetcode(int requestId);


private:
    virtual void init();

    void startSearchTimer();
    void stopSearchTimer();
    /**
     * @brief filter buttons list based of filterString
     * and add them into the view. If filterString is empty
     * it adds all the buttons.
     */
    void processFilteringButtons();
    void singleCharClear();

    vdefc::SearchView *searchPart;
    vdefc::SearchResultView *resultPart;

    std::vector<FlatMenuButton *> menuButtonsList;

    // this is only for fast removing of focus property
    FlatMenuButton *lastFocusedButton;
    FlatMenuButton *selectedUIButton;
    long updateEventTimerId;

    // THE BAD practice for syncronisation.
    bool isTimerRunning;
    std::string lastFilterString;
};

}

#endif /* FILTEREDBUTTONSVC_H_ */
