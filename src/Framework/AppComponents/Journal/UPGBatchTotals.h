/*
 * UPGBatchTotals.h
 *
 *  Created on: Sep 18, 2019
 *      Author: Lenovo
 */

#ifndef SRC_FRAMEWORK_APPCOMPONENTS_JOURNAL_UPGBATCHTOTALS_H_
#define SRC_FRAMEWORK_APPCOMPONENTS_JOURNAL_UPGBATCHTOTALS_H_
#include "Framework\Core\Shared\Amount.h"
namespace journal {

class UPGBatchTotals {
public:
	UPGBatchTotals();
	virtual ~UPGBatchTotals();

	int GetSaleCount();
	int GetRefundCount();

	common::Amount GetSaleAmount();
	common::Amount GetRefundAmount();
	common::Amount GetTerminalTotals();

    std::string GetTotalsLabel(){ return mLabel;};

	void Reset();

	void SetSaleCount(int saleCount);
	void SetRefundCount(int refundCount);


	void SetSaleAmount(common::Amount saleAmount);
	void SetRefundAmount(common::Amount refundAmount);
	void SetTerminalTotals(common::Amount terminalTotals);
    void SetTotalsLabel(std::string aLabel){ mLabel=aLabel;};
	private:

	int saleCount;
	int refundCount;

	common::Amount saleAmount;
	common::Amount refundAmount;
	common::Amount terminalTotals;
	std::string mLabel;
};

} /* namespace journal */

#endif /* SRC_FRAMEWORK_APPCOMPONENTS_JOURNAL_UPGBATCHTOTALS_H_ */
