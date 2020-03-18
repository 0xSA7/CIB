/*
 * UPGRefund.h
 *
 *  Created on: Sep 15, 2019
 *      Author: Lenovo
 */

#ifndef SRC_FRAMEWORK_APPCOMPONENTS_UPGTRANSACTIONS_UPGREFUND_H_
#define SRC_FRAMEWORK_APPCOMPONENTS_UPGTRANSACTIONS_UPGREFUND_H_

#include "UPGTransaction.h"

namespace vfiafc {

class UPGRefund: public vfiafc::UPGTransaction {
public:
	UPGRefund(transaction::GenericDataContainer * dataContainer);
	virtual ~UPGRefund();
	virtual bool execute(int& extendedError);
	void PrintCopy();
	void PrintCCopy();
	void commit();
};

} /* namespace vfiafc */

#endif /* SRC_FRAMEWORK_APPCOMPONENTS_UPGTRANSACTIONS_UPGREFUND_H_ */
