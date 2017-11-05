/*
 * StatusView.h
 *
 *  Created on: Jun 20, 2014
 */

#ifndef STATUSVIEW_H_
#define STATUSVIEW_H_

#include "BaseView.h"
#include <string>

namespace generic {

enum StatusViewStyle {
    UNDEFINED_STATUS_STYLE = 0,            //  Screens
    PRESENT_CARD_STYLE,             // 23, 24
    WAIT_STYLE,                     // 32, 33
    PROGRESS_STYLE,                 // 25, 26
    SCREEN_SAVER_STYLE,             // 27, 28
    ALERT_STYLE,                    // 41, 42
    BLANK_STYLE,
    MAX_STATUS_STYLE
};

namespace StatusViewNS {
    const std::string iconNameId = "icon_title";
	const std::string imageNameId = "image_name";
    // progress bars
    const std::string presentcardProgressId = "led_in_percent";
    const std::string progressFullItemsId = "full_items";
    const std::string progressEmptyItemsId = "empty_items";

    const std::string swipeKey = "swipe";
    const std::string tapKey = "tap";
    const std::string insertKey = "chip";

    const std::string ScrPresentCard = "PresentCard.html";         // 24
    const std::string ScrWait = "ImageView.html";                  // 33
    const std::string ScrProgress = "Progress.html";               // 26
    const std::string ScrScreenSaver = "ScreenSaver.html";         // 28
    const std::string ScrAlert = "AlertView.html";		           // 41
    const std::string ScrBlank = "Blank.html";

	const std::string ScrWaitSpinner = "wait.gif";
}

/**
* This class defines Status view functionality, which will be used by the VCs to
* display StatusView HTML page.
*/
class StatusView: public BaseView {
public:

	/**
	 * class constructor
	 * Constructor calls the init()
	 */
    StatusView();

	/**
	 * class constructor
	 * @param[in,out] id - The view id.
	 * Constructor calls the init()
	 */
    StatusView(const std::string &id);

	/**
	 * class destructor
	 */
    virtual ~StatusView();

	/**
	 *	This is a virtual function that display a dialog
	 */
    virtual void show();

	/**
	 * display a dialog
	 */
    void showAndWait();


    void setStyle(StatusViewStyle style);
    void setFacing(FacingType facing);

    /**
     * 	Sets icon type in the View HTML
     * 	@param[in] icon as IconType
     */
    void setIconType(IconType icon);
    void setProgress(int progress);

    /**
     * 	Sets visibility of the swipe icon in the View HTML
     * 	@param[in] showSwipe as boolean
     * 	true - card swipe icon is displayed
     * 	false - card swipe icon is not displayed
     */
    void setSwipeVisibility(bool showSwipe);

    /**
     * 	Sets visibility of the tab icon for contactless transaction in the View HTML
     * 	@param[in] showTap as boolean
     * 	true - card tap icon is displayed
     * 	false - card tap icon is not displayed
     */
    void setTapVisibility(bool showTap);

    /**
     * 	Sets visibility of the insert icon for contact transaction in the View HTML
     * 	@param[in] showInsert as boolean
     * 	true - card insert icon is displayed
     * 	false - card insert icon is not displayed
     */
    void setInsertVisibility(bool showInsert);

private:

    /**
     * The main place for basic view initialization
     */
    void init();
    /**
     * Based on Style and Facing selects the right html file to show
     */
    void pickHTML();

    StatusViewStyle style;
    int facing;

    bool showSwipeIcon;
    bool showTapIcon;
    bool showInsertIcon;

};

}

#endif /* STATUSVIEW_H_ */
