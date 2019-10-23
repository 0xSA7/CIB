/*
 * Duplicate.h
 *
 *  Created on: Sep 22, 2018
 *      Author: Hisham Zaher
 */

#ifndef SRC_FRAMEWORK_APPCOMPONENTS_FINANCIALTRANSACTIONS_DUPLICATE_H_
#define SRC_FRAMEWORK_APPCOMPONENTS_FINANCIALTRANSACTIONS_DUPLICATE_H_
#include "Transaction.h"
#include "Framework\Core\Card\Card.h"
#include "Framework\Core\Shared\Amount.h"
#include "Framework\Core\Shared\GenericDataContainer.h"
#include "emv/EMV_CT_Interface.h"
#include "../Journal/BaseJournal.h"
#include "Framework\Core\Shared\TransactionTags.h"
#include "Framework\AppComponents\Card\MerchantTags.h"
#include "Framework\Core\Card\CardTags.h"

#include "Framework\AppComponents\Acquirer\AcquirerTags.h"

namespace vfiafc {
class Duplicate  : public Transaction {
public:
	Duplicate(const TransactionParams& params);
	Duplicate(const TransactionParams& params,transaction::GenericDataContainer * dataContainer);//--HSHM--071117--
	virtual ~Duplicate();
	virtual bool execute(int& extendedError);

	int Commit(bool aTransaction_result,bool aCardResult,bool aVendingResult=true);//--HSHM--190418--//--HSHM--200518--

private:

	void initFields();
	bool PrepareTxn();
	bool m_bOnlineStarted;

	typedef struct {
			std::string aSourceTag;
			std::string aDestTag;
			int FieldType;
		}DuplicateField;

    transaction::GenericDataContainer m_ParentTxnDc;
};

} /* namespace vfiafc */

#endif /* SRC_FRAMEWORK_APPCOMPONENTS_FINANCIALTRANSACTIONS_VOID_H_ */
