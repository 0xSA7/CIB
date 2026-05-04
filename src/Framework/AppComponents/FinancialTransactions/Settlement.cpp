
#include "Settlement.h"
#include "SettlementReceipt.h"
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
#include "Framework\AppComponents\Journal\VFIJournal.h"
#include "Framework/AppComponents/Journal/IPNJournal.h"
#include "Framework\Presentation\Controllers\AlertMessageViewController.h"
#include "Framework\AppComponents\Acquirer\ProtocolError.h"
#include "Framework\Presentation\Controllers\StatusVC.h"

namespace vfiafc {

Settlement::Settlement(const TransactionParams& params, std::string bNumber) : Transaction(params) {

	m_pTxnDC->SetDataString(TAG_TXN_TRN_NAME,"Settlement");//--HSHM--071117--use container
	m_pTxnDC->SetDataString(TAG_TXN_RECEIPT_FOOTER, "THANK YOU FOR USING CIB NETWORK");
	this->batchNumber = bNumber;
}

Settlement::~Settlement() {
	// TODO Auto-generated destructor stub
}

bool Settlement::execute(int& extendedError) {
 
    IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	journal::IJournal* journal = AppComponents::getInstance()->getJournal();

	m_pTxnDC->SetDataInt(TAG_TXN_TRN_TYPE, common::MANUAL_SETTLEMENT);

	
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
	acquirer->ConnectWait(*m_pTxnDC);*/
	m_pTxnDC->SetDataInt(TAG_TXN_TRN_STATUS, common::INITIAL);

	DBGF_TRACE("BEFORE ProcessSettlement");

	result = acquirer->ProcessSettlement(*m_pTxnDC);

	DBGF_TRACE("acquirer->ProcessSettlement RET %d", result);

	acquirer->Disconnect();

	extendedError = result;
	if(result != SUCCESS){
		std::string resCode ="",resMessage ="";
		m_pTxnDC->GetDataString(TAG_TXN_HOST_RESPONSE_CODE, resCode);
		m_pTxnDC->GetDataString(TAG_TXN_HOST_RESPONSE_DISPLAY_TEXT, resMessage);
		std::string statusAdditionalText;
		statusAdditionalText = resCode + " "  + resMessage;
		//m_FlowContainer.GetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT, statusAdditionalText);
		//showError("Failed\n"+statusAdditionalText);
		generic::AlertMessageViewController::displayError("Settelment", "Failed\n"+statusAdditionalText);
	}
	else/* (result == SUCCESS)*/
	{

		std::string message = "GB " + this->batchNumber + " ACCEPTED";

		generic::AlertMessageViewController::displayNotification("Settlement", message);

		DBGF_TRACE("Settl success. Deleting JOURNAL");
		//--HSHM-- need to print settlement receipt and save image for farther history printing

		PrintSettlement();

	    std::string txnName = "";
	    m_pTxnDC->GetDataString(TAG_TXN_TRN_NAME, txnName);

		//-------------------------------------------------------------------------------------
		// Delete Journal, w.r.t Terminal business day - refresh the totals
		if((result = journal->Delete(0L, *m_pTxnDC)) != SUCCESS)
		{
			//if(result != VFI_JOURNAL_BATCH_EMPTY_ERROR)
				//return false;
		}

		journal ->DeleteJournal();
		acquirer->IncrementBatchNumber();
		acquirer->CommitAcquirerConfig();
	}

	return true;
}


bool Settlement::PrintSettlement(){
	if(m_pTxnDC){
		bool retVal = false;
		retVal = PrintSettlement(m_pTxnDC);
		IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
		acquirer->FetchUPGReport(common::SUMMRY_REPORT);
		acquirer->FetchIPNReport(common::DETAILED_REPORT);

	}
	return false;
}
bool Settlement::PrintSettlement(std::string MID, std::string BatchNumber){
	if(m_pTxnDC){
		m_pTxnDC->SetDataLong(TAG_ACQ_M_BATCH_NUMBER,std::stol(BatchNumber));
		m_pTxnDC->SetDataString(TAG_ACQ_M_MID, MID);
		//return PrintSettlement(m_pTxnDC);
		bool retVal = false;
		retVal = PrintSettlement(m_pTxnDC);
		IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
		acquirer->FetchUPGReport(common::SUMMRY_REPORT);
		acquirer->FetchIPNReport(common::DETAILED_REPORT);

	}
	return false;
}
bool Settlement::PrintSettlement(transaction::GenericDataContainer *transactionDataParam)
{
	generic::StatusVC::displayWaitingStatus("Settlement","Print Report",tr(UI_STR_PRINTING_MESSAGE));
	transaction::GenericDataContainer *transactionData = transactionDataParam;

	transactionData->SetDataString(TAG_TXN_RECEIPT_FOOTER, "THANK YOU FOR USING CIB NETWORK");

	SettlementReceipt receipt("SETT_RCPT.html");
	int result1, result2;
	common::Amount amount;
	journal::VFIIssuerTotals lGrandTotals;
	journal::VFIIssuerTotals lGrandDCCTotals;
		journal::VFIIssuerTotals lGeneralGrandTotals;
	std::vector<journal::VFIIssuerTotals> issuerTotals;


	journal::VFIJournal* ljournal = (journal::VFIJournal*)AppComponents::getInstance()->getJournal();

	if((result1 = ljournal->GetTotals(issuerTotals)) !=SUCCESS)
	{
		DBGF_TRACE("result1: %d", result1);
		return false;
	}

	// Mostafa--190525 "get instapay journal to add ipn batch to settlment"
	// journal::IPNJournal* lIPNjournal = (journal::IPNJournal*)AppComponents::getInstance()->getIPNJournal();
	// journal::IPNBatchTotals IPNBatchTotals;

	// if((result2 = lIPNjournal->GetTotals(IPNBatchTotals)) ==SUCCESS)
	// {
	// 	journal::VFIIssuerTotals IPNIssuerTotals;
	// 	IPNBatchTotals.CvrtIPNBatchToIssuer(IPNIssuerTotals);
	// 	issuerTotals.push_back(IPNIssuerTotals);
	// 	DBGF_TRACE("result2: %d", result2);
	// }

	// if(result1 != SUCCESS && result2!=SUCCESS){
	// 	DBGF_TRACE("Both Journals are Empty: No Batch");
	// 	return false;
	// }

	//Note: long long is collected in long, as there is an issue with DBGF_TRACE

	lGrandTotals.SetIssuerLabel("Grand Totals");
		lGrandDCCTotals.SetIssuerLabel("DCC Grand Totals");
		lGeneralGrandTotals.SetIssuerLabel("General Grand Totals");
		for(std::vector<journal::VFIIssuerTotals>::iterator it = issuerTotals.begin(); it != issuerTotals.end(); it++)
		{
			DBGF_TRACE("Issuer label: %s", it->GetIssuerLabel().c_str());

			DBGF_TRACE("Sale count: %d", it->GetSaleCount());
			lGrandTotals.SetSaleCount(lGrandTotals.GetSaleCount()+it->GetSaleCount());
			lGrandDCCTotals.SetSaleCount(lGrandTotals.GetSaleCount()+it->GetSaleCount());
			lGeneralGrandTotals.SetSaleCount(lGeneralGrandTotals.GetSaleCount()+it->GetSaleCount());

			DBGF_TRACE("Sale DCC count: %d", it->GetSaleDCCCount());
			lGrandTotals.SetSaleDCCCount(lGrandTotals.GetSaleDCCCount()+it->GetSaleDCCCount());
			lGrandDCCTotals.SetSaleDCCCount(lGrandDCCTotals.GetSaleDCCCount()+it->GetSaleDCCCount());
			lGeneralGrandTotals.SetSaleDCCCount(lGeneralGrandTotals.GetSaleDCCCount()+it->GetSaleDCCCount());

			DBGF_TRACE("Offline Sale count: %d", it->GetOfflineCount());
			lGrandTotals.SetOfflineCount(lGrandTotals.GetOfflineCount()+it->GetOfflineCount());
			lGrandDCCTotals.SetOfflineCount(lGrandDCCTotals.GetOfflineCount()+it->GetOfflineCount());
			lGeneralGrandTotals.SetOfflineCount(lGeneralGrandTotals.GetOfflineCount()+it->GetOfflineCount());

			DBGF_TRACE("Offline SaleDCC count: %d", it->GetOfflineDCCCount());
			lGrandTotals.SetOfflineDCCCount(lGrandTotals.GetOfflineDCCCount()+it->GetOfflineDCCCount());
			lGrandDCCTotals.SetOfflineDCCCount(lGrandDCCTotals.GetOfflineDCCCount()+it->GetOfflineDCCCount());
			lGeneralGrandTotals.SetOfflineDCCCount(lGeneralGrandTotals.GetOfflineDCCCount()+it->GetOfflineDCCCount());

			DBGF_TRACE("Installment count: %d", it->GetInstallmentCount());
			lGrandTotals.SetInstallmentCount(lGrandTotals.GetInstallmentCount()+it->GetInstallmentCount());
			lGrandDCCTotals.SetInstallmentCount(lGrandDCCTotals.GetInstallmentCount()+it->GetInstallmentCount());
			lGeneralGrandTotals.SetInstallmentCount(lGeneralGrandTotals.GetInstallmentCount()+it->GetInstallmentCount());

			DBGF_TRACE("Tip count: %d", it->GetTipCount());
			lGrandTotals.SetTipCount(lGrandTotals.GetTipCount()+it->GetTipCount());
			lGrandDCCTotals.SetTipCount(lGrandDCCTotals.GetTipCount()+it->GetTipCount());
			lGeneralGrandTotals.SetTipCount(lGeneralGrandTotals.GetTipCount()+it->GetTipCount());

			DBGF_TRACE("Online Discount count: %d", it->GetDiscountCount(common::PURCHASE));
			lGrandTotals.SetDiscountCount(lGrandTotals.GetDiscountCount(common::PURCHASE)+it->GetDiscountCount(common::PURCHASE), common::PURCHASE);
			lGrandDCCTotals.SetDiscountCount(lGrandDCCTotals.GetDiscountCount(common::PURCHASE)+it->GetDiscountCount(common::PURCHASE), common::PURCHASE);
			lGeneralGrandTotals.SetDiscountCount(lGeneralGrandTotals.GetDiscountCount(common::PURCHASE)+it->GetDiscountCount(common::PURCHASE), common::PURCHASE);

			DBGF_TRACE("Offline Discount count: %d", it->GetDiscountCount(common::PURCHASE_OFFLINE));
			lGrandTotals.SetDiscountCount(lGrandTotals.GetDiscountCount(common::PURCHASE_OFFLINE)+it->GetDiscountCount(common::PURCHASE_OFFLINE), common::PURCHASE_OFFLINE);
			lGrandDCCTotals.SetDiscountCount(lGrandDCCTotals.GetDiscountCount(common::PURCHASE_OFFLINE)+it->GetDiscountCount(common::PURCHASE_OFFLINE), common::PURCHASE_OFFLINE);
			lGeneralGrandTotals.SetDiscountCount(lGeneralGrandTotals.GetDiscountCount(common::PURCHASE_OFFLINE)+it->GetDiscountCount(common::PURCHASE_OFFLINE), common::PURCHASE_OFFLINE);


			DBGF_TRACE("Refund count: %d", it->GetRefundCount());
			lGrandTotals.SetRefundCount(lGrandTotals.GetRefundCount()+it->GetRefundCount());
			lGrandDCCTotals.SetRefundCount(lGrandDCCTotals.GetRefundCount()+it->GetRefundCount());
			lGeneralGrandTotals.SetRefundCount(lGeneralGrandTotals.GetRefundCount()+it->GetRefundCount());

			DBGF_TRACE("RefundDCC count: %d", it->GetRefundDCCCount());
			lGrandTotals.SetRefundDCCCount(lGrandTotals.GetRefundDCCCount()+it->GetRefundDCCCount());
			lGrandDCCTotals.SetRefundDCCCount(lGrandDCCTotals.GetRefundDCCCount()+it->GetRefundDCCCount());
			lGeneralGrandTotals.SetRefundDCCCount(lGeneralGrandTotals.GetRefundDCCCount()+it->GetRefundDCCCount());

			DBGF_TRACE("Cash count: %d", it->GetCashBackCount());
			lGrandTotals.SetCashBackCount(lGrandTotals.GetCashBackCount()+it->GetCashBackCount());
			lGrandDCCTotals.SetCashBackCount(lGrandDCCTotals.GetCashBackCount()+it->GetCashBackCount());
			lGeneralGrandTotals.SetCashBackCount(lGeneralGrandTotals.GetCashBackCount()+it->GetCashBackCount());

			DBGF_TRACE("Surcharge count: %d", it->GetSurchargeCount());
			lGrandTotals.SetSurchargeCount(lGrandTotals.GetSurchargeCount()+it->GetSurchargeCount());
			lGrandDCCTotals.SetSurchargeCount(lGrandDCCTotals.GetSurchargeCount()+it->GetSurchargeCount());
			lGeneralGrandTotals.SetSurchargeCount(lGeneralGrandTotals.GetSurchargeCount()+it->GetSurchargeCount());

			DBGF_TRACE("Void Sale count: %d", it->GetVoidSaleCount());
			lGrandTotals.SetVoidSaleCount(lGrandTotals.GetVoidSaleCount()+it->GetVoidSaleCount());
			lGrandDCCTotals.SetVoidSaleCount(lGrandDCCTotals.GetVoidSaleCount()+it->GetVoidSaleCount());
			lGeneralGrandTotals.SetVoidSaleCount(lGeneralGrandTotals.GetVoidSaleCount()+it->GetVoidSaleCount());

			DBGF_TRACE("Void Sale DCC count: %d", it->GetVoidSaleDCCCount());
			lGrandTotals.SetVoidSaleDCCCount(lGrandTotals.GetVoidSaleDCCCount()+it->GetVoidSaleDCCCount());
			lGrandDCCTotals.SetVoidSaleDCCCount(lGrandDCCTotals.GetVoidSaleDCCCount()+it->GetVoidSaleDCCCount());
			lGeneralGrandTotals.SetVoidSaleDCCCount(lGeneralGrandTotals.GetVoidSaleDCCCount()+it->GetVoidSaleDCCCount());

			DBGF_TRACE("Void Refund count: %d", it->GetVoidRefundCount());
			lGrandTotals.SetVoidRefundCount(lGrandTotals.GetVoidRefundCount()+it->GetVoidRefundCount());
			lGrandDCCTotals.SetVoidRefundCount(lGrandDCCTotals.GetVoidRefundCount()+it->GetVoidRefundCount());
			lGeneralGrandTotals.SetVoidRefundCount(lGeneralGrandTotals.GetVoidRefundCount()+it->GetVoidRefundCount());

			DBGF_TRACE("Void RefundDCC count: %d", it->GetVoidRefundDCCCount());
			lGrandTotals.SetVoidRefundDCCCount(lGrandTotals.GetVoidRefundDCCCount()+it->GetVoidRefundDCCCount());
			lGrandDCCTotals.SetVoidRefundDCCCount(lGrandDCCTotals.GetVoidRefundDCCCount()+it->GetVoidRefundDCCCount());
			lGeneralGrandTotals.SetVoidRefundDCCCount(lGeneralGrandTotals.GetVoidRefundDCCCount()+it->GetVoidRefundDCCCount());

			DBGF_TRACE("Void Offline count: %d", it->GetVoidOfflineCount());
			lGrandTotals.SetVoidOfflineCount(lGrandTotals.GetVoidOfflineCount()+it->GetVoidOfflineCount());
			lGrandDCCTotals.SetVoidOfflineCount(lGrandDCCTotals.GetVoidOfflineCount()+it->GetVoidOfflineCount());
			lGeneralGrandTotals.SetVoidOfflineCount(lGeneralGrandTotals.GetVoidOfflineCount()+it->GetVoidOfflineCount());

			DBGF_TRACE("Void OfflineDCC count: %d", it->GetVoidOfflineDCCCount());
			lGrandTotals.SetVoidOfflineDCCCount(lGrandTotals.GetVoidOfflineDCCCount()+it->GetVoidOfflineDCCCount());
			lGrandDCCTotals.SetVoidOfflineDCCCount(lGrandDCCTotals.GetVoidOfflineDCCCount()+it->GetVoidOfflineDCCCount());
			lGeneralGrandTotals.SetVoidOfflineDCCCount(lGeneralGrandTotals.GetVoidOfflineDCCCount()+it->GetVoidOfflineDCCCount());

			DBGF_TRACE("Void Installment count: %d", it->GetVoidInstallmentCount());
			lGrandTotals.SetVoidInstallmentCount(lGrandTotals.GetVoidInstallmentCount()+it->GetVoidInstallmentCount());
			lGrandDCCTotals.SetVoidInstallmentCount(lGrandDCCTotals.GetVoidInstallmentCount()+it->GetVoidInstallmentCount());
			lGeneralGrandTotals.SetVoidInstallmentCount(lGeneralGrandTotals.GetVoidInstallmentCount()+it->GetVoidInstallmentCount());


			amount = lGrandTotals.GetSaleAmount()+it->GetSaleAmount();
			lGrandTotals.SetSaleAmount(amount);
			amount = lGrandDCCTotals.GetSaleAmount()+it->GetSaleAmount();
			lGrandDCCTotals.SetSaleAmount(amount);
			amount = lGeneralGrandTotals.GetSaleAmount()+it->GetSaleAmount();
			lGeneralGrandTotals.SetSaleAmount(amount);
			DBGF_TRACE("Sale amount: %s", amount.GetValue().c_str());
	//////////////////
			amount = lGrandTotals.GetSaleDCCAmount()+it->GetSaleDCCAmount();
			lGrandTotals.SetSaleDCCAmount(amount);
			amount = lGrandDCCTotals.GetSaleDCCAmount()+it->GetSaleDCCAmount();
			lGrandDCCTotals.SetSaleDCCAmount(amount);
			amount = lGeneralGrandTotals.GetSaleDCCAmount()+it->GetSaleDCCAmount();
			lGeneralGrandTotals.SetSaleDCCAmount(amount);
			DBGF_TRACE("Sale DCC amount: %s", amount.GetValue().c_str());
	//////////////////
			amount = lGrandTotals.GetOfflineAmount()+it->GetOfflineAmount();
			lGrandTotals.SetOfflineAmount(amount);
			amount = lGrandDCCTotals.GetOfflineAmount()+it->GetOfflineAmount();
			lGrandDCCTotals.SetOfflineAmount(amount);
			amount = lGeneralGrandTotals.GetOfflineAmount()+it->GetOfflineAmount();
			lGeneralGrandTotals.SetOfflineAmount(amount);
			DBGF_TRACE("Offline amount: %s", amount.GetValue().c_str());
	/////////////////
			amount = lGrandTotals.GetOfflineDCCAmount()+it->GetOfflineDCCAmount();
			lGrandTotals.SetOfflineDCCAmount(amount);
			amount = lGrandDCCTotals.GetOfflineDCCAmount()+it->GetOfflineDCCAmount();
			lGrandDCCTotals.SetOfflineDCCAmount(amount);
			amount = lGeneralGrandTotals.GetOfflineDCCAmount()+it->GetOfflineDCCAmount();
			lGeneralGrandTotals.SetOfflineDCCAmount(amount);
			DBGF_TRACE("OfflineDCC amount: %s", amount.GetValue().c_str());
	/////////////////
			amount = lGrandTotals.GetInstallmentAmount()+it->GetInstallmentAmount();
			lGrandTotals.SetInstallmentAmount(amount);
			amount = lGrandDCCTotals.GetInstallmentAmount()+it->GetInstallmentAmount();
			lGrandDCCTotals.SetInstallmentAmount(amount);
			amount = lGeneralGrandTotals.GetInstallmentAmount()+it->GetInstallmentAmount();
			lGeneralGrandTotals.SetInstallmentAmount(amount);
			DBGF_TRACE("Instalmment amount: %s", amount.GetValue().c_str());
	////////////////////

			amount = lGrandTotals.GetTipAmount()+it->GetTipAmount();
			lGrandTotals.SetTipAmount(amount);
			amount = lGrandDCCTotals.GetTipAmount()+it->GetTipAmount();
			lGrandDCCTotals.SetTipAmount(amount);
			amount = lGeneralGrandTotals.GetTipAmount()+it->GetTipAmount();
			lGeneralGrandTotals.SetTipAmount(amount);
			DBGF_TRACE("Tip amount: %s", amount.GetValue().c_str());
	////////////////////

			amount = lGrandTotals.GetDiscountAmount(common::PURCHASE)+it->GetDiscountAmount(common::PURCHASE);
			lGrandTotals.SetDiscountAmount(amount, common::PURCHASE);
			amount = lGrandDCCTotals.GetDiscountAmount(common::PURCHASE)+it->GetDiscountAmount(common::PURCHASE);
			lGrandDCCTotals.SetDiscountAmount(amount, common::PURCHASE);
			amount = lGeneralGrandTotals.GetDiscountAmount(common::PURCHASE)+it->GetDiscountAmount(common::PURCHASE);
			lGeneralGrandTotals.SetDiscountAmount(amount, common::PURCHASE);
			DBGF_TRACE("Online Discount amount: %s", amount.GetValue().c_str());

	////////////////////

			amount = lGrandTotals.GetDiscountAmount(common::PURCHASE_OFFLINE)+it->GetDiscountAmount(common::PURCHASE_OFFLINE);
			lGrandTotals.SetDiscountAmount(amount, common::PURCHASE_OFFLINE);
			amount = lGrandDCCTotals.GetDiscountAmount(common::PURCHASE_OFFLINE)+it->GetDiscountAmount(common::PURCHASE_OFFLINE);
			lGrandDCCTotals.SetDiscountAmount(amount, common::PURCHASE_OFFLINE);
			amount = lGeneralGrandTotals.GetDiscountAmount(common::PURCHASE_OFFLINE)+it->GetDiscountAmount(common::PURCHASE_OFFLINE);
			lGeneralGrandTotals.SetDiscountAmount(amount, common::PURCHASE_OFFLINE);
			DBGF_TRACE("Offline Discount amount: %s", amount.GetValue().c_str());
	////////////////
			amount = lGrandTotals.GetRefundAmount()+it->GetRefundAmount();
			lGrandTotals.SetRefundAmount(amount);
			amount = lGrandDCCTotals.GetRefundAmount()+it->GetRefundAmount();
			lGrandDCCTotals.SetRefundAmount(amount);
			amount = lGeneralGrandTotals.GetRefundAmount()+it->GetRefundAmount();
			lGeneralGrandTotals.SetRefundAmount(amount);
			DBGF_TRACE("Refund amount: %s", amount.GetValue().c_str());
	////////////////

			amount = lGrandTotals.GetRefundDCCAmount()+it->GetRefundDCCAmount();
			lGrandTotals.SetRefundDCCAmount(amount);
			amount = lGrandDCCTotals.GetRefundDCCAmount()+it->GetRefundDCCAmount();
			lGrandDCCTotals.SetRefundDCCAmount(amount);
			amount = lGeneralGrandTotals.GetRefundDCCAmount()+it->GetRefundDCCAmount();
			lGeneralGrandTotals.SetRefundDCCAmount(amount);
			DBGF_TRACE("RefundDCC amount: %s", amount.GetValue().c_str());
	////////////////
			amount = lGrandTotals.GetCashBackAmount()+it->GetCashBackAmount();
			lGrandTotals.SetCashBackAmount(amount);
			amount = lGrandDCCTotals.GetCashBackAmount()+it->GetCashBackAmount();
			lGrandDCCTotals.SetCashBackAmount(amount);
			amount = lGeneralGrandTotals.GetCashBackAmount()+it->GetCashBackAmount();
			lGeneralGrandTotals.SetCashBackAmount(amount);
			DBGF_TRACE("CashBack amount: %s", amount.GetValue().c_str());
	////////////////
			amount = lGrandTotals.GetSurchargeAmount()+it->GetSurchargeAmount();
			lGrandTotals.SetSurchargeAmount(amount);
			amount = lGrandDCCTotals.GetSurchargeAmount()+it->GetSurchargeAmount();
			lGrandDCCTotals.SetSurchargeAmount(amount);
			amount = lGeneralGrandTotals.GetSurchargeAmount()+it->GetSurchargeAmount();
			lGeneralGrandTotals.SetSurchargeAmount(amount);
			DBGF_TRACE("Surcharge amount: %s", amount.GetValue().c_str());
	///////////////
			amount = lGrandTotals.GetVoidSaleAmount()+it->GetVoidSaleAmount();
			lGrandTotals.SetVoidSaleAmount(amount);
			amount = lGrandDCCTotals.GetVoidSaleAmount()+it->GetVoidSaleAmount();
			lGrandDCCTotals.SetVoidSaleAmount(amount);
			amount = lGeneralGrandTotals.GetVoidSaleAmount()+it->GetVoidSaleAmount();
			lGeneralGrandTotals.SetVoidSaleAmount(amount);
			DBGF_TRACE("VoidSale amount: %s", amount.GetValue().c_str());
	/////////////////
			amount = lGrandTotals.GetVoidSaleDCCAmount()+it->GetVoidSaleDCCAmount();
			lGrandTotals.SetVoidSaleDCCAmount(amount);
			amount = lGrandDCCTotals.GetVoidSaleDCCAmount()+it->GetVoidSaleDCCAmount();
			lGrandDCCTotals.SetVoidSaleDCCAmount(amount);
			amount = lGeneralGrandTotals.GetVoidSaleDCCAmount()+it->GetVoidSaleDCCAmount();
			lGeneralGrandTotals.SetVoidSaleDCCAmount(amount);
			DBGF_TRACE("VoidSale DCC amount: %s", amount.GetValue().c_str());
	/////////////////
			amount = lGrandTotals.GetVoidRefundAmount()+it->GetVoidRefundAmount();
			lGrandTotals.SetVoidRefundAmount(amount);
			amount = lGrandDCCTotals.GetVoidRefundAmount()+it->GetVoidRefundAmount();
			lGrandDCCTotals.SetVoidRefundAmount(amount);
			amount = lGeneralGrandTotals.GetVoidRefundAmount()+it->GetVoidRefundAmount();
			lGeneralGrandTotals.SetVoidRefundAmount(amount);
			DBGF_TRACE("VoidRefund amount: %s", amount.GetValue().c_str());
	/////////////////
			amount = lGrandTotals.GetVoidRefundDCCAmount()+it->GetVoidRefundDCCAmount();
			lGrandTotals.SetVoidRefundDCCAmount(amount);
			amount = lGrandDCCTotals.GetVoidRefundDCCAmount()+it->GetVoidRefundDCCAmount();
			lGrandDCCTotals.SetVoidRefundDCCAmount(amount);
			amount = lGeneralGrandTotals.GetVoidRefundDCCAmount()+it->GetVoidRefundDCCAmount();
			lGeneralGrandTotals.SetVoidRefundDCCAmount(amount);
			DBGF_TRACE("VoidRefundDCC amount: %s", amount.GetValue().c_str());
	/////////////////
			amount = lGrandTotals.GetVoidOfflineAmount()+it->GetVoidOfflineAmount();
			lGrandTotals.SetVoidOfflineAmount(amount);
			amount = lGrandDCCTotals.GetVoidOfflineAmount()+it->GetVoidOfflineAmount();
			lGrandDCCTotals.SetVoidOfflineAmount(amount);
			amount = lGeneralGrandTotals.GetVoidOfflineAmount()+it->GetVoidOfflineAmount();
			lGeneralGrandTotals.SetVoidOfflineAmount(amount);
			DBGF_TRACE("VoidOffline amount: %s", amount.GetValue().c_str());
	////////////////
			amount = lGrandTotals.GetVoidOfflineDCCAmount()+it->GetVoidOfflineDCCAmount();
			lGrandTotals.SetVoidOfflineDCCAmount(amount);
			amount = lGrandDCCTotals.GetVoidOfflineDCCAmount()+it->GetVoidOfflineDCCAmount();
			lGrandDCCTotals.SetVoidOfflineDCCAmount(amount);
			amount = lGeneralGrandTotals.GetVoidOfflineDCCAmount()+it->GetVoidOfflineDCCAmount();
			lGeneralGrandTotals.SetVoidOfflineDCCAmount(amount);
			DBGF_TRACE("VoidOfflineDCC amount: %s", amount.GetValue().c_str());
	////////////////
			amount = lGrandTotals.GetVoidInstallmentAmount()+it->GetVoidInstallmentAmount();
			lGrandTotals.SetVoidInstallmentAmount(amount);
			amount = lGrandDCCTotals.GetVoidInstallmentAmount()+it->GetVoidInstallmentAmount();
			lGrandDCCTotals.SetVoidInstallmentAmount(amount);
			amount = lGeneralGrandTotals.GetVoidInstallmentAmount()+it->GetVoidInstallmentAmount();
			lGeneralGrandTotals.SetVoidInstallmentAmount(amount);
			DBGF_TRACE("Void Installment amount: %s", amount.GetValue().c_str());

		}

	if(lGrandTotals.GetSaleCount() >0    || lGrandTotals.GetVoidSaleCount() >0    ||
	   lGrandTotals.GetOfflineCount() >0 || lGrandTotals.GetVoidOfflineCount() >0 ||
	   lGrandTotals.GetRefundCount() >0  || lGrandTotals.GetVoidRefundCount() >0   ||
	   lGrandTotals.GetInstallmentCount() >0 || lGrandTotals.GetVoidInstallmentCount()){

		issuerTotals.push_back(lGrandTotals);
	}

	if(lGrandDCCTotals.GetSaleDCCCount() >0    || lGrandDCCTotals.GetVoidSaleDCCCount() >0    ||
	   lGrandDCCTotals.GetOfflineDCCCount() >0 || lGrandDCCTotals.GetVoidOfflineDCCCount() >0 ||
	   lGrandDCCTotals.GetRefundDCCCount() >0 || lGrandDCCTotals.GetVoidRefundDCCCount() >0){
		issuerTotals.push_back(lGrandDCCTotals);
		issuerTotals.push_back(lGeneralGrandTotals);
	}



	receipt.SetTransactionDataContainer(transactionData);
	receipt.SetIssuersTotals(&issuerTotals);
	//receipt.SetMessage(message);
	receipt.SetReceiptNamePNG("BatchHistory");
	receipt.execute();



	return true;
}
int Settlement::CheckWorkingKey()
{
	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	journal::IJournal* journal = AppComponents::getInstance()->getJournal();


		DBGF_TRACE("Check acquirer");
		if (acquirer == NULL) {
			DBGF_TRACE("Acquirer is not setup");
			return false;
		}



	//if(STATE_KEY_EXCHANGE_REQUIRED != acquirer->GetWorkingKeyState())
		//return SUCCESS;

	// Connect and process payment.
	// TODO: Handle errors properly

	DBGF_TRACE("Try to connect");
	int result = acquirer->ConnectAsyncWait(*m_pTxnDC);
	if (result == HOST_COMM_CONNECT_ERROR) {
//		extendedError = -1;
		return (result == SUCCESS);return HOST_COMM_CONNECT_ERROR;
	}

	/*int result = acquirer->ConnectAsync(*m_pTxnDC);

	result = acquirer->ConnectWait(*m_pTxnDC);
	DBGF_TRACE("ConnectWait %d", result);

	if (result == HOST_COMM_CONNECT_ERROR) {
		return HOST_COMM_CONNECT_ERROR;
	}
*/
	m_pTxnDC->SetDataInt(TAG_TXN_TRN_STATUS, common::INITIAL);


	//checking working key
	result = acquirer->ProcessRKI(*m_pTxnDC);

	acquirer->Disconnect();

	return result;
}
} /* namespace vfiafc */
