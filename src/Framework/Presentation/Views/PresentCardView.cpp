/*
 * PresentCardView.cpp
 *
 *  Created on: Apr 8, 2014
 *      Author: Alex Paniutin
 */

#include <log/liblog.h>
#include <html/gui.h>
//#include "UI/direct.h"
//#include "UI/ui.h"
#include "Framework\Core\Utilities\string_utils.h"
//#include "utility/JsonPacker.h"
#include <list>
#include <vector>
#include "Framework\Presentation\Views\UIControls\SingleValueItem.h"

#include "PresentCardView.h"

using namespace presentCardView;

PresentCardView::PresentCardView() : BaseView()
{
    pickHTML();
}


PresentCardView::~PresentCardView()
{
}


void PresentCardView::setFacing(FacingType facing)
{
    this->facing = facing;
    pickHTML();
}

void PresentCardView::setSwipeVisibility(bool showSwipe)
{
    showSwipeIcon = showSwipe;
}

void PresentCardView::setTapVisibility(bool showTap)
{
    showTapIcon = showTap;
}

void PresentCardView::setInsertVisibility(bool showInsert)
{
    showInsertIcon = showInsert;
}

void PresentCardView::preparePage()
{
    DBGF_TRACE("PresentCardView::preparePage()");
    std::list<utility::IConvertableToMap *> icons;

    bool isCTLSAvailable = showTapIcon;

    if (showSwipeIcon)
    {
        std::string iconName = swipeKey;
        if (isCTLSAvailable)
        {
            iconName += IconSizeSufixSmall;
        }
        else
        {
            iconName += IconSizeSufixLarge;
        }

        generic::SingleValueItem *swipeIcon = new generic::SingleValueItem(IconNameValueId, iconName);
        icons.push_back(swipeIcon);
    }

    if (showTapIcon)
    {
        setHtmlVariables(ctlsEnabilityId, generic::constEnabled);
        setSchemaIconsList();
        generic::SingleValueItem *tapIcon = new generic::SingleValueItem(IconNameValueId, tapKey);
        icons.push_back(tapIcon);
    }
    else
    {
        setHtmlVariables(ctlsEnabilityId, generic::constDisabled);
    }

    if (showInsertIcon)
    {

        std::string iconName = insertKey;
        if (isCTLSAvailable)
        {
            iconName += IconSizeSufixSmall;
        }
        else
        {
            iconName += IconSizeSufixLarge;
        }

        generic::SingleValueItem *insertIcon = new generic::SingleValueItem(IconNameValueId, iconName);
        icons.push_back(insertIcon);
        DBGF_TRACE("Request to show insert/chip");
    }
    DBGF_TRACE("icons amount: %d", icons.size());

    DBGF_TRACE("ConvertToJson...");
    std::string iconsInJson = utility::JsonPacker::ConvertToJson(icons);
    DBGF_TRACE("ConvertToJson done");
    setHtmlVariables(techIconsListId, iconsInJson);

    DBGF_TRACE("cleanup icons...");
    // cleanup
    // for some reason static objects cause crash. needs to be investigated
//    std::list<utility::IConvertableToMap *>::iterator it = icons.begin();
    while (!icons.empty())
    {
        delete icons.front();
        icons.pop_front();
    }

    DBGF_TRACE("cleanup icons done");

}

void PresentCardView::pickHTML()
{
	htmlSourceFileName = ScrPresentCard;
}

void PresentCardView::setSchemaIconsList()
{
    // This may be ina separate function like SetSchemaIconsList
    // build schemas for now.
//    std::list<utility::IConvertableToMap *> schemas;
//    schemas.push_back(new generic::SingleValueItem(IconNameValueId, schemaNameAE));
//    schemas.push_back(new generic::SingleValueItem(IconNameValueId, schemaNameEftpos));
//    schemas.push_back(new generic::SingleValueItem(IconNameValueId, schemaNameMC));
//    schemas.push_back(new generic::SingleValueItem(IconNameValueId, schemaNameVisa));
//
//    std::string schemasInJson = utility::JsonPacker::ConvertToJson(schemas);
//    setHtmlVariables(schemIconsListId, schemasInJson);
//
//    std::list<utility::IConvertableToMap *>::iterator it = schemas.begin();
//    while (it != schemas.end())
//    {
//        utility::IConvertableToMap *icon = *it;
//        delete icon;
//        schemas.pop_back();
//        ++it;
//    }
}

