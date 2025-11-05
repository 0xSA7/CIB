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
        void Reset();

        std::string GetIssuerLabel();
        void SetIssuerLabel(std::string issuerLabel);

// Sale
        int GetSaleCount();
        void SetSaleCount(int saleCount);
        int GetVoidSaleCount();
		void SetVoidSaleCount(int voidCount);
        common::Amount GetSaleAmount();
        void SetSaleAmount(common::Amount saleAmount);
		common::Amount GetVoidSaleAmount();
		void SetVoidSaleAmount(common::Amount voidSaleAmount);
////////////////

//Sale DCC
        int GetSaleDCCCount();
        void SetSaleDCCCount(int saleDCCCount);
        int GetVoidSaleDCCCount();
        void SetVoidSaleDCCCount(int voidCount);
        common::Amount GetSaleDCCAmount();
        void SetSaleDCCAmount(common::Amount saleDCCAmount);
		common::Amount GetVoidSaleDCCAmount();
		void SetVoidSaleDCCAmount(common::Amount voidSaleDCCAmount);
////////////////

//Refund
        int GetRefundCount();
        void SetRefundCount(int refundCount);
        int GetVoidRefundCount();
        void SetVoidRefundCount(int voidCount);
        common::Amount GetRefundAmount();
        void SetRefundAmount(common::Amount refundAmount);
		common::Amount GetVoidRefundAmount();
		void SetVoidRefundAmount(common::Amount voidRefundAmount);
////////////////

//Refund DCC
		int GetRefundDCCCount();
		void SetRefundDCCCount(int refundDCCCount);
		int GetVoidRefundDCCCount();
		void SetVoidRefundDCCCount(int voidDCCCount);
		common::Amount GetRefundDCCAmount();
		void SetRefundDCCAmount(common::Amount refundDCCAmount);
		common::Amount GetVoidRefundDCCAmount();
		void SetVoidRefundDCCAmount(common::Amount voidRefundDCCAmount);
////////////////

// Offline
        int GetOfflineCount();
        void SetOfflineCount(int offlineCount);
        int GetVoidOfflineCount();
        void SetVoidOfflineCount(int voidCount);
        common::Amount GetOfflineAmount();
        void SetOfflineAmount(common::Amount offlineAmount);
		common::Amount GetVoidOfflineAmount();
		void SetVoidOfflineAmount(common::Amount voidOfflineAmount);
////////////////

// Offline DCC
		int GetOfflineDCCCount();
		void SetOfflineDCCCount(int offlineDCCCount);
		int GetVoidOfflineDCCCount();
		void SetVoidOfflineDCCCount(int voidDCCCount);
		common::Amount GetOfflineDCCAmount();
		void SetOfflineDCCAmount(common::Amount offlineDCCAmount);
		common::Amount GetVoidOfflineDCCAmount();
		void SetVoidOfflineDCCAmount(common::Amount voidOfflineDCCAmount);
////////////////

//Installment
        int GetInstallmentCount();
        void SetInstallmentCount(int installmentCount);
		int GetVoidInstallmentCount();
		void SetVoidInstallmentCount(int voidInstallmentCount);
		common::Amount GetInstallmentAmount();
		void SetInstallmentAmount(common::Amount installmentAmount);
		common::Amount GetVoidInstallmentAmount();
		void SetVoidInstallmentAmount(common::Amount voidInstallmentAmount);
////////////////

//Installment CID
		int GetInstallmentCountCID();
		void SetInstallmentCountCID(int installmentCount);
		int GetVoidInstallmentCountCID();
		void SetVoidInstallmentCountCID(int voidInstallmentCount);
		common::Amount GetInstallmentAmountCID();
		void SetInstallmentAmountCID(common::Amount installmentAmount);
		common::Amount GetVoidInstallmentAmountCID();
		void SetVoidInstallmentAmountCID(common::Amount voidInstallmentAmount);

		int GetInstallmentRefundCountCID();
		void SetInstallmentRefundCountCID(int installmentRefundCount);
		common::Amount GetInstallmentRefundAmountCID();
		void SetInstallmentRefundAmountCID(common::Amount installmentAmount);

		common::Amount GetVoidInstallmentRefundAmountCID();
		void SetVoidInstallmentRefundAmountCID(common::Amount voidInstallmentRefundAmount);
		int GetVoidInstallmentRefundCountCID();
		void SetVoidInstallmentRefundCountCID(int voidInstallRefundmentCount);
////////////////

//Installment Fees CID
		int GetInstallmentFeesCountCID();
		void SetInstallmentFeesCountCID(int installmentFeesCount);
		int GetVoidInstallmentFeesCountCID();
		void SetVoidInstallmentFeesCountCID(int voidInstallmentFeesCount);
		common::Amount GetInstallmentFeesAmountCID();
		void SetInstallmentFeesAmountCID(common::Amount installmentFeesAmount);
		common::Amount GetVoidInstallmentFeesAmountCID();
		void SetVoidInstallmentFeesAmountCID(common::Amount voidInstallmentFeesAmount);


		common::Amount GetInstallmentRefundFeesAmountCID();
		void SetInstallmentRefundFeesAmountCID(common::Amount installmentRefundFeesAmount);
		int GetInstallmentRefundFeesCountCID();
		void SetInstallmentRefundFeesCountCID(int installmentRefundFeesCount);

		int GetVoidInstallmentRefundFeesCountCID();
		void SetVoidInstallmentRefundFeesCountCID(int voidInstallmentRefundFeesCount);
		common::Amount GetVoidInstallmentRefundFeesAmountCID();
		void SetVoidInstallmentRefundFeesAmountCID(common::Amount voidInstallmentRefundFeesAmount);

////////////////
//Tip
		int GetTipCount();
		void SetTipCount(int tipCount);
		int GetCashBackCount();
		void SetCashBackCount(int cashBackCount);
		int GetSurchargeCount();
		void SetSurchargeCount(int surchargeCount);
		int GetDiscountCount(int type);
		void SetDiscountCount(int discountCount, int type);
        common::Amount GetTipAmount();
        void SetTipAmount(common::Amount tipAmount);
        common::Amount GetCashBackAmount();
        void SetCashBackAmount(common::Amount cashBackAmount);
        common::Amount GetSurchargeAmount();
        void SetSurchargeAmount(common::Amount surchargeAmount);
		common::Amount GetDiscountAmount(int type);
		void SetDiscountAmount(common::Amount discountAmount, int type);
////////////////

        private:

        std::string issuerLabel;
//Sale
        int saleCount;
        common::Amount saleAmount;
        int voidSaleCount;
        common::Amount voidSaleAmount;
////////////////

//Sale DCC
        int saleDCCCount;
        common::Amount saleDCCAmount;
        int voidSaleDCCCount;
        common::Amount voidSaleDCCAmount;
////////////////

//Refund
        int refundCount;
        common::Amount refundAmount;
        int voidRefundCount;
        common::Amount voidRefundAmount;
////////////////

//Refund DCC
		int refundDCCCount;
		common::Amount refundDCCAmount;
		int voidRefundDCCCount;
		common::Amount voidRefundDCCAmount;
////////////////

//Offline
        int offlineCount;
        common::Amount offlineAmount;
		int voidOfflineCount;
		common::Amount voidOfflineAmount;
////////////////

//Offline DCC
		int offlineDCCCount;
		common::Amount offlineDCCAmount;
		int voidOfflineDCCCount;
		common::Amount voidOfflineDCCAmount;
////////////////
//Installment
		int installmentCount;
		common::Amount installmentAmount;
		int voidInstallmentCount;
		common::Amount voidInstallmentAmount;
////////////////

//Installment CID
		int installmentCountCID;
		common::Amount installmentAmountCID;
		int voidInstallmentCountCID;
		common::Amount voidInstallmentAmountCID;
		int installmentRefundCountCID;
		common::Amount installmentRefundAmountCID;
		int voidInstallmentRefundCountCID;
		common::Amount voidInstallmentRefundAmountCID;
////////////////


//Installment Fees CID
		int installmentFeesCountCID;
		common::Amount installmentFeesAmountCID;
		int voidInstallmentFeesCountCID;
		common::Amount voidInstallmentFeesAmountCID;
		int installmentRefundFeesCountCID;
		common::Amount installmentRefundFeesAmountCID;
		int voidInstallmentRefundFeesCountCID;
		common::Amount voidInstallmentRefundFeesAmountCID;
////////////////

//Tip
		int tipCount;
        common::Amount tipAmount;
        int cashBackCount;
        common::Amount cashBackAmount;
        int surchargeCount;
        common::Amount surchargeAmount;
		int discountCount;
        common::Amount discountAmount;
		int discountCountOffline;
        common::Amount discountAmountOffline;
////////////////

		void Copy(const VFIIssuerTotals &src)
		{
			issuerLabel = src.issuerLabel;
//Sale
////////////////
			saleCount = src.saleCount;
			saleAmount = src.saleAmount;
			voidSaleCount = src.voidSaleCount;
			voidSaleAmount = src.voidSaleAmount;
//Sale DCC
			saleDCCCount = src.saleDCCCount;
			saleDCCAmount = src.saleDCCAmount;
			voidSaleDCCCount = src.voidSaleDCCCount;
			voidSaleDCCAmount = src.voidSaleDCCAmount;
////////////////

//Refund
			refundCount = src.refundCount;
			voidRefundAmount = src.voidRefundAmount;
			voidRefundCount = src.voidRefundCount;
			voidRefundAmount = src.voidRefundAmount;

////////////////

//Refund DCC
			refundDCCCount = src.refundDCCCount;
			voidRefundDCCAmount = src.voidRefundDCCAmount;
			voidRefundDCCCount = src.voidRefundDCCCount;
			voidRefundDCCAmount = src.voidRefundDCCAmount;

////////////////

//Offline
			offlineCount = src.offlineCount;
			offlineAmount = src.offlineAmount;
			voidOfflineCount = src.voidOfflineCount;
			voidOfflineAmount = src.voidOfflineAmount;
////////////////

//Offline DCC
			offlineDCCCount = src.offlineDCCCount;
			offlineDCCAmount = src.offlineDCCAmount;
			voidOfflineDCCCount = src.voidOfflineDCCCount;
			voidOfflineDCCAmount = src.voidOfflineDCCAmount;
////////////////

//Installment
			installmentCount = src.installmentCount;
			installmentAmount = src.installmentAmount;
			voidInstallmentCount = src.voidInstallmentCount;
			voidInstallmentAmount = src.voidInstallmentAmount;
////////////////

//Tips
			tipCount = src.tipCount;
			tipAmount = src.tipAmount;
			cashBackCount = src.cashBackCount;
			cashBackAmount = src.cashBackAmount;
			surchargeCount = src.surchargeCount;
			surchargeAmount = src.surchargeAmount;
			discountCount = src.discountCount;
			discountAmount = src.discountAmount;
			discountCountOffline = src.discountCountOffline;
			discountAmountOffline = src.discountAmountOffline;
////////////////
		}
    };
}

#endif /* VFIISSUERTOTALS_H_ */
