/*
 * VFIUserTotals.h
 *
 *  Created on: 02-Aug-2014
 *      Author: vinnoth_k1
 */

#ifndef VFIUSERTOTALS_H_
#define VFIUSERTOTALS_H_
#include "Framework\Core\Shared\Amount.h"

namespace journal
{

class VFIUserTotals
{
    public:
        VFIUserTotals();
        ~VFIUserTotals();
        VFIUserTotals(short userId);

        int GetUserId();
        int GetSaleCount();
        int GetRefundCount();
        int GetTotalCount();

        bool  operator==(const VFIUserTotals &obj);

        common::Amount GetSaleAmount();
        common::Amount GetRefundAmount();
        common::Amount GetTotalAmount();

        void Reset();

        void SetUserId(short userId);

        void SetSaleCount(int saleCount);
        void SetRefundCount(int refundCount);
        void SetTotalCount(int totalCount);

        void SetSaleAmount(common::Amount saleAmount);
        void SetRefundAmount(common::Amount refundAmount);
        void SetTotalAmount(common::Amount totalAmount);

    private:

        short userId;

        int saleCount;
        int refundCount;
        int totalCount;

        common::Amount saleAmount;
        common::Amount refundAmount;
        common::Amount totalAmount;
};

}

#endif /* VFIUSERTOTALS_H_ */
