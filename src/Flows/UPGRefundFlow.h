/*
 * UPGRefundFlow.h
 *
 *  Created on: Sep 15, 2019
 *      Author: Lenovo
 */

#ifndef SRC_FLOWS_UPGREFUNDFLOW_H_
#define SRC_FLOWS_UPGREFUNDFLOW_H_

#include "BaseFlow.h"

namespace RefPayApp {

class UPGRefundFlow: public BaseFlow {
public:
	UPGRefundFlow();
	virtual ~UPGRefundFlow();
	virtual FlowReturn execute();
private:
	bool PrepareFlowExecution();
	bool processSystemRefNo(std::string &strCode);
};

} /* namespace RefPayApp */

#endif /* SRC_FLOWS_UPGREFUNDFLOW_H_ */
