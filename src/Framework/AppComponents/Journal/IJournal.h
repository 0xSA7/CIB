/*
 * IJournal.h
 *
 *  Created on: 02-Jul-2014
 *      Author: vinnoth_k1
 */

#ifndef IJOURNAL_H_
#define IJOURNAL_H_

#include "Framework\Core\Shared\GenericDataContainer.h"

namespace journal
{

// Journal identifier
#define DEFAULT_JOURNAL_NAME     	"DEFAULT_RECORD"
#define LAST_TXN_JOURNAL_NAME   	"LAST_RECEIPT_RECORD"
#define PFR_TXN_JOURNAL_NAME     	"PFR_RECORD"

// Journal type
const unsigned short JOURNAL_PFR              = (1 << 0);        // Select PFR journal
const unsigned short JOURNAL_DEFAULT    	  = (1 << 1);        // Select Default journal
const unsigned short JOURNAL_LAST             = (1 << 2);        // Select Last transaction journal
const unsigned short JOURNAL_ALL              = (1 << 3);       // Select All journal type

enum JournalType
{
    Close_Tab = 0, Open_Tab, All_Tab /* All_Tab used only for search */
};

enum Position
{
    First_Record = 1, Next_Record, Previous_Record, Last_Record
};

class IJournal
{
public:

    virtual int Update(transaction::GenericDataContainer &txnData, unsigned short journalType = JOURNAL_ALL) = 0;

    virtual int Query(unsigned long txnQualifier, transaction::GenericDataContainer &txnData, int &totalCount, Position pos = First_Record) = 0;

    virtual int GetLastTxn(transaction::GenericDataContainer &txnData) = 0;

    virtual int GetFirstTxn(transaction::GenericDataContainer &txnData) = 0;

    virtual int GetPowerFailTxn(transaction::GenericDataContainer &txnData) = 0;

    virtual int GetTxn(std::map<std::string, std::string> txnReference, transaction::GenericDataContainer &txnData, int &totalCount, Position pos = First_Record) = 0;

    virtual int GetTxnCount(unsigned long txnQualifier, int &totalCount, transaction::GenericDataContainer &txnData) = 0;

    virtual int DeleteTxn(std::map<std::string, std::string> txnReference, transaction::GenericDataContainer &txnData) = 0;

    virtual int Delete(unsigned long txnQualifier, transaction::GenericDataContainer &txnData) = 0;

    virtual int DeleteJournal() =0;
    virtual int Reset() = 0;

    virtual ~IJournal() {}
};

}

#endif /* IJOURNAL_H_ */
