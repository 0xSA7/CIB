/*
 * IPNJournal.h
 *
 *  Created on: Sep 3, 2024
 *      Author: MKK
 */

#ifndef UX_BUILD

#ifndef SRC_FRAMEWORK_APPCOMPONENTS_JOURNAL_IPNJournal_H_
#define SRC_FRAMEWORK_APPCOMPONENTS_JOURNAL_IPNJournal_H_

#include "VFIJournal.h"
#include "IPNBatchTotals.h"

namespace journal {

class IPNJournal: public VFIJournal {
public:


    static IPNJournal* GetIPNJournalInstance(std::string aBaseDir);
    static int DestroyIPNJournalInstance();


    int GetTotals(IPNBatchTotals &batchTotals);
#ifndef UX_BUILD
    virtual int Reset() override;
#else
    virtual int Reset();
#endif
protected:

    virtual int InitialiseFieldDefinition();
    virtual int DeriveJournalName(transaction::GenericDataContainer *transactionData = NULL);

    virtual int Delete(transaction::GenericDataContainer &txnData);
private:
	static IPNJournal* ptrIPNJournal;
	int ComputeBatch(IPNBatchTotals &batchTotals);
	int ComputeBatchTerminalTotals(IPNBatchTotals &batchTotals);
	IPNJournal(std::string  aBaseDir);
	virtual ~IPNJournal();
};

} /* namespace journal */

#endif /* SRC_FRAMEWORK_APPCOMPONENTS_JOURNAL_IPNJournal_H_ */
#endif
