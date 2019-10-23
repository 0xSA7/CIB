

#include "Cashout.h"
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
#include "Framework\AppComponents\Acquirer\ProtocolError.h"

namespace vfiafc {

Cashout::Cashout(const TransactionParams& params) : Transaction(params) {
}

Cashout::~Cashout() {
	// TODO Auto-generated destructor stub
}


bool Cashout::execute(int& extendedError) {
  
	DBGF_TRACE("Cashout::execute");

    IAcquirer* acquirer = AppComponents::getInstance()->getAcquirer();
	journal::IJournal* journal = AppComponents::getInstance()->getJournal();

	m_pTxnDC->SetDataInt(TAG_TXN_TRN_TYPE, common::CASH_OUT);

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

	int result = acquirer->ConnectAsyncWait(*m_pTxnDC);
	if (result == HOST_COMM_CONNECT_ERROR) {
		extendedError = -1;
		return (result == SUCCESS);//return HOST_COMM_CONNECT_ERROR;
	}
	/*DBGF_TRACE("Try to connect");
	acquirer->ConnectAsync(*m_pTxnDC);

	DBGF_TRACE("Try to connect wait");
	int result = acquirer->ConnectWait(*m_pTxnDC);

	DBGF_TRACE("ConnectWait %d", result);

	if(result == HOST_COMM_CONNECT_ERROR)
	{
		extendedError = -1;
		return false;
	}
*/
	m_pTxnDC->SetDataInt(TAG_TXN_TRN_STATUS, common::INITIAL);

	DBGF_TRACE("Update journal");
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
