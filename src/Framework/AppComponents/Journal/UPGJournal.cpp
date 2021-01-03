/*
 * UPGJournal.cpp
 *
 *  Created on: Sep 18, 2019
 *      Author: Lenovo
 */

#include "UPGJournal.h"
#include "Framework\AppComponents\Card\MerchantTags.h"
#include "Framework\Core\Card\CardTags.h"
#include "Framework\AppComponents\Acquirer\UPG_Tags.h"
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

UPGJournal* UPGJournal::ptrUPGJournal = NULL;

#define TAG_END "END"
UPGJournal* UPGJournal::GetUPGJournalInstance(std::string aBaseDir){
    if (!ptrUPGJournal)        // Only allow one instance of class to be generated.
    	ptrUPGJournal = new UPGJournal(aBaseDir);

    return ptrUPGJournal;
}
int UPGJournal::DestroyJournalInstance(){

	 if (ptrUPGJournal)   {
	       delete ptrUPGJournal;
	       ptrUPGJournal =NULL;
	 }
	return SUCCESS;
}

// Batch totals
int UPGJournal::ComputeBatchSale(UPGBatchTotals &batchTotals){
	  int count;
	    common::Amount total;
	    int result = -1;
	    std::string data = "";
	    std::string sqlQuery = "";

	    sqlQuery = "SELECT COUNT(*),";
	    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_BASE_AMT, 2);
	    sqlQuery += "SUM(\"" + data + "\")";
	    sqlQuery += " FROM " + journalNameIt->second;
	    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
	    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
//	    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
//	    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
	    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
//	    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::PURCHASE);
//	    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_PURCHASE);
//	    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::COMPLETION) + ");";
	    sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::UPG_CHCKPAYMENT)+ ";";

	    if((result = GetJournalCountAndTotal(sqlQuery, count, total)) != SUCCESS)
	        ERROR_RETURN(result);

	    batchTotals.SetSaleCount(count);
	    batchTotals.SetSaleAmount(total);

	    return SUCCESS;
}
int UPGJournal::ComputeBatchRefund(UPGBatchTotals &batchTotals){
	 int count;
	    common::Amount total;
	    int result = -1;
	    std::string data = "";
	    std::string sqlQuery = "";

	    sqlQuery = "SELECT COUNT(*),";
	    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TOTAL_AMT, 2);
	    sqlQuery += "SUM(\"" + data + "\")";
	    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
	    sqlQuery += " FROM " + journalNameIt->second;
	    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
//	    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
//	    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
	    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
//	    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::REFUND);
//	    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MERCHANT_DEPOSIT);
//	    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_REFUND) + ");";
	    sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::UPG_REFUND)+";";
	    if((result = GetJournalCountAndTotal(sqlQuery, count, total)) != SUCCESS)
	        ERROR_RETURN(result);

	    batchTotals.SetRefundCount(count);
	    batchTotals.SetRefundAmount(total);

	    return SUCCESS;
}

int UPGJournal::ComputeBatchTerminalTotals(UPGBatchTotals &batchTotals){
    common::Amount terminaltotals;

    terminaltotals = (batchTotals.GetSaleAmount() );
    terminaltotals -= (batchTotals.GetRefundAmount() );
    batchTotals.SetTerminalTotals(terminaltotals);

    return SUCCESS;
}
int UPGJournal::GetTotals(UPGBatchTotals &batchTotals){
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

    // Get Purchase amount and count
    if((result = ComputeBatchSale(batchTotals)) != SUCCESS)
        ERROR_RETURN(result);

    // Get Refund amount count
    if((result = ComputeBatchRefund(batchTotals)) != SUCCESS)
        ERROR_RETURN(result);

    // Get Terminal totals
    if((result = ComputeBatchTerminalTotals(batchTotals)) != SUCCESS)
        ERROR_RETURN(result);

    return SUCCESS;
}
static const BaseJournal::JournalFields UPGJournalFields[] = {

 // Transaction related tags
{TAG_TXN_ID							, BaseJournal::Text},
{TAG_TXN_TRN_TYPE					, BaseJournal::Integer},
{TAG_TXN_TRN_STATUS                 , BaseJournal::Integer},
{TAG_TXN_TOTAL_AMT                  , BaseJournal::Amount},
{TAG_TXN_INFO						, BaseJournal::Long},
{TAG_TXN_HOST_DECISION			    , BaseJournal::Integer},
{TAG_TXN_RECEIPT_INFO               , BaseJournal::Long},
{TAG_TXN_HOST_RESPONSE_RECEIPT_TEXT , BaseJournal::Text},
{TAG_TXN_TRN_NAME					, BaseJournal::Text},
{TAG_TXN_BASE_AMT					, BaseJournal::Amount},
{TAG_TXN_RESULT						, BaseJournal::Integer},
{TAG_TXN_RECEIPT_HEADER				, BaseJournal::Text},
{TAG_TXN_RECEIPT_FOOTER				, BaseJournal::Text},
{TAG_TXN_CURRENCY_NAME				, BaseJournal::Text},
{TAG_ACQ_HOST_BUSINESS_DAY			, BaseJournal::Text},
{TAG_UPG_AmountTrxn       			, BaseJournal::Text},
{TAG_UPG_Currency					, BaseJournal::Text},
{TAG_UPG_MerchantReference			, BaseJournal::Text},
{TAG_UPG_TahweelQR					, BaseJournal::Text},
{TAG_UPG_mVisaQR					, BaseJournal::Text},
{TAG_UPG_MerchantId					, BaseJournal::Text},
{TAG_UPG_TerminalId					, BaseJournal::Text},
{TAG_UPG_DateTimeLocalTrxn			, BaseJournal::Text},
{TAG_UPG_Validity					, BaseJournal::Text},
{TAG_UPG_LoyaltyNumber				, BaseJournal::Text},
{TAG_UPG_CustomerLabel				, BaseJournal::Text},
{TAG_UPG_PurposeOfTransaction		, BaseJournal::Text},
{TAG_UPG_BillNumber					, BaseJournal::Text},
{TAG_UPG_Tip						, BaseJournal::Text},
{TAG_UPG_ConvenienceFeeFixed		, BaseJournal::Text},
{TAG_UPG_ConvenienceFeePercentage	, BaseJournal::Text},
{TAG_UPG_SecureHash					, BaseJournal::Text},
{TAG_UPG_Message					, BaseJournal::Text},
{TAG_UPG_TxnDate					, BaseJournal::Text},
{TAG_UPG_Success					, BaseJournal::Text},
{TAG_UPG_ISOQR 						, BaseJournal::Text},
{TAG_UPG_MName						, BaseJournal::Text},
{TAG_UPG_SystemReference			, BaseJournal::Text},
{TAG_UPG_NetworkReference			, BaseJournal::Text},
{TAG_UPG_RefundReason				, BaseJournal::Text},
{TAG_UPG_ReceiverAccountNumber		, BaseJournal::Text},
{TAG_UPG_ReceiverName				, BaseJournal::Text},
{TAG_UPG_ReceiverScheme				, BaseJournal::Text},
{TAG_UPG_MobileNumber				, BaseJournal::Text},
{TAG_UPG_IsPaid						, BaseJournal::Text},
{TAG_UPG_PaidThrough		   		, BaseJournal::Text},
{TAG_UPG_Payer				   		, BaseJournal::Text},
{TAG_UPG_PayerName			   		, BaseJournal::Text},
{TAG_UPG_Scheme				   		, BaseJournal::Text},
{TAG_UPG_SystemTxnId		   		, BaseJournal::Text},
{TAG_UPG_QR_TXN_SystemReference		, BaseJournal::Text},
{TAG_UPG_QR_TXN_SysRef_ToRefund		, BaseJournal::Text},

//End of tag
{TAG_END, BaseJournal::Text}

};
int UPGJournal::InitialiseFieldDefinition(){
	  // Unique id
	    primaryKey = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ID, 2);

	    journalFieldDef.clear();
	    std::string data = "";
	    int length = 0;
	    for(int index = 0; UPGJournalFields[index].tag != TAG_END; index++)
	    {
	        data = "";
	        data = utility::bytes_to_hex((unsigned char *)UPGJournalFields[index].tag.c_str(), UPGJournalFields[index].tag.length());
	        journalFieldDef[data] = UPGJournalFields[index].dataType;
	    }

	    return SUCCESS;
}

int UPGJournal::DeriveJournalName(transaction::GenericDataContainer *transactionData ){
//	  int batchNumber = 0;
//	    configProvider->get(config::CONFIG_HOST_MERCHANT_CONFIG_BATCH_NUMBER, batchNumber);

	     config::IConfigProvider *configProvider=AppComponents::getInstance()->getConfig();

	    int merchantNumber = 0;
	    if(!configProvider->get(config::CONFIG_MERCHANT_ID, merchantNumber))
	        ERROR_RETURN(VFI_JOURNAL_MERCHANT_NUM_UNKNOWN);

	    int journalType = Close_Tab;
	    if(transactionData)
	        transactionData->GetDataInt(TAG_TXN_JOURNAL_TYPE, journalType);

	    // e.g: J01214 : J - journal, 0 - merchant number, open/close - journal type
	    std::string journalName = "UPGJ" + utility::inttostr((merchantNumber < 0) ? 0 : merchantNumber) + utility::inttostr(journalType);

	    // e.g: J01214 : LJ - journal, 0 - merchant number
	    std::string lastTxnJournalName = "UPGLJ" + utility::inttostr((merchantNumber < 0) ? 0 : merchantNumber);

	    configProvider->get(config::CONFIG_HOST_MERCHANT_CONFIG_BUSINESS_DAY_TERMINAL, bussinessDay);

		//bussinessDay = "1231"; //--HSHM--190418--

	    if(bussinessDay.empty())
	        ERROR_RETURN(VFI_JOURNAL_BUSINESSDAY_EMPTY);

	    journalNames[DEFAULT_JOURNAL_NAME] = journalName;
	    journalNames[LAST_TXN_JOURNAL_NAME] = lastTxnJournalName;

	    DBGF_TRACE("Derived journal name: %s, BusinessDay: %s", journalName.c_str(), bussinessDay.c_str());
	    return SUCCESS;
}


UPGJournal::UPGJournal(std::string  aBaseDir):VFIJournal(aBaseDir){
	//ptrUPGJournal = NULL;//??
    debitIssuer = "DEBITCARD";
    journalNames[PFR_TXN_JOURNAL_NAME] = "UPGPFRRecord";
	InitialiseFieldDefinition();
	//DBGF_TRACE("jrn UPGJournal %x", configProvider);

}
UPGJournal::~UPGJournal(){

}

} /* namespace journal */
