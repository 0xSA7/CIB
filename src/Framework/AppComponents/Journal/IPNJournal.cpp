/*
 * IPNJournal.cpp
 *
 *  Created on: Sep 3, 2024
 *      Author: MKK
 */
#ifndef UX_BUILD

#include "IPNJournal.h"
#include "Framework\AppComponents\Card\MerchantTags.h"
#include "Framework\Core\Card\CardTags.h"
#include "Framework\AppComponents\Acquirer\IPN_Tags.h"
#include "Framework\Core\Shared\TransactionTags.h"
#include "Framework\Core\Shared\TransactionInfo.h"
#include "Framework\Core\Shared\Common.h"
#include "Framework\Core\Shared\AppException.h"
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Core\Utilities\bcd_utils.h"
#include "Framework\Core\Utilities\util.h"

#include "Framework\AppComponents\AppComponents.h"
#include <log/liblog.h>
#include <cstring>   // required for memset ??
#include <string>
#include <sstream>
#include <iomanip>
#include <algorithm>

#include "VFIJournalError.h"

namespace journal {

IPNJournal* IPNJournal::ptrIPNJournal = NULL;

#define TAG_END "END"
IPNJournal* IPNJournal::GetIPNJournalInstance(std::string aBaseDir){
    if (!ptrIPNJournal)        // Only allow one instance of class to be generated.
    	ptrIPNJournal = new IPNJournal(aBaseDir);

    return ptrIPNJournal;
}

int IPNJournal::DestroyIPNJournalInstance(){

	 if (ptrIPNJournal)   {
	       delete ptrIPNJournal;
	       ptrIPNJournal =NULL;
	 }
	return SUCCESS;
}


// Batch totals
int IPNJournal::ComputeBatch(IPNBatchTotals &batchTotals){

	int result = -1;
	std::string data = "";
	std::string sqlQuery = "";
	std::map<std::string, CountAndTotal> countandTotal;

	sqlQuery = "SELECT COUNT(*),";
	data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
	sqlQuery += " \""+ data +"\",";
	data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TOTAL_AMT, 2);
	sqlQuery += " SUM(\"" + data + "\")";
	data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
	sqlQuery += " FROM " + journalNameIt->second;
	sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);

	data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_INFO, 2);
	sqlQuery += " AND NOT \""+data+"\" & "+ std::to_string(TXN_INFO_REVERSAL);

	data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
	sqlQuery += " Group By \""+ data +"\";";

	if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
		ERROR_RETURN(result);


	try {
		batchTotals.SetSaleCount(
				countandTotal[utility::inttostr(common::IPN_GENERATEPAYORDER)].count);
		batchTotals.SetSaleAmount(
				countandTotal[utility::inttostr(common::IPN_GENERATEPAYORDER)].total);
	}catch (std::exception& e) {}


	try {
		batchTotals.SetRefundCount(
				countandTotal[utility::inttostr(common::IPN_REFUND)].count);
		batchTotals.SetRefundAmount(
				countandTotal[utility::inttostr(common::IPN_REFUND)].total);
	}catch (std::exception& e) {}

	return SUCCESS;

}


int IPNJournal::ComputeBatchTerminalTotals(IPNBatchTotals &batchTotals){
    common::Amount terminaltotals;

    terminaltotals = (batchTotals.GetSaleAmount() );
    terminaltotals -= (batchTotals.GetRefundAmount() );
    batchTotals.SetTerminalTotals(terminaltotals);

    return SUCCESS;
}
int IPNJournal::GetTotals(IPNBatchTotals &batchTotals){
    int result = -1;

    DBGF_TRACE("VFIBatchTotals");

    if((result = DeriveJournalName()) != SUCCESS)
        ERROR_RETURN(result);

    journalNameIt = journalNames.find(DEFAULT_JOURNAL_NAME);
    if(journalNameIt == journalNames.end())
        ERROR_RETURN(JOURNAL_NAME_EMPTY);

    bool exist = false;
    if((result = JournalExist(journalNameIt->second, exist)) != SUCCESS)
        ERROR_RETURN(result);

    // Batch empty ?
    if(!exist)
        ERROR_RETURN(VFI_JOURNAL_BATCH_EMPTY_ERROR);

    // Get Purchase & Refund (amounts & counts)
	if((result = ComputeBatch(batchTotals)) != SUCCESS)
		ERROR_RETURN(result);

    // Get Terminal totals
    if((result = ComputeBatchTerminalTotals(batchTotals)) != SUCCESS)
        ERROR_RETURN(result);

    return SUCCESS;
}
static const BaseJournal::JournalFields IPNJournalFields[] = {

 // Transaction related tags
{TAG_TXN_ID							, BaseJournal::Text},
{TAG_TXN_TRN_TYPE					, BaseJournal::Integer},
{TAG_TXN_TRN_STATUS                 , BaseJournal::Integer},
{TAG_TXN_TOTAL_AMT                  , BaseJournal::Amount},
{TAG_TXN_INFO						, BaseJournal::Long},
{TAG_TXN_HOST_DECISION			    , BaseJournal::Integer},
{TAG_TXN_RECEIPT_INFO               , BaseJournal::Long},
//{TAG_TXN_HOST_RESPONSE_RE	CEIPT_TEXT , BaseJournal::Text},
{TAG_TXN_TRN_NAME					, BaseJournal::Text},
{TAG_TXN_BASE_AMT					, BaseJournal::Amount},
{TAG_TXN_RESULT						, BaseJournal::Integer},
{TAG_TXN_RECEIPT_HEADER				, BaseJournal::Text},
{TAG_TXN_RECEIPT_FOOTER				, BaseJournal::Text},
//{TAG_TXN_CURRENCY_NAME				, BaseJournal::Text},
{TAG_ACQ_HOST_BUSINESS_DAY			, BaseJournal::Text},
{TAG_IPN_amount_cents		       	, BaseJournal::Text},
{TAG_IPN_data_tip					, BaseJournal::Bool},
{TAG_IPN_terminal_id				, BaseJournal::Text},
{TAG_IPN_merchant_id				, BaseJournal::Text},
{TAG_IPN_data_merchant_ref_number	, BaseJournal::Text},
{TAG_IPN_success					, BaseJournal::Text},
{TAG_IPN_message					, BaseJournal::Text},
{TAG_IPN_data_paid_tip				, BaseJournal::Text},
//{TAG_IPN_refundAmount				, BaseJournal::Text},
{TAG_IPN_data_payer_address			, BaseJournal::Text},
{TAG_IPN_data_customer_ref_num		, BaseJournal::Text},
{TAG_TXN_DATE_TIME					, BaseJournal::DateAndTime},
{TAG_TXN_INFO						, BaseJournal::Long},
{TAG_IPN_transactionId				, BaseJournal::Text},
{TAG_IPN_payment_token				, BaseJournal::Text},
//End of tag
{TAG_END, BaseJournal::Text}

};
int IPNJournal::InitialiseFieldDefinition(){
	  // Unique id
	    primaryKey = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ID, 2);

	    journalFieldDef.clear();
	    std::string data = "";
	    int length = 0;
	    for(int index = 0; IPNJournalFields[index].tag != TAG_END; index++)
	    {
	        data = "";
	        data = utility::bytes_to_hex((unsigned char *)IPNJournalFields[index].tag.c_str(), IPNJournalFields[index].tag.length());
	        journalFieldDef[data] = IPNJournalFields[index].dataType;
	    }

	    return SUCCESS;
}

int IPNJournal::DeriveJournalName(transaction::GenericDataContainer *transactionData ){

	    int merchantNumber = 0;
	    if(!AppComponents::getInstance()->getConfig()->get(config::CONFIG_MERCHANT_ID, merchantNumber))
	        ERROR_RETURN(VFI_JOURNAL_MERCHANT_NUM_UNKNOWN);

	    int journalType = Close_Tab;
	    if(transactionData)
	        transactionData->GetDataInt(TAG_TXN_JOURNAL_TYPE, journalType);

	    // e.g: J01214 : J - journal, 0 - merchant number, open/close - journal type
	    std::string journalName = "IPNJ" + utility::inttostr((merchantNumber < 0) ? 0 : merchantNumber) + utility::inttostr(journalType);

	    // e.g: J01214 : LJ - journal, 0 - merchant number
	    std::string lastTxnJournalName = "IPNLJ" + utility::inttostr((merchantNumber < 0) ? 0 : merchantNumber);

	    AppComponents::getInstance()->getConfig()->get(config::CONFIG_HOST_MERCHANT_CONFIG_BUSINESS_DAY_TERMINAL, bussinessDay);

		//bussinessDay = "1231"; //--HSHM--190418--

	    if(bussinessDay.empty())
	        ERROR_RETURN(VFI_JOURNAL_BUSINESSDAY_EMPTY);

	    journalNames[DEFAULT_JOURNAL_NAME] = journalName;
	    journalNames[LAST_TXN_JOURNAL_NAME] = lastTxnJournalName;

	    DBGF_TRACE("Derived journal name: %s, BusinessDay: %s", journalName.c_str(), bussinessDay.c_str());
	    return SUCCESS;
}


IPNJournal::IPNJournal(std::string  aBaseDir):VFIJournal(aBaseDir){
	ptrIPNJournal = NULL;
    debitIssuer = "DEBITCARD";
    journalNames[PFR_TXN_JOURNAL_NAME] = "IPNPFRRecord";
	InitialiseFieldDefinition();

}
IPNJournal::~IPNJournal(){

}

int IPNJournal::Reset()
{
    int result = -1;

	transaction::GenericDataContainer txnData;
	if((result = DeriveJournalName(&txnData)) != SUCCESS)
		ERROR_RETURN(result);

    for(JournalNames::iterator it = journalNames.begin(); it != journalNames.end(); it++)
    {
        result = DeleteJournal();
    }

    return SUCCESS;
}

int IPNJournal::Delete(transaction::GenericDataContainer &txnData)
{
    int result = -1;

    if((result = DeriveJournalName(&txnData)) != SUCCESS)
        ERROR_RETURN(result);

    journalNameIt = journalNames.find(DEFAULT_JOURNAL_NAME);
    if(journalNameIt == journalNames.end())
        ERROR_RETURN(JOURNAL_NAME_EMPTY);

    bool exist = false;
    if((result = JournalExist(journalNameIt->second, exist)) != SUCCESS)
        ERROR_RETURN(result);

    // Batch empty ?
    if(!exist)
        ERROR_RETURN(VFI_JOURNAL_BATCH_EMPTY_ERROR);

    if((result = DeleteJournal() != SUCCESS))
        ERROR_RETURN(result);

    return SUCCESS;
}

} /* namespace journal */

#endif
