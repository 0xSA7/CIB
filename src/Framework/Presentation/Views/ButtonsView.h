/*
 * ButtonsView.h
 *
 *  Created on: Jun 17, 2014
 *      Author: Alex Paniutin
 */

#ifndef BUTTONSVIEW_H_
#define BUTTONSVIEW_H_

#include <string>
#include <list>
#include "BaseView.h"
#include "Button.h"
#include "ImageButton.h"
#include "Framework\Presentation\Views\UIControls\FlatMenuButton.h"

namespace generic {

enum ButtonsViewStyle {
    UNDEFINED_BUTTONS_STYLE = 0,    //  Screens
                                    //
    LIMITED_LIST_STYLE,             // 5    6
    PAGINATED_LIST_STYLE,           // 12   13-14 (filtered)
    PAGINATED_KEY_VALUE_BTTN_LIST,   //      19
    FLAT_MENU_STYLE,                 //
    SCROLL_LIST_STYLE,
    MAX_BUTTONS_STYLE
};

namespace ButtonsViewNS {

    const std::string nextPageButtonRetcodeId = "bttn_down_retcode";
    const std::string prevPageButtonRetcodeId = "bttn_up_retcode";
    const std::string extraButtonCaptionId = "bttn_negative";
    const std::string extraButtonRetcodeId = "bttn_negative_retcode";

    const std::string ScrLimitedList = "LmtBttnsList.html";
    const std::string ScrPaginatedList = "PgnBttnsList.html";         // 12
    const std::string ScrPaginatedKeyValBttnStyle = "PgnKeyValBttnsList.html"; // 19

    const std::string ScrFlatMenuStyle = "FlatMenuBottom.html";
    const std::string ScrScrollListStyle = "ScrollListView.html";

    // only for style 38
	const std::string buttonIdPref = "bttn_";
	const std::string buttonRetcodeIdPost = "_retcode";
	const std::string buttonCaptionIdPost = "_caption";

}

/**
* This class defines Buttons view functionality, which will be used by the VCs to
* display ButtonsView HTML page.
*/
class ButtonsView: public BaseView {
public:
	/**
	 * class constructor
	 * Constructor calls the init()
	 */
    ButtonsView();

	/**
	 * class constructor
	 * @param[in,out] id - The view id.
	 * Constructor calls the init()
	 */
    ButtonsView(const std::string &id);

    /**
     * class destructor
     */
    virtual ~ButtonsView();

    void setStyle(ButtonsViewStyle style);
    void setFacing(FacingType facing);

    /**
     * This function set the html variable return code to the next page button
     * @param[in] retcode - The result of the dialog
     */
    void setNextPageRetcode(int retcode);

    /**
     * This function set the html variable return code to the previous page button
     * @param[in] retcode - The result of the dialog
     */
    void setPrevPageRetcode(int retcode);

    /**
     * This function set the html variable displaying the extrabutton text
     * @param[in] caption - string
     */
    void setExtraButtonCaption(const std::string &caption);

    /**
     * This function set the html variable return code to the extra button
     * @param[in] retcode - The result of the dialog
     */
    void setExtraButtonRetcode(int retcode);

    /**
     * This function set the html variables depending on the button style
     * @param[in] style - ButtonStyle
     */
    void setExtraButtonStyle(ButtonStyle style);

    /**
     * This function allows the user to add button
     * @param[in] button - Button
     */
    void addButton(const Button &button);

    /**
     * Overloaded function: Just using const ImageButton for button
     */
    void addButton(const ImageButton &button);
    void cleanButtonsList();

    // temporary switch to a new controls style
    void useUIControls();


protected:
    std::list<Button *> buttons;
    int style;
    int facing;

    virtual void preparePage();
    virtual bool isNextPageAvailable();
    virtual bool isPrevPageAvailable();

    virtual void setEnterRetcode(int retcode) {}

private:

    /**
     * @brief the main place for basic view initialization
     */
    void init();
    void pickHtml();
	void prepareButtonsList();

    // this contains only uiConrols for dynamic list

    // special trigger that forces to use UIControls from uiButtonsList
    bool useNewControlsProcessing;

};

}

#endif /* BUTTONSVIEW_H_ */
