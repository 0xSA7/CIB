/*
 * IPN_Fields.h
 *
 *  Created on: 17 July 2024
 *
 */

#ifndef SRC_FRAMEWORK_APPCOMPONENTS_MESSAGEPACKER_IPN_FIELDS_H_
#define SRC_FRAMEWORK_APPCOMPONENTS_MESSAGEPACKER_IPN_FIELDS_H_

#include "map"

enum IPN_FIELDS_index {

	IPN_api_key,
	IPN_terminal_id,
	IPN_merchant_id,
	IPN_currency,
	IPN_amount_cents,
	IPN_gateway_type,
	IPN_integration_type,
	IPN_terminal_integration,
	// IPN_source_identifier,
	// IPN_source_is_qrcode,
	// IPN_source_subtype,
	IPN_payment_token,
	IPN_transaction,

	IPN_success,
	IPN_message,
	IPN_qr_code,
	// IPN_data_validity,
	// IPN_data_paid_tip,
	// IPN_data_convenience_fees,
	// IPN_data_tip,
	// IPN_data_payer_address,
	// IPN_data_merchant_ref_number,
	// IPN_data_paid_amount,
	// IPN_data_customer_ref_num,
	IPN_source,
	IPN_data,
	IPN_id,
	IPN_transaction_id,
	IPN_pending,
	IPN_merchant_reference,
	IPN_original_transaction,
	IPN_additional_reference
};

static std::string IPN_FIELDS_STR[] = {

/*0*/	"api_key",/*
		--------------------------------------------------------------------
*/
/*1*/	"terminal_id",/*
		--------------------------------------------------------------------
*/
/*2*/	"merchant_id",/*
		--------------------------------------------------------------------
*/
/*3*/	"currency",/*
		--------------------------------------------------------------------
*/
/*4*/	"amount_cents",/*
		--------------------------------------------------------------------
*/
/*5*/	"gateway_type",/*
		--------------------------------------------------------------------
*/
/*6*/	"integration_type",/*
		--------------------------------------------------------------------
*/
/*7*/	"terminal_integration",/*
		--------------------------------------------------------------------
*/
/*8*/	"payment_token",/*
		--------------------------------------------------------------------
*/
/*9*/	"transaction",/*
		--------------------------------------------------------------------
*/
/*10*/	"success",/*
		--------------------------------------------------------------------
*/
/*11*/	"message",/*
		--------------------------------------------------------------------
*/
/*12*/	"qr_code",/*
		--------------------------------------------------------------------
*/
/*13*/	"source",/*
		--------------------------------------------------------------------
*/
/*14*/	"data",/*
		--------------------------------------------------------------------
*/
/*15*/	"id",/*
		--------------------------------------------------------------------
*/
/*16*/	"transaction_id",/*
		--------------------------------------------------------------------
*/
/*17*/	"pending",/*
		--------------------------------------------------------------------
*/
/*18*/	"merchant_reference",/*
		--------------------------------------------------------------------
*/
/*19*/	"original_transaction",/*
		--------------------------------------------------------------------
*/
/*20*/	"additional_reference",/*
		--------------------------------------------------------------------
*/
};

enum IPN_data_fields{

	IPN_data_validity,
	IPN_data_paid_tip,
	IPN_data_convenience_fees,
	IPN_data_tip,
	IPN_data_payer_address,
	IPN_data_merchant_ref_number,
	IPN_data_paid_amount,
	IPN_data_customer_ref_num,
	IPN_data_refund_ref_num,
	IPN_data_txn_response_code,
	IPN_data_message,
	IPN_data_acquirer_merchant_id,

	IPN_last_data_element, // must be the last element in the enum

};

static std::string IPN_DATA_FIELDS_STR[] = {

	"validity",
	"paid_tip",
	"convenience_fees",
	"tip",
	"payer_address",
	"merchant_ref_number",
	"paid_amount",
	"customer_ref_num",
	"refund_ref_num",
	"txn_response_code",
	"message",
	"acquirer_merchant_id",
};

#endif /* SRC_FRAMEWORK_APPCOMPONENTS_MESSAGEPACKER_IPN_FIELDS_H_ */
