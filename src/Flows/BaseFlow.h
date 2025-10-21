
#ifndef _BASEFLOW_H_
#define _BASEFLOW_H_

#include "Framework\AppComponents\Config\IConfigProvider.h"//--HSHM--071117--
#include "Framework\AppComponents\AppComponents.h"//HSHM--071117--
#include "Framework\Presentation\Controllers\StatusVC.h"
#include "Framework\AppComponents\FinancialTransactions\Transaction.h"
#include "sysinfo/vfisyspm.h"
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
		BaseFlow() {mConfigProvider = AppComponents::getInstance()->getConfig();/*//--HSHM--071117--*/
		vfisyspm::vfisyspmError returnCode = vfisyspm::SYS_PM_ERR_OK;
		returnCode = vfisyspm::sys_CriticalSectionEnter(vfisyspm::PM_CRIT_SUPRESS_STANDBY);
		if(vfisyspm::SYS_PM_ERR_OK==returnCode)
		{
		   LOGF_TRACE("BaseFlow() : Critical Section starts");
		}
		else{
			LOGF_TRACE("BaseFlow() : Critical Section start failed:%d",returnCode);
		}

		}
		virtual ~BaseFlow() {
			vfisyspm::vfisyspmError returnCode = vfisyspm::SYS_PM_ERR_OK;
			returnCode = vfisyspm::sys_CriticalSectionExit();
			if(vfisyspm::SYS_PM_ERR_OK==returnCode)
			{
			   LOGF_TRACE("Critical Section ended");
			}
			else
			{
				LOGF_TRACE("Critical Section end failed:%d",returnCode);
			}
		}

		virtual FlowReturn execute() { return FLOW_RET_OK; }

		virtual void setBaseAmount(unsigned long long amt);
		void setECRRefNum(std::string refNum);
		bool GetBaseAmount();
		int asmCahsierResponse(int trxType, char* a_buff, int size);
		int asmCahsierResponse_Americana(int trxType, char* a_buff, int size);

	protected:

        void showProgress(const std::string &header = std::string("Please Wait"), const std::string &message = std::string("Processing Now"));
        void showError(const std::string &error,int timeout=5);
        void showSuccessMessage(const std::string &message = "");
		bool confirmContinueOffline();
		bool processAuthCode(std::string &strCode);
		bool processRRN(std::string &rrn);
		bool processSignature(vfiafc::Transaction *txn);
		bool CheckTMSStatus();
		bool CheckSIMandBATBar();
		bool CheckBATBar();
		bool isConsecutive(std::string pan);
		bool isRussianBinMasterCard(std::string pan);//--Mirna--160322-- reject Russian cards in case of offline trx
		vfiafc::TransactionParams params;
	    transaction::GenericDataContainer m_FlowContainer;//--HSHM--07117-- need to use container to share data with card object and the transaction object
	    config::IConfigProvider* mConfigProvider;//--HSHM--07117-- needed to validate the flow availability
	private:

	};

} // namespace RefPayApp

#endif /* _BASEFLOW_H_ */
