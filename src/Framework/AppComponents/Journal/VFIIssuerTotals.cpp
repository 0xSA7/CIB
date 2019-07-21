/*
 * VFIIssuerTotals.cpp
 *
 *  Created on: 02-Aug-2014
 *      Author: vinnoth_k1
 */

#include "VFIIssuerTotals.h"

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

    saleCount = 0;
    tipCount = 0;
    refundCount = 0;
    cashBackCount = 0;
    surchargeCount = 0;
    voidSaleCount = 0;
    voidRefundCount = 0;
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

void VFIIssuerTotals::SetSaleCount(int saleCount)
{
    this->saleCount = saleCount;
}

void VFIIssuerTotals::SetTipCount(int tipCount)
{
    this->tipCount = tipCount;
}

void VFIIssuerTotals::SetRefundCount(int refundCount)
{
    this->refundCount = refundCount;
}

void VFIIssuerTotals::SetCashBackCount(int cashBackCount)
{
    this->cashBackCount = cashBackCount;
}

void VFIIssuerTotals::SetSurchargeCount(int surchargeCount)
{
    this->surchargeCount = surchargeCount;
}

void VFIIssuerTotals::SetVoidSaleCount(int voidSaleCount)
{
    this->voidSaleCount = voidSaleCount;
}

void VFIIssuerTotals::SetVoidRefundCount(int voidRefundCount)
{
    this->voidRefundCount = voidRefundCount;
}

void VFIIssuerTotals::SetSaleAmount(common::Amount saleAmount)
{
    this->saleAmount = saleAmount;
}

void VFIIssuerTotals::SetTipAmount(common::Amount tipAmount)
{
    this->tipAmount = tipAmount;
}

void VFIIssuerTotals::SetRefundAmount(common::Amount refundAmount)
{
    this->refundAmount = refundAmount;
}

void VFIIssuerTotals::SetCashBackAmount(common::Amount cashBackAmount)
{
    this->cashBackAmount = cashBackAmount;
}

void VFIIssuerTotals::SetSurchargeAmount(common::Amount surchargeAmount)
{
    this->surchargeAmount = surchargeAmount;
}

void VFIIssuerTotals::SetVoidSaleAmount(common::Amount voidSaleAmount)
{
    this->voidSaleAmount = voidSaleAmount;
}

void VFIIssuerTotals::SetVoidRefundAmount(common::Amount voidRefundAmount)
{
    this->voidRefundAmount = voidRefundAmount;
}

std::string VFIIssuerTotals::GetIssuerLabel()
{
    return issuerLabel;
}

int VFIIssuerTotals::GetSaleCount()
{
    return saleCount;
}

int VFIIssuerTotals::GetTipCount()
{
    return  tipCount;
}

int VFIIssuerTotals::GetRefundCount()
{
    return refundCount;
}

int VFIIssuerTotals::GetCashBackCount()
{
    return cashBackCount;
}

int VFIIssuerTotals::GetSurchargeCount()
{
    return surchargeCount;
}

int VFIIssuerTotals::GetVoidSaleCount()
{
    return voidSaleCount;
}

int VFIIssuerTotals::GetVoidRefundCount()
{
    return voidRefundCount;
}

common::Amount VFIIssuerTotals::GetSaleAmount()
{
    return saleAmount;
}

common::Amount VFIIssuerTotals::GetTipAmount()
{
    return tipAmount;
}

common::Amount VFIIssuerTotals::GetRefundAmount()
{
    return refundAmount;
}

common::Amount VFIIssuerTotals::GetCashBackAmount()
{
    return cashBackAmount;
}

common::Amount VFIIssuerTotals::GetSurchargeAmount()
{
    return surchargeAmount;
}

common::Amount VFIIssuerTotals::GetVoidSaleAmount()
{
    return voidSaleAmount;
}

common::Amount VFIIssuerTotals::GetVoidRefundAmount()
{
    return voidRefundAmount;
}
