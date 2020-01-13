/*
 * ButtonsView.cpp
 *
 *  Created on: Jun 17, 2014
 *      Author: Alex Paniutin
 */

#include "ButtonsView.h"
#include <log/liblog.h>
#include <html/gui.h>
#include "Framework\Core\Utilities\string_utils.h"
#include <sstream>

namespace generic {

namespace ButtonsViewNS {

// This may depend on the device
int MaxButtonsPerPageVX820[MAX_BUTTONS_STYLE] = {
		0, // UNDEFINED_BUTTONS_STYLE
        4, // LIMITED_LIST_STYLE                5, 6
        3, // PAGINATED_LIST_STYLE,             12, 13-14 (filtered)
        4, // PAGINATED_KEY_VALUE_BTTN_LIST     19
        40,  // FLAT_MENU_STYLE
		40  //SCROLL_LIST_STYLE
};
}

using namespace ButtonsViewNS;

ButtonsView::ButtonsView() {
    init();
}

ButtonsView::ButtonsView(const std::string &id)
: BaseView(id, "") {
    init();
}

void ButtonsView::init() {
    facing = BaseView::getGlobalFacing();
    style = generic::FLAT_MENU_STYLE;//PAGINATED_LIST_STYLE;
    pickHtml();

    useNewControlsProcessing = false;
}

ButtonsView::~ButtonsView() {
    cleanButtonsList();
}

void ButtonsView::setStyle(ButtonsViewStyle style) {
    this->style = style;
    // for now we use 820 only. Will need to use strategy to set max buttons per page on runtime
    pageSize = MaxButtonsPerPageVX820[style];

    pickHtml();
}

void ButtonsView::setFacing(FacingType facing) {
    this->facing = facing;
    pickHtml();
}

void ButtonsView::setNextPageRetcode(int retcode) {
    setHtmlVariables(nextPageButtonRetcodeId, retcode);
}

void ButtonsView::setPrevPageRetcode(int retcode) {
    setHtmlVariables(prevPageButtonRetcodeId, retcode);
}

void ButtonsView::setExtraButtonCaption(const std::string &caption) {
    setHtmlVariables(extraButtonCaptionId, caption);
}

void ButtonsView::setExtraButtonRetcode(int retcode) {
    setHtmlVariables(extraButtonRetcodeId, retcode);
}

void ButtonsView::setExtraButtonStyle(ButtonStyle style) {
    //setHtmlVariables()
}

void ButtonsView::addButton(const Button &button) {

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

    Button *pButton = new Button(button);
    buttons.push_back(pButton);

}

// simply copy for now. Later Json Packer will be used
void ButtonsView::addButton(const ImageButton &button) {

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

    ImageButton *pButton = new ImageButton(button);
    buttons.push_back(pButton);
}

void ButtonsView::cleanButtonsList() {
    while (!buttons.empty()) {
        Button *button = buttons.back();
        buttons.pop_back();
        delete button;
    }
}

void ButtonsView::useUIControls() {
    useNewControlsProcessing = true;
}


void ButtonsView::pickHtml() {
    DBGF_TRACE("pickHtml: style %d, buttons %d", style, buttons.size());

    switch (style) {
    case UNDEFINED_BUTTONS_STYLE:
        break;
    case LIMITED_LIST_STYLE: // 5 6
        htmlSourceFileName = ScrLimitedList;
        break;
    case PAGINATED_LIST_STYLE: // 12 13-14 //=>PaginateListView h/cpp/html
    	htmlSourceFileName = ScrPaginatedList;
        break;
    case PAGINATED_KEY_VALUE_BTTN_LIST: //=>PaginatedKeyValView h/cpp/html
        htmlSourceFileName = ScrPaginatedKeyValBttnStyle;
        break;
    case FLAT_MENU_STYLE://=>SearchResultView h/cpp/html, and SearchView h/cpp/html for FlatMenuTop.html/BaseView
        htmlSourceFileName = ScrFlatMenuStyle;
        break;
    case SCROLL_LIST_STYLE:
    	htmlSourceFileName = ScrScrollListStyle;
    	break;
    default:
        DBGF_TRACE("Wrong style specified %d", style);
        break;
    }

    DBGF_TRACE("pickHtml: Style %d Facing %d html selected %s", style, facing, htmlSourceFileName.c_str());
}

void ButtonsView::prepareButtonsList() {
	std::list<Button *>::iterator it = buttons.begin();

//	if (buttons.size() > pageSize) {
//		std::advance(it, offset);
//	}

	std::vector<utility::IConvertableToMap *> itemVec;
	while (it != buttons.end()) {
		Button *button = *it;

		utility::StringsMap objPropertyMap = button->toMap();

		itemVec.push_back(button);
//		if (itemVec.size() >= pageSize)
//		{
//			break;
//		}

		++it;
	}

	std::string jsonString = utility::JsonPacker::ConvertToJson(itemVec,false);
	DBGF_TRACE("ButtonsView:: prepareButtonsList: %s %d", jsonString.c_str(), buttons.size());

	setHtmlVariables("select_items", jsonString);

	adjustNavigation(buttons.size());
}


void ButtonsView::preparePage() {
	prepareButtonsList();
}

bool ButtonsView::isNextPageAvailable()
{
    return ((offset + pageSize) < buttons.size());
}

bool ButtonsView::isPrevPageAvailable()
{
    return (offset > 0);
}


}
