/*
 * VFIVFIBatchTotals.cpp
 *
 *  Created on: 02-Aug-2014
 *      Author: vinnoth_k1
 */
#include "VFIBatchTotals.h"

using namespace journal;

VFIBatchTotals::VFIBatchTotals()
{
    Reset();
}

VFIBatchTotals::~VFIBatchTotals()
{

}

void VFIBatchTotals::Reset()
{
    saleCount = 0;
    tipCount = 0;
    refundCount = 0;
    cashBackCount = 0;
    surchargeCount = 0;
    voidSaleCount = 0;
    voidRefundCount = 0;
}

void VFIBatchTotals::SetSaleCount(int saleCount)
{
    this->saleCount = saleCount;
}

void VFIBatchTotals::SetTipCount(int tipCount)
{
    this->tipCount = tipCount;
}

void VFIBatchTotals::SetRefundCount(int refundCount)
{
    this->refundCount = refundCount;
}

void VFIBatchTotals::SetCashBackCount(int cashBackCount)
{
    this->cashBackCount = cashBackCount;
}

void VFIBatchTotals::SetSurchargeCount(int surchargeCount)
{
    this->surchargeCount = surchargeCount;
}

void VFIBatchTotals::SetVoidSaleCount(int voidSaleCount)
{
    this->voidSaleCount = voidSaleCount;
}

void VFIBatchTotals::SetVoidRefundCount(int voidRefundCount)
{
    this->voidRefundCount = voidRefundCount;
}

void VFIBatchTotals::SetSaleAmount(common::Amount saleAmount)
{
    this->saleAmount = saleAmount;
}

void VFIBatchTotals::SetTipAmount(common::Amount tipAmount)
{
    this->tipAmount = tipAmount;
}

void VFIBatchTotals::SetRefundAmount(common::Amount refundAmount)
{
    this->refundAmount = refundAmount;
}

void VFIBatchTotals::SetCashBackAmount(common::Amount cashBackAmount)
{
    this->cashBackAmount = cashBackAmount;
}

void VFIBatchTotals::SetSurchargeAmount(common::Amount surchargeAmount)
{
    this->surchargeAmount = surchargeAmount;
}

void VFIBatchTotals::SetVoidSaleAmount(common::Amount voidSaleAmount)
{
    this->voidSaleAmount = voidSaleAmount;
}

void VFIBatchTotals::SetVoidRefundAmount(common::Amount voidRefundAmount)
{
    this->voidRefundAmount = voidRefundAmount;
}

void VFIBatchTotals::SetTerminalTotals(common::Amount terminalTotals)
{
    this->terminalTotals = terminalTotals;
}

int VFIBatchTotals::GetSaleCount()
{
    return saleCount;
}

int VFIBatchTotals::GetTipCount()
{
    return  tipCount;
}

int VFIBatchTotals::GetRefundCount()
{
    return refundCount;
}

int VFIBatchTotals::GetCashBackCount()
{
    return cashBackCount;
}

int VFIBatchTotals::GetSurchargeCount()
{
    return surchargeCount;
}

int VFIBatchTotals::GetVoidSaleCount()
{
    return voidSaleCount;
}

int VFIBatchTotals::GetVoidRefundCount()
{
    return voidRefundCount;
}

common::Amount VFIBatchTotals::GetSaleAmount()
{
    return saleAmount;
}

common::Amount VFIBatchTotals::GetTipAmount()
{
    return tipAmount;
}

common::Amount VFIBatchTotals::GetRefundAmount()
{
    return refundAmount;
}

common::Amount VFIBatchTotals::GetCashBackAmount()
{
    return cashBackAmount;
}

common::Amount VFIBatchTotals::GetSurchargeAmount()
{
    return surchargeAmount;
}

common::Amount VFIBatchTotals::GetVoidSaleAmount()
{
    return voidSaleAmount;
}

common::Amount VFIBatchTotals::GetVoidRefundAmount()
{
    return voidRefundAmount;
}

common::Amount VFIBatchTotals::GetTerminalTotals()
{
    return terminalTotals;
}
