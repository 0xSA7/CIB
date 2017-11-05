/*
 * ButtonListView.cpp
 *
 *  Created on: March 12, 2015
 *      Author: gssdev
 */

#include "ButtonListView.h"
#include <log/liblog.h>
#include <html/gui.h>
#include "Framework\Core\Utilities\string_utils.h"
#include <sstream>

namespace presentation {

int MaxButtonsPerPageVX820[MAX_BUTTONS_STYLE] = {
        4, // LIMITED_LIST_STYLE                5, 6
        3, // PAGINATED_LIST_STYLE,             12, 13-14 (filtered)
        4, // LIMITED_TILE_STYLE                8
        4, // PAGINATED_TILE_STYLE              15, 16-17
        6, // PAGINATED_GRID_STYLE              18
        3, // LIMITED_IMAGE_LIST_STYLE          38
        3, // LIMITED_LIST_WBTTN_STYLE          7
        4, // LIMITED_TILE_WBTTN_STYLE          39
        4, // LIMITED_TILE_WBTTN_DBL_STYLE       9
        4, // PAGINATED_KEY_VALUE_BTTN_LIST     19
        4  // FLAT_MENU_STYLE
};

namespace ButtonListViewNS {
const std::string HTML = "ButtonListView.html";

const std::string nextPageButtonRetcodeId = "bttn_down_retcode";
const std::string prevPageButtonRetcodeId = "bttn_up_retcode";
const std::string extraButtonCaptionId = "bttn_negative";
const std::string extraButtonRetcodeId = "bttn_negative_retcode";

const std::string ScrPaginatedList = "PgnBttnsList.html";         // 12
const std::string ScrFilteredList1 = "PgnBttnsList.html";         // 13
const std::string ScrFilteredList2 = "PgnBttnsListWFltr.html";  // 14
const std::string ScrLimitedTile = "LmtBttnsTile.html";             // 8
const std::string ScrPaginatedTile = "PgnBttnsTile.html";         // 15
const std::string ScrFilteredTile1 = "PgnBttnsTile.html";         // 16
const std::string ScrFilteredTile2 = "PgnBttnsTileWFltr.html";  // 17
const std::string ScrPaginatedGrid = "PgnGridBttns.html";         // 18
const std::string ScrLimitedImgList = "LmtImgBttnsList.html";       // 38
const std::string ScrLimitedListWBttn = "LmtBttnsListWBttn.html";   // 7
const std::string ScrLimitedTileWBttn = "LmtBttnsTileWBttn.html";   // 39
const std::string ScrLimitedTileWBttnDblStyle = "LmtBttnsTileWBttn.html";     // 9
const std::string ScrPaginatedKeyValBttnStyle = "PgnKeyValBttnsList.html"; // 19

const std::string ScrFlatMenuStyle = "FlatMenuBottom.html";
const std::string buttonIdPref = "bttn_";
const std::string buttonRetcodeIdPost = "_retcode";
const std::string buttonCaptionIdPost = "_caption";
}

using namespace ButtonListViewNS;

ButtonListView::ButtonListView() {
    init();
}

ButtonListView::ButtonListView(const std::string &id): BaseView(id, "") {
    init();
}

ButtonListView::~ButtonListView() {
	cleanButtonsList();
}

void ButtonListView::init() {
	facing = BaseView::getGlobalFacing();
	//style = presentation::PAGINATED_LIST_STYLE;
	pickHtml();

	useNewControlsProcessing = false;
}

void ButtonListView::pickHtml() {
	BaseView::htmlSourceFileName = ButtonListViewNS::HTML;
}

void ButtonListView::setStyle(LimitedButtonsViewStyle style) {

	this->style = style;
	    // for now we use 820 only. Will need to use strategy to set max buttons per page on runtime
	    pageSize = MaxButtonsPerPageVX820[style];

	    pickHtml();
}

void ButtonListView::setFacing(generic::FacingType facing) {
	this->facing = facing;
	pickHtml();

}

void ButtonListView::setNextPageRetcode(int retcode) {
	setHtmlVariables(ButtonListViewNS::nextPageButtonRetcodeId, retcode);
}
void ButtonListView::setPrevPageRetcode(int retcode) {
	setHtmlVariables(ButtonListViewNS::prevPageButtonRetcodeId, retcode);
}
void ButtonListView::setExtraButtonCaption(const std::string &caption) {
	setHtmlVariables(extraButtonCaptionId, caption);
}
void ButtonListView::setExtraButtonRetcode(int retcode) {
	setHtmlVariables(extraButtonRetcodeId, retcode);
}
void ButtonListView::setExtraButtonStyle(generic::ButtonStyle style) {
	//setHtmlVariables()
}

void ButtonListView::addButton(const generic::Button &button) {
	// consider using an object instead of pointer on it
	//if (style == LIMITED_TILE_WBTTN_DBL_STYLE)
	{
		int ndx = buttons.size() + 1;
		std::stringstream ss;

		ss << buttonIdPref << ndx << buttonCaptionIdPost;
		std::string captionId = ss.str();
		ss.str(std::string());

		ss << buttonIdPref << ndx << buttonRetcodeIdPost;
		std::string retcodeId = ss.str();
		ss.str(std::string());

		values[captionId] = button.Caption;
		values[retcodeId] = utility::inttostr(button.Retcode);

	}

	generic::Button *pButton = new generic::Button(button);
	buttons.push_back(pButton);
}

void ButtonListView::addButton(const generic::ImageButton &button) {
	 //if (style == LIMITED_TILE_WBTTN_DBL_STYLE)
	{
		int ndx = buttons.size() + 1;
		
		std::stringstream ss;

		ss << buttonIdPref << ndx << buttonCaptionIdPost;
		std::string captionId = ss.str();
		ss.str(std::string());

		ss << buttonIdPref << ndx << buttonRetcodeIdPost;
		std::string retcodeId = ss.str();
		ss.str(std::string());

		values[captionId] = button.Caption;
		values[retcodeId] = utility::inttostr(button.Retcode);
	}

	generic::ImageButton *pButton = new generic::ImageButton(button);
	buttons.push_back(pButton);

}

void ButtonListView::cleanButtonsList() {
	 while (!buttons.empty()) {
		 generic::Button *button = buttons.back();
		buttons.pop_back();
		delete button;
	}

}

// temporary switch to a new controls style
void ButtonListView::useUIControls() {
	useNewControlsProcessing = true;
}
void ButtonListView::addUIButtonToList(generic::FlatMenuButton *button) {
	uiButtonsList.push_back(button);
}
void ButtonListView::clearUIButtonsList() {
	uiButtonsList.clear();
	// Don't delete buttons here. only list should be empty.

	offset = 0;
}

std::list<generic::FlatMenuButton*> ButtonListView::getVisibleUIButtons() {
	std::list<generic::FlatMenuButton*> visibleButtons;
	std::list<generic::FlatMenuButton*>::iterator it = uiButtonsList.begin();
	// we can keep the iterator on the first item on the page while doing pagination
	std::advance(it, offset);

	while (it != uiButtonsList.end()) {
		generic::FlatMenuButton *button = *it;
		visibleButtons.push_back(button);

		if (visibleButtons.size() >= pageSize) {
			break;
		}

		++it;
	}

	return visibleButtons;
}

void ButtonListView::preparePage() {
	prepareButtonsList();
}

void ButtonListView::prepareButtonsList() {
	std::list<generic::Button *>::iterator it = buttons.begin();

	std::vector<utility::IConvertableToMap *> itemVec;
	while (it != buttons.end())
	{
		generic::Button *button = *it;

		utility::StringsMap objPropertyMap = button->toMap();

		itemVec.push_back(button);

		++it;
	}

	std::string jsonString = utility::JsonPacker::ConvertToJson(itemVec);
	DBGF_TRACE("prepareButtonsList: %s", jsonString.c_str());

	setHtmlVariables("select_items", jsonString);

	adjustNavigation(buttons.size());

}

bool ButtonListView::isNextPageAvailable()
{
    return ((offset + pageSize) < buttons.size());
}

bool ButtonListView::isPrevPageAvailable()
{
    return (offset > 0);
}

}
