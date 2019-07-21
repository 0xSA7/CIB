/*
 * VFIIssuerTotals.h
 *
 *  Created on: 02-Aug-2014
 *      Author: vinnoth_k1
 */

#ifndef VFIISSUERTOTALS_H_
#define VFIISSUERTOTALS_H_

#include <string>
#include "Framework\Core\Shared\Amount.h"

namespace journal
{
    class VFIIssuerTotals
    {
        public:
        VFIIssuerTotals();
        VFIIssuerTotals(const std::string issuerLabel);
        ~VFIIssuerTotals();

        bool  operator == (const VFIIssuerTotals &obj);

        std::string GetIssuerLabel();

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

        void Reset();

        void SetIssuerLabel(std::string issuerLabel);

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

        private:

        std::string issuerLabel;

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

		void Copy(const VFIIssuerTotals &src)
		{
			issuerLabel = src.issuerLabel;
			saleCount = src.saleCount;
			tipCount = src.tipCount;
			refundCount = src.refundCount;
			cashBackCount = src.cashBackCount;
			surchargeCount = src.surchargeCount;
			voidSaleCount = src.voidSaleCount;
			voidRefundCount = src.voidRefundCount;
			saleAmount = src.saleAmount;
			tipAmount = src.tipAmount;
			refundAmount = src.refundAmount;
			cashBackAmount = src.cashBackAmount;
			surchargeAmount = src.surchargeAmount;
			voidSaleAmount = src.voidSaleAmount;
			voidRefundAmount = src.voidRefundAmount;
		}
    };
}

#endif /* VFIISSUERTOTALS_H_ */
