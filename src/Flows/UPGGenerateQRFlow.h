/*
 * UPGGenerateQRFlow.h
 *
 *  Created on: Sep 8, 2019
 *      Author: Lenovo
 */

#ifndef SRC_FLOWS_UPGGENERATEQRFLOW_H_
#define SRC_FLOWS_UPGGENERATEQRFLOW_H_

#include "BaseFlow.h"
namespace RefPayApp {

class UPG_GenerateQR_Flow: public BaseFlow {
public:
	//UPG_GenerateQR_Flow();
	UPG_GenerateQR_Flow(bool _isReq2Pay=false);
	virtual ~UPG_GenerateQR_Flow();
	virtual FlowReturn execute();
private:
	bool PrepareFlowExecution();
	bool isReq2Pay;
	bool processMobileNumber(std::string &strCode);
	//vfiafc::GenerateQR* m_ptr_GenerateQR;
};

} /* namespace RefPayApp */

#endif /* SRC_FLOWS_UPGGENERATEQRFLOW_H_ */
