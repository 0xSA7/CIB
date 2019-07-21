/*
 * VFIHostTotals.h
 *
 *  Created on: 02-Aug-2014
 *      Author: vinnoth_k1
 */

#ifndef VFIHOSTTOTALS_H_
#define VFIHOSTTOTALS_H_
#include "Framework\Core\Shared\Amount.h"

namespace journal
{

class VFIHostTotals
{
    public:
        VFIHostTotals();
        ~VFIHostTotals();

        int GetCreditCount();
        int GetCreditReversalCount();
        int GetDebitCount();
        int GetDebitReversalCount();

        common::Amount GetCreditAmount();
        common::Amount GetCreditReversalAmount();
        common::Amount GetDebitAmount();
        common::Amount GetDebitReversalAmount();
        common::Amount GetNetAmount();
        common::Amount GetCreditFeeAmount();
        common::Amount GetDebitFeeAmount();

        void Reset();

        void SetCreditCount(int creditCount);
        void SetCreditReversalCount(int creditReversalCount);
        void SetDebitCount(int debitCount);
        void SetDebitReversalCount(int debitReversalCount);

        void SetCreditAmount(common::Amount creditAmount);
        void SetCreditReversalAmount(common::Amount creditReversalAmount);
        void SetDebitAmount(common::Amount debitAmount);
        void SetDebitReversalAmount(common::Amount debitReversalAmount);
        void SetNetAmount(common::Amount netAmount);
        void SetCreditFeeAmount(common::Amount creditFeeAmount);
        void SetDebitFeeAmount(common::Amount debitFeeAmount);

    private:
        int creditCount;
        int creditReversalCount;
        int debitCount;
        int debitReversalCount;

        common::Amount creditAmount;
        common::Amount creditReversalAmount;
        common::Amount debitAmount;
        common::Amount debitReversalAmount;
        common::Amount netAmount;
        common::Amount creditFeeAmount;
        common::Amount debitFeeAmount;
};

}

#endif /* VFIHOSTTOTALS_H_ */
