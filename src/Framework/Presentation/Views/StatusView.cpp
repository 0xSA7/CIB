/*
 * StatusView.cpp
 *
 *  Created on: Jun 20, 2014
 *      Author: gssdev
 */

#include "StatusView.h"
#include <vector>
#include <log/liblog.h>
#include <html/gui.h>
#include "Framework\Presentation\UI\direct.h"
#include "Framework\Presentation\UI\ui.h"
#include "Framework\Core\Utilities\string_utils.h"
#include "KeyValueItem.h"
#include "Framework\Core\Utilities\JsonPacker.h"


namespace generic
{

using namespace StatusViewNS;

StatusView::StatusView()
{
    init();
}

StatusView::StatusView(const std::string &id)
: BaseView(id, "")
{
    init();
}

StatusView::~StatusView()
{
}

void StatusView::init()
{
    facing = BaseView::getGlobalFacing();
    style = WAIT_STYLE;
    pickHTML();

    showSwipeIcon = false;
    showTapIcon = false;
    showInsertIcon = false;
}

void StatusView::setStyle(StatusViewStyle style)
{
    this->style = style;
    pickHTML();
}

void StatusView::setFacing(FacingType facing)
{
    this->facing = facing;
    pickHTML();
}

void StatusView::setIconType(IconType icon)
{
    if (icon == CHECK_ICON)
        values[iconNameId] = checkIconName;
    else if (icon == EXCLAMATION_ICON)
        values[iconNameId] = exclamationIconName;
    else if (icon == CROSS_ICON)
        values[iconNameId] = errorIconName;
    else if (icon == QUESTION_ICON)
        values[iconNameId] = questionIconName;
}

void StatusView::setProgress(int progress)
{
    if (style == PRESENT_CARD_STYLE)
    {
        // the possible values for pregress is 0, 25, 50, 75, 100
        if (progress == 0)
        {
            values[presentcardProgressId] = "0";
        }
        else if (progress > 0 && progress <= 25)
        {
            values[presentcardProgressId] = "25";
        }
        else if (progress > 25 && progress <= 50)
        {
            values[presentcardProgressId] = "50";
        }
        else if (progress > 50 && progress <= 75)
        {
            values[presentcardProgressId] = "75";
        }
        else if (progress > 75 && progress <= 100)
        {
            values[presentcardProgressId] = "100";
        }
    }
    else if (style == PROGRESS_STYLE)
    {
        DBGF_WARN("Calculating the progress bars %d", progress);

        int filledBars = progress / 10;
        std::vector<utility::IConvertableToMap *> filled;
        for(int i = 0; i < filledBars; ++i)
        {
            KeyValueItem *bar = new KeyValueItem();
            bar->KeyId = "text";
            bar->Key = "full";
            filled.push_back(bar);
        }
        DBGF_WARN("Filled bars %d", filled.size());

        int emptyBars = 10 - filledBars;
        std::vector<utility::IConvertableToMap *> empty;
        for(int i = 0; i < emptyBars; ++i)
        {
            KeyValueItem *bar = new KeyValueItem();
            bar->KeyId = "text";
            bar->Key = "empty";
            empty.push_back(bar);
        }
        DBGF_WARN("Empty bars %d", empty.size());

        setHtmlVariables("full_items", utility::JsonPacker::ConvertToJson(filled));
        setHtmlVariables("empty_items", utility::JsonPacker::ConvertToJson(empty));

        // clear heap memory;

        while(!filled.empty())
        {
            utility::IConvertableToMap *item = filled.back();
            filled.pop_back();
            delete item;
        }

        while(!empty.empty())
        {
            utility::IConvertableToMap *item = empty.back();
            empty.pop_back();
            delete item;
        }
    }

}

void StatusView::setSwipeVisibility(bool showSwipe)
{
    showSwipeIcon = showSwipe;
}

void StatusView::setTapVisibility(bool showTap)
{
    showTapIcon = showTap;
}

void StatusView::setInsertVisibility(bool showInsert)
{
    showInsertIcon = showInsert;
}

void StatusView::pickHTML()
{
    switch (style)
    {
    case PRESENT_CARD_STYLE:
        htmlSourceFileName = ScrPresentCard;
        break;
    case WAIT_STYLE:
    {
        htmlSourceFileName = ScrWait;
        setHtmlVariables(imageNameId, ScrWaitSpinner);
    }
        break;
    case PROGRESS_STYLE:
        htmlSourceFileName = ScrProgress;
        break;
    case SCREEN_SAVER_STYLE:
    	htmlSourceFileName = ScrScreenSaver;
        break;
    case ALERT_STYLE:
        htmlSourceFileName = ScrAlert;
        break;
    case BLANK_STYLE:
        htmlSourceFileName = ScrBlank;
        break;
    default:
        DBGF_WARN("The selected style is not supported %d", style);
        break;
    }
}

void StatusView::show()
{

    //std::string fileName = ui::direct::resolve_file_name(htmlSourceFileName.c_str(), NULL);
    std::string fileName = htmlSourceFileName;

    ui::SelectItemArray icons;
    ui::SelectItem swipeItem("", swipeKey);
    ui::SelectItem tapItem("", tapKey);
    ui::SelectItem insertItem("", insertKey);

    if(showTapIcon)
    {
        icons.push_back(tapItem);
        DBGF_TRACE("Request to show tap");
    }

    if(showInsertIcon)
    {
        icons.push_back(insertItem);
        DBGF_TRACE("Request to show insert/chip");
    }

    if(showSwipeIcon)
    {
        icons.push_back(swipeItem);
        DBGF_TRACE("Request to show swipe");
    }

    DBGF_TRACE("icons amount: %d", icons.size());

    ui::direct::fill_selection_values(values, icons, NULL, "", "", 0);
    // builds the array of icons

//    traceValues();
//    DBGF_TRACE("showPage Invoking guiserver API uiInvokeURLAsync %s reg %d", fileName.c_str(), regionId);
    uiRequestId = vfigui::uiInvokeURLAsync(regionId, values, fileName, NULL, NULL);
    if (uiRequestId < 0)
    {
        DBGF_ERROR("uiInvokeURLAsync returned an error %d", uiRequestId);
    }
//    DBGF_TRACE("uiInvokeURLAsync returned %d", uiRequestId);
}

void StatusView::showAndWait()
{

    std::string fileName = ui::direct::resolve_file_name(htmlSourceFileName.c_str(), NULL);

    ui::SelectItemArray icons;
    ui::SelectItem swipeItem("", swipeKey);
    ui::SelectItem tapItem("", tapKey);
    ui::SelectItem insertItem("", insertKey);

    if(showTapIcon)
    {
        icons.push_back(tapItem);
        DBGF_TRACE("Request to show tap");
    }

    if(showInsertIcon)
    {
        icons.push_back(insertItem);
        DBGF_TRACE("Request to show insert/chip");
    }

    if(showSwipeIcon)
    {
        icons.push_back(swipeItem);
        DBGF_TRACE("Request to show swipe");
    }

    DBGF_TRACE("icons amount: %d", icons.size());

    traceValues();
    DBGF_TRACE("showPage Invoking guiserver API uiInvokeURLAsync %s", fileName.c_str());
    uiRequestId = vfigui::uiInvokeURL(regionId, values, fileName.c_str(), NULL, NULL);
}

}
