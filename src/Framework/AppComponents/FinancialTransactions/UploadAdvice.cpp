

#include "UploadAdvice.h"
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

namespace vfiafc {

UploadAdvice::UploadAdvice(const TransactionParams& params) : Transaction(params) {
}

UploadAdvice::~UploadAdvice() {
	// TODO Auto-generated destructor stub
}


bool UploadAdvice::execute(int& extendedError) {
 
    IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	journal::IJournal* journal = AppComponents::getInstance()->getJournal();

	m_pTxnDC->SetDataInt(TAG_TXN_TRN_TYPE, common::UPLOAD_ADVICE);


	/*DBGF_TRACE("Try to connect");
	acquirer->ConnectAsync(*m_pTxnDC);

	DBGF_TRACE("Try to connect wait");
	acquirer->ConnectWait(*m_pTxnDC);*/

	DBGF_TRACE("Try to connect");
	int result = acquirer->ConnectAsyncWait(*m_pTxnDC);
	/*if (result == HOST_COMM_CONNECT_ERROR) {
		extendedError = -1;
		return HOST_COMM_CONNECT_ERROR;
	}*/
	m_pTxnDC->SetDataInt(TAG_TXN_TRN_STATUS, common::INITIAL);

	DBGF_TRACE("BEFORE ProcessAdvices");

	result = acquirer->ProcessAdvices(*m_pTxnDC);

	DBGF_TRACE("acquirer->ProcessAdvices RET %d", result);

	acquirer->Disconnect();

	extendedError = result;

	return (result == 0);

}

bool UploadAdvice::GetAdviceCount(int &nTotalCount)
{
	journal::IJournal* journal = AppComponents::getInstance()->getJournal();

	transaction::GenericDataContainer txnDummy;
	nTotalCount = 0;

	if(journal->GetTxnCount(TXN_INFO_ADVICE | TXN_INFO_REPEAT_ADVICE, nTotalCount, txnDummy) != SUCCESS)
		return false;

	return true;
}


} /* namespace vfiafc */
