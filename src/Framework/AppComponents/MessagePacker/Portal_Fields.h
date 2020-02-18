/*
 * Portal_Fields.h
 *
 *  Created on: Jul 1, 2018
 *      Author: Hisham Zaher
 */

#ifndef SRC_FRAMEWORK_APPCOMPONENTS_MESSAGEPACKER_PORTAL_FIELDS_H_
#define SRC_FRAMEWORK_APPCOMPONENTS_MESSAGEPACKER_PORTAL_FIELDS_H_

enum PORTAL_FIELDS_index {
	PF_TransactionID,
	PF_MerchantID,
	PF_Amount,
	PF_MerchantName,
	PF_TransactionDate,
	PF_TransactionTime,
	PF_Receipt,
	PF_BATCHNUMBER,
	PF_TRXTYPE,
	PF_TRXSTATE,
	PF_TID,
	PF_CARDTYPE,
	PF_AUTHCODE
};

static std::string PORTAL_FIELDS_STR[] = {
		"TransactionID",
		"MerchantID",
		"amount",
		"MerchantName",
		"TransactionDate",
		"TransactionTime",
		"Reciet",
		"BatchNumber",
		"TransactionType",
		"TransactionStatus",
		"TID",
		"CardType",
		"AuthorizationCode"
};
#endif /* SRC_FRAMEWORK_APPCOMPONENTS_MESSAGEPACKER_PORTAL_FIELDS_H_ */
