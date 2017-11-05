/*
 * AlertImageView.cpp
 *
 *  Created on: Mar 13, 2015
 *      Author: t_manojg1
 */

#include "AlertImageView.h"
#include <log/liblog.h>
#include <html/gui.h>
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Core\Utilities\JsonPacker.h"
#include "ImageValueItem.h"
#include "KeyValueItem.h"

namespace generic {

static const std::string viewHtml = "AlertImageView.html";
static const std::string extraButtonStyleId = "negative_or_positive";
static const std::string extraButtonPositiveStyle = "positive";
static const std::string extraButtonNegativeStyle = "negative";
static const std::string extraButtonSymbolId = "bttn_symbol";
static const std::string extraButtonPositiveSymbol = "o";
static const std::string extraButtonNegativeSymbol = "x";
static const std::string extraButtonAccessKeyId = "access_bttn_key";
static const std::string extraButtonPositiveAccessKey = "13";
static const std::string extraButtonNegativeAccessKey = "27";
static const std::string extraButtonCaptionId = "negative_or_positive_text";
static const std::string extraButtonRetcodeId = "bttn_negative_or_positive_retcode";
static const std::string positiveButtonRetcodeId = "bttn_positive_retcode";

AlertImageView::AlertImageView() {
    init();
}

AlertImageView::AlertImageView(const std::string &id)
 :BaseView(id, "") {
    init();
}

AlertImageView::~AlertImageView() {
}

void AlertImageView::init() {
 	timeoutInMilliSecs = -1;
 	htmlSourceFileName = viewHtml;
}

void AlertImageView::addKeyValue(const std::string &key, const std::string &value) {
    addKeyValue(StringPair(key, value));
}

void AlertImageView::UpdateKeyValue(const std::string &key, const std::string &value) {
    for (int i = 0; i < keyValueList.size(); i++) {
        if (keyValueList[i].first == key) {
            keyValueList[i].second = value;
            return;
        }
    }
}

void AlertImageView::addKeyValue(const StringPair &pair) {
    keyValueList.push_back(pair);
}

void AlertImageView::setKeyValues(const StringPairList &srcList) {
	keyValueList = srcList;
}

void AlertImageView::clearKeyValues() {
    keyValueList.clear();
}

void AlertImageView::preparePage() {
        DBGF_TRACE("calling prepareImageValueSet...");
        prepareImageValueSet();
}

void AlertImageView::prepareImageValueSet() {
    // convert keyValue into ImageValueItems
    std::list<utility::IConvertableToMap *> imageValueItems;

    DBGF_TRACE("prepareImageValueSet: keyValue items %d", keyValueList.size());

    StringPairList::iterator it = keyValueList.begin();
    while (it != keyValueList.end()) {
        StringPair pair = *it;
        imageValueItems.push_back(new ImageValueItem(pair.first, pair.second));
        ++it;
    }

    DBGF_TRACE("prepareImageValueSet: imageValue items %d", imageValueItems.size());

    std::string jsonString = utility::JsonPacker::ConvertToJson(imageValueItems);
    DBGF_TRACE("converted string: %s", jsonString.c_str());

    setHtmlVariables("image_value_items", jsonString);

    // dispose list
    imageValueItems.begin();
    while (!imageValueItems.empty()) {
        utility::IConvertableToMap *item = imageValueItems.back();
        imageValueItems.pop_back();
        delete item;
    }
}

void AlertImageView::setExtraButtonStyle(ButtonStyle style) {
    if (style == POSITIVE_BUTTON_STYLE) {
        setHtmlVariables(extraButtonStyleId, extraButtonPositiveStyle);
        setHtmlVariables(extraButtonSymbolId, extraButtonPositiveSymbol);
        setHtmlVariables(extraButtonAccessKeyId, extraButtonPositiveAccessKey);
    }
    else if (style == NEGATIVE_BUTTON_STYLE) {
        setHtmlVariables(extraButtonStyleId, extraButtonNegativeStyle);
        setHtmlVariables(extraButtonSymbolId, extraButtonNegativeSymbol);
        setHtmlVariables(extraButtonAccessKeyId, extraButtonNegativeAccessKey);
    }
}

void AlertImageView::setExtraButtonCaption(const std::string &caption) {
    setHtmlVariables(extraButtonCaptionId, caption);
}

void AlertImageView::setExtraButtonRetcode(int retcode) {
    setHtmlVariables(extraButtonRetcodeId, utility::inttostr(retcode));
}

void AlertImageView::setPositiveButtonRetcode(int retcode) {
	setHtmlVariables(positiveButtonRetcodeId, utility::inttostr(retcode));
}

}
