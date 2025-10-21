/*
 * QRView.cpp
 *
 *  Created on: Sep 13, 2019
 *      Author: Lenovo
 */

#include "QRView.h"

#include "Framework\Core\Utilities\string_utils.h"
namespace generic {

using namespace QRViewNS;
QRView::QRView(std::string aQRISO) {
	init(aQRISO);

}

QRView::~QRView() {

}
void QRView::init(std::string aQRISO){
	values[QRISO]=aQRISO;
	htmlSourceFileName=viewHtml;
}
void QRView::setPositiveButtonCaption(const std::string &caption) {
    setHtmlVariables(positiveButtonCaptionId, caption);
}

void QRView::setPositiveButtonRetcode(int retcode) {
    setHtmlVariables(positiveButtonRetcodeId, utility::inttostr(retcode));
}

void QRView::setNegativeButtonCaption(const std::string &caption) {
    setHtmlVariables(negativeButtonCaptionId, caption);
}

void QRView::setNegativeButtonRetcode(int retcode) {
    setHtmlVariables(negativeButtonRetcodeId, utility::inttostr(retcode));
}

void QRView::setExtraButtonCaption(const std::string &caption) {
    setHtmlVariables(extraButtonCaptionId, caption);
}

void QRView::setExtraButtonRetcode(int retcode) {
    setHtmlVariables(extraButtonRetcodeId, utility::inttostr(retcode));
}

void QRView::setExtraButtonStyle(ButtonStyle style) {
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

void QRView::setQrAmount(std::string amount){
    htmlSourceFileName="IPNQRView.html";
	values[QrAmount] = amount;
}

void QRView::setRemianingTime(const std::string &aTime){
	    values[RemainingTime]=aTime;
}

} /* namespace RefPayApp */
