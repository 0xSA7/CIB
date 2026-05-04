/*
 * VFIIssuerTotals.cpp
 *
 *  Created on: 02-Aug-2014
 *      Author: vinnoth_k1
 */

#include "VFIIssuerTotals.h"
#include "Framework/Core/Shared/Common.h"

using namespace journal;

VFIIssuerTotals::VFIIssuerTotals()
{
    Reset();
}

VFIIssuerTotals::VFIIssuerTotals(const std::string issuerLabel)
{
    this->issuerLabel = issuerLabel;
}

VFIIssuerTotals::~VFIIssuerTotals()
{

}

void VFIIssuerTotals::Reset()
{
    issuerLabel = "";

//Sale
    saleCount = 0;
    voidSaleCount = 0;
///////////

//Sale DCC
    saleDCCCount = 0;
    voidSaleDCCCount = 0;
///////////

//Refund
    refundCount = 0;
    voidRefundCount = 0;
///////////

//Refund DCC
	refundDCCCount = 0;
	voidRefundDCCCount = 0;
///////////

//Offline
    offlineCount = 0;
	voidOfflineCount = 0;
///////////

//Offline DCC
	offlineDCCCount = 0;
	voidOfflineDCCCount = 0;
///////////

//Installment
	installmentCount = 0;
	voidInstallmentCount = 0;

	installmentCountCID = 0;
	voidInstallmentCountCID = 0;

	installmentRefundCountCID = 0;
	installmentRefundFeesCountCID =0;

	voidInstallmentRefundCountCID =0;
	voidInstallmentRefundFeesCountCID =0;

///////////

//Tip
    tipCount = 0;
	cashBackCount = 0;
	surchargeCount = 0;
    discountCount = 0;
    discountCountOffline = 0;
///////////

}

bool VFIIssuerTotals::operator==(const VFIIssuerTotals &obj)
{
    if(this->issuerLabel == obj.issuerLabel)
        return true;

    return false;
}

void VFIIssuerTotals::SetIssuerLabel(std::string issuerLabel)
{
    this->issuerLabel = issuerLabel;
}
std::string VFIIssuerTotals::GetIssuerLabel()
{
    return issuerLabel;
}


//Sale
void VFIIssuerTotals::SetSaleCount(int saleCount)
{
    this->saleCount = saleCount;
}
void VFIIssuerTotals::SetSaleAmount(common::Amount saleAmount)
{
    this->saleAmount = saleAmount;
}
void VFIIssuerTotals::SetVoidSaleCount(int voidSaleCount)
{
    this->voidSaleCount = voidSaleCount;
}
void VFIIssuerTotals::SetVoidSaleAmount(common::Amount voidSaleAmount)
{
    this->voidSaleAmount = voidSaleAmount;
}
common::Amount VFIIssuerTotals::GetVoidSaleAmount()
{
    return voidSaleAmount;
}
int VFIIssuerTotals::GetSaleCount()
{
    return saleCount;
}
int VFIIssuerTotals::GetVoidSaleCount()
{
    return voidSaleCount;
}
common::Amount VFIIssuerTotals::GetSaleAmount()
{
    return saleAmount;
}
///////////

//Sale DCC
void VFIIssuerTotals::SetSaleDCCCount(int saleDCCCount)
{
    this->saleDCCCount = saleDCCCount;
}
void VFIIssuerTotals::SetSaleDCCAmount(common::Amount saleDCCAmount)
{
    this->saleDCCAmount = saleDCCAmount;
}
void VFIIssuerTotals::SetVoidSaleDCCCount(int voidSaleDCCCount)
{
    this->voidSaleDCCCount = voidSaleDCCCount;
}
void VFIIssuerTotals::SetVoidSaleDCCAmount(common::Amount voidSaleDCCAmount)
{
    this->voidSaleDCCAmount = voidSaleDCCAmount;
}
common::Amount VFIIssuerTotals::GetVoidSaleDCCAmount()
{
    return voidSaleDCCAmount;
}
int VFIIssuerTotals::GetSaleDCCCount()
{
    return saleDCCCount;
}
int VFIIssuerTotals::GetVoidSaleDCCCount()
{
    return voidSaleDCCCount;
}
common::Amount VFIIssuerTotals::GetSaleDCCAmount()
{
    return saleDCCAmount;
}
///////////

//Refund
void VFIIssuerTotals::SetRefundCount(int refundCount)
{
    this->refundCount = refundCount;
}
void VFIIssuerTotals::SetRefundAmount(common::Amount refundAmount)
{
    this->refundAmount = refundAmount;
}
void VFIIssuerTotals::SetVoidRefundCount(int voidRefundCount)
{
    this->voidRefundCount = voidRefundCount;
}
void VFIIssuerTotals::SetVoidRefundAmount(common::Amount voidRefundAmount)
{
    this->voidRefundAmount = voidRefundAmount;
}
common::Amount VFIIssuerTotals::GetVoidRefundAmount()
{
    return voidRefundAmount;
}
common::Amount VFIIssuerTotals::GetRefundAmount()
{
    return refundAmount;
}
int VFIIssuerTotals::GetRefundCount()
{
    return refundCount;
}
int VFIIssuerTotals::GetVoidRefundCount()
{
    return voidRefundCount;
}
///////////

//Refund DCC
void VFIIssuerTotals::SetRefundDCCCount(int refundDCCCount)
{
    this->refundDCCCount = refundDCCCount;
}
void VFIIssuerTotals::SetRefundDCCAmount(common::Amount refundDCCAmount)
{
    this->refundDCCAmount = refundDCCAmount;
}
void VFIIssuerTotals::SetVoidRefundDCCCount(int voidRefundDCCCount)
{
    this->voidRefundDCCCount = voidRefundDCCCount;
}
void VFIIssuerTotals::SetVoidRefundDCCAmount(common::Amount voidRefundDCCAmount)
{
    this->voidRefundDCCAmount = voidRefundDCCAmount;
}
common::Amount VFIIssuerTotals::GetVoidRefundDCCAmount()
{
    return voidRefundDCCAmount;
}
common::Amount VFIIssuerTotals::GetRefundDCCAmount()
{
    return refundDCCAmount;
}
int VFIIssuerTotals::GetRefundDCCCount()
{
    return refundDCCCount;
}
int VFIIssuerTotals::GetVoidRefundDCCCount()
{
    return voidRefundDCCCount;
}
///////////

//Offline
void VFIIssuerTotals::SetOfflineCount(int offlineCount)
{
    this->offlineCount = offlineCount;
}
void VFIIssuerTotals::SetOfflineAmount(common::Amount offlineAmount)
{
    this->offlineAmount = offlineAmount;
}
void VFIIssuerTotals::SetVoidOfflineCount(int voidOfflineCount)
{
    this->voidOfflineCount = voidOfflineCount;
}
void VFIIssuerTotals::SetVoidOfflineAmount(common::Amount voidOfflineAmount)
{
    this->voidOfflineAmount = voidOfflineAmount;
}
common::Amount VFIIssuerTotals::GetOfflineAmount()
{
    return offlineAmount;
}
common::Amount VFIIssuerTotals::GetVoidOfflineAmount()
{
    return voidOfflineAmount;
}
int VFIIssuerTotals::GetOfflineCount()
{
    return offlineCount;
}
int VFIIssuerTotals::GetVoidOfflineCount()
{
    return voidOfflineCount;
}
///////////

//Offline DCC
void VFIIssuerTotals::SetOfflineDCCCount(int offlineDCCCount)
{
    this->offlineDCCCount = offlineDCCCount;
}
void VFIIssuerTotals::SetOfflineDCCAmount(common::Amount offlineDCCAmount)
{
    this->offlineDCCAmount = offlineDCCAmount;
}
void VFIIssuerTotals::SetVoidOfflineDCCCount(int voidOfflineDCCCount)
{
    this->voidOfflineDCCCount = voidOfflineDCCCount;
}
void VFIIssuerTotals::SetVoidOfflineDCCAmount(common::Amount voidOfflineDCCAmount)
{
    this->voidOfflineDCCAmount = voidOfflineDCCAmount;
}
common::Amount VFIIssuerTotals::GetOfflineDCCAmount()
{
    return offlineDCCAmount;
}
common::Amount VFIIssuerTotals::GetVoidOfflineDCCAmount()
{
    return voidOfflineDCCAmount;
}
int VFIIssuerTotals::GetOfflineDCCCount()
{
    return offlineDCCCount;
}
int VFIIssuerTotals::GetVoidOfflineDCCCount()
{
    return voidOfflineDCCCount;
}
///////////

//Installment
void VFIIssuerTotals::SetInstallmentCount(int installmentCount)
{
    this->installmentCount = installmentCount;
}
void VFIIssuerTotals::SetInstallmentAmount(common::Amount installmentAmount)
{
    this->installmentAmount = installmentAmount;
}
common::Amount VFIIssuerTotals::GetInstallmentAmount()
{
    return installmentAmount;
}
void VFIIssuerTotals::SetVoidInstallmentCount(int voidInstallmentCount)
{
    this->voidInstallmentCount = voidInstallmentCount;
}
common::Amount VFIIssuerTotals::GetVoidInstallmentAmount()
{
    return voidInstallmentAmount;
}
void VFIIssuerTotals::SetVoidInstallmentAmount(common::Amount voidInstallmentAmount)
{
    this->voidInstallmentAmount = voidInstallmentAmount;
}
int VFIIssuerTotals::GetInstallmentCount()
{
    return installmentCount;
}
int VFIIssuerTotals::GetVoidInstallmentCount()
{
    return voidInstallmentCount;
}
///////////

//InstallmentCID
void VFIIssuerTotals::SetInstallmentCountCID(int installmentCount)
{
    this->installmentCountCID = installmentCount;
}
void VFIIssuerTotals::SetInstallmentAmountCID(common::Amount installmentAmount)
{
    this->installmentAmountCID = installmentAmount;
}
common::Amount VFIIssuerTotals::GetInstallmentAmountCID()
{
    return installmentAmountCID;
}
void VFIIssuerTotals::SetVoidInstallmentCountCID(int voidInstallmentCount)
{
    this->voidInstallmentCountCID = voidInstallmentCount;
}
common::Amount VFIIssuerTotals::GetVoidInstallmentAmountCID()
{
    return voidInstallmentAmountCID;
}
void VFIIssuerTotals::SetVoidInstallmentAmountCID(common::Amount voidInstallmentAmount)
{
    this->voidInstallmentAmountCID = voidInstallmentAmount;
}
int VFIIssuerTotals::GetInstallmentCountCID()
{
    return installmentCountCID;
}
int VFIIssuerTotals::GetVoidInstallmentCountCID()
{
    return voidInstallmentCountCID;
}


int VFIIssuerTotals::GetInstallmentRefundCountCID()
{
    return installmentRefundCountCID;
}
void VFIIssuerTotals::SetInstallmentRefundCountCID(int installmentRefundCount)
{
    this->installmentRefundCountCID = installmentRefundCount;
}
common::Amount VFIIssuerTotals::GetInstallmentRefundAmountCID()
{
    return installmentRefundAmountCID;
}
void VFIIssuerTotals::SetInstallmentRefundAmountCID(common::Amount installmentRefundAmount)
{
    this->installmentRefundAmountCID = installmentRefundAmount;
}


int VFIIssuerTotals::GetVoidInstallmentRefundCountCID()
{
    return voidInstallmentRefundCountCID;
}
void VFIIssuerTotals::SetVoidInstallmentRefundCountCID(int voidInstallmentRefundCount)
{
    this->voidInstallmentRefundCountCID = voidInstallmentRefundCount;
}
common::Amount VFIIssuerTotals::GetVoidInstallmentRefundAmountCID()
{
    return voidInstallmentRefundAmountCID;
}
void VFIIssuerTotals::SetVoidInstallmentRefundAmountCID(common::Amount voidInstallmentRefundAmount)
{
    this->voidInstallmentRefundAmountCID = voidInstallmentRefundAmount;
}
///////////


//InstallmentFeesCID
void VFIIssuerTotals::SetInstallmentFeesCountCID(int installmentFeesCount)
{
    this->installmentFeesCountCID = installmentFeesCount;
}
void VFIIssuerTotals::SetInstallmentFeesAmountCID(common::Amount installmentFeesAmount)
{
    this->installmentFeesAmountCID = installmentFeesAmount;
}
common::Amount VFIIssuerTotals::GetInstallmentFeesAmountCID()
{
    return installmentFeesAmountCID;
}
void VFIIssuerTotals::SetVoidInstallmentFeesCountCID(int voidInstallmentFeesCount)
{
    this->voidInstallmentFeesCountCID = voidInstallmentFeesCount;
}
common::Amount VFIIssuerTotals::GetVoidInstallmentFeesAmountCID()
{
    return voidInstallmentFeesAmountCID;
}
void VFIIssuerTotals::SetVoidInstallmentFeesAmountCID(common::Amount voidInstallmentFeesAmount)
{
    this->voidInstallmentFeesAmountCID = voidInstallmentFeesAmount;
}
int VFIIssuerTotals::GetInstallmentFeesCountCID()
{
    return installmentFeesCountCID;
}
int VFIIssuerTotals::GetVoidInstallmentFeesCountCID()
{
    return voidInstallmentFeesCountCID;
}


void VFIIssuerTotals::SetInstallmentRefundFeesCountCID(int installmentRefundFeesCount)
{
    this->installmentRefundFeesCountCID = installmentRefundFeesCount;
}
void VFIIssuerTotals::SetInstallmentRefundFeesAmountCID(common::Amount installmentRefundFeesAmount)
{
    this->installmentRefundFeesAmountCID = installmentRefundFeesAmount;
}
common::Amount VFIIssuerTotals::GetInstallmentRefundFeesAmountCID()
{
    return installmentRefundFeesAmountCID;
}
int VFIIssuerTotals::GetInstallmentRefundFeesCountCID()
{
    return installmentRefundFeesCountCID;
}


void VFIIssuerTotals::SetVoidInstallmentRefundFeesCountCID(int voidInstallmentRefundFeesCount)
{
    this->voidInstallmentRefundFeesCountCID = voidInstallmentRefundFeesCount;
}
void VFIIssuerTotals::SetVoidInstallmentRefundFeesAmountCID(common::Amount voidInstallmentRefundFeesAmount)
{
    this->voidInstallmentRefundFeesAmountCID = voidInstallmentRefundFeesAmount;
}
common::Amount VFIIssuerTotals::GetVoidInstallmentRefundFeesAmountCID()
{
    return voidInstallmentRefundFeesAmountCID;
}
int VFIIssuerTotals::GetVoidInstallmentRefundFeesCountCID()
{
    return voidInstallmentRefundFeesCountCID;
}
///////////


//Tip
void VFIIssuerTotals::SetTipCount(int tipCount)
{
    this->tipCount = tipCount;
}
void VFIIssuerTotals::SetTipAmount(common::Amount tipAmount)
{
    this->tipAmount = tipAmount;
}
void VFIIssuerTotals::SetCashBackCount(int cashBackCount)
{
    this->cashBackCount = cashBackCount;
}
void VFIIssuerTotals::SetCashBackAmount(common::Amount cashBackAmount)
{
    this->cashBackAmount = cashBackAmount;
}
void VFIIssuerTotals::SetSurchargeCount(int surchargeCount)
{
    this->surchargeCount = surchargeCount;
}
void VFIIssuerTotals::SetSurchargeAmount(common::Amount surchargeAmount)
{
    this->surchargeAmount = surchargeAmount;
}
void VFIIssuerTotals::SetDiscountCount(int discountCount, int type)
{
    switch (type)
    {
        case common::PURCHASE:
            this->discountCount = discountCount;
            break;
        case common::PURCHASE_OFFLINE:
            this->discountCountOffline = discountCount;
            break;
    }
    
}
void VFIIssuerTotals::SetDiscountAmount(common::Amount discountAmount, int type)
{
    switch (type)
    {
        case common::PURCHASE:
            this->discountAmount = discountAmount;
            break;
        case common::PURCHASE_OFFLINE:
            this->discountAmountOffline = discountAmount;
            break;
    }
    
}
common::Amount VFIIssuerTotals::GetTipAmount()
{
    return tipAmount;
}
common::Amount VFIIssuerTotals::GetCashBackAmount()
{
    return cashBackAmount;
}
common::Amount VFIIssuerTotals::GetSurchargeAmount()
{
    return surchargeAmount;
}
common::Amount VFIIssuerTotals::GetDiscountAmount(int type)
{
    switch (type)
    {
        case common::PURCHASE:
            return discountAmount;
            break;
        case common::PURCHASE_OFFLINE:
            return discountAmountOffline;
            break;
    }
    
}
int VFIIssuerTotals::GetTipCount()
{
    return  tipCount;
}
int VFIIssuerTotals::GetCashBackCount()
{
    return cashBackCount;
}
int VFIIssuerTotals::GetSurchargeCount()
{
    return surchargeCount;
}
int VFIIssuerTotals::GetDiscountCount(int type)
{
    switch (type)
    {
        case common::PURCHASE:
            return discountCount;
            break;
        case common::PURCHASE_OFFLINE:
            return discountCountOffline;
            break;
    }
}
///////////
