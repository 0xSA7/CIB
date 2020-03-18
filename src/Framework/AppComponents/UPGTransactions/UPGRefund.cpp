/*
 * UPGRefund.cpp
 *
 *  Created on: Sep 15, 2019
 *      Author: Lenovo
 */

#include "UPGRefund.h"
#include <string>
#include "Framework\AppComponents\Acquirer\IAcquirer.h"
#include "Framework\AppComponents\AppComponents.h"

#include <log/liblog.h>
#include <html/prt.h>
#include <time.h>
#include <sstream>
#include "Framework\AppComponents\Acquirer\CIBAcquirer\AcquirerError.h"
#include "Framework\Core\Shared\Common.h"
#include "Framework\AppComponents\Acquirer\ProtocolError.h"

#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\UI\UIDefines.h"
#include "Framework\AppComponents\Acquirer\UPG_Tags.h"

#include "Framework\Core\Utilities\bcd_utils.h"
#include "Framework\Core\Utilities\string_utils.h"

#include "Framework\Core\Utilities\string_utils.h"//--HSHM--190418--
#include "Framework\AppComponents\Config\keys.h"//--HSHM--071117--
#include "Framework\AppComponents\Config\ConfigSQLite\ConfigManager.h"
namespace vfiafc {

UPGRefund::UPGRefund(transaction::GenericDataContainer * dataContainer) :
								UPGTransaction(dataContainer) {

	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	if (acquirer != NULL) {
		//--HSHM--190418--
		acquirer->FetchAcquirerConfig();
	}

	m_pTxnDC->SetDataInt(TAG_TXN_TRN_TYPE,common::UPG_REFUND);//--HSHM--071117--use container


		m_pTxnDC->SetDataString(TAG_TXN_RECEIPT_FOOTER, tr(UI_STR_RECEIPTFOOTER));

		m_pTxnDC->SetDataString(TAG_TXN_TRN_NAME, tr(UI_STR_TRANSACTION_UPG_REFUND));//--HSHM--071117--use container
		m_pTxnDC->SetDataString(TAG_UPG_NetworkReference,"");
}

UPGRefund::~UPGRefund() {
	// TODO Auto-generated destructor stub
}
bool UPGRefund::execute(int& extendedError){
	  DBGF_TRACE("UPGRefund::execute");


	    int result=-1;
	    IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();

		DBGF_TRACE("Check acquirer");
		if (acquirer == NULL)
		{
		    DBGF_TRACE("Acquirer is not setup");
		    return false;
		}


		m_pTxnDC->SetDataInt(TAG_TXN_TRN_STATUS, common::INITIAL);


		DBGF_TRACE("Check payment status");
		result = acquirer->ProcessQR(*m_pTxnDC);
//		acquirer->Disconnect();

		UpdateTxnInfo();
		extendedError = result;

		return (result == 0);
}
void UPGRefund::PrintCopy(){
	PrintMerchantCopy(m_pTxnDC);
}
void UPGRefund::PrintCCopy(){
	PrintCustomerCopy(m_pTxnDC);
}
void UPGRefund::commit(){
	 std::string lSysref;

	 transaction::GenericDataContainer AdviceTxnData;
	 int result=0;
	 int totalCount=-1;
	 m_pTxnDC->GetDataString(TAG_UPG_SystemReference,lSysref);
	common::Amount lAmount;
	std::string lstrAmount;
	m_pTxnDC->GetDataString(TAG_UPG_AmountTrxn, lstrAmount);
	if(lstrAmount.length()>0){
		lAmount.SetValue(lstrAmount);
		m_pTxnDC->SetDataAmount(TAG_TXN_BASE_AMT, lAmount);
		m_pTxnDC->SetDataAmount(TAG_TXN_TOTAL_AMT, lAmount);
		}
	journal::IJournal* journal = AppComponents::getInstance()->getUPGJournal();
	//check if the transaction is already saved
	std::map<std::string, std::string> txnReference;
	txnReference[TAG_TXN_TRN_TYPE] = utility::inttostr(
			common::UPG_REFUND);
	txnReference[TAG_UPG_SystemReference]=lSysref;
	txnReference[TAG_TXN_TRN_STATUS] = utility::inttostr(common::APPROVED);

	if (((result = journal->GetTxn(txnReference, AdviceTxnData, totalCount))
			!= SUCCESS)||(totalCount=0)) {
		//then update
		journal->Update(*m_pTxnDC);
	}

	PrintCopy();
	PrintCCopy();
}
} /* namespace vfiafc */
