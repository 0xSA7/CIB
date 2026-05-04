/*
 * VFIJournal.h
 *
 *  Created on: 09-May-2014
 *      Author: vinnoth_k1
 */

#ifndef VFIJOURNAL_H_
#define VFIJOURNAL_H_

#include "BaseJournal.h"
#include "VFIHostTotals.h"
#include "VFIIssuerTotals.h"
#include "VFIBatchTotals.h"
#include "VFIServerTotals.h"
#include "VFIUserTotals.h"
#include "Framework\Core\Shared\GenericDataContainer.h"

#include "VFIJournalError.h"

namespace journal
{

class VFIJournal: public BaseJournal
{
public:

    static VFIJournal* GetVFIJournalInstance(std::string aBaseDir="");
    static int DestroyJournalInstance();

    virtual int Update(transaction::GenericDataContainer &txnData, unsigned short journalType = JOURNAL_ALL);

    virtual int Query(unsigned long txnQualifier, transaction::GenericDataContainer &txnData, int &totalCount, Position pos = First_Record);

    virtual int GetLastTxn(transaction::GenericDataContainer &txnData);

    virtual int GetFirstTxn(transaction::GenericDataContainer &txnData);

    virtual int GetPowerFailTxn(transaction::GenericDataContainer &txnData);

    virtual int GetTxn(std::map<std::string, std::string> txnReference, transaction::GenericDataContainer &txnData, int &totalCount, Position pos = First_Record);

    virtual int GetTxnCount(unsigned long txnQualifier, int &totalCount, transaction::GenericDataContainer &txnData);

    virtual int Delete(unsigned long txnQualifier, transaction::GenericDataContainer &txnData);

    virtual int DeleteJournal();

    virtual int DeleteTxn(std::map<std::string, std::string> txnReference, transaction::GenericDataContainer &txnData);

    virtual int Reset();

    int GetTipTxn(std::string serverId, transaction::GenericDataContainer &tipTxnData, int &totalCount, Position pos = First_Record);

    int GetTxn(std::string key, common::Amount amount, common::Amount variationAmount, transaction::GenericDataContainer &txnData, int &totalCount, Position pos = First_Record);

    int GetTxn(std::string key, std::string time, std::string variationTime, transaction::GenericDataContainer &txnData, int &totalCount, Position pos = First_Record);

    int UpdateSecondaryBatch();

    int GetTotals(std::vector<VFIIssuerTotals> &issuerTotals);

    int GetTotals(std::vector<VFIServerTotals> &serverTotals);

    int GetTotals(std::vector<VFIUserTotals> &userTotals);

    int GetTotals(VFIHostTotals &hostTotals);

    int GetTotals(VFIBatchTotals &batchTotals);

    int GetOfflineAmount(transaction::GenericDataContainer & txnData, common::Amount & totalAmount);



protected:

    virtual int InitialiseFieldDefinition();

    virtual int DeriveJournalName(transaction::GenericDataContainer *transactionData = NULL);
    virtual int PrepareJournalEntry(transaction::GenericDataContainer &txnData);

      virtual int ExtractJournalEntry(transaction::GenericDataContainer &txnData);

    VFIJournal(std::string aBaseDir="");

    ~VFIJournal();
    JournalNames journalNames;
    JournalNames::const_iterator journalNameIt;
    std::string bussinessDay;
    std::string debitIssuer;
private:
    static VFIJournal* ptrVFIJournal;

    short offset;

    typedef enum
    {
        Count_Query = 0, Select_Query, Delete_Query, Update_Query
    }Query_Type;




    int IsEmpty();
    int ValidateOffset(Position pos, short totalRecordCount);


    std::string FormQuery(std::string journalName, FieldValue searchContext, SearchMethod method, FieldValue splCondition, short offset, Query_Type queryType = Select_Query);

    int FormTimeQuery(std::string key, std::string time, std::string variationTime, transaction::GenericDataContainer txnData, std::string &sqlQuery);

    int FormAmountQuery(std::string key, common::Amount amount, common::Amount variationAmount, transaction::GenericDataContainer txnData, std::string &sqlQuery);

    int GetTimeDifference(std::string time, std::string variationTime, std::string &startTime, std::string &endTime);

    // Issuer totals
    int ComputeIssuerSale(std::vector<VFIIssuerTotals> &issuerTotals);
    int ComputeIssuerSaleDCC(std::vector<VFIIssuerTotals> &issuerTotals);
    int ComputeIssuerOfflineSale(std::vector<VFIIssuerTotals> &issuerTotals);
    int ComputeIssuerOfflineSaleDCC(std::vector<VFIIssuerTotals> &issuerTotals);
    int ComputeIssuerInstallment(std::vector<VFIIssuerTotals> &issuerTotals);
    int ComputeIssuerInstallmentByCID(std::vector<VFIIssuerTotals> &issuerTotals);
    int ComputeIssuerInstallmentFeesByCID(std::vector<VFIIssuerTotals> &issuerTotals);
    int ComputeIssuerInstallmentRefundByCID(std::vector<VFIIssuerTotals> &issuerTotals);
    int ComputeIssuerInstallmentRefundFeesByCID(std::vector<VFIIssuerTotals> &issuerTotals);

    int ComputeIssuerTip(std::vector<VFIIssuerTotals> &issuerTotals);
    int ComputeIssuerDiscount(std::vector<VFIIssuerTotals> &issuerTotals, int type);
    int ComputeIssuerCashBack(std::vector<VFIIssuerTotals> &issuerTotals);
    int ComputeIssuerRefund(std::vector<VFIIssuerTotals> &issuerTotals);
    int ComputeIssuerRefundDCC(std::vector<VFIIssuerTotals> &issuerTotals);
    int ComputeIssuerVoidSale(std::vector<VFIIssuerTotals> &issuerTotals);
    int ComputeIssuerVoidSaleDCC(std::vector<VFIIssuerTotals> &issuerTotals);
    int ComputeIssuerVoidRefund(std::vector<VFIIssuerTotals> &issuerTotals);
    int ComputeIssuerVoidRefundDCC(std::vector<VFIIssuerTotals> &issuerTotals);
    int ComputeIssuerVoidOffline(std::vector<VFIIssuerTotals> &issuerTotals);
    int ComputeIssuerVoidOfflineDCC(std::vector<VFIIssuerTotals> &issuerTotals);
    int ComputeIssuerVoidInstallment(std::vector<VFIIssuerTotals> &issuerTotals);
    int ComputeIssuerVoidInstallmentCID(std::vector<VFIIssuerTotals> &issuerTotals);
    int ComputeIssuerVoidInstallmentFeesCID(std::vector<VFIIssuerTotals> &issuerTotals);

    int ComputeIssuerVoidInstallmentRefundByCID(std::vector<VFIIssuerTotals> &issuerTotals);
    int ComputeIssuerVoidInstallmentRefundFeesByCID(std::vector<VFIIssuerTotals> &issuerTotals);

    int ComputeDebitIssuer(std::vector<VFIIssuerTotals> &issuerTotals);

    int ComputeDebitIssuerSale(std::vector<VFIIssuerTotals> &issuerTotals);
    int ComputeDebitIssuerSaleDCC(std::vector<VFIIssuerTotals> &issuerTotals);
    int ComputeDebitIssuerOfflineSale(std::vector<VFIIssuerTotals> &issuerTotals);
    int ComputeDebitIssuerOfflineSaleDCC(std::vector<VFIIssuerTotals> &issuerTotals);
    int ComputeDebitIssuerInstallment(std::vector<VFIIssuerTotals> &issuerTotals);
    int ComputeDebitIssuerTip(std::vector<VFIIssuerTotals> &issuerTotals);
    int ComputeDebitIssuerCashBack(std::vector<VFIIssuerTotals> &issuerTotals);
    int ComputeDebitIssuerRefund(std::vector<VFIIssuerTotals> &issuerTotals);
    int ComputeDebitIssuerRefundDCC(std::vector<VFIIssuerTotals> &issuerTotals);
    int ComputeDebitIssuerVoidSale(std::vector<VFIIssuerTotals> &issuerTotals);
    int ComputeDebitIssuerVoidSaleDCC(std::vector<VFIIssuerTotals> &issuerTotals);
    int ComputeDebitIssuerVoidRefund(std::vector<VFIIssuerTotals> &issuerTotals);
    int ComputeDebitIssuerVoidRefundDCC(std::vector<VFIIssuerTotals> &issuerTotals);
    int ComputeDebitIssuerVoidOffline(std::vector<VFIIssuerTotals> &issuerTotals);
    int ComputeDebitIssuerVoidOfflineDCC(std::vector<VFIIssuerTotals> &issuerTotals);
    int ComputeDebitIssuerVoidInstallment(std::vector<VFIIssuerTotals> &issuerTotals);

    // Batch totals
    int ComputeBatchSale(VFIBatchTotals &batchTotals);
    int ComputeBatchTip(VFIBatchTotals &batchTotals);
    int ComputeBatchCashBack(VFIBatchTotals &batchTotals);
    int ComputeBatchRefund(VFIBatchTotals &batchTotals);
    int ComputeBatchVoidSale(VFIBatchTotals &batchTotals);
    int ComputeBatchVoidRefund(VFIBatchTotals &batchTotals);
    int ComputeBatchTerminalTotals(VFIBatchTotals &batchTotals);

    // Host totals
    int ComputeHostCredit(VFIHostTotals &hostTotals);
    int ComputeHostCreditReversal(VFIHostTotals &hostTotals);
    int ComputeHostDebit(VFIHostTotals &hostTotals);
    int ComputeHostDebitReversal(VFIHostTotals &hostTotals);
    int ComputeHostNetFee(VFIHostTotals &hostTotals);
    int ComputeHostCreditFee(VFIHostTotals &hostTotals);
    int ComputeHostDebitFee(VFIHostTotals &hostTotals);

    // Server totals
    int ComputeServerSale(std::vector<VFIServerTotals> &serverTotals);
    int ComputeServerTip(std::vector<VFIServerTotals> &serverTotals);
    int ComputeServerTotal(std::vector<VFIServerTotals> &serverTotals);

    // Server totals
    int ComputeUserSale(std::vector<VFIUserTotals> &userTotals);
    int ComputeUserRefund(std::vector<VFIUserTotals> &batchTotals);
    int ComputeUserTotal(std::vector<VFIUserTotals> &userTotals);
};

}

#endif /* VFIJOURNAL_H_ */
