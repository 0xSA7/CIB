/*
 * IPNCancelationFlow.h
 *
 *  Created on: 6 June 2024
 *      Author: MKK
 */

#ifndef SRC_FLOWS_IPNCANCELLATIONFLOW_H_
#define SRC_FLOWS_IPNCANCELLATIONFLOW_H_

#include "IPNRefundFlow.h"
#include "Framework/AppComponents/Acquirer/CIBAcquirer/Acquirer.h"
#include "Framework/AppComponents/Journal/JournalError.h"
#include "Framework/AppComponents/Journal/VFIJournalError.h"
#include "BaseFlow.h"

namespace RefPayApp {

class IPNCancellationFlow {
public:
	IPNCancellationFlow();
	FlowReturn ProcessPendingCancellation();
private:
	int ClearPendingCancellation();
    int FetchPendingCancellation(bool &reversalAvailable);

    transaction::GenericDataContainer reversalTxnData;
    journal::IJournal* IPNjournal;
};

} /* namespace RefPayApp */

#endif /* SRC_FLOWS_IPNCANCELLATIONFLOW_H_ */
