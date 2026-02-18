/*
 * IPNSaleFlow.h
 *
 *  Created on: 21 May 2024
 *      Author: Mkk
 */

#ifndef SRC_FLOWS_IPNSALEFLOW_H_
#define SRC_FLOWS_IPNSALEFLOW_H_


#include "Framework/Presentation/Controllers/StatusVC.h"
#include <log/liblog.h>
#include "Framework/Presentation/Controllers/PresentCardViewController.h"
#include "Framework/Presentation/Controllers/AmountEntryViewController.h"
#include "Framework\Presentation\Controllers\QRImageController.h"
#include "Framework\AppComponents\Card\MerchantTags.h"
#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\UI\UIDefines.h"

#include "Framework\Core\Utilities\bcd_utils.h"//--HSHM--071117--
#include "Framework\Core\Utilities\string_utils.h"//--HSHM--190418--
#include "Framework\AppComponents\Acquirer\IPN_tags.h"
#include "Framework\AppComponents\Config\keys.h"//--HSHM--071117--

#include "Framework\AppComponents\Acquirer\IAcquirer.h"

#include "Framework/AppComponents/IPNTransactions/IPNTransaction.h"
#include "Flows/IPNCancellationFlow.h"

#include <iomanip>
#include "curl/curl.h"

#include "BaseFlow.h"
namespace RefPayApp {

class IPNSaleFlow: public BaseFlow {
public:
	IPNSaleFlow();
	virtual ~IPNSaleFlow();
	virtual FlowReturn execute();
	virtual FlowReturn execute(common::Amount amount);
private:
	bool GetBaseAmount();
	int createKey();
	int createQR();
	int TFC();
	int Cancel();
	int updateFlowContainer();
	void displayError(bool additionalFC);

	long txnInfo = 0L;
	int txnStatus = 0;
	int extendedError = 0;
	std::string timedOut, transactionId, payment_token, tempString;
	transaction::GenericDataContainer additional_FlowContainer;
//	config::IConfigProvider* mConfigProvider=AppComponents::getInstance()->getConfig();
	vfiafc::IPNTransaction* theTransaction;

};

} /* namespace RefPayApp */

#endif /* SRC_FLOWS_IPNSALEFLOW_H_ */
