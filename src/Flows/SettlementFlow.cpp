#include "SettlementFlow.h"
#include "Framework/Presentation/Controllers/AlertMessageViewController.h"
#include "Framework\Presentation\Controllers\GridYesNoViewController.h"
#include "Framework\AppComponents\Journal\VFIJournal.h"
#include "Framework\AppComponents\Journal\IPNJournal.h"
#include "Framework\AppComponents\Config\keys.h"//--HSHM--071117--
#include <log/liblog.h>

#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\UI\UIDefines.h"
#include "Framework/Presentation/Controllers/AlertYesNoViewController.h"
#include "Framework\AppComponents\FinancialTransactions\NoBatch.h"
#include "Flows\TMSDownload.h"
#include <Flows/RMGeolocation.h>
#include <sstream>
#include <iomanip>
#include "Framework/AppComponents/Network/SerialComm.h"
#include "Framework/AppComponents/Cashier/Cashier.h"
#include "Framework\Core\Utilities\SystemUtils.h"

using namespace cashier;
using namespace netutils;
namespace RefPayApp {

SettlementFlow::SettlementFlow(int show)  : BaseFlow() {

	params.type = common::MANUAL_SETTLEMENT;
	params.name = "Settlement";
	this->showMessage = show;
}

SettlementFlow::~SettlementFlow() {
	// TODO Auto-generated destructor stub

}

FlowReturn SettlementFlow::execute() {

	if(CheckBATBar()){
		return FLOW_RET_FAIL;
	}
	//--MPGS
	std::string DefTrx;
	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_DEFTRX, DefTrx);


	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	long batchNumber=0;
	acquirer->GetBatchNumber(batchNumber);
	stringstream strm;
	strm << setfill('0') << setw(6) << std::right << batchNumber;

	vfiafc::TransactionParams params;
	vfiafc::Settlement s(params,strm.str());

	LOGF_TRACE("Getting Confirmation");
	if(showMessage == 1)
		if(!confirmTxn(s))
			return FLOW_RET_CANCEL;

		//--EMAD--230122--
	int totalapproved=0;
	GetApprovedCount(totalapproved);
	if(totalapproved==0)
	{
		transaction::GenericDataContainer dataContainer;
		std::string cashierOn = "";
			AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CASHIERON,cashierOn);

				generic::AlertMessageViewController::displayError("Batch", "No Batch Exist");
				NoBatch receipt("NoBatch.html",&dataContainer);
				receipt.SetTransactionDataContainer(&dataContainer);
				receipt.execute();

				if(cashierOn == "1"){
					CashierMngr* cashierMgr = CashierMngr::GetInstance();
					if(cashierMgr->isCashierTxn()){
						SerialComm* lSerCom = SerialComm::GetInstance();
						lSerCom->SendErrorResponse();
					}
				}
				return FLOW_RET_CANCEL;
	}


	int totalOnlineApproved = 0;
	int totalAdvice = 0;
	GetOnlineCount(totalOnlineApproved);
	GetAdviceCount(totalAdvice);
	common::Amount purchases, refunds, terminalTotals;
	vfiafc::Transaction p(params);
	p.GetTotals(purchases, refunds, terminalTotals);

	if((std::stol(terminalTotals.GetValue()) ==0 && totalOnlineApproved ==0 && totalAdvice ==0)||DefTrx=="2")
	{
		std::string message = "GB " + strm.str() + " ACCEPTED";
		generic::AlertMessageViewController::displayNotification("Settlement", message);

		DBGF_TRACE("Settl success. Deleting JOURNAL");

			string M_ID="";
			if(false == acquirer->GetMerchantID(M_ID))
			{
				DBGF_TRACE("Get M_ID failed");
				return FLOW_RET_CANCEL;
			}

		s.PrintSettlement(M_ID,strm.str() );


		if(p.DeleteJrn() != SUCCESS){
			return FLOW_RET_CANCEL;
		}


		if (false==mConfigProvider->set(config::CONFIG_ACQUIRER_BATCH_OPEN_TIME, "00000000000000"))
		{
			LOGF_TRACE("Failed to set  Batch open time: %s","00000000000000");
		}


		mConfigProvider->set(config::CONFIG_TERMINAL_LAST_PAN, "2");
		//	showSuccessMessage();


		long batchNumber = std::stol(strm.str());
		acquirer->IncrementBatchNumber();
		acquirer->CommitAcquirerConfig();


		//unlock batch after delete it
		long txInfo = 0L ;
		mConfigProvider->set(config::CONFIG_MERCHANT_LAST_SETTLEMENT_INFO, txInfo);


		std::string cashierOn = "";
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CASHIERON,cashierOn);
		if(cashierOn == "1"){
			CashierMngr* cashierMgr = CashierMngr::GetInstance();
			if(cashierMgr->isCashierTxn()){
				SerialComm* lSerCom = SerialComm::GetInstance();
				lSerCom->SendOKResponse();
			}
		}

		int WrkeyResult = s.CheckWorkingKey();

		std::string tmsOn ="";
		if ( AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_TMSON, tmsOn) && tmsOn == "1"){
			//--EMAD--200122--
			journal::VFIJournal *ljournal =
					(journal::VFIJournal*) AppComponents::getInstance()->getJournal();
			ljournal->DeleteJournal();

			//--Seif220226--
//			TMSDownloadFlow flow;
//			flow.Execute_PartialDld();
		}

		//--EMAD--
		std::string Geo_On = "";
		Geo_On.clear();
		AppComponents::getInstance()->getConfig()->get(
				config::CONFIG_TERMINAL_GEOLOCATION_ON, Geo_On);
		if (Geo_On == "1") {
		RM_Geolocation().execute(); // executing Geo location every settlement
		}

		return FLOW_RET_OK;
	}



	long txnInfo = 0L;
	txnInfo |=  TXN_SETTLEMENT_INFO_REPEAT_SETTLEMENT;
	if ( mConfigProvider->set(config::CONFIG_MERCHANT_LAST_SETTLEMENT_INFO, txnInfo)==false)
	{
		//CONFIG_MERCHANT_LAST_SETTLEMENT_INFO = 0
		DBGF_TRACE("Failed to set CONFIG_MERCHANT_LAST_SETTLEMENT_INFO  lastSettlementInfo: %d", txnInfo);
	}


	showProgress();

	int err = 0;
	if(!s.execute(err)) {
		showError("Communication Error");
		//???
	}

	if(err!= SUCCESS) //--HSHM--190418--
	{
		showError("Failed!");
		//int WrkeyResult = s.CheckWorkingKey();
		return FLOW_RET_FAIL;
	}

	//--HSHM--190418-- her we need to reset the batch open time
	if (false==mConfigProvider->set(config::CONFIG_ACQUIRER_BATCH_OPEN_TIME, "00000000000000"))
	{
		LOGF_TRACE("Failed to set  Batch open time: %s","00000000000000");
	}

	//unlock batch after delete it
	long txInfo = 0L ;
	mConfigProvider->set(config::CONFIG_MERCHANT_LAST_SETTLEMENT_INFO, txInfo);


	mConfigProvider->set(config::CONFIG_TERMINAL_LAST_PAN, "2");
//	showSuccessMessage();


	std::string cashierOn = "";
	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CASHIERON,cashierOn);
	if(cashierOn == "1"){
		CashierMngr* cashierMgr = CashierMngr::GetInstance();
		if(cashierMgr->isCashierTxn()){
			SerialComm* lSerCom = SerialComm::GetInstance();
			lSerCom->SendOKResponse();
		}
	}

	int WrkeyResult = s.CheckWorkingKey();

	std::string tmsOn ="";
	if ( AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_TMSON, tmsOn) && tmsOn == "1"){
		//--EMAD--200122--
			journal::VFIJournal *ljournal =
					(journal::VFIJournal*) AppComponents::getInstance()->getJournal();
			ljournal->DeleteJournal();
		TMSDownloadFlow flow;
		flow.Execute_PartialDld();
	}
	//--EMAD--
	std::string Geo_On = "";
	Geo_On.clear();
	AppComponents::getInstance()->getConfig()->get(
			config::CONFIG_TERMINAL_GEOLOCATION_ON, Geo_On);
	if (Geo_On == "1") {
	RM_Geolocation().execute(); // executing Geo location every settlement
	}
	return FLOW_RET_OK;
}



FlowReturn SettlementFlow::autoExecute() {

	if(CheckBATBar()){
		return FLOW_RET_FAIL;
	}
	//--MPGS
	std::string DefTrx;
	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_DEFTRX, DefTrx);


	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();
	long batchNumber=0;
	acquirer->GetBatchNumber(batchNumber);
	stringstream strm;
	strm << setfill('0') << setw(6) << std::right << batchNumber;

	vfiafc::TransactionParams params;
	vfiafc::Settlement s(params,strm.str());

	LOGF_TRACE("Getting Confirmation");
	if(showMessage == 1)
		if(!confirmTxn(s))
			return FLOW_RET_CANCEL;

		//--EMAD--230122--
	int totalapproved=0;
	GetApprovedCount(totalapproved);
	if(totalapproved==0)
	{
//		transaction::GenericDataContainer dataContainer;
//		std::string cashierOn = "";
//			AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CASHIERON,cashierOn);
//
//				generic::AlertMessageViewController::displayError("Batch", "No Batch Exist");
//				NoBatch receipt("NoBatch.html",&dataContainer);
//				receipt.SetTransactionDataContainer(&dataContainer);
//				receipt.execute();
//
//				if(cashierOn == "1"){
//					CashierMngr* cashierMgr = CashierMngr::GetInstance();
//					if(cashierMgr->isCashierTxn()){
//						SerialComm* lSerCom = SerialComm::GetInstance();
//						lSerCom->SendErrorResponse();
//					}
//				}
				return FLOW_RET_OK;
	}


	int totalOnlineApproved = 0;
	int totalAdvice = 0;
	GetOnlineCount(totalOnlineApproved);
	GetAdviceCount(totalAdvice);
	common::Amount purchases, refunds, terminalTotals;
	vfiafc::Transaction p(params);
	p.GetTotals(purchases, refunds, terminalTotals);

	if((std::stol(terminalTotals.GetValue()) ==0 && totalOnlineApproved ==0 && totalAdvice ==0)||DefTrx=="2")
	{
		std::string message = "GB " + strm.str() + " ACCEPTED";
		generic::AlertMessageViewController::displayNotification("Settlement", message);

		DBGF_TRACE("Settl success. Deleting JOURNAL");

			string M_ID="";
			if(false == acquirer->GetMerchantID(M_ID))
			{
				DBGF_TRACE("Get M_ID failed");
				return FLOW_RET_CANCEL;
			}

		s.PrintSettlement(M_ID,strm.str() );


		if(p.DeleteJrn() != SUCCESS){
			return FLOW_RET_CANCEL;
		}


		if (false==mConfigProvider->set(config::CONFIG_ACQUIRER_BATCH_OPEN_TIME, "00000000000000"))
		{
			LOGF_TRACE("Failed to set  Batch open time: %s","00000000000000");
		}


		mConfigProvider->set(config::CONFIG_TERMINAL_LAST_PAN, "2");
		//	showSuccessMessage();


		long batchNumber = std::stol(strm.str());
		acquirer->IncrementBatchNumber();
		acquirer->CommitAcquirerConfig();


		//unlock batch after delete it
		long txInfo = 0L ;
		mConfigProvider->set(config::CONFIG_MERCHANT_LAST_SETTLEMENT_INFO, txInfo);


		std::string cashierOn = "";
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CASHIERON,cashierOn);
		if(cashierOn == "1"){
			CashierMngr* cashierMgr = CashierMngr::GetInstance();
			if(cashierMgr->isCashierTxn()){
				SerialComm* lSerCom = SerialComm::GetInstance();
				lSerCom->SendOKResponse();
			}
		}

		int WrkeyResult = s.CheckWorkingKey();
		return FLOW_RET_OK;
	}


	long txnInfo = 0L;
	txnInfo |=  TXN_SETTLEMENT_INFO_REPEAT_SETTLEMENT;
	if ( mConfigProvider->set(config::CONFIG_MERCHANT_LAST_SETTLEMENT_INFO, txnInfo)==false)
	{
		//CONFIG_MERCHANT_LAST_SETTLEMENT_INFO = 0
		DBGF_TRACE("Failed to set CONFIG_MERCHANT_LAST_SETTLEMENT_INFO  lastSettlementInfo: %d", txnInfo);
	}


	showProgress();

	int err = 0;
	if(!s.execute(err)) {
		showError("Communication Error");
		//???
	}

	if(err!= SUCCESS) //--HSHM--190418--
	{
		showError("Failed!");
		//int WrkeyResult = s.CheckWorkingKey();
		return FLOW_RET_FAIL;
	}

	//--HSHM--190418-- her we need to reset the batch open time
	if (false==mConfigProvider->set(config::CONFIG_ACQUIRER_BATCH_OPEN_TIME, "00000000000000"))
	{
		LOGF_TRACE("Failed to set  Batch open time: %s","00000000000000");
	}

	//unlock batch after delete it
	long txInfo = 0L ;
	mConfigProvider->set(config::CONFIG_MERCHANT_LAST_SETTLEMENT_INFO, txInfo);


	mConfigProvider->set(config::CONFIG_TERMINAL_LAST_PAN, "2");
//	showSuccessMessage();


	std::string cashierOn = "";
	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CASHIERON,cashierOn);
	if(cashierOn == "1"){
		CashierMngr* cashierMgr = CashierMngr::GetInstance();
		if(cashierMgr->isCashierTxn()){
			SerialComm* lSerCom = SerialComm::GetInstance();
			lSerCom->SendOKResponse();
		}
	}

	int WrkeyResult = s.CheckWorkingKey();

	return FLOW_RET_OK;
}

bool SettlementFlow::confirmTxn(vfiafc::Transaction &txn)
{

	transaction::GenericDataContainer dataContainer;

	journal::VFIJournal* ljournal = (journal::VFIJournal*)AppComponents::getInstance()->getJournal();

	std::string cashierOn = "";
	std::string cashierEnc ="";
	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CASHIERON,cashierOn);
	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CASHIERENC,cashierEnc);


	int isSuccess = -1;
	isSuccess = ljournal->GetFirstTxn(dataContainer);
	if(isSuccess != SUCCESS){
		generic::AlertMessageViewController::displayError("Batch", "No Batch Exist");
		NoBatch receipt("NoBatch.html",&dataContainer);
		receipt.SetTransactionDataContainer(&dataContainer);
		receipt.execute();

		if(cashierOn == "1"){
			CashierMngr* cashierMgr = CashierMngr::GetInstance();
			if(cashierMgr->isCashierTxn()){
				SerialComm* lSerCom = SerialComm::GetInstance();
				lSerCom->SendErrorResponse();
			}
		}

		// Mostafa--220525 "ConfirmTxn on IPN"
		dataContainer.Reset();
		journal::IPNJournal* lIPNjournal = (journal::IPNJournal*)AppComponents::getInstance()->getIPNJournal();
		isSuccess = lIPNjournal->GetFirstTxn(dataContainer);
		if(isSuccess!=SUCCESS){
			generic::AlertMessageViewController::displayWarning("Batch", "No IPN Batch Exist");
			return false;
		}

	}

	if(showMessage !=1 ){
		return true;
	}

	if(cashierOn == "1" && cashierEnc=="1"){
		CashierMngr* cashierMgr = CashierMngr::GetInstance();
		if(cashierMgr->isCashierTxn()){
			SerialComm* lSerCom = SerialComm::GetInstance();
			lSerCom->SendMessage("Waiting Confirmation..");
		}
	}



	generic::AlertYesNoViewController vc;
	vc.setTitle("Settelment");
	vc.setHeader("Confirmation");
	vc.setMessage("Proceed ?");

	std::string strTotals;



//	vc.addKeyValue("Purchases", purchases.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL));
	//vc.addKeyValue("Refunds", refunds.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL));
	//vc.addKeyValue("Total", terminalTotals.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL));

	vc.execute();

	if(vc.getReturnType() == VC_EVT_RET_YES)
	{
		return true;
	}

	return false;

	/*
	 generic::GridYesNoViewController vc;
	 vc.setTitle(params.name);
	 vc.setHeader("Proceed ?");

	 std::string strTotals;

	vc.addKeyValue("Purchases", purchases.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL));
	vc.addKeyValue("Refunds", refunds.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL));
	vc.addKeyValue("Total", terminalTotals.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL));

	vc.execute();

	if(vc.getReturnType() == VC_EVT_RET_YES)
	{
		return true;
	}

	return false;
	*/
}

int SettlementFlow::GetOnlineCount(int &nTotalCount) {
	journal::IJournal* journal = AppComponents::getInstance()->getJournal();

	transaction::GenericDataContainer txnDummy;
	nTotalCount = 0;

	if (journal->GetTxnCount(TXN_INFO_COMPLETED_ONLINE | TXN_INFO_HOST_APPROVED,
			nTotalCount, txnDummy) != SUCCESS)
		return false;

	return true;
}

int SettlementFlow::GetAdviceCount(int &nAdviceCount) {
	journal::IJournal* journal = AppComponents::getInstance()->getJournal();

	transaction::GenericDataContainer txnDummy;
	nAdviceCount = 0;

	if (journal->GetTxnCount(TXN_INFO_ADVICE,
			nAdviceCount, txnDummy) != SUCCESS)
		return false;

	return true;
}
//--EMAD--230122--
int SettlementFlow::GetApprovedCount(int &nApprovedCount) {
	journal::IJournal* journal = AppComponents::getInstance()->getJournal();

	transaction::GenericDataContainer txnDummy;
	nApprovedCount = 0;

	if (journal->GetTxnCount(TXN_INFO_HOST_APPROVED	| TXN_INFO_COMPLETED_OFFLINE,
			nApprovedCount, txnDummy) != SUCCESS);
		//return false;
//Abdelazim--280425--add ipn

	std::string IPNOn = "";
		if (AppComponents::getInstance()->getConfig()->get(config::CONFIG_IPN_ENABLED, IPNOn))
		{
			if (IPNOn == "1")
			{
				int ipnApprovedcount =0;

				journal::IJournal* journal = AppComponents::getInstance()->getIPNJournal();

				if (journal->GetTxnCount(TXN_INFO_HOST_APPROVED,	/*| TXN_INFO_COMPLETED_OFFLINE,*/
						ipnApprovedcount, txnDummy) != SUCCESS);
						//return false;
				nApprovedCount+=ipnApprovedcount;
			}

		}


	return true;
}

} /* namespace RefPayApp */
