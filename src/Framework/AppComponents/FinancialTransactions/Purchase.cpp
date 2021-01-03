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
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Presentation\Controllers\AlertMessageViewController.h"
#include "Flows\WorkingKeyFlow.h"
namespace vfiafc {

Purchase::Purchase(const TransactionParams& params) :
		Transaction(params) {
	m_bOnlineStarted = false;

	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	if (acquirer != NULL) {
		//--HSHM--190418--
		acquirer->FetchAcquirerConfig();
	}
}
Purchase::Purchase(const TransactionParams& params,
		transaction::GenericDataContainer * dataContainer) :
		Transaction(params, dataContainer) {
	m_bOnlineStarted = false;
	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	if (acquirer != NULL) {
		//--HSHM--190418--
		acquirer->FetchAcquirerConfig();
	}
}
Purchase::~Purchase() {
	// TODO Auto-generated destructor stub

	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
		if (acquirer != NULL) {
			//--HSHM--190418--
			acquirer->CommitAcquirerConfig();
		}
}

bool Purchase::execute(int& extendedError) {

	DBGF_TRACE("Purchase::execute");

	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	journal::IJournal* journal = AppComponents::getInstance()->getJournal();

	m_pTxnDC->SetDataInt(TAG_TXN_TRN_TYPE, common::PURCHASE);

	DBGF_TRACE("Check acquirer");
	if (acquirer == NULL) {
		DBGF_TRACE("Acquirer is not setup");
		return false;
	}

	DBGF_TRACE("Check journal");
	if (journal == NULL) {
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
		return (result == SUCCESS);//return HOST_COMM_CONNECT_ERROR;
	}
	/*int result = acquirer->ConnectAsync(*m_pTxnDC);

	result = acquirer->ConnectWait(*m_pTxnDC);
	DBGF_TRACE("ConnectWait %d", result);

	if (result == HOST_COMM_CONNECT_ERROR) {
		extendedError = -1;
		return false;
	}*/

	m_pTxnDC->SetDataInt(TAG_TXN_TRN_STATUS, common::INITIAL);

	journal->Update(*m_pTxnDC);


	DBGF_TRACE("Process payment");
	result = acquirer->ProcessPayment(*m_pTxnDC);


	UpdateTxnInfo();

	//journal->Update(*m_pTxnDC);//--HSHM--190418-- will be updated later after card decision

	extendedError = result;


/* if( acquirer->GetWorkingKeyState() == STATE_KEY_EXCHANGE_REQUIRED)//Eman 120319
		result =  acquirer->ProcessRKI(*m_pTxnDC);
	acquirer->Disconnect();*/

	///Print Data
	transaction::TagStatus tagStat = transaction::TAG_NOTFOUND;
	std::string strTSI;
	std::string strPrintVal;

	tagStat = m_pTxnDC->GetDataString(TAG_CARD_9B_TSI, strTSI);
	if(tagStat == transaction::TAG_FOUND)
	{
		DBGF_TRACE("Printing TSI ");
		//strPrintVal = utility::bytes_to_hex((const unsigned char *)strTSI.c_str(), strTSI.length());
		utility::util::printHexLog((unsigned char*)strPrintVal.c_str(),strPrintVal.length());

	}

	std::string strTVR;
	tagStat = m_pTxnDC->GetDataString(TAG_CARD_95_TVR, strTVR);
	if(tagStat == transaction::TAG_FOUND)
	{
		DBGF_TRACE("Printing TVR ");
		//strPrintVal = utility::bytes_to_hex((const unsigned char *)strTVR.c_str(), strTVR.length());
		utility::util::printHexLog((unsigned char*)strPrintVal.c_str(),strPrintVal.length());
	}
	///

	return (result == 0);

}


int Purchase::CheckWorkingKey()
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
int Purchase::Commit(bool aTransaction_result,bool aCardResult,bool aVendingResult)
{
	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	journal::IJournal* journal = AppComponents::getInstance()->getJournal();
	//--HSHM--200518--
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
		 long txnInfo = 0;
		 m_pTxnDC->GetDataLong(TAG_TXN_INFO, txnInfo);

		if(txnInfo & TXN_INFO_HOST_APPROVED)
		{
			txnInfo |=  TXN_INFO_REVERSAL;
			txnInfo |=  TXN_INFO_CARD_DECLINED_Z3;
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

		acquirer->CommitAcquirerConfig();

	int isQPS=0;
	m_pTxnDC->GetDataInt(TAG_TXN_IS_QPS, isQPS);
	if(!isQPS){
		//Do printing after batch update
		DBGF_TRACE("before receipt");
		PrintMerchantCopy();

		//std::string txnName = "";
		//m_pTxnDC->GetDataString(TAG_TXN_TRN_NAME, txnName);

		PrintCustomerCopy();
	}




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
		/*if (result == HOST_COMM_CONNECT_ERROR) {
			//extendedError = -1;
			return HOST_COMM_CONNECT_ERROR;
		}*/
		/*int result= acquirer->ConnectAsync(*m_pTxnDC);

		result = acquirer->ConnectWait(*m_pTxnDC);
		DBGF_TRACE("ConnectWait %d", result);

//		int result = acquirer->ConnectAsyncWait(*m_pTxnDC);
		if (result == HOST_COMM_CONNECT_ERROR) {

			return HOST_COMM_CONNECT_ERROR;
		}*/

		if (result == SUCCESS) {
		//process reversal
		transaction::GenericDataContainer dummyContainer;
		result = acquirer->ProcessReversal(dummyContainer,false);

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


int Purchase::RerverseLastPurchaseTxn()
{
	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();

	DBGF_TRACE("Check acquirer");
	if (acquirer == NULL) {
		DBGF_TRACE("Acquirer is not setup");
		return 1;
	}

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
	}
*/
	m_pTxnDC->SetDataInt(TAG_TXN_TRN_STATUS, common::INITIAL);



	result = acquirer->ReverseLastTxn();

	acquirer->Disconnect();

	return result;

}

} /* namespace vfiafc */
