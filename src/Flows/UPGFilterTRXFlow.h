/*
 * UPGFilterTRXFlow.h
 *
 *  Created on: Jan 31, 2021
 *      Author: Emad
 */

#ifndef SRC_FLOWS_UPGFILTERTRXFLOW_H_
#define SRC_FLOWS_UPGFILTERTRXFLOW_H_

#include "BaseFlow.h"

namespace RefPayApp {

class UPGFilterTRXFlow: public BaseFlow {
public:
	UPGFilterTRXFlow();
	virtual ~UPGFilterTRXFlow();
	virtual FlowReturn execute();
private:
	bool PrepareFlowExecution();
};

} /* namespace RefPayApp */

#endif /* SRC_FLOWS_UPGFilterTRXFlow_H_ */
