/*
 * ScrollableImageView.cpp
 *
 *  Created on: Jul 24, 2018
 *      Author: Hisham Zaher
 */

#include "ScrollableImageView.h"

#include <log/liblog.h>
#include <html/gui.h>
#include "Framework\Core\Utilities\string_utils.h"

namespace generic {

using namespace ScrollableImageViewNS;
ScrollableImageView::ScrollableImageView() {
	init();

}
void ScrollableImageView::init() {
 	timeoutInMilliSecs = -1;
 	htmlSourceFileName = viewHtml;
}
ScrollableImageView::~ScrollableImageView() {
	// TODO Auto-generated destructor stub
}

void ScrollableImageView::Setimage(std::string aImage)
{
	values[imagepath]=aImage;
}
void ScrollableImageView::setPositiveButtonCaption(const std::string &caption) {
    setHtmlVariables(positiveButtonCaptionId, caption);
}

void ScrollableImageView::setPositiveButtonRetcode(int retcode) {
    setHtmlVariables(positiveButtonRetcodeId, utility::inttostr(retcode));
}

void ScrollableImageView::setNegativeButtonCaption(const std::string &caption) {
    setHtmlVariables(negativeButtonCaptionId, caption);
}

void ScrollableImageView::setNegativeButtonRetcode(int retcode) {
    setHtmlVariables(negativeButtonRetcodeId, utility::inttostr(retcode));
}

void ScrollableImageView::setExtraButtonCaption(const std::string &caption) {
    setHtmlVariables(extraButtonCaptionId, caption);
}

void ScrollableImageView::setExtraButtonRetcode(int retcode) {
    setHtmlVariables(extraButtonRetcodeId, utility::inttostr(retcode));
}

void ScrollableImageView::setExtraButtonStyle(ButtonStyle style) {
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

} /* namespace generic */
