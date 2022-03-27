/*
 * Void.h
 *
 *  Created on: Sep 22, 2018
 *      Author: Hisham Zaher
 */

#ifndef SRC_FRAMEWORK_APPCOMPONENTS_FINANCIALTRANSACTIONS_VOID_H_
#define SRC_FRAMEWORK_APPCOMPONENTS_FINANCIALTRANSACTIONS_VOID_H_
#include "Framework/AppComponents/Acquirer/AcquirerTags.h"
#include "Framework/AppComponents/Acquirer/AcquirerTags.h"
#include "Framework/AppComponents/Card/MerchantTags.h"
#include "Framework/AppComponents/FinancialTransactions/Transaction.h"
#include "Framework/AppComponents/Journal/BaseJournal.h"
#include "Framework/Core/Card/Card.h"
#include "Framework/Core/Card/CardTags.h"
#include "Framework/Core/Shared/Amount.h"
#include "Framework/Core/Shared/GenericDataContainer.h"
#include "Framework/Core/Shared/TransactionTags.h"
#include "emv/EMV_CT_Interface.h"

namespace vfiafc {
class Void  : public Transaction {
public:
	Void(const TransactionParams& params);
	Void(const TransactionParams& params,transaction::GenericDataContainer * dataContainer);//--HSHM--071117--
	virtual ~Void();
	virtual bool execute(int& extendedError);

	int Commit(bool aTransaction_result,bool aCardResult,bool aVendingResult=true);//--HSHM--190418--//--HSHM--200518--

	bool GetTrx(int& extendedError);
	bool registerOffline();
private:

	void initFields();
	bool PrepareVoidTxn(bool isAmricana);
	bool m_bOnlineStarted;
	typedef struct {
		std::string aSourceTag;
		std::string aDestTag;
		int FieldType;
	}VoidField;


    transaction::GenericDataContainer m_ParentTxnDc;
};

} /* namespace vfiafc */

#endif /* SRC_FRAMEWORK_APPCOMPONENTS_FINANCIALTRANSACTIONS_VOID_H_ */
