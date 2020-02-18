/*
 * GenerateQR.cpp
 *
 *  Created on: Sep 8, 2019
 *      Author: Lenovo
 */

#include "GenerateQR.h"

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

#include "Framework\Core\Utilities\string_utils.h"//--HSHM--190418--
#include "Framework\AppComponents\Config\keys.h"//--HSHM--071117--
#include "Framework\AppComponents\Config\ConfigSQLite\ConfigManager.h"
#include "Framework\Presentation\Controllers\AlertMessageViewController.h"
namespace vfiafc {

GenerateQR::GenerateQR(transaction::GenericDataContainer * dataContainer) :
				UPGTransaction(dataContainer) {

	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	if (acquirer != NULL) {
		//--HSHM--190418--
		acquirer->FetchAcquirerConfig();
	}

	m_pTxnDC->SetDataInt(TAG_TXN_TRN_TYPE,common::UPG_GEN_QR);//--HSHM--071117--use container


		m_pTxnDC->SetDataString(TAG_TXN_RECEIPT_FOOTER, tr(UI_STR_RECEIPTFOOTER));

		m_pTxnDC->SetDataString(TAG_TXN_TRN_NAME, tr(UI_STR_TRANSACTION_UPG_GEN_QR));//--HSHM--071117--use container
		m_pTxnDC->SetDataString(TAG_UPG_TahweelQR, "true");
		m_pTxnDC->SetDataString(TAG_UPG_mVisaQR, "true");
}

GenerateQR::~GenerateQR() {
	// TODO Auto-generated destructor stub
}

bool GenerateQR::execute(int& extendedError){
	  DBGF_TRACE("GenerateQR::execute");

	    int result=-1;
	    IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();

		DBGF_TRACE("Check acquirer");
		if (acquirer == NULL)
		{
		    DBGF_TRACE("Acquirer is not setup");
		    return false;
		}
		DBGF_TRACE("Try to connect");
		result = acquirer->ConnectAsyncWait(*m_pTxnDC,common::ActiveMediaModes::UPG);
		if(result != common::commSuccess){
			generic::AlertMessageViewController::displayError("Connection","Can't Open Socket");
			extendedError = -1;
			return (result == SUCCESS);//return HOST_COMM_CONNECT_ERROR;
		}
		/*DBGF_TRACE("Try to connect");
		acquirer->ConnectAsync(*m_pTxnDC);

		DBGF_TRACE("Try to connect wait");
		result = acquirer->ConnectWait(*m_pTxnDC);

		DBGF_TRACE("ConnectWait %d", result);*/




//	    result = acquirer->ConnectAsyncWait(*m_pTxnDC);
//
//		if(result == HOST_COMM_CONNECT_ERROR)
//		{
//			extendedError = -1;
//			return false;
//		}

		m_pTxnDC->SetDataInt(TAG_TXN_TRN_STATUS, common::INITIAL);


		DBGF_TRACE("Generate QR");
		result = acquirer->ProcessQR(*m_pTxnDC);
//		acquirer->Disconnect();

		UpdateTxnInfo();
		extendedError = result;

		return (result == 0);

}
} /* namespace RefPayApp */
