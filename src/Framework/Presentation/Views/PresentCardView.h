/*
 * PresentCardView.h
 *
 *  Created on: Apr 8, 2014
 *      Author: Alex Paniutin
 */

#ifndef PRESENTCARDVIEW_H_
#define PRESENTCARDVIEW_H_

#include <string>
#include "BaseView.h"
#include "Common4Views.h"

using namespace generic;

namespace presentCardView
{
    const std::string iconNameId = "icon_title";

    const std::string presentcardProgressId = "led_in_percent";
	const std::string progressFullItemsId = "full_items";
	const std::string progressEmptyItemsId = "empty_items";

	const std::string swipeKey = "swipe";
	const std::string tapKey = "tap";
	const std::string insertKey = "chip";

	const std::string ctlsEnabilityId = "ctls_enability";
	const std::string techIconsListId = "select_card_technology";
	const std::string schemIconsListId = "select_ctls_schemes";

	//const std::string htmlSource = "PresentCardScreen.html";
	const std::string ScrPresentCard = "PresentCardView.html";         // 24

	const std::string IconNameValueId = "key";
	const std::string IconSizeSufixSmall = "_small";
	const std::string IconSizeSufixLarge = "_large";

	const std::string schemaNameAE = "AmaricanExpress";
	const std::string schemaNameEftpos = "Eftpos";
    const std::string schemaNameMC = "Mastercard";
    const std::string schemaNameVisa = "Visa";
}

/**
* This class defines PresentCard view functionality, which will be used by the VCs to
* display PresentCardView HTML page.
*/
class PresentCardView: public BaseView
{
public:

	/**
	 * class constructor
	 * Constructor calls the init()
	 */
    PresentCardView();

	/**
	 * class constructor
	 * @param[in,out] title - string HTML title.
	 * @param[in,out] message - string HTML message.
	 * Constructor calls the init()
	 */
    PresentCardView(const std::string &title, const std::string &message);

	/**
	 * class destructor
	 */
    virtual ~PresentCardView();

    /*
     * Setters
     */
    void setFacing(FacingType facing);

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

protected:
    void preparePage();

private:
    void pickHTML();
    void setSchemaIconsList();


private:
    int facing;
	bool showSwipeIcon;
	bool showTapIcon;
	bool showInsertIcon;
};

#endif /* PRESENTCARDVIEW_H_ */
