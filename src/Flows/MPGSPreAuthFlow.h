
/*

 * MPGSPreAuthFlow.h
 *
 *  Created on: Feb 10, 2015
 *      Author: Alex Paniutin
 */

#ifndef MPGSPREAUTHFLOW_H
#define MPGSPREAUTHFLOW_H

#include "Flows/BaseFlow.h"
#include "Framework/AppComponents/FinancialTransactions/MPGSPreAuth.h"

namespace RefPayApp {

/*
 *
 */
class MPGSPreAuthFlow : public BaseFlow {
public:
	MPGSPreAuthFlow();
    virtual ~MPGSPreAuthFlow();

    virtual FlowReturn execute();

private:
    void doCommit();//--HSHM--200518--

	bool GetBaseAmount();
	bool PrepareFlowExecution();//--HSHM--071117--
	bool PrepareCardFlowExecution();
	bool checkEGPBIN(int cardEntryMode);

	vfiafc::MPGSPreAuth* m_ptr_preAuth;//--HSHM--200518--
	bool mTransaction_result;//--HSHM--200518--
	bool mCardResult;//--HSHM--200518--
	bool mVendingResult;//--HSHM--200518--

};

} /* namespace RefPayApp */
#endif /* MPGSPreAuthFlow_H */
