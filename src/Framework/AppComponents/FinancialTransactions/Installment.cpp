#if 1
/*

* Installment.cpp
 *
 *  Created on: Feb 18, 2015
 *      Author: gssdev
 */

#include "Installment.h"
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
#include "Framework/Presentation/UI/Translation.h"
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Presentation\Controllers\scrollableImageController.h"

#include "html/gui.h"
#include "html/jsobject.h"
#include <sysinfo/sysinfo.h>
#include "unistd.h"
#include "stdio.h"
#include "Flows\WorkingKeyFlow.h"
#include <fstream>
	using namespace std;
	using namespace vfigui;
namespace vfiafc {

Installment::Installment(const TransactionParams& params) : Transaction(params) {
}
Installment::Installment(const TransactionParams& params,
		transaction::GenericDataContainer * dataContainer) :
		Transaction(params, dataContainer) {
	m_bOnlineStarted = false;
	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	if (acquirer != NULL) {
		//--HSHM--190418--
		acquirer->FetchAcquirerConfig();
	}
}
Installment::~Installment() {
	// TODO Auto-generated destructor stub
	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	if (acquirer != NULL) {
		//--HSHM--190418--
		acquirer->CommitAcquirerConfig();
	}
}


bool Installment::execute(int& extendedError) {
    DBGF_TRACE("Installment::execute");

    IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	journal::IJournal* journal = AppComponents::getInstance()->getJournal();

	m_pTxnDC->SetDataInt(TAG_TXN_TRN_TYPE, common::INSTALLMENT);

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

	DBGF_TRACE("Try to connect");
	int result = acquirer->ConnectAsyncWait(*m_pTxnDC);
	if(result != common::commSuccess){
		//Conn TEST //generic::AlertMessageViewController::displayError("Connection","Can't Open Socket");
		extendedError = -1;
		return (result == SUCCESS);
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

	//journal->Update(*m_pTxnDC);//will be updated later after card decision

	extendedError = result;

	return (result == 0);

}
//TODO should be moved to transaction parent class
int Installment::Commit(bool aTransaction_result,bool aCardResult,bool aVendingResult)
{
	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	journal::IJournal* journal = AppComponents::getInstance()->getJournal();
//--HSHM--200518--

	 long txnInfo = 0;
	if(aTransaction_result&&
			(
				(aCardResult==false)
#ifdef SEE_UX

				||
				(aVendingResult==false)
#endif
			)
	  )
	{


		 m_pTxnDC->GetDataLong(TAG_TXN_INFO, txnInfo);
	if(txnInfo & TXN_INFO_HOST_APPROVED)
	{
		txnInfo |=  TXN_INFO_REVERSAL;
		txnInfo |=  TXN_INFO_CARD_DECLINED_Z3;
		std::string statusAdditionalText=tr2(UI_STR_RCPT_CARD_DECLINED_Z3);//"Z3- Offline Declined";

		m_pTxnDC->SetDataString(TAG_TXN_HOST_RESPONSE_DISPLAY_TEXT,statusAdditionalText);//aelshal to
		m_pTxnDC->SetDataString(TAG_TXN_HOST_RESPONSE_RECEIPT_TEXT,statusAdditionalText);
		m_pTxnDC->SetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT, statusAdditionalText);
	}
	m_pTxnDC->SetDataLong(TAG_TXN_INFO, txnInfo);
	m_pTxnDC->SetDataInt(TAG_TXN_TRN_STATUS,common::DECLINED);
	}
//--------------------------

	DBGF_TRACE("Check acquirer");
	if (acquirer == NULL) {
		DBGF_TRACE("Acquirer is not setup");
		return false;
	}



	journal->Update(*m_pTxnDC);

//-----------------------------------------------------------------------------------
//Do printing after batch update
	acquirer->CommitAcquirerConfig();
	DBGF_TRACE("before receipt");

	PrintMerchantCopy();


	PrintCustomerCopy();
	// Connect and process reversal.
	// TODO: Handle errors properly

	transaction::GenericDataContainer reversalTxnData(common::REVERSAL);
	int result;
	DBGF_TRACE("In ProcessReversal");

	bool reversalAvailable = false;
	acquirer->FetchReversal(reversalTxnData, reversalAvailable);

	if(reversalAvailable)
	{
		DBGF_TRACE("Try to connect");
		int result = acquirer->ConnectAsyncWait(*m_pTxnDC);
		if(result != common::commSuccess){
			//generic::AlertMessageViewController::displayError("Connection","Can't Open Socket");
			return HOST_COMM_CONNECT_ERROR;
		}

		if (result == SUCCESS) {

		//process reversal

		transaction::GenericDataContainer dummyContainer;
		acquirer->ProcessReversal(dummyContainer,false);

		acquirer->Disconnect();
		}
	}


	//--HSHM--190418-- HSHM--130518--

	long lTransInfo = 0;
	int txnStatus = common::DECLINED;
	if( (m_pTxnDC->GetDataLong(TAG_TXN_INFO, lTransInfo) == transaction::TAG_FOUND)&&
		(!(lTransInfo & TXN_INFO_REVERSAL))&&
		(aCardResult==false)&&
		(m_pTxnDC->GetDataInt(TAG_TXN_TRN_STATUS, txnStatus)== transaction::TAG_FOUND)&&
		(txnStatus!=common::APPROVED))
	{

		map<std::string,std::string> searchContext;
		std::string txnID = "";
		m_pTxnDC->GetDataString(TAG_TXN_ID, txnID);


		searchContext[TAG_TXN_ID]=txnID;
		journal->DeleteTxn(searchContext,*m_pTxnDC);

	}
	return result;
}

int Installment::CheckWorkingKey()
{
	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	journal::IJournal* journal = AppComponents::getInstance()->getJournal();


		DBGF_TRACE("Check acquirer");
		if (acquirer == NULL) {
			DBGF_TRACE("Acquirer is not setup");
			return false;
		}



	if(STATE_KEY_EXCHANGE_REQUIRED != acquirer->GetWorkingKeyState())
		return SUCCESS;

	// Connect and process payment.
	// TODO: Handle errors properly

	DBGF_TRACE("Try to connect");
	int result = acquirer->ConnectAsyncWait(*m_pTxnDC);
	if (result == HOST_COMM_CONNECT_ERROR) {
	//	extendedError = -1;
		return HOST_COMM_CONNECT_ERROR;
	}
	/*int result = acquirer->ConnectAsync(*m_pTxnDC);

	result = acquirer->ConnectWait(*m_pTxnDC);
	DBGF_TRACE("ConnectWait %d", result);

	if (result == HOST_COMM_CONNECT_ERROR) {
		return HOST_COMM_CONNECT_ERROR;
	}*/

	m_pTxnDC->SetDataInt(TAG_TXN_TRN_STATUS, common::INITIAL);


	//checking working key
	//result = acquirer->ProcessRKI(*m_pTxnDC);
	RefPayApp::WorkingKeyFlow Flow;
	Flow.execute();
	acquirer->Disconnect();

	return result;
}

} /* namespace vfiafc */
#endif
