
/*

 * PreAuthFlow.h
 *
 *  Created on: Feb 10, 2015
 *      Author: Alex Paniutin
 */

#ifndef PREAUTHFLOW_H
#define PREAUTHFLOW_H

#include "Flows/BaseFlow.h"
#include "Framework/AppComponents/FinancialTransactions/PreAuth.h"

namespace RefPayApp
{

	/*
	 *
	 */
	class PreAuthFlow : public BaseFlow
	{
	public:
		PreAuthFlow();
		virtual ~PreAuthFlow();

		virtual FlowReturn execute();

	private:
		void doCommit(); //--HSHM--200518--

		bool GetBaseAmount();
		bool PrepareFlowExecution(); //--HSHM--071117--
		bool PrepareCardFlowExecution();
		bool checkEGPBIN(int cardEntryMode);

		vfiafc::PreAuth *m_ptr_preAuth; //--HSHM--200518--
		bool mTransaction_result;		//--HSHM--200518--
		bool mCardResult;				//--HSHM--200518--
		bool mVendingResult;			//--HSHM--200518--
	};

} /* namespace RefPayApp */
#endif /* PREAUTHFLOW_H */
