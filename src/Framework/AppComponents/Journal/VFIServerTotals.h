/*
 * VFIServerTotals.h
 *
 *  Created on: 02-Aug-2014
 *      Author: vinnoth_k1
 */

#ifndef VFISERVERTOTALS_H_
#define VFISERVERTOTALS_H_

#include <string>
#include "Framework\Core\Shared\Amount.h"

namespace journal
{
    class VFIServerTotals
    {
        public:
        VFIServerTotals();
        VFIServerTotals(const std::string serverId);
        ~VFIServerTotals();

        bool  operator == (const VFIServerTotals &obj);

        std::string GetServerId();

        int GetSaleCount();
        int GetTipCount();
        int GetTotalCount();

        common::Amount GetSaleAmount();
        common::Amount GetTipAmount();
        common::Amount GetTotalAmount();

        void Reset();

        void SetServerId(std::string serverId);

        void SetSaleCount(int saleCount);
        void SetTipCount(int tipCount);
        void SetTotalCount(int totalCount);

        void SetSaleAmount(common::Amount saleAmount);
        void SetTipAmount(common::Amount tipAmount);
        void SetTotalAmount(common::Amount totalAmount);

        private:

        std::string serverId;

        int saleCount;
        int tipCount;
        int totalCount;

        common::Amount saleAmount;
        common::Amount tipAmount;
        common::Amount totalAmount;
    };
}

#endif /* VFISERVERTOTALS_H_ */
