
#include "SettlementFlow.h"
#include "Framework\Presentation\Controllers\AlertYesNoViewController.h"
#include "Framework\Presentation\Controllers\GridYesNoViewController.h"

#include "Framework\AppComponents\Config\keys.h"//--HSHM--071117--
#include <log/liblog.h>


namespace RefPayApp {

SettlementFlow::SettlementFlow()  : BaseFlow() {
	params.type = common::MANUAL_SETTLEMENT;
	params.name = "Settlement";
}

SettlementFlow::~SettlementFlow() {
	// TODO Auto-generated destructor stub
}

FlowReturn SettlementFlow::execute() {

	vfiafc::TransactionParams params;
	vfiafc::Settlement s(params);

	LOGF_TRACE("Getting Confirmation");
	if(!confirmTxn(s))
		return FLOW_RET_CANCEL;

	showProgress();

	int err = 0;
	if(!s.execute(err)) {
		showError("Communication Error");
		//???
	}
	else if(err!= SUCCESS) //--HSHM--190418--
	{
		showError("Failed!");
		return FLOW_RET_FAIL;
	}

	//--HSHM--190418-- her we need to reset the batch open time
	if (false==mConfigProvider->set(config::CONFIG_ACQUIRER_BATCH_OPEN_TIME, "00000000000000"))
	{
		LOGF_TRACE("Failed to set  Batch open time: %s","00000000000000");
	}
	showSuccessMessage();

	return FLOW_RET_OK;
}

bool SettlementFlow::confirmTxn(vfiafc::Transaction &txn)
{

	common::Amount purchases, refunds, terminalTotals;
	txn.GetTotals(purchases, refunds, terminalTotals);

	return true;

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

} /* namespace RefPayApp */
