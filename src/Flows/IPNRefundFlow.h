/*
 * IPNRefundFlow.h
 *
 *  Created on: 23 May 2024
 *      Author: MKK
 */

#ifndef SRC_FLOWS_IPNREFUNDFLOW_H_
#define SRC_FLOWS_IPNREFUNDFLOW_H_


#include "Framework\Presentation\Controllers\StatusVC.h"
#include <log/liblog.h>
#include "Framework\Presentation\Controllers\PresentCardViewController.h"
#include "Framework/Presentation/Controllers/AmountEntryViewController.h"
#include "Framework/Presentation/Controllers/TextInputViewController.h"

#include "Framework\Presentation\Controllers\QRImageController.h"
#include "Framework\AppComponents\Card\MerchantTags.h"
#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\UI\UIDefines.h"

#include "Framework\Core\Utilities\bcd_utils.h"//--HSHM--071117--
#include "Framework\Core\Utilities\string_utils.h"//--HSHM--190418--
#include "Framework\AppComponents\Acquirer\IPN_tags.h"
#include "Framework\AppComponents\Config\keys.h"//--HSHM--071117--

#include "Framework\AppComponents\Acquirer\IAcquirer.h"

#include "Framework/AppComponents/IPNTransactions/IPNTransactionReceipt.h"
#include "Framework/AppComponents/IPNTransactions/IPNTransaction.h"
#include "Flows/IPNCancellationFlow.h"
#include "BaseFlow.h"

namespace RefPayApp {

class IPNRefundFlow: public BaseFlow {
public:
	IPNRefundFlow();
	virtual ~IPNRefundFlow();
	virtual FlowReturn execute();
	virtual FlowReturn execute(common::Amount amount);
private:
	bool GetBaseAmount();
	bool PrepareFlowExecution();
	bool processOriginalMerchantRefNum();
};

} /* namespace RefPayApp */

#endif /* SRC_FLOWS_IPNREFUNDFLOW_H_ */
