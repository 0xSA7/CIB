
/*

 * PurchaseFlow.h
 *
 *  Created on: Feb 10, 2015
 *      Author: Alex Paniutin
 */

#ifndef REFUNDFLOW_H
#define REFUNDFLOW_H

#include "BaseFlow.h"
#include "Framework\AppComponents\FinancialTransactions\Refund.h"

namespace RefPayApp
{

	/*
	 *
	 */
	class RefundFlow : public BaseFlow
	{
	public:
		RefundFlow();
		virtual ~RefundFlow();

		virtual FlowReturn execute();

	private:
		void doCommit(); //--HSHM--200518--

		bool GetBaseAmount();
		bool processOffline(vfiafc::Refund &txn);
		bool processOnline();		 // abdelazim--140725
		bool PrepareFlowExecution(); //--HSHM--071117--
		bool PrepareCardFlowExecution();
		bool checkEGPBIN(int cardEntryMode);
		bool GetInstallmentPlan();
		vfiafc::Refund *m_ptr_refund; //--HSHM--200518--
		bool mTransaction_result;	  //--HSHM--200518--
		bool mCardResult;			  //--HSHM--200518--
		bool mVendingResult;		  //--HSHM--200518--
		bool m_bOffline;
	};

} /* namespace RefPayApp */
#endif /* PURCHASEFLOW_H_ */
