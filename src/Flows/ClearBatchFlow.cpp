
#include "ClearBatchFlow.h"

#include <log/liblog.h>

#include "Framework\AppComponents\FinancialTransactions\UploadAdvice.h"
#include "Framework\Presentation\Controllers\AlertYesNoViewController.h"
#include "Framework\AppComponents\Config\IConfigProvider.h"//--HSHM--071117--
#include "Framework/AppComponents/Config/keys_config.h"
namespace RefPayApp {

ClearBatchFlow::ClearBatchFlow()  : BaseFlow() {
	params.type = common::CLEAR_BATCH;
	params.name = "Clear Batch";
}

ClearBatchFlow::~ClearBatchFlow() {
	// TODO Auto-generated destructor stub
}

FlowReturn ClearBatchFlow::execute() {

	if(!confirmTxn())
		return FLOW_RET_CANCEL;

	showProgress();

	vfiafc::TransactionParams params;
	vfiafc::Transaction p(params);

	if(p.DeleteJrn() != SUCCESS) {
		showError("Delete failed");
		return FLOW_RET_FAIL;
	}

	showSuccessMessage();

	long lConfigParam = 0L ;

	config::IConfigProvider* configProvider = AppComponents::getInstance()->getConfig();
	if( configProvider){
		configProvider->set(config::CONFIG_MERCHANT_LAST_SETTLEMENT_INFO, lConfigParam);
		mConfigProvider->set(config::CONFIG_ACQUIRER_BATCH_OPEN_TIME, "00000000000000");
	}
	return FLOW_RET_OK;
}

bool ClearBatchFlow::confirmTxn()
{
	generic::AlertYesNoViewController vc;
	vc.setTitle(params.name);
	vc.setHeader("Warning");
	vc.setMessage("Are you sure you want to delete all registered transactions?");
	vc.execute();

	if(vc.getReturnType() == VC_EVT_RET_YES)
	{
		return true;
	}

	return false;
}

} /* namespace RefPayApp */
