/*
 * AlertYesNoView.cpp
 *
 *  Created on: Mar 13, 2015
 *      Author: t_manojg1
 */

#include "AlertYesNoView.h"
#include <log/liblog.h>
#include <html/gui.h>
#include "Framework\Core\Utilities\string_utils.h"

namespace generic {

using namespace AlertYesNoViewNS;

AlertYesNoView::AlertYesNoView() {
    init();
}

AlertYesNoView::AlertYesNoView(const std::string &id)
 :BaseView(id, "") {
    init();
}

AlertYesNoView::~AlertYesNoView() {
}

void AlertYesNoView::init() {
 	timeoutInMilliSecs = -1;
 	htmlSourceFileName = viewHtml;
}

void AlertYesNoView::setIconType(IconType iconType) {
    if (iconType == CHECK_ICON)
        values[iconNameId] = checkIconName;
    else if (iconType == EXCLAMATION_ICON)
        values[iconNameId] = exclamationIconName;
    else if (iconType == CROSS_ICON)
        values[iconNameId] = errorIconName;
    else if (iconType == QUESTION_ICON)
        values[iconNameId] = questionIconName;
}

void AlertYesNoView::setPositiveButtonCaption(const std::string &caption) {
    setHtmlVariables(positiveButtonCaptionId, caption);
}

void AlertYesNoView::setPositiveButtonRetcode(int retcode) {
    setHtmlVariables(positiveButtonRetcodeId, utility::inttostr(retcode));
}

void AlertYesNoView::setNegativeButtonCaption(const std::string &caption) {
    setHtmlVariables(negativeButtonCaptionId, caption);
}

void AlertYesNoView::setNegativeButtonRetcode(int retcode) {
    setHtmlVariables(negativeButtonRetcodeId, utility::inttostr(retcode));
}

}
