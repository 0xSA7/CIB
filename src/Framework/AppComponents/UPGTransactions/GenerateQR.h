/*
 * GenerateQR.h
 *
 *  Created on: Sep 8, 2019
 *      Author: Lenovo
 */

#ifndef SRC_FRAMEWORK_APPCOMPONENTS_UPGTRANSACTIONS_GENERATEQR_H_
#define SRC_FRAMEWORK_APPCOMPONENTS_UPGTRANSACTIONS_GENERATEQR_H_

#include "UPGTransaction.h"

namespace vfiafc {

class GenerateQR: public UPGTransaction {
public:
	GenerateQR(transaction::GenericDataContainer * dataContainer);
	virtual ~GenerateQR();
	virtual bool execute(int& extendedError);
};

} /* namespace RefPayApp */

#endif /* SRC_FRAMEWORK_APPCOMPONENTS_UPGTRANSACTIONS_GENERATEQR_H_ */
