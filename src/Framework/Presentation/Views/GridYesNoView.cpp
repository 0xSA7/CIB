/*
 * GridYesNoView.cpp
 *
 *  Created on: Mar 13, 2015
 *      Author: t_manojg1
 */

#include "GridYesNoView.h"
#include <log/liblog.h>
#include <html/gui.h>
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Core\Utilities\JsonPacker.h"
#include "ImageValueItem.h"
#include "KeyValueItem.h"

namespace generic {

using namespace GridYesNoViewNS;

GridYesNoView::GridYesNoView(int layout) {
    init(layout);
}

GridYesNoView::GridYesNoView(const std::string &id)
 :BaseView(id, "") {
    init(0);
}

GridYesNoView::~GridYesNoView() {
}

void GridYesNoView::init(int layout) {
 	timeoutInMilliSecs = -1;
 	if(layout == 1)
 		htmlSourceFileName = viewHtmlEPP;
 	else
 		htmlSourceFileName = viewHtml;
}

void GridYesNoView::setYesBttnRetcode(int retcode) {
	setHtmlVariables(yesButtonRetcodeId, retcode);
}

void GridYesNoView::setNoBttnRetcode(int retcode) {
	setHtmlVariables(noButtonRetcodeId, retcode);
}

void GridYesNoView::addKeyValue(const std::string &key, const std::string &value) {
    addKeyValue(StringPair(key, value));
}

void GridYesNoView::UpdateKeyValue(const std::string &key, const std::string &value) {
    for (int i = 0; i < keyValueList.size(); i++) {
        if (keyValueList[i].first == key) {
            keyValueList[i].second = value;
            return;
        }
    }
}

void GridYesNoView::addKeyValue(const StringPair &pair) {
    keyValueList.push_back(pair);
}

void GridYesNoView::setKeyValues(const StringPairList &srcList) {
	keyValueList = srcList;
}

void GridYesNoView::clearKeyValues() {
    keyValueList.clear();
}

void GridYesNoView::preparePage() {
        DBGF_TRACE("calling prepareKeyValueSet...");
        prepareKeyValueSet();

        DBGF_TRACE("calling adjustNavigation...");
        adjustNavigation(keyValueList.size());
}

bool GridYesNoView::isNextPageAvailable()
{
    return ((offset + pageSize) < keyValueList.size());
}

bool GridYesNoView::isPrevPageAvailable()
{
    return (offset > 0);
}

void GridYesNoView::prepareKeyValueSet() {
    // convert keyValue into ImageValueItems
    std::list<utility::IConvertableToMap *> keyValueItems;

    DBGF_TRACE("prepareKeyValueSet: keyValueList %d, pageSize", keyValueList.size(),pageSize);

    StringPairList::iterator it = keyValueList.begin() + offset;
    StringPairList::iterator itEnd = it + pageSize;
    while (it != itEnd && it != keyValueList.end()) {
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
    while (!keyValueItems.empty()) {
        utility::IConvertableToMap *item = keyValueItems.back();
        keyValueItems.pop_back();
        delete item;
    }
}

void GridYesNoView::setPositiveButtonCaption(const std::string &caption) {
	setHtmlVariables("bttn_positive", caption);
}

void GridYesNoView::setNegativeButtonCaption(const std::string &caption) {
	setHtmlVariables("bttn_negative", caption);
}

}
