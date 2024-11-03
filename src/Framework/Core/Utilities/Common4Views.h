/*
 * Common4Views.h
 *
 *  Created on: Jun 20, 2014
 *      Author: gssdev
 */

#ifndef COMMON4VIEWS_H_
#define COMMON4VIEWS_H_

#include <string>
#include <vector>

namespace generic
{

// maybe we can move that to some common place? It may be reused in some other classes
typedef std::pair<std::string, std::string> StringPair;
typedef std::pair<std::string, StringPair> StringStringPair;
typedef std::vector<StringPair> StringPairList;
typedef std::vector<StringStringPair> StringStringPairList;
enum IconType
{
    UNDEFINED_ICON_TYPE,
    CHECK_ICON,
    EXCLAMATION_ICON,
    CROSS_ICON,
    QUESTION_ICON,
};

    const std::string checkIconName = "OK";
    const std::string exclamationIconName = "attention";
    const std::string errorIconName = "error";
    const std::string questionIconName = "question";
    const std::string batchreviewIconName = "batchreview";
    const std::string batchtotalIconName = "batchtotal";
    const std::string cashoutIconName = "cashout";
    const std::string depositIconName = "deposit";
    const std::string logonIconName = "logon";
    const std::string preauthIconName = "pre-auth";
    const std::string purchaseIconName = "purchase";
    const std::string refundIconName = "refund";
    const std::string reprintsIconName = "reprints";
    const std::string settingsIconName = "settings";
    const std::string settlementIconName = "settlement";
    const std::string tipadjustIconName = "tipadjust";
    const std::string voidIconName = "void";
    const std::string voucherentryIconName = "voucherentry";

    // back button disabling
    const std::string backButtonEnableId = "disabled_back_bttn";
    const std::string constEnabled = "enabled";
    const std::string constDisabled = "disabled";

    const std::string titleId = "header_title";
    const std::string headerId = "body_header";
    const std::string messageId = "body_message";
    const std::string disclaimerId = "disclaimer";

    const std::string backButtonRetcodeId = "bttn_back_retcode";
    const std::string cancelButtonRetcodeId = "bttn_cancel_retcode";
    const std::string enterButtonRetcode = "bttn_enter_retcode";


    const std::string placeholderExpiryDate = "MM/YY";
    const std::string maskExpiryDate = "**/**";

    const std::string placeholderPhone = "000000000000000";
    const std::string maskPhone = "";
    const int maxPhoneDigits = 15;

    const std::string placeholderIP = "000.000.000.000";
    const std::string maskIP = "***.***.***.***"; // cant really require this mask. too confusing devs and users :)

    const std::string placeholderCardNumber = "0000 0000 0000 0000 000";
    const std::string maskCardNumber = "**** **** **** **** ***";

    const std::string placeholderTime = "HH:MM:SS";
    const std::string maskTime = "**:**:**";

    const std::string placeholderTerminalID = "00000000";
    //const std::string placeholderAmount = "$0.00";   // check what is the mask right now
    const std::string placeholderPort = "00000";
    const std::string placeholderServerID = "0000";
    const std::string placeholderUserID = "0000";
    const std::string placeholderCVV = "000";
    const std::string placeholderSTAN = "000000";
    const std::string placeholderAuthID = "00000000";
    const std::string placeholderNII = "000";


enum FacingType
{
    UNDEFINED_FACING,
    MERCHANT_FACING,
    CUSTOMER_FACING
};

enum ButtonStyle
{
    POSITIVE_BUTTON_STYLE,
    NEGATIVE_BUTTON_STYLE
};

enum Alignment
{
    LEFT_ALIGNMENT,
    RIGHT_ALIGNMENT
};

enum ButtonStatus
{
    ENABLE_BUTTON,
    DISABLE_BUTTON
};

}

#endif /* COMMON4VIEWS_H_ */
