
#ifndef _BASEFLOW_H_
#define _BASEFLOW_H_

#include "Framework\Presentation\Controllers\StatusVC.h"
#include "Framework\AppComponents\FinancialTransactions\Transaction.h"

namespace RefPayApp
{
	enum FlowReturn
	{
		FLOW_RET_UNDEFINED = 0,
		FLOW_RET_OK = 1,
		FLOW_RET_CANCEL,
		FLOW_RET_FAIL,
		FLOW_RET_TIMEOUT,

		// ...

		FLOW_RET_CUSTOM,
		FLOW_RET_MAX = 1000
	};

	enum FlowType
	{
		FLOW_UNDEFINED = 0,
		FLOW_BOOT = 1,
		FLOW_LOGON,
		FLOW_PURCHASE,
		FLOW_REFUND,
		FLOW_UPLOAD_ADVICE,
		FLOW_SETTLEMENT,
		FLOW_CLEAR_BATCH,


		FLOW_CUSTOM,
		FLOW_MAX = 1000
	};

	class BaseFlow
	{
	public:
		BaseFlow() {}
		virtual ~BaseFlow() {}

		virtual FlowReturn execute() { return FLOW_RET_OK; }

		virtual void setBaseAmount(unsigned long long amt);
	protected:

        void showProgress(const std::string &header = std::string("Please Wait"), const std::string &message = std::string("Processing Now"));
        void showError(const std::string &error);
        void showSuccessMessage(const std::string &message = "");
		bool confirmContinueOffline();
		bool processAuthCode(std::string &strCode);
		bool processSignature(vfiafc::Transaction *txn);

		vfiafc::TransactionParams params;
	private:

	};

} // namespace RefPayApp

#endif /* _BASEFLOW_H_ */
