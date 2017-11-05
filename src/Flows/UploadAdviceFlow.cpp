
#include "UploadAdviceFlow.h"
#include <log/liblog.h>
#include "Framework\Presentation\Controllers\AlertYesNoViewController.h"
#include "Framework\AppComponents\FinancialTransactions\UploadAdvice.h"

namespace RefPayApp {

UploadAdviceFlow::UploadAdviceFlow()  : BaseFlow() {
	params.type = common::UPLOAD_ADVICE;
	params.name = "Upload Advice";
}

UploadAdviceFlow::~UploadAdviceFlow() {
	// TODO Auto-generated destructor stub
}

FlowReturn UploadAdviceFlow::execute() {

	vfiafc::TransactionParams params;
	vfiafc::UploadAdvice ua(params);

	int nCount = 0;
	if(!ua.GetAdviceCount(nCount) || !nCount) {
		showError("No Pending Advices");
		return FLOW_RET_FAIL;
	}

	if(!ConfirmTxn(nCount)) {
		return FLOW_RET_CANCEL;
	}

	showProgress();

	int err = 0;
	if(!ua.execute(err))
	{
		showError("Communication Error");
		return FLOW_RET_FAIL;
	}

	showSuccessMessage();

	return FLOW_RET_OK;
}

bool UploadAdviceFlow::ConfirmTxn(int nCount) {

	generic::AlertYesNoViewController vc;
	vc.setTitle("Upload Advice");
	vc.setHeader("Upload Now ?");

	std::stringstream msg;
	msg << "Total Advices: " << nCount;
	vc.setMessage(msg.str());
	vc.execute();

	if(vc.getReturnType() == VC_EVT_RET_YES)
	{
		return true;
	}
	return false;
}

} /* namespace RefPayApp */
