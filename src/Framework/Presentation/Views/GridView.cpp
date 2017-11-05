/*
 * GridView.cpp
 *
 *  Created on: Mar 13, 2015
 *      Author: t_manojg1
 */

#include "GridView.h"
#include <log/liblog.h>
#include <html/gui.h>
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Core\Utilities\JsonPacker.h"
#include "ImageValueItem.h"
#include "KeyValueItem.h"

namespace generic {

using namespace GridViewNS;

GridView::GridView() {
    init();
}

GridView::GridView(const std::string &id)
 :BaseView(id, "") {
    init();
}

GridView::~GridView() {
}

void GridView::init() {
 	timeoutInMilliSecs = -1;
 	htmlSourceFileName = viewHtml;
}

void GridView::addKeyValue(const std::string &key, const std::string &value) {
    addKeyValue(StringPair(key, value));
}

void GridView::UpdateKeyValue(const std::string &key, const std::string &value) {
    for (int i = 0; i < keyValueList.size(); i++) {
        if (keyValueList[i].first == key) {
            keyValueList[i].second = value;
            return;
        }
    }
}

void GridView::addKeyValue(const StringPair &pair) {
    keyValueList.push_back(pair);
}

void GridView::setKeyValues(const StringPairList &srcList) {
	keyValueList = srcList;
}

void GridView::clearKeyValues() {
    keyValueList.clear();
}

void GridView::preparePage() {
        DBGF_TRACE("calling prepareKeyValueSet...");
        prepareKeyValueSet();

        DBGF_TRACE("calling adjustNavigation...");
        adjustNavigation(keyValueList.size());
}

bool GridView::isNextPageAvailable()
{
    return ((offset + pageSize) < keyValueList.size());
}

bool GridView::isPrevPageAvailable()
{
    return (offset > 0);
}

void GridView::prepareKeyValueSet() {
    // convert keyValue into ImageValueItems
    std::list<utility::IConvertableToMap *> keyValueItems;

    DBGF_TRACE("prepareKeyValueSet: keyValueList %d", keyValueList.size());

    StringPairList::iterator it = keyValueList.begin() + offset;
    StringPairList::iterator itEnd = it + pageSize;
    while (it != itEnd && it != keyValueList.end()) {
        StringPair pair = *it;
        keyValueItems.push_back(new KeyValueItem(pair.first, pair.second, RIGHT_ALIGNMENT));
        ++it;
    }

    DBGF_TRACE("prepareImageValueSet: keyValueItems %d", keyValueItems.size());

    std::string jsonString = utility::JsonPacker::ConvertToJson(keyValueItems);
    DBGF_TRACE("converted string: %s", jsonString.c_str());

    setHtmlVariables("key_value_items", jsonString);

    // dispose list
    keyValueItems.begin();
    while (!keyValueItems.empty()) {
        utility::IConvertableToMap *item = keyValueItems.back();
        keyValueItems.pop_back();
        delete item;
    }
}


}
