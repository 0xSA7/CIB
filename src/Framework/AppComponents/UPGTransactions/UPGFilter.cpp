/*
 * UPGFilter.cpp
 *
 *  Created on: Jan 31, 2021
 *      Author: Emad
 */

#include "Framework/AppComponents/UPGTransactions/UPGFilter.h"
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

#include "Framework\Presentation\Controllers\StatusVC.h"
#include "Framework\Core\Utilities\string_utils.h"//--HSHM--190418--
#include "Framework\AppComponents\Config\keys.h"//--HSHM--071117--
#include "Framework\AppComponents\Config\ConfigSQLite\ConfigManager.h"
#include "Framework/AppComponents/FinancialTransactions/ReportReceipt.h"
namespace vfiafc {

UPGFilter::UPGFilter(transaction::GenericDataContainer * dataContainer) :
								UPGTransaction(dataContainer) {

	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	if (acquirer != NULL) {
		//--HSHM--190418--
		acquirer->FetchAcquirerConfig();
	}

	m_pTxnDC->SetDataInt(TAG_TXN_TRN_TYPE,common::UPG_FILTER_TRX);//--HSHM--071117--use container


		m_pTxnDC->SetDataString(TAG_TXN_RECEIPT_FOOTER, tr(UI_STR_RECEIPTFOOTER));

		m_pTxnDC->SetDataString(TAG_TXN_TRN_NAME,"");//--HSHM--071117--use container
		m_pTxnDC->SetDataString(TAG_UPG_NetworkReference,"");
}

UPGFilter::~UPGFilter() {
	// TODO Auto-generated destructor stub
}
bool UPGFilter::execute(int& extendedError){
	  DBGF_TRACE("UPGFilter::execute");


	    int result=-1;
	    IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();

		DBGF_TRACE("Check acquirer");
		if (acquirer == NULL)
		{
		    DBGF_TRACE("Acquirer is not setup");
		    return false;
		}


		m_pTxnDC->SetDataInt(TAG_TXN_TRN_STATUS, common::INITIAL);

		//set date from and date to
		time_t t = time(0);
		struct tm *dateTime = ::localtime(&t);
		  char buffer [80];
		  memset(buffer,0,sizeof(buffer));
		if(!dateTime){


			  DBGF_TRACE("localtime is missing ");
			  			return false;
		}

		  strftime (buffer,80,"%Y%m%d",dateTime);
		m_pTxnDC->SetDataString(TAG_UPG_DateFrom,buffer);
		m_pTxnDC->SetDataString(TAG_UPG_DateTo,buffer);
		m_pTxnDC->SetDataString(TAG_UPG_DisplayLength,"10");
		//set fetch type
		m_pTxnDC->SetDataString(TAG_UPG_FetchType,"2");

		DBGF_TRACE("Filter Trx ");
		result = acquirer->ProcessQR(*m_pTxnDC);
//		acquirer->Disconnect();

		UpdateTxnInfo();
		extendedError = result;

		return (result == 0);
}
void UPGFilter::PrintCopy(){
	DBGF_TRACE("PrintCopy ");
	  	int result;
	  	generic::StatusVC::displayWaitingStatus("Report",
	  			tr(UI_STR_PLEASE_WAIT),
	  			tr(UI_STR_PROCESSING_MESSAGE));
	  	std::string lTransactionsData_str;
	  	vfiipc::JSObject lTransactionsData;
			m_pTxnDC->GetDataString(TAG_UPG_Transactions, lTransactionsData_str);
			if(lTransactionsData.load(lTransactionsData_str)&&(lTransactionsData.size()>0))
			{
	//  	if(type == common::AUDIT_REPORT){
	//

			for(int i=0;i<	lTransactionsData.size();i++)
			{
				vfiipc::JSObject lDayTransactionsData;
				if(lDayTransactionsData.load(lTransactionsData[i]) )
				{
					UPGFilterReceipt receipt("QR_DETAILED.html");

					receipt.SetTransactionDataContainer(m_pTxnDC);
			  	  	receipt.SetUPGFilterTransactions(&lDayTransactionsData);
					receipt.execute();
				}
			}
	//  	  	}
			}
	  	//generic::scrollableImageController rv("/mnt/flash/logs/share/r.png","");
	  	//rv.execute();

	  	DBGF_TRACE("FetcUPGhReport end: success");
}
void UPGFilter::commit(){
	 std::string lSysref;

		 transaction::GenericDataContainer AdviceTxnData;
		 int result=0;
		 int totalCount=-1;
		 m_pTxnDC->SetDataString(TAG_TXN_RECEIPT_FOOTER, "THANK YOU FOR USING NBE  NETWORK");

		 m_pTxnDC->GetDataString(TAG_UPG_SystemReference,lSysref);
		common::Amount lAmount;
		std::string lstrAmount;
		m_pTxnDC->GetDataString(TAG_UPG_AmountTrxn, lstrAmount);
		if(lstrAmount.length()>0){
			lAmount.SetValue(lstrAmount);
			m_pTxnDC->SetDataAmount(TAG_TXN_BASE_AMT, lAmount);
			m_pTxnDC->SetDataAmount(TAG_TXN_TOTAL_AMT, lAmount);
			}

	PrintCopy();
}
} /* namespace vfiafc */
