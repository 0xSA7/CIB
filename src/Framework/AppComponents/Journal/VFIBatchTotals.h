/*
 * VFIBatchTotals.h
 *
 *  Created on: 02-Aug-2014
 *      Author: vinnoth_k1
 */

#ifndef VFIBATCHTOTALS_H_
#define VFIBATCHTOTALS_H_
#include "Framework\Core\Shared\Amount.h"

namespace journal
{
    class VFIBatchTotals
    {
        public:
        VFIBatchTotals();
        ~VFIBatchTotals();

        int GetSaleCount();
        int GetTipCount();
        int GetRefundCount();
        int GetCashBackCount();
        int GetSurchargeCount();
        int GetVoidSaleCount();
        int GetVoidRefundCount();

        common::Amount GetSaleAmount();
        common::Amount GetTipAmount();
        common::Amount GetRefundAmount();
        common::Amount GetCashBackAmount();
        common::Amount GetSurchargeAmount();
        common::Amount GetVoidSaleAmount();
        common::Amount GetVoidRefundAmount();
        common::Amount GetTerminalTotals();

        void Reset();

        void SetSaleCount(int saleCount);
        void SetTipCount(int tipCount);
        void SetRefundCount(int refundCount);
        void SetCashBackCount(int cashBackCount);
        void SetSurchargeCount(int surchargeCount);
        void SetVoidSaleCount(int voidCount);
        void SetVoidRefundCount(int voidCount);

        void SetSaleAmount(common::Amount saleAmount);
        void SetTipAmount(common::Amount tipAmount);
        void SetRefundAmount(common::Amount refundAmount);
        void SetCashBackAmount(common::Amount cashBackAmount);
        void SetSurchargeAmount(common::Amount surchargeAmount);
        void SetVoidSaleAmount(common::Amount voidSaleAmount);
        void SetVoidRefundAmount(common::Amount voidRefundAmount);
        void SetTerminalTotals(common::Amount terminalTotals);

        private:

        int saleCount;
        int tipCount;
        int refundCount;
        int cashBackCount;
        int surchargeCount;
        int voidSaleCount;
        int voidRefundCount;

        common::Amount saleAmount;
        common::Amount tipAmount;
        common::Amount refundAmount;
        common::Amount cashBackAmount;
        common::Amount surchargeAmount;
        common::Amount voidSaleAmount;
        common::Amount voidRefundAmount;
        common::Amount terminalTotals;
    };
}

#endif /* VFIBATCHTOTALS_H_ */
