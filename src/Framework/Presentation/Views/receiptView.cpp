/*
 * receiptView.cpp
 *
 */

#include "receiptView.h"
#include <log/liblog.h>
#include <fstream>
#include <cstdlib>
#include <string.h>
#include <assert.h>

using namespace vfiapp;

// HTML Variables (these variable names are coming from main.html)
#define		TERMINAL_ID			"var_term_id"
#define		MERCHANT_ID			"var_merch_id"
#define		AMOUNT				"var_amount"
#define		STATUS				"var_status"
#define		TRX_TYPE			"var_trx_type"
#define		CARD_TYPE			"var_card_type"
#define		PAN					"var_pan"
#define		STAN				"var_stan"
#define 	DISCLAIMER			"var_disclaimer"
#define 	COPY				"var_copy"
#define 	CARD_HOLDER_NAME    "var_card_holder_name"
#define 	DATE				"var_date"
#define 	TIME				"var_time"
#define 	AUTH				"var_auth"
receiptView::receiptView(const std::string &id,
		const vfiafc::TransactionParams& params,
		transaction::GenericDataContainer * dataContainer,
		int timeout) 
		: BaseView(id, "receiptView")
{
	Init(params,dataContainer);
}

receiptView::~receiptView() {
	;
}

void receiptView::Init(const vfiafc::TransactionParams& params,transaction::GenericDataContainer * dataContainer) {

 	setHtmlSourceFileName("receipt.html");
 	SetTimeoutInMillisecs(-1);

 	std:string tempValue="";
 	dataContainer->GetDataString(TAG_ACQ_M_TID,tempValue);

 	setHtmlVariables(TERMINAL_ID, tempValue);

 	tempValue.clear();
 	dataContainer->GetDataString(TAG_ACQ_M_MID,tempValue);
	setHtmlVariables(MERCHANT_ID, tempValue);

	common::Amount txnAmt;
	dataContainer->GetDataAmount(TAG_TXN_TOTAL_AMT, txnAmt);
	double amount =  atof(txnAmt.GetValue().c_str())/100.0;
	std::ostringstream str;
	str<<amount;

	tempValue.clear();
	tempValue = str.str();
	setHtmlVariables(AMOUNT, tempValue + "   " + txnAmt.GetCurrencySymbol());



	 int txnType = common::UNDEFINED;
	dataContainer->GetDataInt( TAG_TXN_TRN_TYPE,txnType);
	if(txnType == common::PURCHASE)
		setHtmlVariables(TRX_TYPE, "Purchase");
	else
		setHtmlVariables(TRX_TYPE, "Undefined");


	setHtmlVariables(STATUS, "APPROVED");

	long stan = 0;

	dataContainer->GetDataLong(TAG_ACQ_M_STAN,stan);
	char sStan[11] ;
	memset(sStan,0,sizeof(sStan));
	sprintf(sStan,"%d",stan);
	setHtmlVariables(STAN, sStan);


	tempValue.clear();
	dataContainer->GetDataString(TAG_CARD_PAN,tempValue);
	setHtmlVariables(PAN, tempValue);

	if(tempValue[0]=='5')
	{
		setHtmlVariables(CARD_TYPE, "MASTERCARD");
	}
	else if(tempValue[0]=='4')
	{
		setHtmlVariables(CARD_TYPE, "VISA");
	}

	setHtmlVariables(DISCLAIMER, "PLEASE CREDIT THE ABOVE AMOUNT TO MY ACCOUNT, I CONFIRM RECEIPT OF MERCHANDISE INSIDE THE SHOP AND IN GOD CONDITION");

	setHtmlVariables(COPY, "MERCHANT COPY");

	tempValue.clear();
	dataContainer->GetDataString(TAG_CARD_CARDHOLDER_NAME,tempValue);
	setHtmlVariables(CARD_HOLDER_NAME, tempValue);

	time_t t = time(0);
	struct tm *dateTime = ::localtime(&t);
	assert(dateTime != NULL);

	dateTime->tm_mon += 1;
	dateTime->tm_year += 1900;
	char buffer[11] ;
	memset(buffer,0,sizeof(buffer));
	sprintf(buffer,"%d-%d-%d",dateTime->tm_year,dateTime->tm_mon,dateTime->tm_mday);
	setHtmlVariables(DATE, buffer);

	memset(buffer,0,sizeof(buffer));
	sprintf(buffer,"%d:%d:%d",dateTime->tm_hour,dateTime->tm_min,dateTime->tm_sec);
	setHtmlVariables(TIME, buffer);

	tempValue.clear();
	dataContainer->GetDataString(TAG_ACQ_M_AUTH_CODE,tempValue);
	setHtmlVariables(AUTH, tempValue);

}
