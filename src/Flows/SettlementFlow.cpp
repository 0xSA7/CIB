#include "SettlementFlow.h"
#include "Framework/Presentation/Controllers/AlertMessageViewController.h"
#include "Framework\Presentation\Controllers\GridYesNoViewController.h"
#include "Framework\AppComponents\Journal\VFIJournal.h"
#include "Framework\AppComponents\Config\keys.h"//--HSHM--071117--
#include <log/liblog.h>

#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\UI\UIDefines.h"
#include "Framework/Presentation/Controllers/AlertYesNoViewController.h"
#include "Framework\AppComponents\FinancialTransactions\NoBatch.h"
#include "Flows\TMSDownload.h"
#include <sstream>
#include <iomanip>
namespace RefPayApp {

SettlementFlow::SettlementFlow()  : BaseFlow() {
	params.type = common::MANUAL_SETTLEMENT;
	params.name = "Settlement";
}

SettlementFlow::~SettlementFlow() {
	// TODO Auto-generated destructor stub
}

FlowReturn SettlementFlow::execute() {
	IAcquirer* acquirer = AppComponents::getInstance()->getCIBAcquirer();//getAcquirer();
	long batchNumber=0;
	acquirer->GetBatchNumber(batchNumber);
	stringstream strm;
	strm << setfill('0') << setw(6) << std::right << batchNumber;

	vfiafc::TransactionParams params;
	vfiafc::Settlement s(params,strm.str());

	LOGF_TRACE("Getting Confirmation");
	if(!confirmTxn(s))
		return FLOW_RET_CANCEL;


	int totalOnlineApproved = 0;
	int totalAdvice = 0;
	GetOnlineCount(totalOnlineApproved);
	GetAdviceCount(totalAdvice);
	common::Amount purchases, refunds, terminalTotals;
	vfiafc::Transaction p(params);
	p.GetTotals(purchases, refunds, terminalTotals);

	if(std::stol(terminalTotals.GetValue()) ==0 && totalOnlineApproved ==0 && totalAdvice ==0)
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


		mConfigProvider->set(config::CONFIG_TERMINAL_LAST_PAN, "0");
		//	showSuccessMessage();


		long batchNumber = std::stol(strm.str());
		acquirer->IncrementBatchNumber();
		acquirer->CommitAcquirerConfig();
		int WrkeyResult = s.CheckWorkingKey();

		//TMSDownloadFlow flow;
		//flow.Execute_PartialDld();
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
	else if(err!= SUCCESS) //--HSHM--190418--
	{
		std::string resCode ="",resMessage ="";
		m_FlowContainer.GetDataString(TAG_TXN_HOST_RESPONSE_CODE, resCode);
		m_FlowContainer.GetDataString(TAG_TXN_HOST_RESPONSE_DISPLAY_TEXT, resMessage);
		std::string statusAdditionalText;
		statusAdditionalText = resCode + " "  + resMessage;
		//m_FlowContainer.GetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT, statusAdditionalText);
		showError("Failed\n"+statusAdditionalText);


		//showError("Failed!");
		int WrkeyResult = s.CheckWorkingKey();
		return FLOW_RET_FAIL;
	}

	//--HSHM--190418-- her we need to reset the batch open time
	if (false==mConfigProvider->set(config::CONFIG_ACQUIRER_BATCH_OPEN_TIME, "00000000000000"))
	{
		LOGF_TRACE("Failed to set  Batch open time: %s","00000000000000");
	}
	mConfigProvider->set(config::CONFIG_TERMINAL_LAST_PAN, "0");
//	showSuccessMessage();

	int WrkeyResult = s.CheckWorkingKey();
	return FLOW_RET_OK;
}

bool SettlementFlow::confirmTxn(vfiafc::Transaction &txn)
{

	transaction::GenericDataContainer dataContainer;

	journal::VFIJournal* ljournal = (journal::VFIJournal*)AppComponents::getInstance()->getJournal();

	int isSuccess = -1;
	isSuccess = ljournal->GetFirstTxn(dataContainer);
	if(isSuccess != SUCCESS){
		generic::AlertMessageViewController::displayError("Batch", "No Batch Exist");
		NoBatch receipt("NoBatch.html",&dataContainer);
		receipt.SetTransactionDataContainer(&dataContainer);
		receipt.execute();
		return false;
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

} /* namespace RefPayApp */
