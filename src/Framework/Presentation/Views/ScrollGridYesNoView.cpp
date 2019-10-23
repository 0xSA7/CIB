/*
 * ScrollGridYesNoView.cpp
 *
 *  Created on: Mar 13, 2015
 *      Author: t_manojg1
 */

#include "ScrollGridYesNoView.h"
#include <log/liblog.h>
#include <html/gui.h>
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Core\Utilities\JsonPacker.h"
#include "ImageValueItem.h"
#include "KeyValueItem.h"

namespace generic
{

using namespace ScrollGridYesNoViewNS;

ScrollGridYesNoView::ScrollGridYesNoView()
{
    init();
}

ScrollGridYesNoView::ScrollGridYesNoView(const std::string &id)
 :BaseView(id, "")
{
    init();
}

ScrollGridYesNoView::~ScrollGridYesNoView()
{
}

void ScrollGridYesNoView::init()
{
 	timeoutInMilliSecs = -1;
 	htmlSourceFileName = viewHtml;
}

void ScrollGridYesNoView::setNextPageRetcode(int retcode)
{
    setHtmlVariables(nextPageButtonRetcodeId, retcode);
}

void ScrollGridYesNoView::setPrevPageRetcode(int retcode)
{
    setHtmlVariables(prevPageButtonRetcodeId, retcode);
}

void ScrollGridYesNoView::setYesBttnRetcode(int retcode)
{
	setHtmlVariables(yesButtonRetcodeId, retcode);
}

void ScrollGridYesNoView::setNoBttnRetcode(int retcode)
{
	setHtmlVariables(noButtonRetcodeId, retcode);
}

void ScrollGridYesNoView::addKeyValue(const std::string &key, const std::string &value)
{
    addKeyValue(StringPair(key, value));
}

void ScrollGridYesNoView::UpdateKeyValue(const std::string &key, const std::string &value)
{
    for (int i = 0; i < keyValueList.size(); i++)
    {
        if (keyValueList[i].first == key)
        {
            keyValueList[i].second = value;
            return;
        }
    }
}

void ScrollGridYesNoView::addKeyValue(const StringPair &pair)
{
    keyValueList.push_back(pair);
}

void ScrollGridYesNoView::setKeyValues(const StringPairList &srcList)
{
	keyValueList = srcList;
}

void ScrollGridYesNoView::clearKeyValues()
{
    keyValueList.clear();
}

void ScrollGridYesNoView::preparePage()
{
        DBGF_TRACE("calling prepareKeyValueSet...");
        prepareKeyValueSet();

        DBGF_TRACE("calling adjustNavigation...");
        adjustNavigation(keyValueList.size());
}

bool ScrollGridYesNoView::isNextPageAvailable()
{
    return ((offset + pageSize) < keyValueList.size());
}

bool ScrollGridYesNoView::isPrevPageAvailable()
{
    return (offset > 0);
}

void ScrollGridYesNoView::prepareKeyValueSet()
{
    // convert keyValue into ImageValueItems
    std::list<utility::IConvertableToMap *> keyValueItems;

    DBGF_TRACE("prepareKeyValueSet: keyValueList %d", keyValueList.size());

    StringPairList::iterator it = keyValueList.begin() + offset;
    StringPairList::iterator itEnd = it + pageSize;
    while (it != itEnd && it != keyValueList.end())
    {
        StringPair pair = *it;
        keyValueItems.push_back(new KeyValueItem(pair.first, pair.second, RIGHT_ALIGNMENT));
        ++it;
    }

    DBGF_TRACE("prepareKeyValueSetYesNo: keyValueItems %d", keyValueItems.size());

    std::string jsonString = utility::JsonPacker::ConvertToJson(keyValueItems);
    DBGF_TRACE("converted string: %s", jsonString.c_str());

    setHtmlVariables("key_value_items", jsonString);

    // dispose list
    keyValueItems.begin();
    while (!keyValueItems.empty())
    {
        utility::IConvertableToMap *item = keyValueItems.back();
        keyValueItems.pop_back();
        delete item;
    }
}
void ScrollGridYesNoView::setPositiveButtonCaption(const std::string &caption) {
	setHtmlVariables("bttn_positive", caption);
}

void ScrollGridYesNoView::setNegativeButtonCaption(const std::string &caption) {
	setHtmlVariables("bttn_negative", caption);
}

}
