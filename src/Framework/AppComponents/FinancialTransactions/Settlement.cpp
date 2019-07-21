
#include "Settlement.h"
#include <log/liblog.h>
#include <html/prt.h>
#include <time.h>
#include <sstream>

#include "Framework\AppComponents\AppComponents.h"
#include "Framework\AppComponents\Acquirer\IAcquirer.h"
#include "Framework\Core\Shared\TransactionTags.h"
#include "Framework\AppComponents\Card\MerchantTags.h"
#include "Framework\Core\Card\CardTags.h"
#include "Framework\Core\Shared\Common.h"
#include "Framework\AppComponents\Journal\VFIJournal.h"

namespace vfiafc {

Settlement::Settlement(const TransactionParams& params) : Transaction(params) {
}

Settlement::~Settlement() {
	// TODO Auto-generated destructor stub
}

bool Settlement::execute(int& extendedError) {
 
    IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();//getAcquirer();
	journal::IJournal* journal = AppComponents::getInstance()->getJournal();

	m_pTxnDC->SetDataInt(TAG_TXN_TRN_TYPE, common::MANUAL_SETTLEMENT);

	
	DBGF_TRACE("Try to connect");
	acquirer->ConnectAsync(*m_pTxnDC);

	DBGF_TRACE("Try to connect wait");
	acquirer->ConnectWait(*m_pTxnDC);
	m_pTxnDC->SetDataInt(TAG_TXN_TRN_STATUS, common::INITIAL);

	DBGF_TRACE("BEFORE ProcessSettlement");

	int result = acquirer->ProcessSettlement(*m_pTxnDC);

	DBGF_TRACE("acquirer->ProcessSettlement RET %d", result);

	acquirer->Disconnect();

	extendedError = result;

	if(result == SUCCESS)
	{
		DBGF_TRACE("Settl success. Deleting JOURNAL");

		// Delete Journal, w.r.t Terminal business day - refresh the totals
		if((result = journal->Delete(0L, *m_pTxnDC)) != SUCCESS)
		{
			if(result != VFI_JOURNAL_BATCH_EMPTY_ERROR)
				return false;
		}

	}
	
	return true;
}


} /* namespace vfiafc */
