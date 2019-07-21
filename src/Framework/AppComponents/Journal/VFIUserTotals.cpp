/*
 * VFIUserTotals.cpp
 *
 *  Created on: 02-Aug-2014
 *      Author: vinnoth_k1
 */

#include "VFIUserTotals.h"

using namespace journal;

VFIUserTotals::VFIUserTotals()
{
    Reset();
}

VFIUserTotals::~VFIUserTotals()
{

}

void VFIUserTotals::Reset()
{
    userId = 0;
    saleCount = 0;
    refundCount = 0;
    totalCount = 0;
}

VFIUserTotals::VFIUserTotals(short userId)
{
    this->userId = userId;
}

bool VFIUserTotals::operator==(const VFIUserTotals &obj)
{
    if(this->userId == obj.userId)
        return true;

    return false;
}

void VFIUserTotals::SetUserId(short userId)
{
    this->userId = userId;
}

void VFIUserTotals::SetSaleCount(int saleCount)
{
    this->saleCount = saleCount;
}

void VFIUserTotals::SetRefundCount(int refundCount)
{
    this->refundCount = refundCount;
}

void VFIUserTotals::SetTotalCount(int totalCount)
{
    this->totalCount = totalCount;
}

void VFIUserTotals::SetSaleAmount(common::Amount saleAmount)
{
    this->saleAmount = saleAmount;
}

void VFIUserTotals::SetRefundAmount(common::Amount refundAmount)
{
    this->refundAmount = refundAmount;
}

void VFIUserTotals::SetTotalAmount(common::Amount totalAmount)
{
    this->totalAmount = totalAmount;
}

int VFIUserTotals::GetUserId()
{
    return userId;
}

int VFIUserTotals::GetSaleCount()
{
    return saleCount;
}

int VFIUserTotals::GetRefundCount()
{
    return refundCount;
}

int VFIUserTotals::GetTotalCount()
{
    return totalCount;
}

common::Amount VFIUserTotals::GetSaleAmount()
{
    return saleAmount;
}

common::Amount VFIUserTotals::GetRefundAmount()
{
    return refundAmount;
}

common::Amount VFIUserTotals::GetTotalAmount()
{
    return totalAmount;
}
