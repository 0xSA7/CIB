/*
 * QR_Tags.h
 *
 *  Created on: Sep 7, 2019
 *      Author: Lenovo
 */

#ifndef SRC_FRAMEWORK_APPCOMPONENTS_ACQUIRER_UPG_TAGS_H_
#define SRC_FRAMEWORK_APPCOMPONENTS_ACQUIRER_UPG_TAGS_H_

#include "Framework\AppComponents\MessagePacker\QR_Fields.h"
#define TAG_UPG_AmountTrxn       					"\x5E\x00"
#define TAG_UPG_Currency							"\x5E\x01"
#define TAG_UPG_MerchantReference					"\x5E\x02"
#define TAG_UPG_TahweelQR							"\x5E\x03"
#define TAG_UPG_mVisaQR								"\x5E\x04"
#define TAG_UPG_MerchantId							"\x5E\x05"
#define TAG_UPG_TerminalId							"\x5E\x06"
#define TAG_UPG_DateTimeLocalTrxn					"\x5E\x07"
#define TAG_UPG_Validity							"\x5E\x08"
#define TAG_UPG_LoyaltyNumber						"\x5E\x09"
#define TAG_UPG_CustomerLabel						"\x5E\x0A"
#define TAG_UPG_PurposeOfTransaction				"\x5E\x0B"
#define TAG_UPG_BillNumber							"\x5E\x0C"
#define TAG_UPG_Tip									"\x5E\x0D"
#define TAG_UPG_ConvenienceFeeFixed					"\x5E\x0E"
#define TAG_UPG_ConvenienceFeePercentage			"\x5E\x0F"
#define TAG_UPG_SecureHash							"\x5E\x10"
#define TAG_UPG_Message								"\x5E\x11"
#define TAG_UPG_TxnDate								"\x5E\x12"
#define TAG_UPG_Success								"\x5E\x13"
#define TAG_UPG_ISOQR 								"\x5E\x14"
#define TAG_UPG_MName								"\x5E\x15"
#define TAG_UPG_SystemReference						"\x5E\x16"
#define TAG_UPG_NetworkReference					"\x5E\x17"
#define TAG_UPG_RefundReason						"\x5E\x18"
#define TAG_UPG_ReceiverAccountNumber				"\x5E\x19"
#define TAG_UPG_ReceiverName						"\x5E\x1A"
#define TAG_UPG_ReceiverScheme						"\x5E\x1B"
#define TAG_UPG_MobileNumber						"\x5E\x1C"
#define TAG_UPG_IsPaid								"\x5E\x1D"
#define TAG_UPG_PaidThrough							"\x5E\x1E"
#define TAG_UPG_Payer								"\x5E\x1F"
#define TAG_UPG_PayerName							"\x5E\x20"
#define TAG_UPG_Scheme								"\x5E\x21"
#define TAG_UPG_SystemTxnId							"\x5E\x22"

#define TAG_UPG_QR_IsTahweelQR					    "\x5E\x23"
#define TAG_UPG_QR_IsmVisaQR						"\x5E\x24"
//
#define TAG_UPG_HASHKEY							    "\x5E\x25"//"QR_HASHKEY"
//"\x5E\x24"
#define TAG_UPG_QR_TXN_SystemReference				"\x5E\x26"//"QR_TXN_SystemReference"
#define TAG_UPG_QR_TXN_SysRef_ToRefund              "\x5E\x27" // this tag to save systemRef ID after Paid success //--EMAD--171220--
#define TAG_UPG_QR_TXN_Orginal_SysRef               "\x5E\x28" // this tag to save The typed in case of refund trx //--EMAD--171220--
#define TAG_UPG_Transactions                        "\x5E\x29" // this tag to save The array of filter Trx
#define TAG_UPG_FAILED_MSG                          "\x5E\x30" // this tag saves the reason of failure MsG


#define TAG_UPG_FetchType											"\x5E\x31"
#define TAG_UPG_DisplayLength										"\x5E\x32"
#define TAG_UPG_DisplayStart										"\x5E\x33"
#define TAG_UPG_DateFrom											"\x5E\x35"
#define TAG_UPG_DateTo												"\x5E\x36"

#endif /* SRC_FRAMEWORK_APPCOMPONENTS_ACQUIRER_UPG_TAGS_H_ */
