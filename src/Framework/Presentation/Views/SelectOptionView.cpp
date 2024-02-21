/*
 * SelectCurrencyView.cpp
 *
 *  Created on: Oct 14, 2019
 *      Author: aelshal
 */

#include "SelectOptionView.h"
#include <log/liblog.h>
#include <html/gui.h>
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Core\Utilities\JsonPacker.h"
#include "ImageValueItem.h"
#include "KeyValueItem.h"

namespace generic {

using namespace SelectOptionViewNS;

SelectOptionView::SelectOptionView() {
    init();
}

SelectOptionView::SelectOptionView(const std::string &id)
 :BaseView(id, "") {
    init();
}

SelectOptionView::~SelectOptionView() {
}

void SelectOptionView::init() {
 	timeoutInMilliSecs = -1;
 	htmlSourceFileName = viewHtml;
}

void SelectOptionView::setYesBttnRetcode(int retcode) {
	setHtmlVariables(yesButtonRetcodeId, retcode);
}

void SelectOptionView::setNoBttnRetcode(int retcode) {
	setHtmlVariables(noButtonRetcodeId, retcode);
}

void SelectOptionView::setForignBttnRetcode(int retcode) {
	setHtmlVariables(forignButtonRetcodeId, retcode);
}

void SelectOptionView::setLocalBttnRetcode(int retcode) {
	setHtmlVariables(localButtonRetcodeId, retcode);
}


void SelectOptionView::addKeyValue(const std::string &key, const std::string &value) {
    addKeyValue(StringPair(key, value));
}

void SelectOptionView::UpdateKeyValue(const std::string &key, const std::string &value) {
    for (int i = 0; i < keyValueList.size(); i++) {
        if (keyValueList[i].first == key) {
            keyValueList[i].second = value;
            return;
        }
    }
}

void SelectOptionView::addKeyValue(const StringPair &pair) {
    keyValueList.push_back(pair);
}

void SelectOptionView::setKeyValues(const StringPairList &srcList) {
	keyValueList = srcList;
}

void SelectOptionView::clearKeyValues() {
    keyValueList.clear();
}

void SelectOptionView::preparePage() {
        DBGF_TRACE("calling prepareKeyValueSet...");
        prepareKeyValueSet();

        DBGF_TRACE("calling adjustNavigation...");
        adjustNavigation(keyValueList.size());
}

bool SelectOptionView::isNextPageAvailable()
{
    return ((offset + pageSize) < keyValueList.size());
}

bool SelectOptionView::isPrevPageAvailable()
{
    return (offset > 0);
}

void SelectOptionView::prepareKeyValueSet() {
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

void SelectOptionView::setPositiveButtonCaption(const std::string &caption) {
	setHtmlVariables("bttn_positive", caption);
}

void SelectOptionView::setNegativeButtonCaption(const std::string &caption) {
	setHtmlVariables("bttn_negative", caption);
}

}
