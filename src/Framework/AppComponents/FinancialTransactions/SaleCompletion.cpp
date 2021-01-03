#if 1
/*

* SaleCompletion.cpp
 *
 *  Created on: Feb 18, 2015
 *      Author: gssdev
 */

#include "SaleCompletion.h"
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

#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Presentation\Controllers\scrollableImageController.h"

#include "html/gui.h"
#include "html/jsobject.h"
#include <sysinfo/sysinfo.h>
#include "unistd.h"
#include "stdio.h"

#include <fstream>
	using namespace std;
	using namespace vfigui;
namespace vfiafc {

SaleCompletion::SaleCompletion(const TransactionParams& params) : Transaction(params) {
}
SaleCompletion::SaleCompletion(const TransactionParams& params,
		transaction::GenericDataContainer * dataContainer) :
		Transaction(params, dataContainer) {
	m_bOnlineStarted = false;
	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	if (acquirer != NULL) {
		//--HSHM--190418--
		acquirer->FetchAcquirerConfig();
	}
}
SaleCompletion::~SaleCompletion() {
	// TODO Auto-generated destructor stub
	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	if (acquirer != NULL) {
		//--HSHM--190418--
		acquirer->CommitAcquirerConfig();
	}
}


bool SaleCompletion::execute(int& extendedError) {
    DBGF_TRACE("SaleCompletion::execute");

    IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	journal::IJournal* journal = AppComponents::getInstance()->getJournal();

	m_pTxnDC->SetDataInt(TAG_TXN_TRN_TYPE, common::COMPLETION);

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
	}*/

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
//TODO should be moved to transaction parent class
int SaleCompletion::Commit(bool aTransaction_result,bool aCardResult,bool aVendingResult)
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
	int txnStatus = common::DECLINED;
	if( (m_pTxnDC->GetDataInt(TAG_TXN_TRN_STATUS, txnStatus)== transaction::TAG_FOUND)&&
		(txnStatus == common::APPROVED)
		)
	{
	//--- signature

/*
		map<string,string> value;
		int r,s=0;
		if ((r = uiInvokeURL(value, "signature.html")) != UI_ERR_OK) {
			uiDisplay(uiPrint("Result: %d<br>", r));
			sleep(3);
		}

		else {
			JSObject v;
			v.load(value["signature"]);
			if (v.isArray()) {
				for (unsigned i = 0; i < v.size(); i++) {
					printf("%d %d\n", int(v[i]("x")), int(v[i]("y")));
				}
			} else {
				string sigfile = value["signature"];
				if (sigfile == "") {
					uiDisplay("No signature was given");
					sleep(3);

				} else {
					FILE *fp = fopen(sigfile.c_str(), "rb");
					if (!fp) {
						uiDisplay(
								uiPrint("Couldn't open file %s!<br>",
										sigfile.c_str()));
						sleep(3);
					} else {
						fclose(fp);
	//					if (fp) {
	//						uiDisplay("signature was given");
	//						sleep(3);
	//						std::ifstream infile(sigfile.c_str(),
	//								std::ios::in | std::ios::binary
	//										| std::ios::ate);
	//						if (infile.is_open()) {
	//							uiDisplay(
	//									uiPrint("in file=%s is opened<br>", sigfile.c_str()));
	//							sleep(3);
	//							infile.seekg(0, std::ios::beg);
	//
	//							if( remove( "./www/print/SIGCAP.png" ) != 0 )
	//							{
	//								uiDisplay(
	//										uiPrint("Error deleting file=%s <br>", "./www/print/SIGCAP.png"));
	//								sleep(3);
	//							}
	//						  else
	//						  {
	//							  uiDisplay(
	//											uiPrint("deleted file=%s <br>", "./www/print/SIGCAP.png"));
	//									sleep(3);
	//						  }
	//							std::ofstream out("./www/print/SIGCAP.png",
	//									std::ios::out | std::ios::binary
	//											| std::ios::ate);
	//							if (out.good()) {
	//								uiDisplay(
	//										uiPrint("out file=%s is opened<br>", "./www/print/SIGCAP.png"));
	//								sleep(3);
	//								out << infile.rdbuf();
	//								out.close();
	//							}
	//							else{
	////								uiDisplay(
	////											uiPrint("out file=%s failed to be opened<br>", "./www/print/SIGCAP.png"));
	////								sleep(3);
	//							}
	//						}
	//						infile.close();
	//					}
	//					uiDisplay(
	//							uiPrint("file=%s<br>", value["signature"].c_str()));
	//					sleep(3);
					}
				}
			}
		}*/
	}
//-----------------------------------------------------------------------------------
	acquirer->CommitAcquirerConfig();
//Do printing after batch update
	DBGF_TRACE("before receipt");
	//purchase.PrintMerchantCopy();
	//vfiapp::receiptViewController rv(Transaction::mParams,m_pTxnDC);
	//rv.execute();
	PrintMerchantCopy();

    std::string txnName = "";
    m_pTxnDC->GetDataString(TAG_TXN_TRN_NAME, txnName);

	//generic::scrollableImageController rv("/mnt/flash/logs/share/r.png",txnName);
	//rv.execute();

//	int result = acquirer->ConnectAsync(*m_pTxnDC);
	int isPrinterAvailable = 0;

//	vfisysinfo::sysGetPropertyInt(vfisysinfo::SYS_PROP_PRINTER_AVAILABLE ,&isPrinterAvailable);
//	if(isPrinterAvailable == 0){
//	acquirer->ProcessUploadPaymentReceipt(*m_pTxnDC);
//	}

	PrintCustomerCopy();
//
//
//	result = acquirer->ConnectWait(*m_pTxnDC);
//	DBGF_TRACE("ConnectWait %d", result);
//
//	if (result == HOST_COMM_CONNECT_ERROR) {
//
//		return HOST_COMM_CONNECT_ERROR;
//	}


	//--HSHM--190418--
	//acquirer->CommitAcquirerConfig();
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
			extendedError = -1;
			return HOST_COMM_CONNECT_ERROR;
		}*/
		/*int result= acquirer->ConnectAsync(*m_pTxnDC);

		result = acquirer->ConnectWait(*m_pTxnDC);
		DBGF_TRACE("ConnectWait %d", result);*/

//		int result = acquirer->ConnectAsyncWait(*m_pTxnDC);
//		if (result == HOST_COMM_CONNECT_ERROR) {
//
//			return HOST_COMM_CONNECT_ERROR;
//		}

		if (result == SUCCESS) {

		//process reversal

		transaction::GenericDataContainer dummyContainer;
		acquirer->ProcessReversal(dummyContainer,false);

		acquirer->Disconnect();
		}
	}


	//--HSHM--190418-- HSHM--130518--

	 m_pTxnDC->GetDataLong(TAG_TXN_INFO, txnInfo);
	if((!(txnInfo & TXN_INFO_REVERSAL))
		&&(aTransaction_result==false) )
	{
/*	 map<std::string,std::string> searchContext;
	 searchContext[TAG_TXN_INFO]=utility::lltostr(txnInfo);
	 long Templ=0L;
	 m_pTxnDC->GetDataLong(TAG_ACQ_M_STAN, Templ);

	 searchContext[TAG_ACQ_M_STAN]=utility::lltostr(Templ);
	 Templ=0L;
	 m_pTxnDC->GetDataLong(TAG_ACQ_M_BATCH_NUMBER, Templ);

	 searchContext[TAG_ACQ_M_BATCH_NUMBER]=utility::lltostr(Templ);
	 journal->DeleteTxn(searchContext,*m_pTxnDC);*/

		map<std::string,std::string> searchContext;
			 std::string txnID = "";
			 m_pTxnDC->GetDataString(TAG_TXN_ID, txnID);


			 searchContext[TAG_TXN_ID]=txnID;
			 journal->DeleteTxn(searchContext,*m_pTxnDC);

	}
	return result;
}


} /* namespace vfiafc */
#endif
