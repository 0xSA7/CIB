/*
 * VFIJournal.cpp
 *
 *  Created on: 09-May-2014
 *      Author: vinnoth_k1
 */

#include <log/liblog.h>
#include <cstring>   // required for memset ??
#include <string>
#include <sstream>
#include <iomanip>
#include <algorithm>

#include "VFIJournalError.h"
#include "VFIJournal.h"
#include "Framework\AppComponents\Card\MerchantTags.h"
#include "Framework\Core\Card\CardTags.h"
#include "Framework\AppComponents\Acquirer\AcquirerTags.h"
#include "Framework\Core\Shared\TransactionTags.h"
#include "Framework\Core\Shared\TransactionInfo.h"
#include "Framework\Core\Shared\Common.h"
#include "Framework\Core\Shared\AppException.h"
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Core\Utilities\bcd_utils.h"
#include "Framework\Core\Utilities\util.h"

#include "Framework\AppComponents\AppComponents.h"

using namespace journal;

VFIJournal* VFIJournal::ptrVFIJournal = NULL;

#define TAG_END "END"

int VFIJournal::Update(transaction::GenericDataContainer &txnData, unsigned short journalType)
{
    int result = -1;

    if((journalType & JOURNAL_ALL) || (journalType & JOURNAL_DEFAULT))
    {
        if(primaryKey.empty())
            ERROR_RETURN(VFI_JOURNAL_PRIMARY_KEY_EMPTY);
    }

    if((result = DeriveJournalName(&txnData)) != SUCCESS)
        ERROR_RETURN(result);

    if((result = PrepareJournalEntry(txnData)) != SUCCESS)
        ERROR_RETURN(result);

    DBGF_TRACE("Journal Type: %d", journalType);

    if((result = UpdateJournalEntry(journalNames, journalType)) != SUCCESS)
        ERROR_RETURN(result);

    return SUCCESS;
}

int VFIJournal::Query(unsigned long txnQualifier, transaction::GenericDataContainer &txnData, int &totalCount, Position pos)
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

    if(!exist)
        ERROR_RETURN(VFI_JOURNAL_BATCH_EMPTY_ERROR);

    if(primaryKey.empty())
        ERROR_RETURN(VFI_JOURNAL_PRIMARY_KEY_EMPTY);

    FieldValue searchContext;
    searchContext = FieldValue();
    if(txnQualifier > 0)
    {
        std::stringstream stream;
        stream << txnQualifier;

        std::string data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_INFO, 2);
        searchContext[data] = stream.str();
    }

    FieldValue splCondition;
    splCondition = FieldValue();

    // DIRTY_FIX: Need to remove business day logic from get functions.
    int journalType = Close_Tab;
    txnData.GetDataInt(TAG_TXN_JOURNAL_TYPE, journalType);
    if(Close_Tab == journalType)
    {
        std::string data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
        splCondition[data] = bussinessDay;
    }

    if((result = CountJournalEntries(FormQuery(journalNameIt->second, searchContext, Bitwise, splCondition, -1, Count_Query), totalCount)) != SUCCESS)
        ERROR_RETURN(result);

    if((result = ValidateOffset(pos, totalCount)) != SUCCESS)
        ERROR_RETURN(result);

    if((result = ReadJournalEntry(FormQuery(journalNameIt->second, searchContext, Bitwise, splCondition, offset))) != SUCCESS)
            ERROR_RETURN(result);

    if((result = ExtractJournalEntry(txnData)) != SUCCESS)
        ERROR_RETURN(result);

    return SUCCESS;
}

int VFIJournal::GetTxn(std::map<std::string, std::string> txnReference, transaction::GenericDataContainer &txnData, int &totalCount ,Position pos)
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

    if(!exist)
        ERROR_RETURN(VFI_JOURNAL_BATCH_EMPTY_ERROR);

    FieldValue searchContext;
    for(std::map<std::string, std::string>::iterator it = txnReference.begin(); it != txnReference.end(); it++)
    {
        std::string data = utility::bytes_to_hex((const unsigned char*)it->first.c_str(), 2);
        searchContext[data] = it->second;
    }

	/*
    // DIRTY_FIX: Need to remove business day logic from get functions.
    int journalType = Close_Tab;
    txnData.GetDataInt(TAG_TXN_JOURNAL_TYPE, journalType);
    if(Close_Tab == journalType)
    {
        std::string data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
        searchContext[data] = bussinessDay;
    }
	*/
    if((result = ReadJournalEntry(journalNameIt->second, Default, totalCount, pos, searchContext)) != SUCCESS)
        ERROR_RETURN(result);

    if((result = ExtractJournalEntry(txnData)) != SUCCESS)
        ERROR_RETURN(result);

    return SUCCESS;
}


int VFIJournal::GetTxn(std::string key, common::Amount amt, common::Amount variationAmt, transaction::GenericDataContainer &txnData, int &totalCount, Position pos)
{
	int result;
	std::string sqlQuery = "";

	if((result = FormAmountQuery(key, amt, variationAmt, txnData, sqlQuery)) != SUCCESS)
		ERROR_RETURN(result);

	if(sqlQuery.empty())
		ERROR_RETURN(VFI_JOURNAL_INTERNAL_ERROR);

	if((result = CountJournalEntries("SELECT COUNT(*) FROM (" + sqlQuery + ");", totalCount)) != SUCCESS)
		ERROR_RETURN(result);

	if((result = ValidateOffset(pos, totalCount)) != SUCCESS)
		ERROR_RETURN(result);

	if((result = ReadJournalEntry("SELECT * FROM (" + sqlQuery + ")  LIMIT 1 OFFSET " + utility::inttostr(offset) + " ;")) != SUCCESS)
		ERROR_RETURN(result);

	if((result = ExtractJournalEntry(txnData)) != SUCCESS)
		ERROR_RETURN(result);

	return SUCCESS;
}


int VFIJournal::GetTxn(std::string key, std::string time, std::string variationTime, transaction::GenericDataContainer &txnData, int &totalCount, Position pos)
{
	int result;
	std::string sqlQuery = "";

	if((result = FormTimeQuery(key, time, variationTime, txnData, sqlQuery)) != SUCCESS)
		ERROR_RETURN(result);

	if(sqlQuery.empty())
		ERROR_RETURN(VFI_JOURNAL_INTERNAL_ERROR);

	if((result = CountJournalEntries("SELECT COUNT(*) FROM (" + sqlQuery + ");", totalCount)) != SUCCESS)
		ERROR_RETURN(result);

	if((result = ValidateOffset(pos, totalCount)) != SUCCESS)
		ERROR_RETURN(result);

	if((result = ReadJournalEntry("SELECT * FROM (" + sqlQuery + ")  LIMIT 1 OFFSET " + utility::inttostr(offset) + " ;")) != SUCCESS)
		ERROR_RETURN(result);

	if((result = ExtractJournalEntry(txnData)) != SUCCESS)
		ERROR_RETURN(result);

	return SUCCESS;
}


int VFIJournal::GetLastTxn(transaction::GenericDataContainer &txnData)
{
    int result = -1, totalCount = 0;

    if((result = DeriveJournalName(&txnData)) != SUCCESS)
        ERROR_RETURN(result);

    journalNameIt = journalNames.find(LAST_TXN_JOURNAL_NAME);
    if(journalNameIt == journalNames.end())
        ERROR_RETURN(JOURNAL_NAME_EMPTY);

    if((result = ReadJournalEntry(journalNameIt->second, Default, totalCount, First_Record)) != SUCCESS)
        ERROR_RETURN(result);

    if((result = ExtractJournalEntry(txnData)) != SUCCESS)
        ERROR_RETURN(result);

    return SUCCESS;
}


int VFIJournal::GetFirstTxn(transaction::GenericDataContainer &txnData)
{
    int result = -1, totalCount = 0;

    if((result = DeriveJournalName(&txnData)) != SUCCESS)
        ERROR_RETURN(result);

    journalNameIt = journalNames.find(DEFAULT_JOURNAL_NAME);
    if(journalNameIt == journalNames.end())
        ERROR_RETURN(JOURNAL_NAME_EMPTY);

    if((result = ReadJournalEntry(journalNameIt->second, Default, totalCount, First_Record)) != SUCCESS)
        ERROR_RETURN(result);

    if((result = ExtractJournalEntry(txnData)) != SUCCESS)
        ERROR_RETURN(result);

    return SUCCESS;
}

int VFIJournal::GetPowerFailTxn(transaction::GenericDataContainer &txnData)
{
    int result = -1, totalCount = 0;

    journalNameIt = journalNames.find(PFR_TXN_JOURNAL_NAME);
    if(journalNameIt == journalNames.end())
        ERROR_RETURN(JOURNAL_NAME_EMPTY);

    if((result = ReadJournalEntry(journalNameIt->second, Default, totalCount, First_Record)) != SUCCESS)
        ERROR_RETURN(result);

    if((result = ExtractJournalEntry(txnData)) != SUCCESS)
        ERROR_RETURN(result);

    return SUCCESS;
}

int VFIJournal::GetTxnCount(unsigned long txnQualifier, int &totalCount, transaction::GenericDataContainer &txnData)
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

    if(primaryKey.empty())
        ERROR_RETURN(VFI_JOURNAL_PRIMARY_KEY_EMPTY);

    FieldValue searchContext;
    searchContext = FieldValue();
    if(txnQualifier > 0)
    {
        std::stringstream stream;
        stream << txnQualifier;

        std::string data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_INFO, 2);
        searchContext[data] = stream.str();
    }

    FieldValue splCondition;
    splCondition = FieldValue();
    std::string data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    splCondition[data] = bussinessDay;

    if((result = CountJournalEntries(FormQuery(journalNameIt->second, searchContext, Bitwise, splCondition, -1, Count_Query), totalCount)) != SUCCESS)
        ERROR_RETURN(result);

    return SUCCESS;
}



int VFIJournal::GetOfflineAmount(transaction::GenericDataContainer & txnData, common::Amount & totalAmount)
{
    int result = -1;
    int count = 0;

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

    if(primaryKey.empty())
        ERROR_RETURN(VFI_JOURNAL_PRIMARY_KEY_EMPTY);

    std::string sqlQuery = "";
    //  SELECT COUNT(*), SUM("1E07") from journalName where ("1E17" & txnQualifierON) > 0 AND "1E17" & txnQualifierOFF) = 0  and "3E05" = 'bussinessDay';
    sqlQuery = "SELECT COUNT(*), SUM(\"" + utility::bytes_to_hex((const unsigned char*)TAG_TXN_TOTAL_AMT, 2) + "\") FROM " + journalNameIt->second + " where ";

    sqlQuery += "(\"" + utility::bytes_to_hex((const unsigned char*)TAG_TXN_INFO, 2)  + "\" & " + utility::ulltostr(TXN_INFO_ADVICE | TXN_INFO_REPEAT_ADVICE) + ") > 0 AND ";

    sqlQuery += "(\"" + utility::bytes_to_hex((const unsigned char*)TAG_TXN_INFO, 2)  + "\" & " + utility::ulltostr(TXN_INFO_VOIDED) + ") = 0 AND ";

    sqlQuery += "\"" + utility::bytes_to_hex((const unsigned char*)TAG_ACQ_HOST_BUSINESS_DAY, 2) + "\" = \'" + bussinessDay + "\';";

    if((result = GetJournalCountAndTotal(sqlQuery, count, totalAmount)) != SUCCESS)
        ERROR_RETURN(result);

    return SUCCESS;
}

int VFIJournal::IsEmpty()
{
int result = -1;

journalNameIt = journalNames.find(DEFAULT_JOURNAL_NAME);
if(journalNameIt == journalNames.end())
    return JOURNAL_NAME_EMPTY;
return 0;
}
int VFIJournal::DeleteTxn(std::map<std::string, std::string> txnReference, transaction::GenericDataContainer &txnData)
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

    FieldValue searchContext;
    for(std::map<std::string, std::string>::iterator it = txnReference.begin(); it != txnReference.end(); it++)
    {
        std::string data = utility::bytes_to_hex((const unsigned char*)it->first.c_str(), 2);
        searchContext[data] = it->second;
    }

    std::string data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    searchContext[data] = bussinessDay;

    if((result = DeleteJournalEntry(journalNameIt->second, Default, searchContext)) != SUCCESS)
        ERROR_RETURN(result);

    return SUCCESS;
}

int VFIJournal::Reset()
{
    int result = -1;
    std::vector<std::string> tableNames;

    if((result = GetJournalNames(tableNames)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::vector<std::string>::iterator it = tableNames.begin(); it != tableNames.end(); it++)
    {
        if((result = DeleteJournalEntry(*it, Default)) != SUCCESS)
            ERROR_RETURN(result);
    }

    return SUCCESS;
}

int VFIJournal::Delete(unsigned long txnQualifier, transaction::GenericDataContainer &txnData)
{
    int result = -1;
    FieldValue searchContext;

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

    if(primaryKey.empty())
        ERROR_RETURN(VFI_JOURNAL_PRIMARY_KEY_EMPTY);

    searchContext = FieldValue();

    if(txnQualifier > 0)
    {
        std::stringstream stream;
        stream << txnQualifier;

        std::string data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_INFO, 2);
        searchContext[data] = stream.str();
    }

    FieldValue splCondition;
    splCondition = FieldValue();
    std::string data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    splCondition[data] = bussinessDay;

    if((result = DeleteJournalEntry(FormQuery(journalNameIt->second, searchContext, Bitwise, splCondition, -1, Delete_Query))) != SUCCESS)
        ERROR_RETURN(result);

    return SUCCESS;
}

int VFIJournal::DeleteJournal()
{
   return DeleteJournalDB();
}
int VFIJournal::GetTotals(VFIHostTotals &hostTotals)
{
    int result = -1;

    DBGF_TRACE("VFIHostTotals");

    if((result = DeriveJournalName()) != SUCCESS)
        ERROR_RETURN(result);

    journalNameIt = journalNames.find(DEFAULT_JOURNAL_NAME);
    if(journalNameIt == journalNames.end())
        ERROR_RETURN(JOURNAL_NAME_EMPTY);

    bool exist = false;
    if((result = JournalExist(journalNameIt->second, exist)) != SUCCESS)
        ERROR_RETURN(result);

    // Batch empty ? shal
    if(!exist)
        ERROR_RETURN(VFI_JOURNAL_BATCH_EMPTY_ERROR);

    if((result = ComputeHostCredit(hostTotals)) != SUCCESS)
        ERROR_RETURN(result);

    if((result = ComputeHostCreditReversal(hostTotals)) != SUCCESS)
        ERROR_RETURN(result);

    if((result = ComputeHostDebit(hostTotals)) != SUCCESS)
        ERROR_RETURN(result);

    if((result = ComputeHostDebitReversal(hostTotals)) != SUCCESS)
        ERROR_RETURN(result);

    if((result = ComputeHostNetFee(hostTotals)) != SUCCESS)
        ERROR_RETURN(result);

    if((result = ComputeHostCreditFee(hostTotals)) != SUCCESS)
        ERROR_RETURN(result);

    if((result = ComputeHostDebitFee(hostTotals)) != SUCCESS)
        ERROR_RETURN(result);

    return SUCCESS;
}

int VFIJournal::GetTotals(std::vector<VFIIssuerTotals> &issuerTotals)
{
    int result = -1;

    DBGF_TRACE("VFIIssuerTotals");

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

    // Sale Amount
    if((result = ComputeIssuerSale(issuerTotals)) != SUCCESS)
        ERROR_RETURN(result);

    // Sale DCC Amount
      if((result = ComputeIssuerSaleDCC(issuerTotals)) != SUCCESS)
          ERROR_RETURN(result);

    // Offline Sale Amount
    if((result = ComputeIssuerOfflineSale(issuerTotals)) != SUCCESS)
        ERROR_RETURN(result);

    // Offline SaleDCC Amount
	if((result = ComputeIssuerOfflineSaleDCC(issuerTotals)) != SUCCESS)
		ERROR_RETURN(result);

	if((result = ComputeIssuerInstallment(issuerTotals)) != SUCCESS)
        ERROR_RETURN(result);

	 if((result = ComputeIssuerInstallmentByCID(issuerTotals)) != SUCCESS)
	        ERROR_RETURN(result);

	 if((result = ComputeIssuerInstallmentFeesByCID(issuerTotals)) != SUCCESS)
			ERROR_RETURN(result);

	 std::string defTrx = "";
	if (AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_DEFTRX, defTrx) == true && (defTrx == "1")){
		if((result = ComputeIssuerInstallmentRefundByCID(issuerTotals)) != SUCCESS)
					ERROR_RETURN(result);


			 if((result = ComputeIssuerInstallmentRefundFeesByCID(issuerTotals)) != SUCCESS)
					ERROR_RETURN(result);
	}




    // Tip Amount
    if((result = ComputeIssuerTip(issuerTotals)) != SUCCESS)
        ERROR_RETURN(result);

    // Get Discount on online sale amount and count
    if((result = ComputeIssuerDiscount(issuerTotals, common::PURCHASE)) != SUCCESS)
        ERROR_RETURN(result);
    
    // Get Discount on offline sale amount and count
    if((result = ComputeIssuerDiscount(issuerTotals, common::PURCHASE_OFFLINE)) != SUCCESS)
        ERROR_RETURN(result);

    // Refund amount
    if((result = ComputeIssuerRefund(issuerTotals)) != SUCCESS)
        ERROR_RETURN(result);

    // RefundDCC amount
    if((result = ComputeIssuerRefundDCC(issuerTotals)) != SUCCESS)
        ERROR_RETURN(result);

    // Cashout amount
    if((result = ComputeIssuerCashBack(issuerTotals)) != SUCCESS)
        ERROR_RETURN(result);

    // Void of Purchase
    if((result = ComputeIssuerVoidSale(issuerTotals)) != SUCCESS)
        ERROR_RETURN(result);

    // Void of Purchase DCC
   if((result = ComputeIssuerVoidSaleDCC(issuerTotals)) != SUCCESS)
	   ERROR_RETURN(result);

   // Void of Refund
    if((result = ComputeIssuerVoidRefund(issuerTotals)) != SUCCESS)
        ERROR_RETURN(result);

    // Void of RefundDCC
    if((result = ComputeIssuerVoidRefundDCC(issuerTotals)) != SUCCESS)
    	ERROR_RETURN(result);

    // Void of OfflineSale
	if((result = ComputeIssuerVoidOffline(issuerTotals)) != SUCCESS)
		ERROR_RETURN(result);

	// Void of OfflineSaleDCC
	if((result = ComputeIssuerVoidOfflineDCC(issuerTotals)) != SUCCESS)
		ERROR_RETURN(result);


	if((result = ComputeIssuerVoidInstallment(issuerTotals)) != SUCCESS)
		ERROR_RETURN(result);

	if((result = ComputeIssuerVoidInstallmentCID(issuerTotals)) != SUCCESS)
			ERROR_RETURN(result);

	if((result = ComputeIssuerVoidInstallmentFeesCID(issuerTotals)) != SUCCESS)
			ERROR_RETURN(result);

	if (defTrx == "1"){
		if((result = ComputeIssuerVoidInstallmentRefundByCID(issuerTotals)) != SUCCESS)
							ERROR_RETURN(result);

			 if((result = ComputeIssuerVoidInstallmentRefundFeesByCID(issuerTotals)) != SUCCESS)
							ERROR_RETURN(result);
	}



    // Debit issuer total computation
    if((result = ComputeDebitIssuer(issuerTotals)) != SUCCESS)
        ERROR_RETURN(result);

    return SUCCESS;
}

int VFIJournal::GetTotals(VFIBatchTotals &batchTotals)
{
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

    // Get Tip amount and count
    if((result = ComputeBatchTip(batchTotals)) != SUCCESS)
        ERROR_RETURN(result);

    // Get Cash amount and count
    if((result = ComputeBatchCashBack(batchTotals)) != SUCCESS)
        ERROR_RETURN(result);

    // Get Refund amount count
    if((result = ComputeBatchRefund(batchTotals)) != SUCCESS)
        ERROR_RETURN(result);

    // Get Void Sale amount count
    if((result = ComputeBatchVoidSale(batchTotals)) != SUCCESS)
        ERROR_RETURN(result);

    // Get Void Refund amount count
    if((result = ComputeBatchVoidRefund(batchTotals)) != SUCCESS)
        ERROR_RETURN(result);

    batchTotals.SetSurchargeCount(0);
    batchTotals.SetSurchargeAmount(common::Amount());

    // Get Terminal totals
    if((result = ComputeBatchTerminalTotals(batchTotals)) != SUCCESS)
        ERROR_RETURN(result);

    return SUCCESS;
}

int VFIJournal::GetTotals(std::vector<VFIServerTotals> &serverTotals)
{
    int result = -1;

    DBGF_TRACE("VFIServerTotals");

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

    // Get Sale amount and count
    if((result = ComputeServerSale(serverTotals)) != SUCCESS)
        ERROR_RETURN(result);

    // Get Tip amount and count
    if((result = ComputeServerTip(serverTotals)) != SUCCESS)
        ERROR_RETURN(result);

    // Get Total amount and count
    if((result = ComputeServerTotal(serverTotals)) != SUCCESS)
        ERROR_RETURN(result);

    return SUCCESS;
}

int VFIJournal::GetTotals(std::vector<VFIUserTotals> &userTotals)
{
    int result = -1;

    DBGF_TRACE("VFIUserTotals");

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

    // Get Sale amount and count
    if((result = ComputeUserSale(userTotals)) != SUCCESS)
        ERROR_RETURN(result);

    // Get Refund amount and count
    if((result = ComputeUserRefund(userTotals)) != SUCCESS)
        ERROR_RETURN(result);

    // Get Total amount and count
    if((result = ComputeUserTotal(userTotals)) != SUCCESS)
        ERROR_RETURN(result);

    return SUCCESS;
}

VFIJournal::VFIJournal(std::string aBaseDir):BaseJournal(aBaseDir)
{
    //ptrVFIJournal = NULL;
    journalNames = JournalNames ();
    bussinessDay = "";
    offset = 0;


    debitIssuer = "DEBITCARD";
    journalNames[PFR_TXN_JOURNAL_NAME] = "PFRRecord";

    // Initialise field definition to journal module.
    InitialiseFieldDefinition();

	configProvider = AppComponents::getInstance()->getConfig();

	DBGF_TRACE("jrn CP %x", configProvider);
}

VFIJournal::~VFIJournal()
{

}

int VFIJournal::DestroyJournalInstance(){

	 if (ptrVFIJournal)   {
	       delete ptrVFIJournal;
           ptrVFIJournal =NULL;
	 }
	return SUCCESS;
}
VFIJournal* VFIJournal::GetVFIJournalInstance(std::string aBaseDir)
{
    if (!ptrVFIJournal)        // Only allow one instance of class to be generated.
        ptrVFIJournal = new VFIJournal(aBaseDir);

    return ptrVFIJournal;
}

static const BaseJournal::JournalFields VFIJournalFields[] = {

 // Transaction related tags
{TAG_TXN_ID, BaseJournal::Text},
{TAG_TXN_PARENT_ID, BaseJournal::Text},
{TAG_TXN_CHILD_ID, BaseJournal::Text},
{TAG_TXN_TRN_TYPE, BaseJournal::Integer},
{TAG_TXN_ACCOUNT_TYPE, BaseJournal::Character},
{TAG_TXN_TIP_AMOUNT, BaseJournal::Amount},
{TAG_TXN_TRN_STATUS, BaseJournal::Integer},
{TAG_TXN_CASHBACK_AMT, BaseJournal::Amount},
{TAG_TXN_DISCOUNT_AMT, BaseJournal::Amount},
{TAG_TXN_TOTAL_AMT, BaseJournal::Amount},
{TAG_TXN_PARENT_TOTAL_AMT, BaseJournal::Amount},
{TAG_TXN_INFO, BaseJournal::Long},
{TAG_TXN_RECEIPT_INFO, BaseJournal::Long},
{TAG_TXN_HOST_RESPONSE_CODE, BaseJournal::Text},
{TAG_TXN_HOST_RESPONSE_DISPLAY_TEXT, BaseJournal::Text},
{TAG_TXN_HOST_RESPONSE_RECEIPT_TEXT, BaseJournal::Text},
{TAG_TXN_DATE_TIME, BaseJournal::DateAndTime},
{TAG_TXN_TRN_NAME, BaseJournal::Text},
{TAG_TXN_BASE_AMT, BaseJournal::Amount},
{TAG_TXN_SERVER_ID, BaseJournal::Text},
{TAG_TXN_USER_ID, BaseJournal::Integer},
{TAG_TXN_MASK_FORMAT_MERCH_COPY, BaseJournal::Text},
{TAG_TXN_MASK_FORMAT_CUST_COPY, BaseJournal::Text},
{TAG_TXN_PARENT_TXN_TYPE, BaseJournal::Integer},
{TAG_TXN_RESULT, BaseJournal::Integer},
{TAG_TXN_ERROR_CODE, BaseJournal::Integer},
{TAG_TXN_RECEIPT_HEADER, BaseJournal::Text},
{TAG_TXN_RECEIPT_FOOTER, BaseJournal::Text},
{TAG_TXN_PIN_STATUS, BaseJournal::Character},
{TAG_TXN_CURRENCY_NAME, BaseJournal::Text},
{TAG_TXN_TRN_STATE,BaseJournal::Integer},
{TAG_TXN_MASK_EXPIRY_DATE,BaseJournal::Bool},
{TAG_TXN_HOST_DECISION,BaseJournal::Integer},
{TAG_TXN_REF_NUM, BaseJournal::Text},


//for Void
{TAG_TXN_FIELD_12, BaseJournal::Text},
{TAG_TXN_FIELD_13, BaseJournal::Text},
//{TAG_TXN_FIELD_14, BaseJournal::Text},
//DCC
{TAG_TXN_IS_DCC, BaseJournal::Integer},
{TAG_TXN_DCC_EXCHANGE_RATE, BaseJournal::Text},
{TAG_TXN_DCC_CONV_FEES, BaseJournal::Text},
{TAG_TXN_DCC_CURR_SYMBOL, BaseJournal::Text},
{TAG_TXN_TOTAL_DCC_AMT, BaseJournal::Amount},
{TAG_TXN_BASE_DCC_AMT, BaseJournal::Amount},
{TAG_TXN_DCC_CURRENCY_CODE, BaseJournal::Text},
{TAG_TXN_DCC_DECIMAL, BaseJournal::Text},



//installment
{TAG_TXN_INSTALLMENT_NAME, BaseJournal::Text},
{TAG_TXN_INSTALLMENT_FEES, BaseJournal::Text},
{TAG_TXN_INSTALLMENT_PERIOD, BaseJournal::Text},
{TAG_TXN_INSTALLMENT_BENEFICIARY, BaseJournal::Text},
{TAG_TXN_INSTALLMENT_CANCEL_FEES, BaseJournal::Text},


// Acquirer related tags
{TAG_ACQ_M_STAN, BaseJournal::Long},
{TAG_ACQ_M_MID, BaseJournal::Text},
{TAG_ACQ_M_TID, BaseJournal::Text},
{TAG_ACQ_M_AIIC, BaseJournal::Text},
{TAG_ACQ_M_MSG_ID, BaseJournal::Integer},
{TAG_ACQ_M_RRN, BaseJournal::Text},
{TAG_ACQ_M_AUTH_CODE, BaseJournal::Text},
{TAG_ACQ_M_BATCH_NUMBER, BaseJournal::Long},
{TAG_ACQ_INFO, BaseJournal::Long},
{TAG_ACQ_M_PARENT_MSG_ID, BaseJournal::Integer},
{TAG_ACQ_M_PARENT_STAN, BaseJournal::Long},
{TAG_ACQ_M_PARENT_AIIC, BaseJournal::Text},
{TAG_ACQ_PARENT_TX_DATE_TIME, BaseJournal::DateAndTime},
{TAG_ACQ_TX_DATE_TIME, BaseJournal::DateAndTime},
{TAG_ACQ_HOST_BUSINESS_DAY, BaseJournal::Text},

//Merchant tags
{TAG_MER_NAME, BaseJournal::Text},
{TAG_MER_ADDRESS, BaseJournal::Text},
{TAG_MER_CITY, BaseJournal::Text},
// Card related tags
{TAG_CARD_PAN, BaseJournal::Text},
{TAG_CARD_LABEL, BaseJournal::Text},
{TAG_CARD_MANUAL_ENTRY_TYPE, BaseJournal::Integer},
{TAG_CARD_ISSUER_NAME, BaseJournal::Text},
{TAG_CARD_ISSUER_ID, BaseJournal::Integer},
{TAG_CARD_ENTRY_MODE, BaseJournal::Integer},
{TAG_CARD_SERVICE_CODE, BaseJournal::Binary},
{TAG_CARD_CARDACCOUNT_TYPE, BaseJournal::Character},
//{TAG_CARD_CARD_TYPE, BaseJournal::Integer},
{TAG_CARD_EXPIRY_DATE, BaseJournal::Text},
{TAG_CARD_CARDHOLDER_NAME, BaseJournal::Text},
{TAG_CARD_5A_PAN, BaseJournal::Binary},
{TAG_CARD_TRACK2_DATA, BaseJournal::Text},
{TAG_CARD_TRACK2_LENGTH, BaseJournal::Integer},
{TAG_CARD_9F27_CID, BaseJournal::Binary},
{TAG_CARD_9F36_ATC, BaseJournal::Binary},
{TAG_CARD_9F26_CRYPTOGRAM, BaseJournal::Binary},
{TAG_CARD_9F39_POS_ENTRY_MODE, BaseJournal::Binary},
{TAG_CARD_9F41_TRANS_COUNT, BaseJournal::Binary},
{TAG_CARD_5F34_PAN_SEQ_NO, BaseJournal::Binary},
{TAG_CARD_9F10_ISS_APPL_DATA, BaseJournal::Binary},
{TAG_CARD_9F37_RANDOM_NUMBER, BaseJournal::Binary},
{TAG_CARD_95_TVR, BaseJournal::Binary},
{TAG_CARD_9A_DATE, BaseJournal::Binary},
{TAG_CARD_9F21_TIME, BaseJournal::Binary},
{TAG_CARD_9C_TRANS_TYPE, BaseJournal::Binary},
{TAG_CARD_5F2A_TRANS_CURRENCY, BaseJournal::Binary},
{TAG_CARD_82_AIP, BaseJournal::Binary},
{TAG_CARD_9F1A_TERM_COUNTRY_CODE, BaseJournal::Binary},
{TAG_CARD_9F34_CVM_RES, BaseJournal::Binary},
{TAG_CARD_9F33_TERM_CAPABILITY, BaseJournal::Binary},
{TAG_CARD_9F35_TERM_TYPE, BaseJournal::Binary},
{TAG_CARD_9F1E_IFD_NUMBER, BaseJournal::Binary},
{TAG_CARD_84_DEDICATED_FILE_NAME, BaseJournal::Binary},
{TAG_CARD_9F09_VERSION_NUMBER, BaseJournal::Binary},
{TAG_CARD_9F55_ISS_SCRIPT_RESULT, BaseJournal::Binary},
{TAG_CARD_9B_TSI, BaseJournal::Binary},
{TAG_CARD_9F06_AID, BaseJournal::Binary},
{TAG_CARD_DF29_ADD_TAGS, BaseJournal::Binary},
{TAG_CARD_9F02_TXN_AMOUNT, BaseJournal::Binary},
{TAG_CARD_9F03_TXN_ADD_AMOUNT, BaseJournal::Binary},
{TAG_CARD_9F53_MER_CATECORY_CODE, BaseJournal::Binary},
{TAG_CARD_APPL_NAME, BaseJournal::Text},
{TAG_CARD_5F25_APP_EFFECT_DATE, BaseJournal::Binary},
{TAG_CARD_5F28_ISS_COUNTRY_CODE, BaseJournal::Binary},
{TAG_CARD_9F45_DATA_AUTH_CODE, BaseJournal::Binary},
{TAG_CARD_9F4C_ICC_DYNAMIC_NO, BaseJournal::Binary},
{TAG_CARD_DF21_TAC_DENIAL, BaseJournal::Binary},
{TAG_CARD_DF22_TAC_ONLINE, BaseJournal::Binary},
{TAG_CARD_DF23_TAC_DEFAULT, BaseJournal::Binary},
{TAG_CARD_9F0E_IAC_DENIAL, BaseJournal::Binary},
{TAG_CARD_9F0F_IAC_ONLINE, BaseJournal::Binary},
{TAG_CARD_9F0D_IAC_DEFAULT, BaseJournal::Binary},
{TAG_CARD_9F40_ADD_TERM_CAPAB, BaseJournal::Binary},
{TAG_CARD_9F16_MER_ID, BaseJournal::Binary},
{TAG_CARD_DF63_DISPLAY_TEXT, BaseJournal::Binary},
{TAG_CARD_5F20_CARD_HOLDER_NAME, BaseJournal::Binary},
{TAG_CARD_5F2D_LANG_PREFERENCE, BaseJournal::Binary},
{TAG_CARD_9F08_ICC_APPL_VER, BaseJournal::Binary},
{TAG_CARD_5F36_TXN_CURRENCY_EXPO, BaseJournal::Binary},
{TAG_CARD_8E_CVM_LIST, BaseJournal::Binary},
{TAG_CARD_DF61_INFO_DATA, BaseJournal::Binary},
{TAG_CARD_8A_RESP_CODE, BaseJournal::Binary},
{TAG_CARD_SCHEME_ADD_TAG, BaseJournal::Binary},
{TAG_CARD_SCHEME_ADD_TLV, BaseJournal::Binary},
{TAG_CARD_5F24_APPL_EXPIRY_DATE, BaseJournal::Binary},
{TAG_CARD_95_1ST_GEN_TVR, BaseJournal::Binary},
{TAG_CARD_95_2ND_GEN_TVR, BaseJournal::Binary},
{TAG_CARD_9B_1ST_GEN_TSI, BaseJournal::Binary},
{TAG_CARD_9B_2ND_GEN_TSI, BaseJournal::Binary},
{TAG_CARD_8F_CAPK_INDEX, BaseJournal::Binary},



//FOR ECR Amricana
{TAG_TXN_ECR_REF_NUM, BaseJournal::Text},

//FOR MPGS
//--EMAD--290822-- // SaveMPGS Data
{TAG_TXN_MPGS_ENCRYPT_STATE,BaseJournal::Text},
{TAG_ACQ_MPGS_TRXID,BaseJournal::Text},
{TAG_ACQ_MPGS_OrderId,BaseJournal::Text},
{TAG_ACQ_MPGS_RCPTNO,BaseJournal::Text},
{TAG_ACQ_MPGS_BATCHNO,BaseJournal::Text},

//End of tag
{TAG_END, BaseJournal::Text}

};

int VFIJournal::InitialiseFieldDefinition()
{
    // Unique id
    primaryKey = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ID, 2);

    std::string data = "";
    int length = 0;
    for(int index = 0; VFIJournalFields[index].tag != TAG_END; index++)
    {
        data = "";
        data = utility::bytes_to_hex((unsigned char *)VFIJournalFields[index].tag.c_str(), VFIJournalFields[index].tag.length());
        journalFieldDef[data] = VFIJournalFields[index].dataType;
    }

    return SUCCESS;
}

int VFIJournal::DeriveJournalName(transaction::GenericDataContainer *transactionData)
{
    int batchNumber = 0;
    configProvider->get(config::CONFIG_HOST_MERCHANT_CONFIG_BATCH_NUMBER, batchNumber);

    int merchantNumber = 0;
    if(!configProvider->get(config::CONFIG_MERCHANT_ID, merchantNumber))
        ERROR_RETURN(VFI_JOURNAL_MERCHANT_NUM_UNKNOWN);

    int journalType = Close_Tab;
    if(transactionData)
        transactionData->GetDataInt(TAG_TXN_JOURNAL_TYPE, journalType);

    // e.g: J01214 : J - journal, 0 - merchant number, open/close - journal type
    std::string journalName = 'J' + utility::inttostr((merchantNumber < 0) ? 0 : merchantNumber) + utility::inttostr(journalType);

    // e.g: J01214 : LJ - journal, 0 - merchant number
    std::string lastTxnJournalName = "LJ" + utility::inttostr((merchantNumber < 0) ? 0 : merchantNumber);

    configProvider->get(config::CONFIG_HOST_MERCHANT_CONFIG_BUSINESS_DAY_TERMINAL, bussinessDay);

	//bussinessDay = "1231"; //--HSHM--190418--

    if(bussinessDay.empty())
        ERROR_RETURN(VFI_JOURNAL_BUSINESSDAY_EMPTY);

    journalNames[DEFAULT_JOURNAL_NAME] = journalName;
    journalNames[LAST_TXN_JOURNAL_NAME] = lastTxnJournalName;

    DBGF_TRACE("Derived journal name: %s, BusinessDay: %s", journalName.c_str(), bussinessDay.c_str());
    return SUCCESS;
}

int VFIJournal::PrepareJournalEntry(transaction::GenericDataContainer &txnData)
{
    bool boolData = false;
    int intData = 0, length = 0;
    long longData = 0L;
    unsigned char charData = 0;
    std::string stringData, tag;
    unsigned char tagData[8] = {0};
    journalFieldData = FieldValue();

    std::stringstream stream;
    for (FieldDefinition::iterator it = journalFieldDef.begin(); it != journalFieldDef.end(); it++)
    {
        boolData = false;
        intData = longData = charData = 0;
        stringData = tag = "";

        memset(tagData, 0x00, sizeof(tagData));

        // we need a utility function that operates on string objects
        utility::bcd::ascii_to_hex_buffer((unsigned char*)it->first.c_str(), tagData, &length);
        tag.assign((const char *)tagData, length);
        switch(it->second)
        {
            case Integer:
                if(txnData.GetDataInt(tag, intData) == transaction::TAG_FOUND)
                {
                    stream.str("");
                    stream << intData;
                    journalFieldData[it->first] = stream.str();
                }
                else
                    journalFieldData[it->first] = "";

                break;

            case Long:
                if(txnData.GetDataLong(tag, longData) == transaction::TAG_FOUND)
                {
                    stream.str("");
                    stream << longData;
                    journalFieldData[it->first] = stream.str();
                }
                else
                    journalFieldData[it->first] = "";

                break;

            case Character:
                if(txnData.GetDataChar(tag, charData) == transaction::TAG_FOUND)
                {
                    stream.str("");
                    stream << (int)charData;
                    journalFieldData[it->first] = stream.str();
                }
                else
                    journalFieldData[it->first] = "";

                break;

            case Bool:
                if(txnData.GetDataBool(tag, boolData) == transaction::TAG_FOUND)
                {
                    stream.str("");
                    stream << boolData;
                    journalFieldData[it->first] = stream.str();
                }
                else
                    journalFieldData[it->first] = "";

                break;

            case Text:
                if(txnData.GetDataString(tag, stringData) == transaction::TAG_FOUND)
                {
                    journalFieldData[it->first] = stringData;
                }
                else
                    journalFieldData[it->first] = "";

                break;

            case Binary:
                if(txnData.GetDataBinary(tag, stringData) == transaction::TAG_FOUND)
                {
                    journalFieldData[it->first] = stringData;
                }
                else
                    journalFieldData[it->first] = "";

                break;

            case DateAndTime:
            {
                struct tm dateTime = {0};
                if(txnData.GetDateTime(tag, dateTime) == transaction::TAG_FOUND)
                {
                    std::ostringstream strm;

                    // YYYYMMDDHHMMSS
                    strm << setfill('0') << std::setw(4) << std::right << dateTime.tm_year
                            << setfill('0') << std::setw(2) << std::right << dateTime.tm_mon
                            << setfill('0') << std::setw(2) << std::right << dateTime.tm_mday
                            << setfill('0') << std::setw(2) << std::right << dateTime.tm_hour
                            << setfill('0') << std::setw(2) << std::right << dateTime.tm_min
                            << setfill('0') << std::setw(2) << std::right << dateTime.tm_sec;

                    journalFieldData[it->first] = strm.str();
                }
                else
                    journalFieldData[it->first] = "";
            }
                break;

            case Amount:
            {
                common::Amount amountData;
                if(txnData.GetDataAmount(tag, amountData) == transaction::TAG_FOUND)
                {
                    journalFieldData[it->first] = amountData.GetValue();
                }
                else
                    journalFieldData[it->first] = "";

                break;
            }
        }
    }

    return SUCCESS;
}

int VFIJournal::ExtractJournalEntry(transaction::GenericDataContainer &txnData)
{
    std::string tag = "";
    int data = 0, length = 0;
    long longData = 0L;
    unsigned char tagData[8] = {0};
    DBGF_TRACE(" --------------------ExtractJournalEntry Start--------------------");
    for (FieldDefinition::iterator it = journalFieldDef.begin(); it != journalFieldDef.end(); it++)
    {
        data = longData = 0;
        tag = "";

        FieldValue::iterator it1 = journalFieldData.find(it->first);

        if(it1 == journalFieldData.end())
//            break;
        	continue;

        memset(tagData, 0x00, sizeof(tagData));

        // we need a utility function that operates on string objects
        utility::bcd::ascii_to_hex_buffer((unsigned char*)it1->first.c_str(), tagData, &length);
        tag.assign((const char *)tagData, length);

	    if(it1->second.empty())
	    {
            DBGF_TRACE("it1_tag->is Empty [%s]",it1->first.c_str());
       		continue;
        }
	    else
	    	DBGF_TRACE(" [%s] : [%s]",it1->first.c_str(),it1->second.c_str());
        switch(it->second)
        {
            case Integer:
                data = atoi(it1->second.c_str());
                txnData.SetDataInt(tag, data);
                break;

            case Long:
                longData = atol(it1->second.c_str());
                txnData.SetDataLong(tag, longData);
                break;

            case Bool:
                data = atoi(it1->second.c_str());
                txnData.SetDataBool(tag, (data == 0) ? false : true);
                break;

            case Character:
                data = atoi(it1->second.c_str());
                txnData.SetDataChar(tag, data);
                break;

            case Binary:
                txnData.SetDataBinary(tag, it1->second.length(), it1->second.c_str());
                break;

            case Text:
                txnData.SetDataString(tag, it1->second);
                break;

            case DateAndTime:
            {
                struct tm dateTime = {0};
                if(!it1->second.empty())
                {
                    dateTime.tm_year = (it1->second.c_str()[0] - '0') * 1000 + (it1->second.c_str()[1] - '0') * 100 +
                                                    (it1->second.c_str()[2] - '0') * 10 + (it1->second.c_str()[3] - '0') * 1;
                    dateTime.tm_mon = (it1->second.c_str()[4] - '0') * 10 + (it1->second.c_str()[5] - '0') * 1;
                    dateTime.tm_mday = (it1->second.c_str()[6] - '0') * 10 + (it1->second.c_str()[7] - '0') * 1;
                    dateTime.tm_hour = (it1->second.c_str()[8] - '0') * 10 + (it1->second.c_str()[9] - '0') * 1;
                    dateTime.tm_min = (it1->second.c_str()[10] - '0') * 10 + (it1->second.c_str()[11] - '0') * 1;
                    dateTime.tm_sec = (it1->second.c_str()[12] - '0') * 10 + (it1->second.c_str()[13] - '0') * 1;
                }

                txnData.SetDateTime(tag, dateTime);
                //DBGF_TRACE("Year: %d, Month: %d, Day: %d, Hour: %d, Minute: %d, Second: %d", dateTime.tm_year, dateTime.tm_mon, dateTime.tm_mday, dateTime.tm_hour, dateTime.tm_min, dateTime.tm_sec);
            }
                break;

            case Amount:
            {
                // By default, for amount, exponent is 2 and symbol is "$"
                common::Amount amountData(it1->second);
                txnData.SetDataAmount(tag, amountData);

                break;
            }
        }
    }
    DBGF_TRACE(" --------------------ExtractJournalEntry END--------------------");

    return SUCCESS;
}

int VFIJournal::GetTipTxn(std::string serverId, transaction::GenericDataContainer &tipTxnData, int &totalCount, Position pos)
{
    int result, totalRecordCount;
    std::string data = "";
    std::string sqlQuery = "";
    std::string sqlConditionQuery = "";
    sqlite3_stmt *statementChk = NULL;

    if(serverId.empty())
        ERROR_RETURN(VFI_JOURNAL_INTERNAL_ERROR);

    if((result = DeriveJournalName(&tipTxnData)) != SUCCESS)
        ERROR_RETURN(result);

    journalNameIt = journalNames.find(DEFAULT_JOURNAL_NAME);
    if(journalNameIt == journalNames.end())
        ERROR_RETURN(JOURNAL_NAME_EMPTY);

    bool exist = false;
    if((result = JournalExist(journalNameIt->second, exist)) != SUCCESS)
        ERROR_RETURN(result);

    if(!exist)
        ERROR_RETURN(VFI_JOURNAL_BATCH_EMPTY_ERROR);

    sqlQuery = "SELECT COUNT(*) FROM " + journalNameIt->second;

    // If tip amount is greater than zero
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_TIP_AMOUNT, 2);
    sqlConditionQuery += " WHERE \"" + data + "\" IS NOT \'0\' AND \"" + data + "\" IS NOT \'\'";

    // Transaction status is approved
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_TRN_STATUS, 2);
    sqlConditionQuery += " AND \"" + data + "\" = " + utility::inttostr(common::APPROVED);

    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlConditionQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";

    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_SERVER_ID, 2);
    sqlConditionQuery += " AND \"" + data + "\" = " + serverId;
    sqlQuery += sqlConditionQuery + ";";

    if((result = CountJournalEntries(sqlQuery, totalRecordCount)) != SUCCESS)
        ERROR_RETURN(result);

    if((result = ValidateOffset(pos, totalRecordCount)) != SUCCESS)
        ERROR_RETURN(result);

    // Initialise
    sqlQuery = "SELECT * FROM "+ journalNameIt->second;

    sqlQuery += sqlConditionQuery + "  LIMIT 1 OFFSET " + utility::inttostr(offset) + " ;";

    if((result = ReadJournalEntry(sqlQuery)) != SUCCESS)
        ERROR_RETURN(result);

    if((result = ExtractJournalEntry(tipTxnData)) != SUCCESS)
        ERROR_RETURN(result);

    return SUCCESS;
}


int VFIJournal::GetTimeDifference(std::string time, std::string variationTime, std::string &startTime, std::string &endTime)
{
    std::string data;
    long long timeInSeconds = 0L;
    short hour, minute, seconds, variationSeconds;

    if(!utility::util::ValidateTime(time))
        ERROR_RETURN(VFI_JOURNAL_INVALID_TIME_ERROR);

    if(!utility::util::ValidateTime(variationTime))
        ERROR_RETURN(VFI_JOURNAL_INVALID_TIME_ERROR);

    // Reset
    hour = minute = seconds = variationSeconds = 0;

    data = time.substr(0, 2); // HH
    hour = atoi(data.c_str());

    timeInSeconds +=  (hour * 60) * 60;

    data = time.substr(2, 2); // MM
    minute = atoi(data.c_str());

    timeInSeconds +=  minute * 60;

    data = time.substr(4, 2); // SS
    seconds = atoi(data.c_str());

    timeInSeconds +=  seconds;

    data = variationTime.substr(2, 2); // Variation minutes
    variationSeconds = atoi(data.c_str()) * 60;

    // Calculation
    hour = (timeInSeconds + variationSeconds)/3600;
    minute = ((timeInSeconds + variationSeconds)%3600)/60;
    seconds = ((timeInSeconds + variationSeconds)%3600)%60;

    std::stringstream strm;
    strm << setfill('0') << setw(2) << std::right << hour;
    strm << setfill('0') << setw(2) << std::right << minute;
    strm << setfill('0') << setw(2) << std::right << seconds;

    // Set end time
    endTime = strm.str();
    DBGF_TRACE("End time: %s", endTime.c_str());

    if((timeInSeconds - variationSeconds) < 0)
    {
        hour = ((24 * 60 * 60) - (variationSeconds - timeInSeconds))/3600;
        minute = (((24 * 60 * 60) - (variationSeconds - timeInSeconds))%3600)/60;
        seconds = (((24 * 60 * 60) - (variationSeconds - timeInSeconds))%3600)%60;
    }
    else
    {
        hour = (timeInSeconds - variationSeconds)/3600;
        minute = ((timeInSeconds - variationSeconds)%3600)/60;
        seconds = ((timeInSeconds - variationSeconds)%3600)%60;
    }

    strm.clear();
    strm.str("");
    strm << setfill('0') << setw(2) << std::right << hour;
    strm << setfill('0') << setw(2) << std::right << minute;
    strm << setfill('0') << setw(2) << std::right << seconds;

    // Set start time
    startTime = strm.str();
    DBGF_TRACE("Start time: %s", startTime.c_str());

    return SUCCESS;
}

int VFIJournal::ValidateOffset(Position pos, short totalRecordCount)
{
    if(totalRecordCount <= 0)
        ERROR_RETURN(VFI_JOURNAL_BATCH_EMPTY_ERROR);

    switch(pos)
    {
        case First_Record:
            offset = 0;
            break;

        case Next_Record:
            if(offset + 1 >= totalRecordCount)
                ERROR_RETURN(VFI_JOURNAL_INVALID_OFFSET);

            ++offset;
            break;

        case Previous_Record:
            if(offset - 1 < 0)
                ERROR_RETURN(VFI_JOURNAL_INVALID_OFFSET);

            --offset;
            break;

        case Last_Record:
            offset = totalRecordCount - 1;
            break;

        default:
            ERROR_RETURN(VFI_JOURNAL_INVALID_OFFSET);
    }

    return SUCCESS;
}

int VFIJournal::ComputeIssuerSale(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_BASE_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    sqlQuery += " FROM " + journalNameIt->second;
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::SAVINGS);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::CHEQUE);
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_IS_DCC, 2);
	sqlQuery += " AND \"" + data + "\" IS NOT 1";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::PURCHASE) ;
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_PURCHASE); //--EMAD--290822-- ADD MPGS
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_PURCHASE);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::COMPLETION);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_COMPLETION)+ ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), it->first);
        if(it1 != issuerTotals.end())
        {
            it1->SetSaleCount(it->second.count);
            it1->SetSaleAmount(it->second.total);
        }
        else
        {
            totals.SetIssuerLabel(it->first);

            totals.SetSaleCount(it->second.count);
            totals.SetSaleAmount(it->second.total);

            issuerTotals.push_back(totals);
        }
    }

    return SUCCESS;
}

// SALE DCC
int VFIJournal::ComputeIssuerSaleDCC(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_BASE_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    sqlQuery += " FROM " + journalNameIt->second;
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::SAVINGS);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::CHEQUE);
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_IS_DCC, 2);
	sqlQuery += " AND \"" + data + "\" IS NOT 0";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::PURCHASE) ;
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_PURCHASE);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::COMPLETION) + ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), it->first);
        if(it1 != issuerTotals.end())
        {
            it1->SetSaleDCCCount(it->second.count);
            it1->SetSaleDCCAmount(it->second.total);
        }
        else
        {
            totals.SetIssuerLabel(it->first);

            totals.SetSaleDCCCount(it->second.count);
            totals.SetSaleDCCAmount(it->second.total);

            issuerTotals.push_back(totals);
        }
    }

    return SUCCESS;
}


int VFIJournal::ComputeIssuerOfflineSale(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_BASE_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    sqlQuery += " FROM " + journalNameIt->second;
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::SAVINGS);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::CHEQUE);
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_IS_DCC, 2);
	sqlQuery += " AND \"" + data + "\" IS NOT 1";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::PURCHASE_OFFLINE) + ")";
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_PURCHASE);
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::COMPLETION) + ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), it->first);
        if(it1 != issuerTotals.end())
        {
            it1->SetOfflineCount(it->second.count);
            it1->SetOfflineAmount(it->second.total);
        }
        else
        {
            totals.SetIssuerLabel(it->first);

            totals.SetOfflineCount(it->second.count);
            totals.SetOfflineAmount(it->second.total);

            issuerTotals.push_back(totals);
        }
    }

    return SUCCESS;
}

int VFIJournal::ComputeIssuerOfflineSaleDCC(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_BASE_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    sqlQuery += " FROM " + journalNameIt->second;
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::SAVINGS);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::CHEQUE);
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_IS_DCC, 2);
	sqlQuery += " AND \"" + data + "\" IS NOT 0";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::PURCHASE_OFFLINE) + ")";
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_PURCHASE);
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::COMPLETION) + ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), it->first);
        if(it1 != issuerTotals.end())
        {
            it1->SetOfflineDCCCount(it->second.count);
            it1->SetOfflineDCCAmount(it->second.total);
        }
        else
        {
            totals.SetIssuerLabel(it->first);

            totals.SetOfflineDCCCount(it->second.count);
            totals.SetOfflineDCCAmount(it->second.total);

            issuerTotals.push_back(totals);
        }
    }

    return SUCCESS;
}

int VFIJournal::ComputeIssuerInstallment(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME/*TAG_TXN_INSTALLMENT_NAME*/, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TOTAL_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    sqlQuery += " FROM " + journalNameIt->second;
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::SAVINGS);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::CHEQUE);
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::INSTALLMENT);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_INSTALMENT)+ ")";
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_PURCHASE);
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::COMPLETION) + ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID/*TAG_TXN_INSTALLMENT_NAME*/, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), it->first);
        if(it1 != issuerTotals.end())
        {
            it1->SetInstallmentCount(it->second.count);
            it1->SetInstallmentAmount(it->second.total);
        }
        else
        {
            totals.SetIssuerLabel(it->first);

            totals.SetInstallmentCount(it->second.count);
            totals.SetInstallmentAmount(it->second.total);

            issuerTotals.push_back(totals);
        }
    }

    return SUCCESS;
}

int VFIJournal::ComputeIssuerInstallmentByCID(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)/*TAG_CARD_ISSUER_NAME*/TAG_TXN_INSTALLMENT_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_BASE_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    sqlQuery += " FROM " + journalNameIt->second;
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::SAVINGS);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::CHEQUE);
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::INSTALLMENT);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_INSTALMENT)+ ")";
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_PURCHASE);
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::COMPLETION) + ")";
    data = utility::bytes_to_hex((const unsigned char*)/*TAG_CARD_ISSUER_ID*/TAG_TXN_INSTALLMENT_NAME, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), it->first);
        if(it1 != issuerTotals.end())
        {
            it1->SetInstallmentCountCID(it->second.count);
            it1->SetInstallmentAmountCID(it->second.total);
        }
        else
        {
            totals.SetIssuerLabel(it->first);

            totals.SetInstallmentCountCID(it->second.count);
            totals.SetInstallmentAmountCID(it->second.total);

            issuerTotals.push_back(totals);
        }
    }

    return SUCCESS;
}


int VFIJournal::ComputeIssuerInstallmentRefundByCID(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)/*TAG_CARD_ISSUER_NAME*/TAG_TXN_INSTALLMENT_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_BASE_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    sqlQuery += " FROM " + journalNameIt->second;
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::SAVINGS);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::CHEQUE);
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::REFUND) + ")";
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_PURCHASE);
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::COMPLETION) + ")";
    data = utility::bytes_to_hex((const unsigned char*)/*TAG_CARD_ISSUER_ID*/TAG_TXN_INSTALLMENT_NAME, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), it->first);
        if(it1 != issuerTotals.end())
        {
            it1->SetInstallmentRefundCountCID(it->second.count);
            it1->SetInstallmentRefundAmountCID(it->second.total);
        }
        else
        {
            totals.SetIssuerLabel(it->first);

            totals.SetInstallmentRefundCountCID(it->second.count);
            totals.SetInstallmentRefundAmountCID(it->second.total);

            issuerTotals.push_back(totals);
        }
    }

    return SUCCESS;
}


int VFIJournal::ComputeIssuerInstallmentFeesByCID(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)/*TAG_CARD_ISSUER_NAME*/TAG_TXN_INSTALLMENT_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TIP_AMOUNT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    sqlQuery += " FROM " + journalNameIt->second;
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::SAVINGS);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::CHEQUE);
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::INSTALLMENT) + ")";
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_PURCHASE);
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::COMPLETION) + ")";
    data = utility::bytes_to_hex((const unsigned char*)/*TAG_CARD_ISSUER_ID*/TAG_TXN_INSTALLMENT_NAME, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), it->first);
        if(it1 != issuerTotals.end())
        {
            it1->SetInstallmentFeesCountCID(it->second.count);
            it1->SetInstallmentFeesAmountCID(it->second.total);
        }
        else
        {
            totals.SetIssuerLabel(it->first);

            totals.SetInstallmentFeesCountCID(it->second.count);
            totals.SetInstallmentFeesAmountCID(it->second.total);

            issuerTotals.push_back(totals);
        }
    }

    return SUCCESS;
}


int VFIJournal::ComputeIssuerInstallmentRefundFeesByCID(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)/*TAG_CARD_ISSUER_NAME*/TAG_TXN_INSTALLMENT_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TIP_AMOUNT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    sqlQuery += " FROM " + journalNameIt->second;
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::SAVINGS);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::CHEQUE);
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::REFUND) + ")";
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_PURCHASE);
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::COMPLETION) + ")";
    data = utility::bytes_to_hex((const unsigned char*)/*TAG_CARD_ISSUER_ID*/TAG_TXN_INSTALLMENT_NAME, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), it->first);
        if(it1 != issuerTotals.end())
        {
            it1->SetInstallmentRefundFeesCountCID(it->second.count);
            it1->SetInstallmentRefundFeesAmountCID(it->second.total);
        }
        else
        {
            totals.SetIssuerLabel(it->first);

            totals.SetInstallmentRefundFeesCountCID(it->second.count);
            totals.SetInstallmentRefundFeesAmountCID(it->second.total);

            issuerTotals.push_back(totals);
        }
    }

    return SUCCESS;
}

int VFIJournal::ComputeIssuerTip(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TIP_AMOUNT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    sqlQuery += " FROM " + journalNameIt->second;
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::SAVINGS);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::CHEQUE);
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::PURCHASE);
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TIP_AMOUNT, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT \'0\'";
    sqlQuery += " AND \"" + data + "\" IS NOT \'\'";
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), it->first);
        if(it1 != issuerTotals.end())
            it1->SetTipAmount(it->second.total);
        else
        {
            totals.SetIssuerLabel(it->first);

            totals.SetTipAmount(it->second.total);

            issuerTotals.push_back(totals);
        }
    }

    // Tip amount
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TIP_AMOUNT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    sqlQuery += " FROM " + journalNameIt->second;
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::SAVINGS);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::CHEQUE);
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::TIP_ADJUST);
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TIP_AMOUNT, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT \'0\'";
    sqlQuery += " AND \"" + data + "\" IS NOT \'\'";
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), it->first);
        if(it1 != issuerTotals.end())
        {
            it1->SetTipCount(it1->GetTipCount() + it->second.count);
            it1->SetTipAmount(it1->GetTipAmount() + it->second.total);
        }
        else
        {
            totals.SetIssuerLabel(it->first);

            totals.SetTipCount(it->second.count);
            totals.SetTipAmount(it->second.total);

            issuerTotals.push_back(totals);
        }
    }

    return SUCCESS;
}

int VFIJournal::ComputeIssuerDiscount(std::vector<VFIIssuerTotals> &issuerTotals, int type)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_DISCOUNT_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    sqlQuery += " FROM " + journalNameIt->second;
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_IS_DCC, 2);
	sqlQuery += " AND \"" + data + "\" IS NOT 1";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    if(type==common::PURCHASE)
        sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::PURCHASE)+ ")";
    else if(type==common::PURCHASE_OFFLINE)
        sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::PURCHASE_OFFLINE)+ ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), it->first);
        if(it1 != issuerTotals.end())
        {
            it1->SetDiscountCount(it->second.count, type);
            it1->SetDiscountAmount(it->second.total, type);
        }
        else
        {
            totals.SetIssuerLabel(it->first);

            totals.SetDiscountCount(it->second.count, type);
            totals.SetDiscountAmount(it->second.total, type);

            issuerTotals.push_back(totals);
        }
    }

    return SUCCESS;
}

int VFIJournal::ComputeIssuerCashBack(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_CASHBACK_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::SAVINGS);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::CHEQUE);
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_CASHBACK_AMT, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT \'0\'";
    sqlQuery += " AND \"" + data + "\" IS NOT \'\'";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::PURCHASE);
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), it->first);
        if(it1 != issuerTotals.end())
        {
            it1->SetCashBackCount(it->second.count);
            it1->SetCashBackAmount(it->second.total);
        }
        else
        {
            totals.SetIssuerLabel(it->first);

            totals.SetCashBackCount(it->second.count);
            totals.SetCashBackAmount(it->second.total);

            issuerTotals.push_back(totals);
        }
    }

    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_BASE_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::SAVINGS);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::CHEQUE);
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::CASH_OUT);
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), it->first);
        if(it1 != issuerTotals.end())
        {
            it1->SetCashBackCount(it1->GetCashBackCount() + it->second.count);
            it1->SetCashBackAmount(it1->GetCashBackAmount() + it->second.total);
        }
        else
        {
            totals.SetIssuerLabel(it->first);

            totals.SetCashBackCount(it->second.count);
            totals.SetCashBackAmount(it->second.total);

            issuerTotals.push_back(totals);
        }
    }

    return SUCCESS;
}

int VFIJournal::ComputeIssuerRefund(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TOTAL_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::SAVINGS);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::CHEQUE);
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_IS_DCC, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT 1";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::REFUND);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MERCHANT_DEPOSIT);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_REFUND);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_REFUND)+ ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), it->first);
        if(it1 != issuerTotals.end())
        {
            it1->SetRefundCount(it->second.count);
            it1->SetRefundAmount(it->second.total);
        }
        else
        {
            totals.SetIssuerLabel(it->first);

            totals.SetRefundCount(it->second.count);
            totals.SetRefundAmount(it->second.total);

            issuerTotals.push_back(totals);
        }
    }

    return SUCCESS;
}
int VFIJournal::ComputeIssuerRefundDCC(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TOTAL_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::SAVINGS);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::CHEQUE);
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_IS_DCC, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT 0";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::REFUND);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MERCHANT_DEPOSIT);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_REFUND) + ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), it->first);
        if(it1 != issuerTotals.end())
        {
            it1->SetRefundDCCCount(it->second.count);
            it1->SetRefundDCCAmount(it->second.total);
        }
        else
        {
            totals.SetIssuerLabel(it->first);

            totals.SetRefundDCCCount(it->second.count);
            totals.SetRefundDCCAmount(it->second.total);

            issuerTotals.push_back(totals);
        }
    }

    return SUCCESS;
}
int VFIJournal::ComputeIssuerVoidSale(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TOTAL_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::SAVINGS);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::CHEQUE);
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::VOID);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_VOID)+ ")";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_IS_DCC, 2);
	sqlQuery += " AND \"" + data + "\" IS NOT 1";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_PARENT_TXN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::PURCHASE) ;
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_PURCHASE); //--EMAD--290822-- ADD MPGS
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_PURCHASE);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::COMPLETION);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_COMPLETION)+ ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), it->first);
        if(it1 != issuerTotals.end())
        {
            it1->SetVoidSaleCount(it->second.count);
            it1->SetVoidSaleAmount(it->second.total);
        }
        else
        {
            totals.SetIssuerLabel(it->first);

            totals.SetVoidSaleCount(it->second.count);
            totals.SetVoidSaleAmount(it->second.total);

            issuerTotals.push_back(totals);
        }
    }

    // Tip amount
     data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
     sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
     data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TIP_AMOUNT, 2);
     sqlQuery += "SUM(\"" + data + "\")";
     sqlQuery += " FROM " + journalNameIt->second;
     data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
     sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
     data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
     sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
     data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
     sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::SAVINGS);
     sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::CHEQUE);
     data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
     sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::VOID);
     data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_IS_DCC, 2);
	 sqlQuery += " AND \"" + data + "\" IS NOT 1";
     data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_PARENT_TXN_TYPE, 2);
     sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::TIP_ADJUST);
     data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TIP_AMOUNT, 2);
     sqlQuery += " AND \"" + data + "\" IS NOT \'0\'";
     sqlQuery += " AND \"" + data + "\" IS NOT \'\'";
     data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
     sqlQuery += " GROUP BY \"" + data + "\";";

     if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
         ERROR_RETURN(result);

     for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
     {
         std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), it->first);
         if(it1 != issuerTotals.end())
         {
             it1->SetVoidSaleCount(it1->GetVoidSaleCount() + it->second.count);
             it1->SetVoidSaleAmount(it1->GetVoidSaleAmount() + it->second.total);
         }
         else
         {
             totals.SetIssuerLabel(it->first);

             totals.SetVoidSaleCount(it->second.count);
             totals.SetVoidSaleAmount(it->second.total);

             issuerTotals.push_back(totals);
         }
     }

    return SUCCESS;
}


int VFIJournal::ComputeIssuerVoidSaleDCC(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TOTAL_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::SAVINGS);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::CHEQUE);
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::VOID);
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_IS_DCC, 2);
	sqlQuery += " AND \"" + data + "\" IS NOT 0";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_PARENT_TXN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::PURCHASE) ;
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_PURCHASE);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::COMPLETION) + ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), it->first);
        if(it1 != issuerTotals.end())
        {
            it1->SetVoidSaleDCCCount(it->second.count);
            it1->SetVoidSaleDCCAmount(it->second.total);
        }
        else
        {
            totals.SetIssuerLabel(it->first);

            totals.SetVoidSaleDCCCount(it->second.count);
            totals.SetVoidSaleDCCAmount(it->second.total);

            issuerTotals.push_back(totals);
        }
    }

    // Tip amount
     data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
     sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
     data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TIP_AMOUNT, 2);
     sqlQuery += "SUM(\"" + data + "\")";
     sqlQuery += " FROM " + journalNameIt->second;
     data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
     sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
     data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
     sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
     data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
     sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::SAVINGS);
     sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::CHEQUE);
     data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
     sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::VOID);
     data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_IS_DCC, 2);
	 sqlQuery += " AND \"" + data + "\" IS NOT 0";
     data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_PARENT_TXN_TYPE, 2);
     sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::TIP_ADJUST);
     data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TIP_AMOUNT, 2);
     sqlQuery += " AND \"" + data + "\" IS NOT \'0\'";
     sqlQuery += " AND \"" + data + "\" IS NOT \'\'";
     data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
     sqlQuery += " GROUP BY \"" + data + "\";";

     if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
         ERROR_RETURN(result);

     for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
     {
         std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), it->first);
         if(it1 != issuerTotals.end())
         {
             it1->SetVoidSaleDCCCount(it1->GetVoidSaleDCCCount() + it->second.count);
             it1->SetVoidSaleDCCAmount(it1->GetVoidSaleDCCAmount() + it->second.total);
         }
         else
         {
             totals.SetIssuerLabel(it->first);

             totals.SetVoidSaleDCCCount(it->second.count);
             totals.SetVoidSaleDCCAmount(it->second.total);

             issuerTotals.push_back(totals);
         }
     }

    return SUCCESS;
}

int VFIJournal::ComputeIssuerVoidRefund(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TOTAL_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::SAVINGS);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::CHEQUE);
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_IS_DCC, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT 1";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::VOID);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_VOID)+ ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_PARENT_TXN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::REFUND);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_REFUND);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MERCHANT_DEPOSIT);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_REFUND) + ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), it->first);
        if(it1 != issuerTotals.end())
        {
            it1->SetVoidRefundCount(it->second.count);
            it1->SetVoidRefundAmount(it->second.total);
        }
        else
        {
            totals.SetIssuerLabel(it->first);

            totals.SetVoidRefundCount(it->second.count);
            totals.SetVoidRefundAmount(it->second.total);

            issuerTotals.push_back(totals);
        }
    }

    return SUCCESS;
}

int VFIJournal::ComputeIssuerVoidRefundDCC(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_BASE_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::SAVINGS);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::CHEQUE);
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_IS_DCC, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT 0";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::VOID);
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_PARENT_TXN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::REFUND);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MERCHANT_DEPOSIT);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_REFUND) + ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), it->first);
        if(it1 != issuerTotals.end())
        {
            it1->SetVoidRefundDCCCount(it->second.count);
            it1->SetVoidRefundDCCAmount(it->second.total);
        }
        else
        {
            totals.SetIssuerLabel(it->first);

            totals.SetVoidRefundDCCCount(it->second.count);
            totals.SetVoidRefundDCCAmount(it->second.total);

            issuerTotals.push_back(totals);
        }
    }

    return SUCCESS;
}
int VFIJournal::ComputeIssuerVoidOffline(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_BASE_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::SAVINGS);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::CHEQUE);
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::VOID);
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_IS_DCC, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT 1";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_PARENT_TXN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::PURCHASE_OFFLINE)+")";
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MERCHANT_DEPOSIT);
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_REFUND) + ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), it->first);
        if(it1 != issuerTotals.end())
        {
            it1->SetVoidOfflineCount(it->second.count);
            it1->SetVoidOfflineAmount(it->second.total);
        }
        else
        {
            totals.SetIssuerLabel(it->first);

            totals.SetVoidOfflineCount(it->second.count);
            totals.SetVoidOfflineAmount(it->second.total);

            issuerTotals.push_back(totals);
        }
    }

    return SUCCESS;
}

int VFIJournal::ComputeIssuerVoidOfflineDCC(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_BASE_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::SAVINGS);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::CHEQUE);
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_IS_DCC, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT 0";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::VOID);
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_PARENT_TXN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::PURCHASE_OFFLINE)+")";
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MERCHANT_DEPOSIT);
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_REFUND) + ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), it->first);
        if(it1 != issuerTotals.end())
        {
            it1->SetVoidOfflineDCCCount(it->second.count);
            it1->SetVoidOfflineDCCAmount(it->second.total);
        }
        else
        {
            totals.SetIssuerLabel(it->first);

            totals.SetVoidOfflineDCCCount(it->second.count);
            totals.SetVoidOfflineDCCAmount(it->second.total);

            issuerTotals.push_back(totals);
        }
    }

    return SUCCESS;
}

int VFIJournal::ComputeIssuerVoidInstallment(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TOTAL_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::SAVINGS);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::CHEQUE);
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::VOID);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_VOID)+ ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_PARENT_TXN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::INSTALLMENT);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_INSTALMENT)+")";
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MERCHANT_DEPOSIT);
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_REFUND) + ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), it->first);
        if(it1 != issuerTotals.end())
        {
            it1->SetVoidInstallmentCount(it->second.count);
            it1->SetVoidInstallmentAmount(it->second.total);
        }
        else
        {
            totals.SetIssuerLabel(it->first);

            totals.SetVoidInstallmentCount(it->second.count);
            totals.SetVoidInstallmentAmount(it->second.total);

            issuerTotals.push_back(totals);
        }
    }

    return SUCCESS;
}


int VFIJournal::ComputeIssuerVoidInstallmentCID(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)/*TAG_CARD_ISSUER_NAME*/TAG_TXN_INSTALLMENT_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_BASE_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::SAVINGS);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::CHEQUE);
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::VOID);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_VOID)+ ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_PARENT_TXN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::INSTALLMENT);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_INSTALMENT)+")";
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MERCHANT_DEPOSIT);
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_REFUND) + ")";
    data = utility::bytes_to_hex((const unsigned char*)/*TAG_CARD_ISSUER_ID*/TAG_TXN_INSTALLMENT_NAME, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), it->first);
        if(it1 != issuerTotals.end())
        {
            it1->SetVoidInstallmentCountCID(it->second.count);
            it1->SetVoidInstallmentAmountCID(it->second.total);
        }
        else
        {
            totals.SetIssuerLabel(it->first);

            totals.SetVoidInstallmentCountCID(it->second.count);
            totals.SetVoidInstallmentAmountCID(it->second.total);

            issuerTotals.push_back(totals);
        }
    }

    return SUCCESS;
}

int VFIJournal::ComputeIssuerVoidInstallmentFeesCID(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)/*TAG_CARD_ISSUER_NAME*/TAG_TXN_INSTALLMENT_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TIP_AMOUNT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::SAVINGS);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::CHEQUE);
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::VOID);
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_PARENT_TXN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::INSTALLMENT)+")";
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MERCHANT_DEPOSIT);
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_REFUND) + ")";
    data = utility::bytes_to_hex((const unsigned char*)/*TAG_CARD_ISSUER_ID*/TAG_TXN_INSTALLMENT_NAME, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), it->first);
        if(it1 != issuerTotals.end())
        {
            it1->SetVoidInstallmentFeesCountCID(it->second.count);
            it1->SetVoidInstallmentFeesAmountCID(it->second.total);
        }
        else
        {
            totals.SetIssuerLabel(it->first);

            totals.SetVoidInstallmentFeesCountCID(it->second.count);
            totals.SetVoidInstallmentFeesAmountCID(it->second.total);

            issuerTotals.push_back(totals);
        }
    }

    return SUCCESS;
}


int VFIJournal::ComputeIssuerVoidInstallmentRefundByCID(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)/*TAG_CARD_ISSUER_NAME*/TAG_TXN_INSTALLMENT_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_BASE_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::SAVINGS);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::CHEQUE);
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::VOID);
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_PARENT_TXN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::REFUND)+")";
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MERCHANT_DEPOSIT);
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_REFUND) + ")";
    data = utility::bytes_to_hex((const unsigned char*)/*TAG_CARD_ISSUER_ID*/TAG_TXN_INSTALLMENT_NAME, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), it->first);
        if(it1 != issuerTotals.end())
        {
            it1->SetVoidInstallmentRefundCountCID(it->second.count);
            it1->SetVoidInstallmentRefundAmountCID(it->second.total);
        }
        else
        {
            totals.SetIssuerLabel(it->first);

            totals.SetVoidInstallmentRefundCountCID(it->second.count);
            totals.SetVoidInstallmentRefundAmountCID(it->second.total);

            issuerTotals.push_back(totals);
        }
    }

    return SUCCESS;
}

int VFIJournal::ComputeIssuerVoidInstallmentRefundFeesByCID(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)/*TAG_CARD_ISSUER_NAME*/TAG_TXN_INSTALLMENT_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TIP_AMOUNT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::SAVINGS);
    sqlQuery += " AND \"" + data + "\" IS NOT " + utility::inttostr(common::CHEQUE);
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::VOID);
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_PARENT_TXN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::REFUND)+")";
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MERCHANT_DEPOSIT);
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_REFUND) + ")";
    data = utility::bytes_to_hex((const unsigned char*)/*TAG_CARD_ISSUER_ID*/TAG_TXN_INSTALLMENT_NAME, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), it->first);
        if(it1 != issuerTotals.end())
        {
            it1->SetVoidInstallmentRefundFeesCountCID(it->second.count);
            it1->SetVoidInstallmentRefundFeesAmountCID(it->second.total);
        }
        else
        {
            totals.SetIssuerLabel(it->first);

            totals.SetVoidInstallmentRefundFeesCountCID(it->second.count);
            totals.SetVoidInstallmentRefundFeesAmountCID(it->second.total);

            issuerTotals.push_back(totals);
        }
    }

    return SUCCESS;
}
int VFIJournal::ComputeDebitIssuer(std::vector<VFIIssuerTotals> &issuerTotals)
{
    int result = -1;

    // Sale Amount
    if((result = ComputeDebitIssuerSale(issuerTotals)) != SUCCESS)
        ERROR_RETURN(result);


    // Sale DCC Amount
	if((result = ComputeDebitIssuerSaleDCC(issuerTotals)) != SUCCESS)
		ERROR_RETURN(result);

    // Offline Sale Amount
	if((result = ComputeDebitIssuerOfflineSale(issuerTotals)) != SUCCESS)
		ERROR_RETURN(result);

	// Offline Sale DCC Amount
	if((result = ComputeDebitIssuerOfflineSaleDCC(issuerTotals)) != SUCCESS)
		ERROR_RETURN(result);

	if((result = ComputeDebitIssuerInstallment(issuerTotals)) != SUCCESS)
		ERROR_RETURN(result);
    // Tip Amount
    if((result = ComputeDebitIssuerTip(issuerTotals)) != SUCCESS)
        ERROR_RETURN(result);

    // CashBack Amount
    if((result = ComputeDebitIssuerCashBack(issuerTotals)) != SUCCESS)
        ERROR_RETURN(result);

    // Refund Amount
    if((result = ComputeDebitIssuerRefund(issuerTotals)) != SUCCESS)
        ERROR_RETURN(result);

    // RefundDCC Amount
    if((result = ComputeDebitIssuerRefundDCC(issuerTotals)) != SUCCESS)
        ERROR_RETURN(result);

    // Void Sale Amount
    if((result = ComputeDebitIssuerVoidSale(issuerTotals)) != SUCCESS)
        ERROR_RETURN(result);

    // Void Sale DCC Amount
	if((result = ComputeDebitIssuerVoidSaleDCC(issuerTotals)) != SUCCESS)
		ERROR_RETURN(result);

	// Void Refund Amount
    if((result = ComputeDebitIssuerVoidRefund(issuerTotals)) != SUCCESS)
        ERROR_RETURN(result);

    // Void RefundDCC Amount
	if((result = ComputeDebitIssuerVoidRefundDCC(issuerTotals)) != SUCCESS)
		ERROR_RETURN(result);
    // Void Offline Amount
	if((result = ComputeDebitIssuerVoidOffline(issuerTotals)) != SUCCESS)
		ERROR_RETURN(result);

    // Void Offline Amount DCC
	if((result = ComputeDebitIssuerVoidOfflineDCC(issuerTotals)) != SUCCESS)
		ERROR_RETURN(result);

	if((result = ComputeDebitIssuerVoidInstallment(issuerTotals)) != SUCCESS)
		ERROR_RETURN(result);

    return SUCCESS;
}

int VFIJournal::ComputeDebitIssuerSale(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_BASE_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    sqlQuery += " FROM " + journalNameIt->second;
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::SAVINGS);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::CHEQUE) + ")";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_IS_DCC, 2);
	sqlQuery += " AND \"" + data + "\" IS NOT 1";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::PURCHASE);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_PURCHASE); //--EMAD--290822-- ADD MPGS
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_PURCHASE);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::COMPLETION);
	sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_COMPLETION)+ ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), debitIssuer);
        if(it1 != issuerTotals.end())
        {
            it1->SetSaleCount(it1->GetSaleCount() + it->second.count);
            it1->SetSaleAmount(it1->GetSaleAmount() + it->second.total);
        }
        else
        {
            totals.SetIssuerLabel(debitIssuer);

            totals.SetSaleCount(it->second.count);
            totals.SetSaleAmount(it->second.total);

            issuerTotals.push_back(totals);
        }
    }

    return SUCCESS;
}

int VFIJournal::ComputeDebitIssuerSaleDCC(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_BASE_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    sqlQuery += " FROM " + journalNameIt->second;
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::SAVINGS);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::CHEQUE) + ")";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_IS_DCC, 2);
	sqlQuery += " AND \"" + data + "\" IS NOT 0";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::PURCHASE);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_PURCHASE);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::COMPLETION) + ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), debitIssuer);
        if(it1 != issuerTotals.end())
        {
            it1->SetSaleDCCCount(it1->GetSaleDCCCount() + it->second.count);
            it1->SetSaleDCCAmount(it1->GetSaleDCCAmount() + it->second.total);
        }
        else
        {
            totals.SetIssuerLabel(debitIssuer);

            totals.SetSaleDCCCount(it->second.count);
            totals.SetSaleDCCAmount(it->second.total);

            issuerTotals.push_back(totals);
        }
    }

    return SUCCESS;
}

int VFIJournal::ComputeDebitIssuerOfflineSale(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_BASE_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    sqlQuery += " FROM " + journalNameIt->second;
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::SAVINGS);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::CHEQUE) + ")";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_IS_DCC, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT 1";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::PURCHASE_OFFLINE) +")";
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_PURCHASE);
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::COMPLETION) + ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), debitIssuer);
        if(it1 != issuerTotals.end())
        {
            it1->SetOfflineCount(it1->GetOfflineCount() + it->second.count);
            it1->SetOfflineAmount(it1->GetOfflineAmount() + it->second.total);
        }
        else
        {
            totals.SetIssuerLabel(debitIssuer);

            totals.SetOfflineCount(it->second.count);
            totals.SetOfflineAmount(it->second.total);

            issuerTotals.push_back(totals);
        }
    }

    return SUCCESS;
}
int VFIJournal::ComputeDebitIssuerOfflineSaleDCC(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_BASE_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    sqlQuery += " FROM " + journalNameIt->second;
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::SAVINGS);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::CHEQUE) + ")";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_IS_DCC, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT 0";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::PURCHASE_OFFLINE) +")";
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_PURCHASE);
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::COMPLETION) + ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), debitIssuer);
        if(it1 != issuerTotals.end())
        {
            it1->SetOfflineDCCCount(it1->GetOfflineDCCCount() + it->second.count);
            it1->SetOfflineDCCAmount(it1->GetOfflineDCCAmount() + it->second.total);
        }
        else
        {
            totals.SetIssuerLabel(debitIssuer);

            totals.SetOfflineDCCCount(it->second.count);
            totals.SetOfflineDCCAmount(it->second.total);

            issuerTotals.push_back(totals);
        }
    }

    return SUCCESS;
}
int VFIJournal::ComputeDebitIssuerInstallment(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_BASE_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    sqlQuery += " FROM " + journalNameIt->second;
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::SAVINGS);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::CHEQUE) + ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::INSTALLMENT);
	sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_INSTALMENT)+")";
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_PURCHASE);
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::COMPLETION) + ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), debitIssuer);
        if(it1 != issuerTotals.end())
        {
            it1->SetInstallmentCount(it1->GetInstallmentCount() + it->second.count);
            it1->SetInstallmentAmount(it1->GetInstallmentAmount() + it->second.total);
        }
        else
        {
            totals.SetIssuerLabel(debitIssuer);

            totals.SetInstallmentCount(it->second.count);
            totals.SetInstallmentAmount(it->second.total);

            issuerTotals.push_back(totals);
        }
    }

    return SUCCESS;
}
int VFIJournal::ComputeDebitIssuerTip(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TIP_AMOUNT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    sqlQuery += " FROM " + journalNameIt->second;
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::SAVINGS);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::CHEQUE) + ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::PURCHASE);
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TIP_AMOUNT, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT \'0\'";
    sqlQuery += " AND \"" + data + "\" IS NOT \'\'";
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), debitIssuer);
        if(it1 != issuerTotals.end())
            it1->SetTipAmount(it1->GetTipAmount() + it->second.total);
        else
        {
            totals.SetIssuerLabel(debitIssuer);

            totals.SetTipAmount(it->second.total);

            issuerTotals.push_back(totals);
        }
    }

    // Tip amount
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TIP_AMOUNT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    sqlQuery += " FROM " + journalNameIt->second;
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::SAVINGS);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::CHEQUE) + ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::TIP_ADJUST);
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TIP_AMOUNT, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT \'0\'";
    sqlQuery += " AND \"" + data + "\" IS NOT \'\'";
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), debitIssuer);
        if(it1 != issuerTotals.end())
        {
            it1->SetTipCount(it1->GetTipCount() + it->second.count);
            it1->SetTipAmount(it1->GetTipAmount() + it->second.total);
        }
        else
        {
            totals.SetIssuerLabel(debitIssuer);

            totals.SetTipCount(it->second.count);
            totals.SetTipAmount(it->second.total);

            issuerTotals.push_back(totals);
        }
    }

    return SUCCESS;
}

int VFIJournal::ComputeDebitIssuerCashBack(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_CASHBACK_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::SAVINGS);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::CHEQUE) + ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_CASHBACK_AMT, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT \'0\'";
    sqlQuery += " AND \"" + data + "\" IS NOT \'\'";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::PURCHASE);
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), debitIssuer);
        if(it1 != issuerTotals.end())
        {
            it1->SetCashBackCount(it1->GetCashBackCount() + it->second.count);
            it1->SetCashBackAmount(it1->GetCashBackAmount() + it->second.total);
        }
        else
        {
            totals.SetIssuerLabel(debitIssuer);

            totals.SetCashBackCount(it->second.count);
            totals.SetCashBackAmount(it->second.total);

            issuerTotals.push_back(totals);
        }
    }

    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_BASE_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::SAVINGS);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::CHEQUE) + ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::CASH_OUT);
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), debitIssuer);
        if(it1 != issuerTotals.end())
        {
            it1->SetCashBackCount(it1->GetCashBackCount() + it->second.count);
            it1->SetCashBackAmount(it1->GetCashBackAmount() + it->second.total);
        }
        else
        {
            totals.SetIssuerLabel(debitIssuer);

            totals.SetCashBackCount(it->second.count);
            totals.SetCashBackAmount(it->second.total);

            issuerTotals.push_back(totals);
        }
    }

    return SUCCESS;
}

int VFIJournal::ComputeDebitIssuerRefund(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TOTAL_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::SAVINGS);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::CHEQUE) + ")";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_IS_DCC, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT 1";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::REFUND);
	sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_REFUND);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MERCHANT_DEPOSIT);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_REFUND) + ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
         std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), debitIssuer);
         if(it1 != issuerTotals.end())
         {
             it1->SetRefundCount(it1->GetRefundCount() + it->second.count);
             it1->SetRefundAmount(it1->GetRefundAmount() + it->second.total);
         }
         else
         {
             totals.SetIssuerLabel(debitIssuer);

             totals.SetRefundCount(it->second.count);
             totals.SetRefundAmount(it->second.total);

             issuerTotals.push_back(totals);
         }
    }

    return SUCCESS;
}

int VFIJournal::ComputeDebitIssuerRefundDCC(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TOTAL_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::SAVINGS);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::CHEQUE) + ")";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_IS_DCC, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT 0";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::REFUND);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MERCHANT_DEPOSIT);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_REFUND) + ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
         std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), debitIssuer);
         if(it1 != issuerTotals.end())
         {
             it1->SetRefundDCCCount(it1->GetRefundDCCCount() + it->second.count);
             it1->SetRefundDCCAmount(it1->GetRefundDCCAmount() + it->second.total);
         }
         else
         {
             totals.SetIssuerLabel(debitIssuer);

             totals.SetRefundDCCCount(it->second.count);
             totals.SetRefundDCCAmount(it->second.total);

             issuerTotals.push_back(totals);
         }
    }

    return SUCCESS;
}
int VFIJournal::ComputeDebitIssuerVoidSale(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TOTAL_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::SAVINGS);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::CHEQUE) + ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::VOID);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_VOID)+ ")";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_IS_DCC, 2);
	sqlQuery += " AND \"" + data + "\" IS NOT 1";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_PARENT_TXN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::PURCHASE) ;
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_PURCHASE); //--EMAD--290822-- ADD MPGS
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_PURCHASE);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::COMPLETION);
	sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_COMPLETION)+ ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
         std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), debitIssuer);
         if(it1 != issuerTotals.end())
         {
             it1->SetVoidSaleCount(it1->GetVoidSaleCount() + it->second.count);
             it1->SetVoidSaleAmount(it1->GetVoidSaleAmount() + it->second.total);
         }
         else
         {
             totals.SetIssuerLabel(debitIssuer);

             totals.SetVoidSaleCount(it->second.count);
             totals.SetVoidSaleAmount(it->second.total);

             issuerTotals.push_back(totals);
         }
    }

    // Tip amount
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TIP_AMOUNT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    sqlQuery += " FROM " + journalNameIt->second;
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::SAVINGS);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::CHEQUE) + ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::VOID);
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_IS_DCC, 2);
	sqlQuery += " AND \"" + data + "\" IS NOT 1";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_PARENT_TXN_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::TIP_ADJUST);
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TIP_AMOUNT, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT \'0\'";
    sqlQuery += " AND \"" + data + "\" IS NOT \'\'";
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
      ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
          std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), it->first);
          if(it1 != issuerTotals.end())
          {
              it1->SetVoidSaleCount(it1->GetVoidSaleCount() + it->second.count);
              it1->SetVoidSaleAmount(it1->GetVoidSaleAmount() + it->second.total);
          }
          else
          {
              totals.SetIssuerLabel(it->first);

              totals.SetVoidSaleCount(it->second.count);
              totals.SetVoidSaleAmount(it->second.total);

              issuerTotals.push_back(totals);
          }
    }

    return SUCCESS;
}

int VFIJournal::ComputeDebitIssuerVoidSaleDCC(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TOTAL_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::SAVINGS);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::CHEQUE) + ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::VOID);
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_IS_DCC, 2);
	sqlQuery += " AND \"" + data + "\" IS NOT 0";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_PARENT_TXN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::PURCHASE) ;
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_PURCHASE);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::COMPLETION) + ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
         std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), debitIssuer);
         if(it1 != issuerTotals.end())
         {
             it1->SetVoidSaleDCCCount(it1->GetVoidSaleDCCCount() + it->second.count);
             it1->SetVoidSaleDCCAmount(it1->GetVoidSaleDCCAmount() + it->second.total);
         }
         else
         {
             totals.SetIssuerLabel(debitIssuer);

             totals.SetVoidSaleDCCCount(it->second.count);
             totals.SetVoidSaleDCCAmount(it->second.total);

             issuerTotals.push_back(totals);
         }
    }

    // Tip amount
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TIP_AMOUNT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    sqlQuery += " FROM " + journalNameIt->second;
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::SAVINGS);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::CHEQUE) + ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::VOID);
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_IS_DCC, 2);
	sqlQuery += " AND \"" + data + "\" IS NOT 0";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_PARENT_TXN_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::TIP_ADJUST);
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TIP_AMOUNT, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT \'0\'";
    sqlQuery += " AND \"" + data + "\" IS NOT \'\'";
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
      ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
          std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), it->first);
          if(it1 != issuerTotals.end())
          {
              it1->SetVoidSaleDCCCount(it1->GetVoidSaleDCCCount() + it->second.count);
              it1->SetVoidSaleDCCAmount(it1->GetVoidSaleDCCAmount() + it->second.total);
          }
          else
          {
              totals.SetIssuerLabel(it->first);

              totals.SetVoidSaleDCCCount(it->second.count);
              totals.SetVoidSaleDCCAmount(it->second.total);

              issuerTotals.push_back(totals);
          }
    }

    return SUCCESS;
}

int VFIJournal::ComputeDebitIssuerVoidRefund(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_BASE_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::SAVINGS);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::CHEQUE) + ")";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_IS_DCC, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT 1";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::VOID);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_VOID)+ ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_PARENT_TXN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::REFUND);
	sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_REFUND);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MERCHANT_DEPOSIT);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_REFUND) + ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
         std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), debitIssuer);
         if(it1 != issuerTotals.end())
         {
             it1->SetVoidRefundCount(it1->GetVoidRefundCount() + it->second.count);
             it1->SetVoidRefundAmount(it1->GetVoidRefundAmount() + it->second.total);
         }
         else
         {
             totals.SetIssuerLabel(debitIssuer);

             totals.SetVoidRefundCount(it->second.count);
             totals.SetVoidRefundAmount(it->second.total);

             issuerTotals.push_back(totals);
         }
    }

    return SUCCESS;
}

int VFIJournal::ComputeDebitIssuerVoidRefundDCC(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_BASE_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::SAVINGS);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::CHEQUE) + ")";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_IS_DCC, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT 0";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::VOID);
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_PARENT_TXN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::REFUND);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MERCHANT_DEPOSIT);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_REFUND) + ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
         std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), debitIssuer);
         if(it1 != issuerTotals.end())
         {
             it1->SetVoidRefundDCCCount(it1->GetVoidRefundDCCCount() + it->second.count);
             it1->SetVoidRefundDCCAmount(it1->GetVoidRefundDCCAmount() + it->second.total);
         }
         else
         {
             totals.SetIssuerLabel(debitIssuer);

             totals.SetVoidRefundDCCCount(it->second.count);
             totals.SetVoidRefundDCCAmount(it->second.total);

             issuerTotals.push_back(totals);
         }
    }

    return SUCCESS;
}
int VFIJournal::ComputeDebitIssuerVoidOffline(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_BASE_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::SAVINGS);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::CHEQUE) + ")";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_IS_DCC, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT 1";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::VOID);
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_PARENT_TXN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::PURCHASE_OFFLINE)+")";
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MERCHANT_DEPOSIT);
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_REFUND) + ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
         std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), debitIssuer);
         if(it1 != issuerTotals.end())
         {
             it1->SetVoidOfflineCount(it1->GetVoidOfflineCount() + it->second.count);
             it1->SetVoidOfflineAmount(it1->GetVoidOfflineAmount() + it->second.total);
         }
         else
         {
             totals.SetIssuerLabel(debitIssuer);

             totals.SetVoidOfflineCount(it->second.count);
             totals.SetVoidOfflineAmount(it->second.total);

             issuerTotals.push_back(totals);
         }
    }

    return SUCCESS;
}

int VFIJournal::ComputeDebitIssuerVoidOfflineDCC(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_BASE_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::SAVINGS);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::CHEQUE) + ")";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_IS_DCC, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT 0";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::VOID);
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_PARENT_TXN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::PURCHASE_OFFLINE)+")";
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MERCHANT_DEPOSIT);
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_REFUND) + ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
         std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), debitIssuer);
         if(it1 != issuerTotals.end())
         {
             it1->SetVoidOfflineDCCCount(it1->GetVoidOfflineDCCCount() + it->second.count);
             it1->SetVoidOfflineDCCAmount(it1->GetVoidOfflineDCCAmount() + it->second.total);
         }
         else
         {
             totals.SetIssuerLabel(debitIssuer);

             totals.SetVoidOfflineDCCCount(it->second.count);
             totals.SetVoidOfflineDCCAmount(it->second.total);

             issuerTotals.push_back(totals);
         }
    }

    return SUCCESS;
}
int VFIJournal::ComputeDebitIssuerVoidInstallment(std::vector<VFIIssuerTotals> &issuerTotals)
{
    VFIIssuerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_NAME, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_BASE_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_ACCOUNT_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::SAVINGS);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::CHEQUE) + ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::VOID);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_VOID)+ ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_PARENT_TXN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::INSTALLMENT);
	sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_INSTALMENT)+")";
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MERCHANT_DEPOSIT);
    //sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_REFUND) + ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_CARD_ISSUER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
         std::vector<VFIIssuerTotals>::iterator it1 = std::find(issuerTotals.begin(), issuerTotals.end(), debitIssuer);
         if(it1 != issuerTotals.end())
         {
             it1->SetVoidInstallmentCount(it1->GetVoidInstallmentCount() + it->second.count);
             it1->SetVoidInstallmentAmount(it1->GetVoidInstallmentAmount() + it->second.total);
         }
         else
         {
             totals.SetIssuerLabel(debitIssuer);

             totals.SetVoidInstallmentCount(it->second.count);
             totals.SetVoidInstallmentAmount(it->second.total);

             issuerTotals.push_back(totals);
         }
    }

    return SUCCESS;
}

int VFIJournal::ComputeBatchSale(VFIBatchTotals &batchTotals)
{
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
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::PURCHASE);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_PURCHASE); //--EMAD--290822-- ADD MPGS
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::PURCHASE_OFFLINE);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::INSTALLMENT);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_INSTALMENT);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::COMPLETION);
	sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_COMPLETION)+ ");";

    if((result = GetJournalCountAndTotal(sqlQuery, count, total)) != SUCCESS)
        ERROR_RETURN(result);

    batchTotals.SetSaleCount(count);
    batchTotals.SetSaleAmount(total);

    return SUCCESS;
}

int VFIJournal::ComputeBatchTip(VFIBatchTotals &batchTotals)
{
    int count;
    common::Amount total;
    int result = -1;
    std::string data = "";
    std::string sqlQuery = "";

    sqlQuery = "SELECT COUNT(*),";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TIP_AMOUNT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    sqlQuery += " FROM " + journalNameIt->second;
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::TIP_ADJUST);
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TIP_AMOUNT, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT \'0\'";
    sqlQuery += " AND \"" + data + "\" IS NOT \'\';";

    if((result = GetJournalCountAndTotal(sqlQuery, count, total)) != SUCCESS)
        ERROR_RETURN(result);

    batchTotals.SetTipCount(count);
    batchTotals.SetTipAmount(total);
    total = common::Amount();

    sqlQuery = "SELECT COUNT(*),";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TIP_AMOUNT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    sqlQuery += " FROM " + journalNameIt->second;
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::PURCHASE);
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TIP_AMOUNT, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT \'0\'";
    sqlQuery += " AND \"" + data + "\" IS NOT \'\';";

    if((result = GetJournalCountAndTotal(sqlQuery, count, total)) != SUCCESS)
        ERROR_RETURN(result);

    batchTotals.SetTipAmount(batchTotals.GetTipAmount() + total);

    return SUCCESS;
}

int VFIJournal::ComputeBatchCashBack(VFIBatchTotals &batchTotals)
{
    int count;
    common::Amount total;
    int result = -1;
    std::string data = "";
    std::string sqlQuery = "";
    sqlQuery = "SELECT COUNT(*),";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_CASHBACK_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_CASHBACK_AMT, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT \'0\'";
    sqlQuery += " AND \"" + data + "\" IS NOT \'\'";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::PURCHASE) + ";";

    if((result = GetJournalCountAndTotal(sqlQuery, count, total)) != SUCCESS)
        ERROR_RETURN(result);

    batchTotals.SetCashBackCount(count);
    batchTotals.SetCashBackAmount(total);
    total = common::Amount();

    sqlQuery = "SELECT COUNT(*),";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_BASE_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::CASH_OUT) + ";";

    if((result = GetJournalCountAndTotal(sqlQuery, count, total)) != SUCCESS)
        ERROR_RETURN(result);

    batchTotals.SetCashBackCount(batchTotals.GetCashBackCount() + count);
    batchTotals.SetCashBackAmount(batchTotals.GetCashBackAmount() + total);

    return SUCCESS;
}

int VFIJournal::ComputeBatchRefund(VFIBatchTotals &batchTotals)
{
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
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::REFUND);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_REFUND);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MERCHANT_DEPOSIT);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_REFUND) + ");";

    if((result = GetJournalCountAndTotal(sqlQuery, count, total)) != SUCCESS)
        ERROR_RETURN(result);

    batchTotals.SetRefundCount(count);
    batchTotals.SetRefundAmount(total);

    return SUCCESS;
}

int VFIJournal::ComputeBatchVoidSale(VFIBatchTotals &batchTotals)
{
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
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::VOID);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_VOID)+ ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_PARENT_TXN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::PURCHASE);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_PURCHASE); //--EMAD--290822-- ADD MPGS
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::PURCHASE_OFFLINE);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::COMPLETION);
	sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_COMPLETION);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::INSTALLMENT);
	sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_INSTALMENT)+ ");";

    if((result = GetJournalCountAndTotal(sqlQuery, count, total)) != SUCCESS)
        ERROR_RETURN(result);

    batchTotals.SetVoidSaleCount(count);
    batchTotals.SetVoidSaleAmount(total);

    sqlQuery = "SELECT COUNT(*),";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TIP_AMOUNT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::VOID);
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_PARENT_TXN_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::TIP_ADJUST);

    if((result = GetJournalCountAndTotal(sqlQuery, count, total)) != SUCCESS)
        ERROR_RETURN(result);

    batchTotals.SetVoidSaleCount(batchTotals.GetVoidSaleCount() + count);
    batchTotals.SetVoidSaleAmount(batchTotals.GetVoidSaleAmount() + total);

    return SUCCESS;
}

int VFIJournal::ComputeBatchVoidRefund(VFIBatchTotals &batchTotals)
{
    int count;
    common::Amount total;
    int result = -1;
    std::string data = "";
    std::string sqlQuery = "";

    sqlQuery = "SELECT COUNT(*),";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_BASE_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::VOID);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_VOID)+ ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_PARENT_TXN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::REFUND);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_REFUND);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MERCHANT_DEPOSIT);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_REFUND) + ");";

    if((result = GetJournalCountAndTotal(sqlQuery, count, total)) != SUCCESS)
        ERROR_RETURN(result);

    batchTotals.SetVoidRefundCount(count);
    batchTotals.SetVoidRefundAmount(total);

    return SUCCESS;
}

int VFIJournal::ComputeBatchTerminalTotals(VFIBatchTotals &batchTotals)
{
    common::Amount terminaltotals;

    terminaltotals = (batchTotals.GetSaleAmount() + batchTotals.GetTipAmount() + batchTotals.GetVoidRefundAmount() + batchTotals.GetCashBackAmount());
    terminaltotals -= (batchTotals.GetRefundAmount() + batchTotals.GetVoidSaleAmount());
    batchTotals.SetTerminalTotals(terminaltotals);

    return SUCCESS;
}

int VFIJournal::ComputeHostDebit(VFIHostTotals &hostTotals)
{
    int result  =-1;
    int count;
    common::Amount total;
    std::string data = "";
    std::string sqlQuery = "";

    sqlQuery = "SELECT COUNT(*),";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TOTAL_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::PURCHASE);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_PURCHASE); //--EMAD--290822-- ADD MPGS
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::PURCHASE_OFFLINE);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::INSTALLMENT);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_INSTALMENT);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::COMPLETION);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_COMPLETION)+ ");";

    if((result = GetJournalCountAndTotal(sqlQuery, count, total)) != SUCCESS)
        ERROR_RETURN(result);

    hostTotals.SetDebitCount(count);
    hostTotals.SetDebitAmount(total);
    total = common::Amount();

    sqlQuery = "SELECT COUNT(*),";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TIP_AMOUNT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::TIP_ADJUST) + ";";

    if((result = GetJournalCountAndTotal(sqlQuery, count, total)) != SUCCESS)
        ERROR_RETURN(result);

    hostTotals.SetDebitCount(hostTotals.GetDebitCount() + count);
    hostTotals.SetDebitAmount(hostTotals.GetDebitAmount() + total);

    return SUCCESS;
}

int VFIJournal::ComputeHostDebitReversal(VFIHostTotals &hostTotals)
{
    int result  =-1;
    int count;
    common::Amount total;
    std::string data = "";
    std::string sqlQuery = "";

    sqlQuery = "SELECT COUNT(*),";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TOTAL_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::VOID);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_VOID)+ ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_PARENT_TXN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::PURCHASE);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::PURCHASE_OFFLINE);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::COMPLETION);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_COMPLETION);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_INSTALMENT);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::INSTALLMENT) + ");";

    if((result = GetJournalCountAndTotal(sqlQuery, count, total)) != SUCCESS)
        ERROR_RETURN(result);

    hostTotals.SetDebitReversalCount(count);
    hostTotals.SetDebitReversalAmount(total);

    sqlQuery = "SELECT COUNT(*),";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TIP_AMOUNT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::VOID);
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_PARENT_TXN_TYPE, 2);
    sqlQuery += " AND \"" + data + "\" = " + utility::inttostr(common::TIP_ADJUST) + ";";

    if((result = GetJournalCountAndTotal(sqlQuery, count, total)) != SUCCESS)
        ERROR_RETURN(result);

    hostTotals.SetDebitReversalCount(hostTotals.GetDebitReversalCount() + count);
    hostTotals.SetDebitReversalAmount(hostTotals.GetDebitReversalAmount() + total);

    return SUCCESS;
}

int VFIJournal::ComputeHostCredit(VFIHostTotals &hostTotals)
{
    int result  =-1;
    int count;
    common::Amount total;
    std::string data = "";
    std::string sqlQuery = "";

    sqlQuery = "SELECT COUNT(*),";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TOTAL_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::REFUND);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_REFUND);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MERCHANT_DEPOSIT);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_REFUND) + ");";

    if((result = GetJournalCountAndTotal(sqlQuery, count, total)) != SUCCESS)
        ERROR_RETURN(result);

    hostTotals.SetCreditCount(count);
    hostTotals.SetCreditAmount(total);

    return SUCCESS;
}

int VFIJournal::ComputeHostCreditReversal(VFIHostTotals &hostTotals)
{
    int result  =-1;
    int count;
    common::Amount total;
    std::string data = "";
    std::string sqlQuery = "";

    sqlQuery = "SELECT COUNT(*),";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TOTAL_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::VOID);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_VOID)+ ")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_PARENT_TXN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::REFUND);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_REFUND);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MERCHANT_DEPOSIT);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_REFUND) + ");";

    if((result = GetJournalCountAndTotal(sqlQuery, count, total)) != SUCCESS)
        ERROR_RETURN(result);

    hostTotals.SetCreditReversalCount(count);
    hostTotals.SetCreditReversalAmount(total);

    return SUCCESS;
}

int VFIJournal::ComputeHostNetFee(VFIHostTotals &hostTotals)
{
    common::Amount total;

    total = hostTotals.GetDebitAmount() - hostTotals.GetDebitReversalAmount() - hostTotals.GetCreditAmount() + hostTotals.GetCreditReversalAmount();

    hostTotals.SetNetAmount(total);

    return SUCCESS;
}

int VFIJournal::ComputeHostCreditFee(VFIHostTotals &hostTotals)
{
    common::Amount total;

    total = hostTotals.GetCreditAmount() - hostTotals.GetCreditReversalAmount();

    hostTotals.SetCreditFeeAmount(total);

    return SUCCESS;
}

int VFIJournal::ComputeHostDebitFee(VFIHostTotals &hostTotals)
{
    common::Amount total;

    total = hostTotals.GetDebitAmount() - hostTotals.GetDebitReversalAmount();

    hostTotals.SetDebitFeeAmount(total);

    return SUCCESS;
}

int VFIJournal::ComputeServerSale(std::vector<VFIServerTotals> &serverTotals)
{
    VFIServerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_SERVER_ID, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_BASE_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::PURCHASE);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_PURCHASE); //--EMAD--290822-- ADD MPGS
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::TIP_ADJUST) + ")";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_TIP_AMOUNT, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT \'0\'";
    sqlQuery += " AND \"" + data + "\" IS NOT \'\'";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_SERVER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIServerTotals>::iterator it1 = std::find(serverTotals.begin(), serverTotals.end(), it->first);
        if(it1 != serverTotals.end())
        {
            it1->SetSaleCount(it->second.count);
            it1->SetSaleAmount(it->second.total);
        }
        else
        {
            totals.SetServerId(it->first);

            totals.SetSaleCount(it->second.count);
            totals.SetSaleAmount(it->second.total);

            serverTotals.push_back(totals);
        }
    }

    return SUCCESS;
}

int VFIJournal::ComputeServerTip(std::vector<VFIServerTotals> &serverTotals)
{
    VFIServerTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_SERVER_ID, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TIP_AMOUNT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::PURCHASE);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::TIP_ADJUST) + ")";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_TIP_AMOUNT, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT \'0\'";
    sqlQuery += " AND \"" + data + "\" IS NOT \'\'";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_SERVER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIServerTotals>::iterator it1 = std::find(serverTotals.begin(), serverTotals.end(), it->first);
        if(it1 != serverTotals.end())
        {
            it1->SetTipCount(it->second.count);
            it1->SetTipAmount(it->second.total);
        }
        else
        {
            totals.SetServerId(it->first);

            totals.SetTipCount(it->second.count);
            totals.SetTipAmount(it->second.total);

            serverTotals.push_back(totals);
        }
    }

    return SUCCESS;
}

int VFIJournal::ComputeServerTotal(std::vector<VFIServerTotals> &serverTotals)
{
    for(std::vector<VFIServerTotals>::iterator it = serverTotals.begin(); it != serverTotals.end(); it++)
    {
        it->SetTotalCount(it->GetTipCount()); // Sale + Tip should contain only one count
        it->SetTotalAmount(it->GetSaleAmount() + it->GetTipAmount());
    }

    return SUCCESS;
}

int VFIJournal::ComputeUserSale(std::vector<VFIUserTotals> &userTotals)
{
    VFIUserTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_USER_ID, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_BASE_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::PURCHASE);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_PURCHASE); //--EMAD--290822-- ADD MPGS
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_PURCHASE) + ")";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_BASE_AMT, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT \'0\'";
    sqlQuery += " AND \"" + data + "\" IS NOT \'\'";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_USER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIUserTotals>::iterator it1 = std::find(userTotals.begin(), userTotals.end(), atoi(it->first.c_str()));
        if(it1 != userTotals.end())
        {
            it1->SetSaleCount(it->second.count);
            it1->SetSaleAmount(it->second.total);
        }
        else
        {
            totals.SetUserId(atoi(it->first.c_str()));

            totals.SetSaleCount(it->second.count);
            totals.SetSaleAmount(it->second.total);

            userTotals.push_back(totals);
        }
    }

    return SUCCESS;
}

int VFIJournal::ComputeUserRefund(std::vector<VFIUserTotals> &userTotals)
{
    VFIUserTotals totals;
    std::map<std::string, CountAndTotal> countandTotal;
    std::string data = "";
    std::string sqlQuery = "";
    int result = -1;

    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_USER_ID, 2);
    sqlQuery = "SELECT COUNT(*), \"" + data + "\",";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_BASE_AMT, 2);
    sqlQuery += "SUM(\"" + data + "\")";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_STATUS, 2);
    sqlQuery += " FROM " + journalNameIt->second;
    sqlQuery += " WHERE \"" + data + "\" = " + utility::inttostr(common::APPROVED);
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    sqlQuery += " AND \"" + data + "\" = \'" + bussinessDay + "\'";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_TRN_TYPE, 2);
    sqlQuery += " AND (\"" + data + "\" = " + utility::inttostr(common::REFUND);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::MPGS_REFUND);
    sqlQuery += " OR \"" + data + "\" = " + utility::inttostr(common::VOUCHER_ENTRY_REFUND) + ")";
    data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_BASE_AMT, 2);
    sqlQuery += " AND \"" + data + "\" IS NOT \'0\'";
    sqlQuery += " AND \"" + data + "\" IS NOT \'\'";
    data = utility::bytes_to_hex((const unsigned char*)TAG_TXN_USER_ID, 2);
    sqlQuery += " GROUP BY \"" + data + "\";";

    if((result = GetJournalCountAndTotal(sqlQuery, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    for(std::map<std::string, CountAndTotal>::iterator it = countandTotal.begin(); it != countandTotal.end(); it++)
    {
        std::vector<VFIUserTotals>::iterator it1 = std::find(userTotals.begin(), userTotals.end(), atoi(it->first.c_str()));
        if(it1 != userTotals.end())
        {
            it1->SetRefundCount(it->second.count);
            it1->SetRefundAmount(it->second.total);
        }
        else
        {
            totals.SetUserId(atoi(it->first.c_str()));

            totals.SetRefundCount(it->second.count);
            totals.SetRefundAmount(it->second.total);

            userTotals.push_back(totals);
        }
    }

    return SUCCESS;
}

int VFIJournal::ComputeUserTotal(std::vector<VFIUserTotals> &userTotals)
{
    for(std::vector<VFIUserTotals>::iterator it = userTotals.begin(); it != userTotals.end(); it++)
    {
        it->SetTotalCount(it->GetSaleCount() + it->GetRefundCount());
        it->SetTotalAmount(it->GetSaleAmount() - it->GetRefundAmount());
    }

    return SUCCESS;
}

std::string VFIJournal::FormQuery(std::string journalName, FieldValue searchContext, SearchMethod method, FieldValue splCondition, short offset, Query_Type queryType)
{
    bool whereClauseIsAdded = false, moreThanOneCondition = false;
    std::string sqlQuery = "";

    if(journalName.empty())
        return sqlQuery;

    switch(queryType)
    {
        case Count_Query:
            sqlQuery = "SELECT COUNT(*) FROM " + journalName;
            break;

        case Select_Query:
            sqlQuery = "SELECT * FROM " + journalName;
            break;

        case Delete_Query:
            sqlQuery = "DELETE FROM " + journalName;
            break;

        case Update_Query:
            sqlQuery = "UPDATE " + journalName + " SET ";


            for(FieldValue::iterator it = journalFieldData.begin(); it != journalFieldData.end(); it++)
            {
                if(moreThanOneCondition)
                    sqlQuery += ", ";

                std::string data = utility::bytes_to_hex((unsigned char *)it->first.c_str(), it->first.length());

                sqlQuery += "\'" + data + "\'" + " = " + "\'" + it->second + "\'";

                moreThanOneCondition = true;
            }

            moreThanOneCondition = false;
            break;

        default:
            return "";
    }

    if(!searchContext.empty())
    {
        whereClauseIsAdded = true;
        sqlQuery += " WHERE ";

        for (FieldValue::iterator it = searchContext.begin(); it != searchContext.end(); it++)
        {
            if(moreThanOneCondition)
                sqlQuery += " AND ";

            if(method == Bitwise)
                sqlQuery += "(\"" + it->first + "\"" + " & " + it->second + ")" + " >  0";//--HSHM--190418-- ">0" won't work for multiconditions for example for approved transactions we need to get transactions that are approved and not reversed
            else
                sqlQuery += "\"" + it->first + "\"" + " = \'" + it->second + "\'";

            moreThanOneCondition = true;
        }
    }

    if(!splCondition.empty())
    {
        if(!whereClauseIsAdded)
            sqlQuery += " WHERE ";

        for (FieldValue::iterator it = splCondition.begin(); it != splCondition.end(); it++)
        {
            if(moreThanOneCondition)
                sqlQuery += " AND ";

            sqlQuery += "\"" + it->first + "\"" + " = \'" + it->second + "\'";

            moreThanOneCondition = true;
        }
    }

    if(offset >= 0)
        sqlQuery += " LIMIT 1 OFFSET " + utility::inttostr(offset);

    sqlQuery += ";";

    return sqlQuery;
}

int VFIJournal::FormTimeQuery(std::string key, std::string time, std::string variationTime, transaction::GenericDataContainer txnData, std::string &sqlQuery)
{
    int result = -1;
    int journalType = Close_Tab;
    std::string startTime = "", endTime = "";

    if((result = GetTimeDifference(time, variationTime, startTime, endTime)) != SUCCESS)
        ERROR_RETURN(result);

    txnData.GetDataInt(TAG_TXN_JOURNAL_TYPE, journalType);

    switch(journalType)
    {
        case Close_Tab:
        {
            bool closeTabExist = false;

            if((result = DeriveJournalName(&txnData)) != SUCCESS)
                ERROR_RETURN(result);

            journalNameIt = journalNames.find(DEFAULT_JOURNAL_NAME);
            if(journalNameIt == journalNames.end())
                ERROR_RETURN(JOURNAL_NAME_EMPTY);

            if((result = JournalExist(journalNameIt->second, closeTabExist)) != SUCCESS)
                ERROR_RETURN(result);

            if(!closeTabExist)
                ERROR_RETURN(VFI_JOURNAL_BATCH_EMPTY_ERROR);

            sqlQuery = "SELECT * FROM " + journalNameIt->second;

            // Concentrate only on HHMMSS
            sqlQuery += " WHERE (SUBSTR(\"" + utility::bytes_to_hex((const unsigned char *)key.c_str(), 2) + "\", 9, 6) BETWEEN \'" + startTime + "\' AND \'" + endTime + "\')";

            // Business day
            sqlQuery += " AND \"" + utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2) + "\" = \'" + bussinessDay + "\'";

            // Transaction status is approved
            sqlQuery += " AND \"" + utility::bytes_to_hex((const unsigned char *)TAG_TXN_TRN_STATUS, 2) + "\" = " + utility::inttostr(common::APPROVED);
        }
            break;

        case Open_Tab:
        {
            bool openTabExist = false;

            if((result = DeriveJournalName(&txnData)) != SUCCESS)
                ERROR_RETURN(result);

            journalNameIt = journalNames.find(DEFAULT_JOURNAL_NAME);
            if(journalNameIt == journalNames.end())
                ERROR_RETURN(JOURNAL_NAME_EMPTY);

            if((result = JournalExist(journalNameIt->second, openTabExist)) != SUCCESS)
                ERROR_RETURN(result);

            if(!openTabExist)
                ERROR_RETURN(VFI_JOURNAL_BATCH_EMPTY_ERROR);

            sqlQuery = "SELECT * FROM " + journalNameIt->second;

            // Concentrate only on HHMMSS
            sqlQuery += " WHERE (SUBSTR(\"" + utility::bytes_to_hex((const unsigned char *)key.c_str(), 2) + "\", 9, 6) BETWEEN \'" + startTime + "\' AND \'" + endTime + "\')";

            // Transaction status is approved
            sqlQuery += " AND \"" + utility::bytes_to_hex((const unsigned char *)TAG_TXN_TRN_STATUS, 2) + "\" = " + utility::inttostr(common::APPROVED);

        }
            break;

        case All_Tab:
        {
            bool openTabExist = false, closeTabExist = false;

            txnData.SetDataInt(TAG_TXN_JOURNAL_TYPE, Open_Tab);
            if((result = DeriveJournalName(&txnData)) != SUCCESS)
                ERROR_RETURN(result);

            journalNameIt = journalNames.find(DEFAULT_JOURNAL_NAME);
            if(journalNameIt == journalNames.end())
                ERROR_RETURN(JOURNAL_NAME_EMPTY);

            JournalExist(journalNameIt->second, openTabExist);
            if(openTabExist)
            {
                sqlQuery = "SELECT * FROM " + journalNameIt->second;

                // Concentrate only on HHMMSS
                sqlQuery += " WHERE (SUBSTR(\"" + utility::bytes_to_hex((const unsigned char *)key.c_str(), 2) + "\", 9, 6) BETWEEN \'" + startTime + "\' AND \'" + endTime + "\')";

                // Business day
                sqlQuery += " AND \"" + utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2) + "\" = \'" + bussinessDay + "\'";

                // Transaction status is approved
                sqlQuery += " AND \"" + utility::bytes_to_hex((const unsigned char *)TAG_TXN_TRN_STATUS, 2) + "\" = " + utility::inttostr(common::APPROVED);
            }

            txnData.SetDataInt(TAG_TXN_JOURNAL_TYPE, Close_Tab);
            if((result = DeriveJournalName(&txnData)) != SUCCESS)
                ERROR_RETURN(result);

            journalNameIt = journalNames.find(DEFAULT_JOURNAL_NAME);
            if(journalNameIt == journalNames.end())
                ERROR_RETURN(JOURNAL_NAME_EMPTY);

            JournalExist(journalNameIt->second, closeTabExist);
            if(closeTabExist)
            {
                if(openTabExist)
                    sqlQuery += " UNION ALL ";

                sqlQuery += "SELECT * FROM " + journalNameIt->second;

                // Concentrate only on HHMMSS
                sqlQuery += " WHERE (SUBSTR(\"" + utility::bytes_to_hex((const unsigned char *)key.c_str(), 2) + "\", 9, 6) BETWEEN \'" + startTime + "\' AND \'" + endTime + "\')";

                // Transaction status is approved
                sqlQuery += " AND \"" + utility::bytes_to_hex((const unsigned char *)TAG_TXN_TRN_STATUS, 2) + "\" = " + utility::inttostr(common::APPROVED);
            }

            if(!openTabExist && !closeTabExist)
                ERROR_RETURN(VFI_JOURNAL_BATCH_EMPTY_ERROR);
        }
            break;
    }

    return SUCCESS;
}

int VFIJournal::FormAmountQuery(std::string key, common::Amount amount, common::Amount variationAmount, transaction::GenericDataContainer txnData, std::string &sqlQuery)
{
    int result = -1;
    int journalType = Close_Tab;

    txnData.GetDataInt(TAG_TXN_JOURNAL_TYPE, journalType);

    common::Amount maxAmt = amount + variationAmount;
    common::Amount minAmt = amount - variationAmount;

    if ((long long)minAmt <= 0L)
        minAmt.SetValue("0");

    if(minAmt.GetValue().empty() || maxAmt.GetValue().empty())
       ERROR_RETURN(VFI_JOURNAL_INTERNAL_ERROR);

    switch(journalType)
    {
        case Close_Tab:
        {
            bool closeTabExist = false;

            if((result = DeriveJournalName(&txnData)) != SUCCESS)
                ERROR_RETURN(result);

            journalNameIt = journalNames.find(DEFAULT_JOURNAL_NAME);
            if(journalNameIt == journalNames.end())
                ERROR_RETURN(JOURNAL_NAME_EMPTY);

            if((result = JournalExist(journalNameIt->second, closeTabExist)) != SUCCESS)
                ERROR_RETURN(result);

            if(!closeTabExist)
                ERROR_RETURN(VFI_JOURNAL_BATCH_EMPTY_ERROR);

            sqlQuery = "SELECT * FROM " + journalNameIt->second;

            sqlQuery += " WHERE CAST(\"" + utility::bytes_to_hex((const unsigned char *)key.c_str(), 2) + "\" AS LONG) BETWEEN " + minAmt.GetValue() + " AND " + maxAmt.GetValue();

            // Business day
            sqlQuery += " AND \"" + utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2) + "\" = \'" + bussinessDay + "\'";

            // Transaction status is approved
            sqlQuery += " AND \"" + utility::bytes_to_hex((const unsigned char *)TAG_TXN_TRN_STATUS, 2) + "\" = " + utility::inttostr(common::APPROVED);
        }
            break;

        case Open_Tab:
        {
            bool openTabExist = false;

            if((result = DeriveJournalName(&txnData)) != SUCCESS)
                ERROR_RETURN(result);

            journalNameIt = journalNames.find(DEFAULT_JOURNAL_NAME);
            if(journalNameIt == journalNames.end())
                ERROR_RETURN(JOURNAL_NAME_EMPTY);

            if((result = JournalExist(journalNameIt->second, openTabExist)) != SUCCESS)
                ERROR_RETURN(result);

            if(!openTabExist)
                ERROR_RETURN(VFI_JOURNAL_BATCH_EMPTY_ERROR);

            sqlQuery = "SELECT * FROM " + journalNameIt->second;

            // Condition
            sqlQuery += " WHERE CAST(\"" + utility::bytes_to_hex((const unsigned char *)key.c_str(), 2) + "\" AS LONG) BETWEEN " + minAmt.GetValue() + " AND " + maxAmt.GetValue();

            // Transaction status is approved
            sqlQuery += " AND \"" + utility::bytes_to_hex((const unsigned char *)TAG_TXN_TRN_STATUS, 2) + "\" = " + utility::inttostr(common::APPROVED);

        }
            break;

        case All_Tab:
        {
            bool openTabExist = false, closeTabExist = false;

            txnData.SetDataInt(TAG_TXN_JOURNAL_TYPE, Open_Tab);
            if((result = DeriveJournalName(&txnData)) != SUCCESS)
                ERROR_RETURN(result);

            journalNameIt = journalNames.find(DEFAULT_JOURNAL_NAME);
            if(journalNameIt == journalNames.end())
                ERROR_RETURN(JOURNAL_NAME_EMPTY);

            JournalExist(journalNameIt->second, openTabExist);
            if(openTabExist)
            {
                sqlQuery = "SELECT * FROM " + journalNameIt->second;

                // Condition
                sqlQuery += " WHERE CAST(\"" + utility::bytes_to_hex((const unsigned char *)key.c_str(), 2) + "\" AS LONG) BETWEEN " + minAmt.GetValue() + " AND " + maxAmt.GetValue();

                // Business day
                sqlQuery += " AND \"" + utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2) + "\" = \'" + bussinessDay + "\'";

                // Transaction status is approved
                sqlQuery += " AND \"" + utility::bytes_to_hex((const unsigned char *)TAG_TXN_TRN_STATUS, 2) + "\" = " + utility::inttostr(common::APPROVED);
            }

            txnData.SetDataInt(TAG_TXN_JOURNAL_TYPE, Close_Tab);
            if((result = DeriveJournalName(&txnData)) != SUCCESS)
                ERROR_RETURN(result);

            journalNameIt = journalNames.find(DEFAULT_JOURNAL_NAME);
            if(journalNameIt == journalNames.end())
                ERROR_RETURN(JOURNAL_NAME_EMPTY);

            JournalExist(journalNameIt->second, closeTabExist);
            if(closeTabExist)
            {
                if(openTabExist)
                    sqlQuery += " UNION ALL ";

                sqlQuery += "SELECT * FROM " + journalNameIt->second;

                // Condition
                sqlQuery += " WHERE CAST(\"" + utility::bytes_to_hex((const unsigned char *)key.c_str(), 2) + "\" AS LONG) BETWEEN " + minAmt.GetValue() + " AND " + maxAmt.GetValue();

                // Transaction status is approved
                sqlQuery += " AND \"" + utility::bytes_to_hex((const unsigned char *)TAG_TXN_TRN_STATUS, 2) + "\" = " + utility::inttostr(common::APPROVED);
            }

            if(!openTabExist && !closeTabExist)
                ERROR_RETURN(VFI_JOURNAL_BATCH_EMPTY_ERROR);
        }
            break;
    }

    return SUCCESS;
}

int VFIJournal::UpdateSecondaryBatch()
{
    int result = -1;
    std::string hostBussinessDay = "";

    configProvider->get(config::CONFIG_HOST_MERCHANT_CONFIG_BUSINESS_DAY_HOST, hostBussinessDay);

    if(hostBussinessDay.empty())
        ERROR_RETURN(VFI_JOURNAL_BUSINESSDAY_EMPTY);

    if((result = DeriveJournalName()) != SUCCESS)
        ERROR_RETURN(result);

    journalNameIt = journalNames.find(DEFAULT_JOURNAL_NAME);
    if(journalNameIt == journalNames.end())
        ERROR_RETURN(JOURNAL_NAME_EMPTY);

    bool exist = false;
    if((result = JournalExist(journalNameIt->second, exist)) != SUCCESS)
        ERROR_RETURN(result);

    if(!exist)
        ERROR_RETURN(VFI_JOURNAL_BATCH_EMPTY_ERROR);

    journalFieldData = FieldValue();
    journalFieldData[TAG_ACQ_HOST_BUSINESS_DAY] = hostBussinessDay;

    std::stringstream stream;
    stream << (TXN_INFO_ADVICE | TXN_INFO_REPEAT_ADVICE);

    FieldValue searchContext;
    std::string data = utility::bytes_to_hex((const unsigned char *)TAG_TXN_INFO, 2);
    searchContext[data] = stream.str();

    FieldValue splCondition;
    splCondition = FieldValue();
    data = utility::bytes_to_hex((const unsigned char *)TAG_ACQ_HOST_BUSINESS_DAY, 2);
    splCondition[data] = bussinessDay;

    if((result = UpdateJournalEntryFields(FormQuery(journalNameIt->second, searchContext, Bitwise, splCondition, -1, Update_Query))) != SUCCESS)
        ERROR_RETURN(result);

    return SUCCESS;
}
