/*
 * UPGInquiryFlow.h
 *
 *  Created on: Sep 14, 2019
 *      Author: Lenovo
 */

#ifndef SRC_FLOWS_UPGINQUIRYFLOW_H_
#define SRC_FLOWS_UPGINQUIRYFLOW_H_

#include "BaseFlow.h"

namespace RefPayApp {

class UPGInquiryFlow: public BaseFlow {
public:
	UPGInquiryFlow(bool IslastTrx=false);
	virtual ~UPGInquiryFlow();
	virtual FlowReturn execute();
private:
	bool _IslastTrx;
	bool PrepareFlowExecution();
	bool processSystemRefNo(std::string &strCode);
};

} /* namespace RefPayApp */

#endif /* SRC_FLOWS_UPGINQUIRYFLOW_H_ */
