/*
 * Request2Pay.h
 *
 *  Created on: Sep 8, 2019
 *      Author: Lenovo
 */

#ifndef SRC_FRAMEWORK_APPCOMPONENTS_UPGTRANSACTIONS_REQUEST2PAY_H_
#define SRC_FRAMEWORK_APPCOMPONENTS_UPGTRANSACTIONS_REQUEST2PAY_H_

#include "UPGTransaction.h"

namespace vfiafc {

class Request2Pay: public UPGTransaction {
public:
	Request2Pay(transaction::GenericDataContainer * dataContainer);
	virtual ~Request2Pay();
	virtual bool execute(int& extendedError);
};

} /* namespace RefPayApp */

#endif /* SRC_FRAMEWORK_APPCOMPONENTS_UPGTRANSACTIONS_REQUEST2PAY_H_ */
