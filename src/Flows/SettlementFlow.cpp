
#include "SettlementFlow.h"
#include "Framework\Presentation\Controllers\AlertYesNoViewController.h"
#include "Framework\Presentation\Controllers\GridYesNoViewController.h"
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

	if(!confirmTxn(s))
		return FLOW_RET_CANCEL;

	showProgress();

	int err = 0;
	if(!s.execute(err)) {
		showError("Communication Error");
	}

	showSuccessMessage();

	return FLOW_RET_OK;
}

bool SettlementFlow::confirmTxn(vfiafc::Transaction &txn)
{
	generic::GridYesNoViewController vc;
	vc.setTitle(params.name);
	vc.setHeader("Proceed ?");

	std::string strTotals;

	common::Amount purchases, refunds, terminalTotals;
	txn.GetTotals(purchases, refunds, terminalTotals);

	vc.addKeyValue("Purchases", purchases.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL));
	vc.addKeyValue("Refunds", refunds.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL));
	vc.addKeyValue("Total", terminalTotals.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL));

	vc.execute();

	if(vc.getReturnType() == VC_EVT_RET_YES)
	{
		return true;
	}

	return false;
}

} /* namespace RefPayApp */
