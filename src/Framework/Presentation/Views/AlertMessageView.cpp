/*
 * AlertMessageView.cpp
 *
 *  Created on: Mar 13, 2015
 *      Author: t_manojg1
 */

#include "AlertMessageView.h"
#include <log/liblog.h>
#include <html/gui.h>
#include "Framework\Core\Utilities\string_utils.h"

namespace generic {

using namespace AlertMessageViewNS;

AlertMessageView::AlertMessageView() {
    init();
}

AlertMessageView::AlertMessageView(const std::string &id)
 :BaseView(id, "") {
    init();
}

AlertMessageView::~AlertMessageView() {
}

void AlertMessageView::init() {
 	timeoutInMilliSecs = -1;
 	htmlSourceFileName = viewHtml;
}

void AlertMessageView::setIconType(IconType iconType) {
    if (iconType == CHECK_ICON)
        values[iconNameId] = checkIconName;
    else if (iconType == EXCLAMATION_ICON)
        values[iconNameId] = exclamationIconName;
    else if (iconType == CROSS_ICON)
        values[iconNameId] = errorIconName;
    else if (iconType == QUESTION_ICON)
        values[iconNameId] = questionIconName;
}

void AlertMessageView::setPositiveButtonCaption(const std::string &caption) {
    setHtmlVariables(positiveButtonCaptionId, caption);
}

void AlertMessageView::setPositiveButtonRetcode(int retcode) {
    setHtmlVariables(positiveButtonRetcodeId, utility::inttostr(retcode));
}

void AlertMessageView::setNegativeButtonCaption(const std::string &caption) {
    setHtmlVariables(negativeButtonCaptionId, caption);
}

void AlertMessageView::setNegativeButtonRetcode(int retcode) {
    setHtmlVariables(negativeButtonRetcodeId, utility::inttostr(retcode));
}

void AlertMessageView::setExtraButtonCaption(const std::string &caption) {
    setHtmlVariables(extraButtonCaptionId, caption);
}

void AlertMessageView::setExtraButtonRetcode(int retcode) {
    setHtmlVariables(extraButtonRetcodeId, utility::inttostr(retcode));
}

void AlertMessageView::setExtraButtonStyle(ButtonStyle style) {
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

}
