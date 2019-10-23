/*
 * SelectCurrencyView.cpp
 *
 *  Created on: Oct 14, 2019
 *      Author: aelshal
 */

#include "SelectCurrencyView.h"
#include <log/liblog.h>
#include <html/gui.h>
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Core\Utilities\JsonPacker.h"
#include "ImageValueItem.h"
#include "KeyValueItem.h"

namespace generic {

using namespace SelectCurrencyViewNS;

SelectCurrencyView::SelectCurrencyView() {
    init();
}

SelectCurrencyView::SelectCurrencyView(const std::string &id)
 :BaseView(id, "") {
    init();
}

SelectCurrencyView::~SelectCurrencyView() {
}

void SelectCurrencyView::init() {
 	timeoutInMilliSecs = -1;
 	htmlSourceFileName = viewHtml;
}

void SelectCurrencyView::setYesBttnRetcode(int retcode) {
	setHtmlVariables(yesButtonRetcodeId, retcode);
}

void SelectCurrencyView::setNoBttnRetcode(int retcode) {
	setHtmlVariables(noButtonRetcodeId, retcode);
}

void SelectCurrencyView::setForignBttnRetcode(int retcode) {
	setHtmlVariables(forignButtonRetcodeId, retcode);
}

void SelectCurrencyView::setLocalBttnRetcode(int retcode) {
	setHtmlVariables(localButtonRetcodeId, retcode);
}


void SelectCurrencyView::addKeyValue(const std::string &key, const std::string &value) {
    addKeyValue(StringPair(key, value));
}

void SelectCurrencyView::UpdateKeyValue(const std::string &key, const std::string &value) {
    for (int i = 0; i < keyValueList.size(); i++) {
        if (keyValueList[i].first == key) {
            keyValueList[i].second = value;
            return;
        }
    }
}

void SelectCurrencyView::addKeyValue(const StringPair &pair) {
    keyValueList.push_back(pair);
}

void SelectCurrencyView::setKeyValues(const StringPairList &srcList) {
	keyValueList = srcList;
}

void SelectCurrencyView::clearKeyValues() {
    keyValueList.clear();
}

void SelectCurrencyView::preparePage() {
        DBGF_TRACE("calling prepareKeyValueSet...");
        prepareKeyValueSet();

        DBGF_TRACE("calling adjustNavigation...");
        adjustNavigation(keyValueList.size());
}

bool SelectCurrencyView::isNextPageAvailable()
{
    return ((offset + pageSize) < keyValueList.size());
}

bool SelectCurrencyView::isPrevPageAvailable()
{
    return (offset > 0);
}

void SelectCurrencyView::prepareKeyValueSet() {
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

void SelectCurrencyView::setPositiveButtonCaption(const std::string &caption) {
	setHtmlVariables("bttn_positive", caption);
}

void SelectCurrencyView::setNegativeButtonCaption(const std::string &caption) {
	setHtmlVariables("bttn_negative", caption);
}

}
