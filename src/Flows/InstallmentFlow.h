
/*

 * InstallmentFlow.h
 *
 *  Created on: Feb 10, 2015
 *      Author: Alex Paniutin
 */

#ifndef INSTALLMENTFLOW_H
#define INSTALLMENTFLOW_H

#include "BaseFlow.h"
#include "Framework\AppComponents\FinancialTransactions\Installment.h"
#include "InstallmentPlanes.h"
#include "sysinfo/vfisyspm.h"
namespace RefPayApp {

/*
 *
 */



class InstallmentFlow : public BaseFlow {
public:
	InstallmentFlow();
    virtual ~InstallmentFlow();

    virtual FlowReturn execute();

private:
    void doCommit();//--HSHM--200518--

	bool GetBaseAmount();
	bool GetInstallmentPlan();
	bool processOffline(vfiafc::Installment &txn);
	bool PrepareFlowExecution();//--HSHM--071117--
	bool PrepareCardFlowExecution();
	bool checkEGPBIN(int cardEntryMode);
	vfiafc::Installment* m_ptr_installment;//--HSHM--200518--
	bool mTransaction_result;//--HSHM--200518--
	bool mCardResult;//--HSHM--200518--
	bool mVendingResult;//--HSHM--200518--
	bool m_bOffline;
};

} /* namespace RefPayApp */
#endif /* INSTALLMENTFLOW_H_ */
