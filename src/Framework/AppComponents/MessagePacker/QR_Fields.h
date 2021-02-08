/*
 * QR_Fields.h
 *
 *  Created on: Sep 5, 2019
 *      Author: Lenovo
 */

#ifndef SRC_FRAMEWORK_APPCOMPONENTS_MESSAGEPACKER_QR_FIELDS_H_
#define SRC_FRAMEWORK_APPCOMPONENTS_MESSAGEPACKER_QR_FIELDS_H_

enum QR_FIELDS_index {
	QR_AmountTrxn,
	QR_Currency,
	QR_MerchantReference,
	QR_TahweelQR,
    QR_mVisaQR,
    QR_MerchantId,
	QR_TerminalId,
	QR_DateTimeLocalTrxn,
    QR_Validity,
    QR_LoyaltyNumber,
	QR_CustomerLabel,
    QR_PurposeOfTransaction,
    QR_BillNumber,
    QR_Tip,
    QR_ConvenienceFeeFixed,
    QR_ConvenienceFeePercentage,
	QR_SecureHash,
    QR_Message,
    QR_TxnDate,
	QR_Success,
    QR_ISOQR ,
	QR_MName,
	QR_SystemReference,
    QR_NetworkReference,
    QR_RefundReason,
	QR_ReceiverAccountNumber,
	QR_ReceiverName,
	QR_ReceiverScheme,
    QR_MobileNumber,
	QR_IsPaid,
	QR_PaidThrough,
	QR_Payer,
	QR_PayerName,
	QR_Scheme,
	QR_SystemTxnId,
	QR_IsTahweelQR,
	QR_IsmVisaQR,
	QR_FetchType,
	QR_DisplayLength,
	QR_DisplayStart,
	QR_FromDate,
	QR_ToDate,
	QR_TransType,
	QR_TotalCountAllTransaction,
	QR_ExternalTxnId,
	QR_TransactionId,
	QR_TxnDateTime,
	QR_IsRefund,
	QR_Transactions,
	QR_DateTransactions,
	QR_TransactionChannel,
	QR_OriginalTxnId,
	QR_Date
};
static std::string QR_FIELDS_STR[] = {

/*0*/			"AmountTrxn",  /*
							  |           		  |         |     	|    |
								AmountTrxn 		  | Integer | 1-15	| M  | The amount in piasters to be
															|     	|    |encoded at QR data and should
															|     	|    |be greater than zero
						      --------------------------------------------------------------------

							*/
/*1*/		    "Currency",     /*
								Currency   		  | Integer | 3-3 	| M  | The Transaction Currency shall
												  |         |     	|    | conform to [ISO 4217] and shall
															|	  	|    | contain the 3-digit numeric
															|	  	|    | representation of the currency.
															|	  	|    | For example, EGP is
															|	  	|    | represented by the value "818"
							--------------------------------------------------------------------
							*/
/*2*/            "MerchantReference",//			MerchantReference | String  | 0-300 | O  | Merchant Reference for this
								//													 | transaction
								//--------------------------------------------------------------------
/*3*/        	 "TahweelQR",//		TahweelQR 		  | Boolean | 4-5   | M  | QR to contain Tahweel
						//							 | merchant data
		                //--------------------------------------------------------------------

/*4*/			 "mVisaQR",//		mVisaQR 		  | Boolean | 4-5   | M  | QR to contain mVisa merchant
				  //										data
		          //--------------------------------------------------------------------
/*5*/			"MerchantId",//		MerchantId 		  | String 	| 11-18 | M  | The UPG merchant ID
		             //--------------------------------------------------------------------
/*6*/			"TerminalId",//		TerminalId 		  | String  | 6-8   | M  | The UPG terminal ID
		             //--------------------------------------------------------------------
/*7*/			"DateTimeLocalTrxn",/*	DateTimeLocalTrxn | String  | 12-12 | M  | The request execution date and
													   time with format
													   “YYMMDDHHMMSS” and it
													   should be unique per terminal
													   requests
							--------------------------------------------------------------------
							*/
/*8*/			"Validity",/*Validity 		  | String  | 0-15   | O |Transaction validity in minutes.
													  If not provided, defaults to
											    	  system default configuration
											          ConsumerMobileNumber String 0-25 O Encode consumer mobile
													  number at QR data. To prompt
													  the consumer for this value,
													  please set field value with
													  "***".
						--------------------------------------------------------------------
						*/
/*9*/			"LoyaltyNumber",/* LoyaltyNumber     | String  | 0-25   | O |Encode loyalty number at QR
													  data. To prompt the consumer
													  for this value, please set field
													  value with "***".
							--------------------------------------------------------------------
							*/
/*10*/			"CustomerLabel",/*CustomerLabel 	  | String  | 0-25   | O | Encode customer label at QR
													   data. To prompt the consumer
														for this value, please set field
														value with "***".
								--------------------------------------------------------------------
								*/
/*11*/			"PurposeOfTransaction",/*PurposeOfTransaction | String  | 0-25  | O |Encode purpose of transaction
														at QR data. To prompt the
														consumer for this value, please
														set field value with "***".
									--------------------------------------------------------------------
									*/
/*12*/			"BillNumber",/*BillNumber 	       | String  | 0-25   | O | Encode bill number at QR data.
														To prompt the consumer for
														this value, please set field value
														with "***".
							--------------------------------------------------------------------
							*/
/*13*/			"Tip",/*Tip				   |  Boolean| 4-5    | C | Encode special value at QR to
														have mobile application to
														prompt the consumer to input
														tip amount. Absent if the
														request has
														ConvenienceFeeFixed or
														ConvenienceFeePercentage
							--------------------------------------------------------------------
							*/
/*14*/			"ConvenienceFeeFixed",/*ConvenienceFeeFixed |Decimal | 1-15  | C  |The convenience fee fixed
																					amount in piasters to be
																					encoded at QR data. Absent if
																					the request Tip enabled or has
																					ConvenienceFeePercentage
									--------------------------------------------------------------------
			 	 	 	 	 	 	 */
/*15*/			"ConvenienceFeePercentage",/* ConvenienceFeePercentage | Decimal | 1-5  | C  |The convenience fee
																				percentage to be encoded at
																				QR data. Only two decimal
																				places allowed. Absent if the
																				request Tip enabled or has
																				ConvenienceFeeFixed
										--------------------------------------------------------------------
			 	 	 	 	 	 	   */
/*16*/			"SecureHash",/*SecureHash  			| String  | 20-250  | M  |	A keyed hash message
																authorization code (HMAC) is aD
							--------------------------------------------------------------------
			 	 	 	 */
/*17*/			"Message",/*Message 				  String     0-250   M  The message describes the
										 	 	 	 	 	 transaction execution result
                      */
/*18*/			"TxnDate",/*TxnDate 				  String      12-12   O The QR transaction initiation
										 	 	 	 	     	 	 	 datetime
										 	 	 	 	     	 	 	 */

/*19*/			"Success",//Success     			  Boolean      4-5    M  True, if the QR transaction initiated
						  //									 successfully
/*20*/			"ISOQR" ,//ISOQR 	                  String     150-500  M  The QR code formatted in ISO.

/*21*/			"MName", //MName       			  String      1-250   M The UPG merchant name

/*22*/			"SystemReference",/* SystemReference 		  Integer     1-10    M  QR initiated UPG transaction ID.
																						  This fields will be used at check
																						   payment status request so that in
																							success payment it enables you to
																							replace QR with transaction
																							receipt. Also, this field value is
																							encoded at QR data as Reference
																							label and consumer mobile
																							application send it back to backend
																							server for transaction
																							confirmation.
										----------------------------------------------------------------------
								*/
/*23*/			"NetworkReference",/*NetworkReference 		  String 		10-36 M Tahweel transaction ID in case of
																						original transaction is Tahweel
																						transaction. Or mVisa reference
																						number in case of original
																						transaction is mVisa transaction.
																						Absent if the request includes value
																						for TxnId
		-----------------------------------------------------------------------*/
/*24*/			"RefundReason",/* RefundReason    		String          0-250 O The refund reason
		-----------------------------------------------------------------------
*/
/*25*/			"ReceiverAccountNumber" ,/*ReceiverAccountNumber   String           9-14 O Registered
																							Consumer/Merchant Mobile
																							Number or Merchant Id for
																							Tahweel transactions and
																							masked mVisa card number
																							for mVisa transactions
		-----------------------------------------------------------------------
*/
/*26*/			"ReceiverName",/* ReceiverName 			String 			1-64 O Receiver consumer name as
																				per receiver scheme response
																				for Tahweel transactions or
																				receiver name for mVisa
																				transactions
									-----------------------------------------------------------------------
							*/
/*27*/		    "ReceiverScheme",/* ReceiverScheme 			String 			3-20 O Receiver Tahweel Scheme
															Name
									-----------------------------------------------------------------------
							*/
/*28*/			"MobileNumber", /*MobileNumber 			String 			9-14 M (consumer mobile number,
																				or merchant mobile
																				number, or Tahweel
																				merchant ID) registered at
																				Tahweel to receive the R2P
																				request
		-----------------------------------------------------------------------
*/
/*29*/			"IsPaid",/* IsPaid 					Boolean          4-5 M Transaction payment
															status
		-----------------------------------------------------------------------
*/
/*30*/			"PaidThrough",/*PaidThrough 			String 			4-50 M The source of transaction
									  	  	  	  	  	  	  execution (Card, Tahweel,
									  	  	  	  	  	  	  mVisa)

		-----------------------------------------------------------------------
*/
/*31*/			"Payer",/* Payer 					String 			9-16 O Masked card number in
																		   case of (card or mVisa)
     																	  transaction or (mobile
																			number or Tahweel
																			merchant ID) in case of
																			Tahweel transaction
		-----------------------------------------------------------------------
*/
/*32*/			"PayerName",/*PayerName 				String        0-100 O payer name that
														  	  	  	  	  	  confirmed/paid the
														  	  	  	  	  	  transaction
		-----------------------------------------------------------------------
*/
/*33*/			"Scheme",/*Scheme 					String 		  3-20  O  payer Tahweel Scheme
																			Name for Tahweel
																			transactions
		-----------------------------------------------------------------------
*/
/*34*/			"SystemTxnId", /*SystemTxnId 			String 		  10-14 O The transaction Id in UPG.
 	 	 	 	 	 	 	 	 	 	 	 	 	 	 	 	 	 	 	 	 	 	 */
/*35*/			"IsTahweelQR", /*IsTahweelQR Boolean 4-5 M True if the returned QR contain
															Tahweel block*/
/*36*/			"IsmVisaQR",/*IsmVisaQR Boolean 4-5 M True if the returned QR contain
															mVisa block*/
/*37*/          "FetchType",/*FetchType string 1-1 * 0 = Fetch by Transaction Number
                                                   * 1 = Fetch for Merchant
                                                    * 2 = Fetch within dates range
                                                                                   */

/*38*/          "DisplayLength",/*DisplayLength String 1-5 M Number of Transactions
		                                                      required to be returned for the request*/

/*39*/          "DisplayStart",/*DisplayStart String 1-5 M The index to start fetch data from*/

/*40*/          "DateFrom",/*DateFrom String 12-12 M The transaction execution date and time with format
		                                                                “yyyyMMdd” to start search from*/

/*41*/          "DateTo",/*DateTo String 12-12 M The transaction execution date and time with format
		                                                                   “yyyyMMdd” to end search to*/
/*42*/         "TransType", /*TransType String 1-25 M The transaction type (Refund or sale ) in case of Filter TRX*/

/*43*/         "TotalCountAllTransaction", /*TotalCountAllTransaction Integer 1-10 M TThe total count of returned transactions from search result*/

/*44*/         "ExternalTxnId", /*ExternalTxnId */

/*45*/         "TransactionId", /*TransactionId */

/*46*/         "TxnDateTime",    /*TxnDateTime*/

/*47*/         "IsRefund",    /*IsRefund string false or true to recognize the type of trx*/

/*48*/         "Transactions", /* *The array of transactions returned from applying search parameters*/

/*49*/         "DateTransactions", /*DateTransactions The array of the transactions */

/*50*/         "TransactionChannel", /*TransactionChannel like PaidThrough String 	4-50 M The source of transaction
									  	  	  	  	  	  	  execution (Card, Tahweel, mVisa*/

/*51*/         "OriginalTxnId",	/*OriginalTxnId		*/
/*52*/          "Date" /*Date*/
};


#endif /* SRC_FRAMEWORK_APPCOMPONENTS_MESSAGEPACKER_QR_FIELDS_H_ */
