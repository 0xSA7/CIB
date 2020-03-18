/*
 * CheckPayment.h
 *
 *  Created on: Sep 14, 2019
 *      Author: Lenovo
 */

#ifndef SRC_FRAMEWORK_APPCOMPONENTS_UPGTRANSACTIONS_CHECKPAYMENT_H_
#define SRC_FRAMEWORK_APPCOMPONENTS_UPGTRANSACTIONS_CHECKPAYMENT_H_
#include "UPGTransaction.h"
namespace vfiafc {

class CheckPayment : public UPGTransaction{
public:
	CheckPayment(transaction::GenericDataContainer * dataContainer);
	virtual ~CheckPayment();
	virtual bool execute(int& extendedError);
	void PrintCopy();
	void PrintCCopy();
	void commit();
};

} /* namespace vfiafc */

#endif /* SRC_FRAMEWORK_APPCOMPONENTS_UPGTRANSACTIONS_CHECKPAYMENT_H_ */
