/*
 * Request2Pay.cpp
 *
 *  Created on: Sep 8, 2019
 *      Author: Lenovo
 */

#include "Request2Pay.h"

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

Request2Pay::Request2Pay(transaction::GenericDataContainer * dataContainer) :
				UPGTransaction(dataContainer) {

	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	if (acquirer != NULL) {
		//--HSHM--190418--
		acquirer->FetchAcquirerConfig();
	}

	m_pTxnDC->SetDataInt(TAG_TXN_TRN_TYPE,common::UPG_R2PAY);//--HSHM--071117--use container


		m_pTxnDC->SetDataString(TAG_TXN_RECEIPT_FOOTER, tr(UI_STR_RECEIPTFOOTER));

		m_pTxnDC->SetDataString(TAG_TXN_TRN_NAME, tr(UI_STR_TRANSACTION_UPG_GEN_QR));//--HSHM--071117--use container
		m_pTxnDC->SetDataString(TAG_UPG_TahweelQR, "true");
		m_pTxnDC->SetDataString(TAG_UPG_mVisaQR, "true");
}

Request2Pay::~Request2Pay() {
	// TODO Auto-generated destructor stub
}

bool Request2Pay::execute(int& extendedError){
	  DBGF_TRACE("GenerateQR::execute");

	    int result=-1;
	    IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();

		DBGF_TRACE("Check acquirer");
		if (acquirer == NULL)
		{
		    DBGF_TRACE("Acquirer is not setup");
		    return false;
		}

		m_pTxnDC->SetDataInt(TAG_TXN_TRN_STATUS, common::INITIAL);


		DBGF_TRACE("Generate QR");
		result = acquirer->ProcessQR(*m_pTxnDC);
//		acquirer->Disconnect();

		UpdateTxnInfo();
		extendedError = result;

		return (result == 0);

}
} /* namespace RefPayApp */
