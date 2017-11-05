/*
 * intents_common.h
 *
 *  Created on: 2013. gada 23. maijs
 *      Author: vladislavsz1
 */

#ifndef INTENTS_COMMON_H_
#define INTENTS_COMMON_H_

#include "ui.h"

namespace ui
{

/**
 * @brief Common business function (intent) tags
 */
namespace common
{

static const Intent PleaseWait = 1;
static const Intent AmountConfirmation = 2;
static const Intent ApplicationSelection = 3;
static const Intent DemoHostResponseSelection = 4;
static const Intent DemoHostReferalBankResponse = 5;
static const Intent PinEntryRetry = 6;
static const Intent PinEntryLastTry = 7;
static const Intent ConfirmPrintout = 8;
static const Intent Printing = 9;
static const Intent PleaseRemoveCard = 10;
static const Intent PrinterError = 11;
static const Intent OutOfPaperAddPaper = 12;
static const Intent DebugMsg = 14;
static const Intent GenericError = 15;
static const Intent ProvideCard = 16;
static const Intent HostResponse = 17;
static const Intent GenericMsg = 18;
static const Intent TransactionFinished = 19;
static const Intent Signature = 20;
static const Intent GenericWarning = 21;
static const Intent Track2Data = 22;
static const Intent MethodNotAvailable = 23;
static const Intent UseAnotherMethod = 24;
static const Intent TransactionNotPossible = 25;
static const Intent CheckMobileAndRetap = 26;
static const Intent TransactionTerminated = 27;
static const Intent VISA_AOSA = 28;
static const Intent MembershipNumber = 29;
static const Intent PINEntry = 30;
static const Intent SelectPaymentType = 31;
}
}

#endif /* INTENTS_COMMON_H_ */
