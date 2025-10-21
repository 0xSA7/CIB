/*
 * IPNDuplicate.cpp
 *
 *  Created on: Sep 22, 2018
 *      Author: Hisham Zaher
 */

#include "IPNDuplicate.h"

#include <log/liblog.h>
#include <html/prt.h>
#include <time.h>
#include <sstream>
#include "Framework\AppComponents\Acquirer\CIBAcquirer\AcquirerError.h"
#include "Framework\AppComponents\AppComponents.h"
#include "Framework\AppComponents\Acquirer\IAcquirer.h"
#include "Framework\Core\Shared\Common.h"
#include "Framework\AppComponents\Acquirer\ProtocolError.h"

#include "Framework\Presentation\UI\Translation.h"

#include "Framework\Presentation\UI\UIDefines.h"

#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Core\Card\CardFactory.h"
#include "Framework\Core\Card\CardValidator.h"
#include "Framework\Presentation\Controllers\scrollableImageController.h"
#include "Framework/AppComponents/Acquirer/IPN_Tags.h"



#include "html/gui.h"
#include "html/jsobject.h"

#include "unistd.h"
#include "stdio.h"

#include <fstream>
	using namespace std;
	using namespace vfigui;

namespace vfiafc {

void setIPNDuplicateField(transaction::GenericDataContainer& aSourceContainer,transaction::GenericDataContainer& aDistContainer,std::string aSourceField,std::string aDestField,int aType)
{
	std::string lStrData;
	int lIntData=0;
	long lLongData=0;
	bool lBoolData=false;
	unsigned char lCharData=0;
	tm lDateTimeData;


	common::Amount lAmountdata;
    switch(aType)
    {
        case journal::BaseJournal::Integer:

            DBGF_TRACE("setIPNDuplicateField  aSourceField:%s aDestField:%s journal::BaseJournal::Integer",aSourceField.c_str(),aDestField.c_str());
            if(transaction::TAG_FOUND==aSourceContainer.GetDataInt(aSourceField,lIntData))
            	aDistContainer.SetDataInt(aDestField, lIntData);
            break;

        case journal::BaseJournal::Long:
        	DBGF_TRACE("setIPNDuplicateField  aSourceField:%s aDestField:%s journal::BaseJournal::Long",aSourceField.c_str(),aDestField.c_str());
            if(transaction::TAG_FOUND==aSourceContainer.GetDataLong(aSourceField,lLongData))
            	aDistContainer.SetDataLong(aDestField, lLongData);
            break;

        case journal::BaseJournal::Bool:

        	DBGF_TRACE("setIPNDuplicateField  aSourceField:%s aDestField:%s journal::BaseJournal::Bool",aSourceField.c_str(),aDestField.c_str());
        	if(transaction::TAG_FOUND==aSourceContainer.GetDataBool(aSourceField,lBoolData))
               aDistContainer.SetDataBool(aDestField,lBoolData);
            break;

        case journal::BaseJournal::Character:

        	DBGF_TRACE("setIPNDuplicateField  aSourceField:%s aDestField:%s journal::BaseJournal::Character",aSourceField.c_str(),aDestField.c_str());
        	if(transaction::TAG_FOUND==aSourceContainer.GetDataChar(aSourceField,lCharData))
        		aDistContainer.SetDataChar(aDestField, lCharData);
            break;

        case journal::BaseJournal::Binary:

        	DBGF_TRACE("setIPNDuplicateField  aSourceField:%s aDestField:%s journal::BaseJournal::Binary",aSourceField.c_str(),aDestField.c_str());
        	if(transaction::TAG_FOUND==aSourceContainer.GetDataBinary(aSourceField,lStrData))
        		aDistContainer.SetDataBinary(aDestField, lStrData.length(), lStrData.c_str());
            break;

        case journal::BaseJournal::Text:
        	DBGF_TRACE("setIPNDuplicateField  aSourceField:%s aDestField:%s journal::BaseJournal::Text",aSourceField.c_str(),aDestField.c_str());
        	if(transaction::TAG_FOUND==aSourceContainer.GetDataString(aSourceField,lStrData))
        	   aDistContainer.SetDataString(aDestField,lStrData);
            break;

        case journal::BaseJournal::DateAndTime:
        {
        	DBGF_TRACE("setIPNDuplicateField  aSourceField:%s aDestField:%s journal::BaseJournal::DateAndTime",aSourceField.c_str(),aDestField.c_str());
        	if(transaction::TAG_FOUND==aSourceContainer.GetDateTime(aSourceField,lDateTimeData))
        	{

        		aDistContainer.SetDateTime(aDestField, lDateTimeData);
        	}
            //DBGF_TRACE("Year: %d, Month: %d, Day: %d, Hour: %d, Minute: %d, Second: %d", dateTime.tm_year, dateTime.tm_mon, dateTime.tm_mday, dateTime.tm_hour, dateTime.tm_min, dateTime.tm_sec);
        }
            break;

        case journal::BaseJournal::Amount:
        {
        	DBGF_TRACE("setIPNDuplicateField  aSourceField:%s aDestField:%s journal::BaseJournal::Amount",aSourceField.c_str(),aDestField.c_str());
            // By default, for amount, exponent is 2 and symbol is "$"
        	if(transaction::TAG_FOUND==aSourceContainer.GetDataAmount(aSourceField,lAmountdata))
        	{
        		DBGF_TRACE("setIPNDuplicateField  lAmountdata:%ld",(long)lAmountdata);

        	    aDistContainer.SetDataAmount(aDestField, lAmountdata);
        	}
            break;
        }
    }
}
//
//IPNDuplicate::IPNDuplicate(const TransactionParams& params) : Transaction(params) {
//}
IPNDuplicate::IPNDuplicate(
		transaction::GenericDataContainer * dataContainer) :
		IPNTransaction( dataContainer) {
	m_bOnlineStarted = false;
	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	if (acquirer != NULL) {
		//--HSHM--190418--
		acquirer->FetchAcquirerConfig();
	}


}

IPNDuplicate::~IPNDuplicate() {
	// TODO Auto-generated destructor stub
	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	if (acquirer != NULL) {
		//--HSHM--190418--
		acquirer->CommitAcquirerConfig();
	}
}
void IPNDuplicate::initFields()
{

	IPNDuplicateField m_IPNDuplicateFields[]={


			{TAG_TXN_ID,TAG_TXN_ID, journal::BaseJournal::Text},
			{TAG_TXN_TRN_TYPE,TAG_TXN_TRN_TYPE					, journal::BaseJournal::Integer},
			{TAG_TXN_TRN_STATUS,TAG_TXN_TRN_STATUS                 , journal::BaseJournal::Integer},
			{TAG_TXN_TOTAL_AMT,TAG_TXN_TOTAL_AMT                  , journal::BaseJournal::Amount},
			{TAG_TXN_INFO,TAG_TXN_INFO						, journal::BaseJournal::Long},
			{TAG_TXN_HOST_DECISION,TAG_TXN_HOST_DECISION			    , journal::BaseJournal::Integer},
			{TAG_TXN_RECEIPT_INFO,TAG_TXN_RECEIPT_INFO               , journal::BaseJournal::Long},
			//{TAG_TXN_HOST_RESPONSE_RE	CEIPT_TEXT , BaseJournal::Text},
			{TAG_TXN_TRN_NAME,TAG_TXN_TRN_NAME					, journal::BaseJournal::Text},
			{TAG_TXN_BASE_AMT,TAG_TXN_BASE_AMT					, journal::BaseJournal::Amount},
			{TAG_TXN_RESULT	,TAG_TXN_RESULT					, journal::BaseJournal::Integer},
			{TAG_TXN_RECEIPT_HEADER,TAG_TXN_RECEIPT_HEADER				, journal::BaseJournal::Text},
			{TAG_TXN_RECEIPT_FOOTER,TAG_TXN_RECEIPT_FOOTER				, journal::BaseJournal::Text},
			//{TAG_TXN_CURRENCY_NAME				, BaseJournal::Text},
			{TAG_ACQ_HOST_BUSINESS_DAY,TAG_ACQ_HOST_BUSINESS_DAY			, journal::BaseJournal::Text},
			{TAG_IPN_amount_cents,TAG_IPN_amount_cents		       	, journal::BaseJournal::Text},
			{TAG_IPN_data_tip,TAG_IPN_data_tip					, journal::BaseJournal::Bool},
			{TAG_IPN_terminal_id,TAG_IPN_terminal_id				, journal::BaseJournal::Text},
			{TAG_IPN_merchant_id,TAG_IPN_merchant_id				, journal::BaseJournal::Text},
			{TAG_IPN_data_merchant_ref_number,TAG_IPN_data_merchant_ref_number	, journal::BaseJournal::Text},
			{TAG_IPN_success,TAG_IPN_success					, journal::BaseJournal::Text},
			{TAG_IPN_message,TAG_IPN_message					, journal::BaseJournal::Text},
			{TAG_IPN_data_paid_tip,TAG_IPN_data_paid_tip				, journal::BaseJournal::Text},
			//{TAG_IPN_refundAmount				, BaseJournal::Text},
			{TAG_IPN_data_payer_address,TAG_IPN_data_payer_address			, journal::BaseJournal::Text},
			{TAG_IPN_data_customer_ref_num,TAG_IPN_data_customer_ref_num		, journal::BaseJournal::Text},
			{TAG_TXN_DATE_TIME,TAG_TXN_DATE_TIME					, journal::BaseJournal::DateAndTime},
			{TAG_TXN_INFO,TAG_TXN_INFO						, journal::BaseJournal::Long},
			{TAG_IPN_transactionId,TAG_IPN_transactionId				, journal::BaseJournal::Text},
			{TAG_IPN_payment_token,TAG_IPN_payment_token				, journal::BaseJournal::Text},



//
//						{TAG_TXN_ID,TAG_TXN_PARENT_ID,journal::BaseJournal::Text},
//
//						{TAG_IPN_transactionId,TAG_IPN_transactionId,journal::BaseJournal::Text},
//						{TAG_IPN_terminal_id,TAG_IPN_terminal_id,journal::BaseJournal::Text},
//						{TAG_IPN_merchant_id,TAG_IPN_merchant_id,journal::BaseJournal::Text},
//						{TAG_IPN_currency,TAG_IPN_currency,journal::BaseJournal::Text},
//						{TAG_TXN_TRN_STATUS,TAG_TXN_TRN_STATUS, journal::BaseJournal::Integer},
//
//						{TAG_IPN_amount_cents,TAG_IPN_amount_cents,journal::BaseJournal::Amount},
//					    {TAG_IPN_gateway_type,TAG_IPN_gateway_type,journal::BaseJournal::Text},
//					    {TAG_IPN_payment_token,TAG_IPN_payment_token,journal::BaseJournal::Text},
//					    {TAG_IPN_success,TAG_IPN_success,journal::BaseJournal::Text},
//					    {TAG_IPN_message,TAG_IPN_message,journal::BaseJournal::Text},
//					    {TAG_IPN_data_paid_tip,TAG_IPN_data_paid_tip,journal::BaseJournal::Amount},
//						 //m_VoidFields.insert({TAG_TXN_PARENT_TOTAL_AMT, journal::BaseJournal::Amount);
//						{TAG_IPN_data_convenience_fees,TAG_IPN_data_convenience_fees, journal::BaseJournal::Amount},
//						//{TAG_TXN_RECEIPT_INFO,TAG_TXN_RECEIPT_INFO, journal::BaseJournal::Long);//
//						{TAG_IPN_data_payer_address,TAG_IPN_data_payer_address, journal::BaseJournal::Text},
//						{TAG_IPN_data_merchant_ref_number, TAG_IPN_data_merchant_ref_number,journal::BaseJournal::Text},
//						{TAG_IPN_data_customer_ref_num, TAG_IPN_data_customer_ref_num,journal::BaseJournal::Text},
//					    //{TAG_TXN_DATE_TIME,TAG_ACQ_PARENT_TX_DATE_TIME,journal::BaseJournal::DateAndTime},
//					    {TAG_TXN_TRN_NAME,TAG_TXN_TRN_NAME,journal::BaseJournal::Text},
//						{TAG_IPN_data_paid_amount,TAG_IPN_data_paid_amount,journal:: BaseJournal::Amount},
//						{TAG_IPN_merchant_reference,TAG_IPN_merchant_reference,journal::BaseJournal::Text},
//						{TAG_IPN_data_txn_response_code,TAG_IPN_data_txn_response_code,journal:: BaseJournal::Integer},
//						{TAG_IPN_original_transaction,TAG_IPN_original_transaction,journal::BaseJournal::Text},
//						{TAG_ACQ_M_MID,TAG_ACQ_M_MID,journal::BaseJournal::Text},
//						{TAG_ACQ_M_TID,TAG_ACQ_M_TID, journal::BaseJournal::Text},
//
//						{TAG_ACQ_TX_DATE_TIME, TAG_ACQ_TX_DATE_TIME,journal::BaseJournal::DateAndTime},
//						{TAG_ACQ_HOST_BUSINESS_DAY,TAG_ACQ_HOST_BUSINESS_DAY, journal::BaseJournal::Text},
//						//Merchant tags
//						{TAG_MER_NAME,TAG_MER_NAME,journal::BaseJournal::Text},
//						{TAG_MER_ADDRESS,TAG_MER_ADDRESS,journal::BaseJournal::Text},
//						{TAG_MER_CITY,TAG_MER_CITY,journal::BaseJournal::Text},
//						// Card related tags
//						{TAG_CARD_PAN,TAG_CARD_PAN,journal::BaseJournal::Text},
//						{TAG_CARD_LABEL,TAG_CARD_LABEL,journal::BaseJournal::Text},
//						{TAG_CARD_MANUAL_ENTRY_TYPE,TAG_CARD_MANUAL_ENTRY_TYPE,journal::BaseJournal::Integer},
//						{TAG_CARD_ISSUER_NAME,TAG_CARD_ISSUER_NAME,journal::BaseJournal::Text},
//						{TAG_CARD_ISSUER_ID,TAG_CARD_ISSUER_ID,journal::BaseJournal::Integer},
//						{TAG_CARD_ENTRY_MODE,TAG_CARD_ENTRY_MODE,journal::BaseJournal::Integer},
//						{TAG_CARD_SERVICE_CODE,TAG_CARD_SERVICE_CODE,journal::BaseJournal::Binary},
//						{TAG_CARD_CARDACCOUNT_TYPE,TAG_CARD_CARDACCOUNT_TYPE,journal::BaseJournal::Character},
//						//{TAG_CARD_CARD_TYPE,TAG_CARD_CARD_TYPE,journal::BaseJournal::Integer},
//						{TAG_CARD_EXPIRY_DATE,TAG_CARD_EXPIRY_DATE,journal::BaseJournal::Text},
//						{TAG_CARD_CARDHOLDER_NAME,TAG_CARD_CARDHOLDER_NAME,journal::BaseJournal::Text},
//						{TAG_CARD_5A_PAN,TAG_CARD_5A_PAN,journal::BaseJournal::Binary},
//						{TAG_CARD_TRACK2_DATA,TAG_CARD_TRACK2_DATA,journal::BaseJournal::Text},
//						{TAG_CARD_TRACK2_LENGTH,TAG_CARD_TRACK2_LENGTH,journal::BaseJournal::Integer},

		};
	for(int i=0;
			i<sizeof(m_IPNDuplicateFields)/sizeof(m_IPNDuplicateFields[0]);
			i++)
	{

		setIPNDuplicateField(m_ParentTxnDc,*m_pTxnDC,m_IPNDuplicateFields[i].aSourceTag,m_IPNDuplicateFields[i].aDestTag,m_IPNDuplicateFields[i].FieldType);
	}


}

bool IPNDuplicate::PrepareTxn()
{
    DBGF_TRACE("IPNDuplicate::execute");

    int result=-1;

	std::string strBuf;
	int intBuf=0;
	long longBuf=0;
	int parentTxnType = common::UNDEFINED;

    IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	journal::IJournal* journal = AppComponents::getInstance()->getIPNJournal();

	//--fetch the parent transaction from journal

	// This transaction ID should be unique for every transaction, as journal is depend on this.
	std::string str;
		m_pTxnDC->GetDataString(TAG_IPN_data_merchant_ref_number,str);
//		AppComponents::getInstance()->getConfig()->get(config::CONFIG_IPN_MER_RRN, str);

		longBuf=std::stol(str);

	if(SUCCESS!=(result=acquirer->FetchIPNTxn(m_ParentTxnDc,longBuf)))
	{

		switch(result){
		case INVALID_RECEIPT_NUMBER:
			generic::AlertMessageViewController::displayError("Duplicate", "Invalid Receipt Number");
			break;
		}
		return false;
	}

	initFields();

	strBuf.clear();

	m_ParentTxnDc.GetDataString(TAG_TXN_TRN_NAME,strBuf);//--HSHM--071117--use container


	tm dateTime = {0};
	m_ParentTxnDc.GetDateTime(TAG_TXN_DATE_TIME, dateTime);

	m_pTxnDC->SetDataString(TAG_TXN_TRN_NAME, strBuf/*+ tr(UI_STR_TRANSACTION_IPNDuplicate)*/);

	m_pTxnDC->SetDateTime(TAG_TXN_DATE_TIME, dateTime);
////---------------------------------------------

	return true;
}
bool IPNDuplicate::execute(int& extendedError) {
    DBGF_TRACE("IPNDuplicate::execute");

    int result=-1;
    IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	journal::IJournal* journal = AppComponents::getInstance()->getIPNJournal();

	m_pTxnDC->SetDataInt(TAG_TXN_TRN_TYPE, common::IPN_DUPLICATE);

	DBGF_TRACE("Check acquirer");
	if (acquirer == NULL)
	{
	    DBGF_TRACE("Acquirer is not setup");
	    return false;
	}

	DBGF_TRACE("Check journal");
	if (journal == NULL)
	{
	    DBGF_TRACE("Journal is not setup");
        return false;
	}

	//--fetch the parent transaction from journal

	if(!PrepareTxn())
		return false;

	//based on the entry mode we need to create the appropriate card type and validate it

//	int Card_Entry_mode= card::ICard::CARD_TECH_UNDEFINED;
//	m_pTxnDC->GetDataInt(TAG_CARD_ENTRY_MODE, Card_Entry_mode);
//
//	 card::CardValidator lCardValidator;
//    card::ICard *lCard = card::CardFactory::GetCard(Card_Entry_mode);
//    if (lCard == NULL)
//    {
//    	m_pTxnDC->SetDataInt(TAG_CARD_RESULT, CARD_INTERNAL_ERROR);//--HSHM--071117--
//
//    	return false;
//
//    }
//    lCard->SetCardContainer(m_pTxnDC);//--HSHM--071117-- use the same flow container
//
//
//
//    card::CardValidationResult validationRes = lCardValidator.Validate(lCard);
//
//    if (lCard != NULL)
//      {
//          delete lCard;
//      }
//      lCard = NULL;
//
//    if (validationRes != card::CARD_VALIDATION_OK)
//    {
//        DBGF_ERROR("Card Validation failed. Clear card");
//        m_pTxnDC->SetDataInt(TAG_CARD_RESULT, CARD_UNKNOWN);//--HSHM--071117-- added
//
//        return false;
//    }

	return true;

}
//TODO should be moved to transaction parent class
int IPNDuplicate::Commit(bool aTransaction_result,bool aCardResult,bool aVendingResult)
{
	DBGF_TRACE("IPNDuplicate::commit --------------------------start--------------------------");
	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	journal::IJournal* journal = AppComponents::getInstance()->getJournal();
	 long txnInfo = 0;

	//--------------------------

	DBGF_TRACE("Check acquirer");
	if (acquirer == NULL) {
		DBGF_TRACE("Acquirer is not setup");
		return false;
	}



		//-----------------------------------------------------------------------------------

//Do printing after batch update
	DBGF_TRACE("before receipt");
	//purchase.PrintMerchantCopy();
	//vfiapp::receiptViewController rv(Transaction::mParams,m_pTxnDC);
	//rv.execute();
	std::string txnName = "";
	m_pTxnDC->GetDataString(TAG_TXN_TRN_NAME, txnName);
	//m_pTxnDC->SetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT, "DUBLICATE");
	PrintIPNDuplicate();
	//	generic::scrollableImageController rv("/mnt/flash/logs/share/r.png",txnName);
		//rv.execute();
	//}
//	int result = acquirer->ConnectAsync(*m_pTxnDC);
//
	//acquirer->ProcessUploadPaymentReceipt(*m_pTxnDC);


/*	if(PrintCustomerCopy()){
		generic::scrollableImageController crv("/mnt/flash/logs/share/r.png",txnName);
		crv.execute();
	}*/

//
//
//	result = acquirer->ConnectWait(*m_pTxnDC);
//	DBGF_TRACE("ConnectWait %d", result);
//
//	if (result == HOST_COMM_CONNECT_ERROR) {
//
//		return HOST_COMM_CONNECT_ERROR;
//	}


	// Connect and process reversal.
	// TODO: Handle errors properly




	DBGF_TRACE("IPNDuplicate::commit --------------------------end::result  %d--------------------------",SUCCESS);
	return SUCCESS;
}


} /* namespace vfiafc */
