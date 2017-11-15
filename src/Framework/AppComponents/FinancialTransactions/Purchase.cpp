/*
 * Purchase.cpp
 *
 *  Created on: Feb 18, 2015
 *      Author: gssdev
 */

#include "Purchase.h"
#include <log/liblog.h>

#include "Framework\AppComponents\AppComponents.h"
#include "Framework\AppComponents\Acquirer\IAcquirer.h"
#include "Framework\Core\Shared\TransactionTags.h"
#include "Framework\AppComponents\Card\MerchantTags.h"
#include "Framework\Core\Card\CardTags.h"
#include "Framework\Core\Shared\Common.h"
#include "Framework\AppComponents\Acquirer\ProtocolError.h"

namespace vfiafc {

Purchase::Purchase(const TransactionParams& params) : Transaction(params) {
	m_bOnlineStarted = false;
}
Purchase::Purchase(const TransactionParams& params,transaction::GenericDataContainer * dataContainer): Transaction(params,dataContainer) {
	m_bOnlineStarted = false;
}
Purchase::~Purchase() {
	// TODO Auto-generated destructor stub
}

bool Purchase::execute(int& extendedError) {

    DBGF_TRACE("Purchase::execute");

    IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	journal::IJournal* journal = AppComponents::getInstance()->getJournal();

	m_pTxnDC->SetDataInt(TAG_TXN_TRN_TYPE, common::PURCHASE);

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
	// Connect and process payment.
	// TODO: Handle errors properly

	int result = acquirer->ConnectAsync(*m_pTxnDC);

	result = acquirer->ConnectWait(*m_pTxnDC);
	DBGF_TRACE("ConnectWait %d", result);

	if(result == HOST_COMM_CONNECT_ERROR)
	{
		extendedError = -1;
		return false;
	}

	m_pTxnDC->SetDataInt(TAG_TXN_TRN_STATUS, common::INITIAL);

	journal->Update(*m_pTxnDC);

	DBGF_TRACE("Process payment");
	result = acquirer->ProcessPayment(*m_pTxnDC);
	acquirer->Disconnect();

	UpdateTxnInfo();

	journal->Update(*m_pTxnDC);

	extendedError = result;

	return (result == 0);

}




} /* namespace vfiafc */
