/*
 * UPGJournal.h
 *
 *  Created on: Sep 18, 2019
 *      Author: Lenovo
 */

#ifndef SRC_FRAMEWORK_APPCOMPONENTS_JOURNAL_UPGJOURNAL_H_
#define SRC_FRAMEWORK_APPCOMPONENTS_JOURNAL_UPGJOURNAL_H_

#include "VFIJournal.h"
#include "UPGBatchTotals.h"

namespace journal {

class UPGJournal: public VFIJournal {
public:


    static UPGJournal* GetUPGJournalInstance(std::string aBaseDir="");
    static int DestroyJournalInstance();
    int GetTotals(UPGBatchTotals &batchTotals);
protected:

    virtual int InitialiseFieldDefinition();

    virtual int DeriveJournalName(transaction::GenericDataContainer *transactionData = NULL);


private:
	static UPGJournal* ptrUPGJournal;
	int ComputeBatchSale(UPGBatchTotals &batchTotals);
	int ComputeBatchRefund(UPGBatchTotals &batchTotals);
	int ComputeBatchTerminalTotals(UPGBatchTotals &batchTotals);
	UPGJournal(std::string  aBaseDir="");
	virtual ~UPGJournal();
};

} /* namespace journal */

#endif /* SRC_FRAMEWORK_APPCOMPONENTS_JOURNAL_UPGJOURNAL_H_ */
