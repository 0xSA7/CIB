
/*

 * MPGSInstallmentFlow.h
 *
 *  Created on: Feb 10, 2015
 *      Author: Alex Paniutin
 */

#ifndef MPGSINSTALLMENTFLOW_H
#define MPGSINSTALLMENTFLOW_H

#include "BaseFlow.h"
#include "Framework\AppComponents\FinancialTransactions\MPGSInstallment.h"
#include "InstallmentPlanes.h"
#include "sysinfo/vfisyspm.h"
namespace RefPayApp {

/*
 *
 */



class MPGSInstallmentFlow : public BaseFlow {
public:
	MPGSInstallmentFlow();
    virtual ~MPGSInstallmentFlow();

    virtual FlowReturn execute();

private:
    void doCommit();//--HSHM--200518--

	bool GetBaseAmount();
	bool GetInstallmentPlan();
	bool PrepareFlowExecution();//--HSHM--071117--
	bool PrepareCardFlowExecution();
	bool checkEGPBIN(int cardEntryMode);
	vfiafc::MPGSInstallment* m_ptr_mpgsinstallment;//--HSHM--200518--
	bool mTransaction_result;//--HSHM--200518--
	bool mCardResult;//--HSHM--200518--
	bool mVendingResult;//--HSHM--200518--
};

} /* namespace RefPayApp */
#endif /* MPGSInstallmentFlow_H_ */
