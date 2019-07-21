/*
 * VFIServerTotals.cpp
 *
 *  Created on: 02-Aug-2014
 *      Author: vinnoth_k1
 */

#include "VFIServerTotals.h"

using namespace journal;

VFIServerTotals::VFIServerTotals()
{
    Reset();
}

VFIServerTotals::VFIServerTotals(const std::string serverId)
{
    this->serverId = serverId;
}

VFIServerTotals::~VFIServerTotals()
{

}

void VFIServerTotals::Reset()
{
    serverId = "";

    saleCount = 0;
    tipCount = 0;
    totalCount = 0;
}

bool VFIServerTotals::operator==(const VFIServerTotals &obj)
{
    if(this->serverId == obj.serverId)
        return true;

    return false;
}

void VFIServerTotals::SetServerId(std::string serverId)
{
    this->serverId = serverId;
}

void VFIServerTotals::SetSaleCount(int saleCount)
{
    this->saleCount = saleCount;
}

void VFIServerTotals::SetTipCount(int tipCount)
{
    this->tipCount = tipCount;
}

void VFIServerTotals::SetTotalCount(int totalCount)
{
    this->totalCount = totalCount;
}

void VFIServerTotals::SetSaleAmount(common::Amount saleAmount)
{
    this->saleAmount = saleAmount;
}

void VFIServerTotals::SetTipAmount(common::Amount tipAmount)
{
    this->tipAmount = tipAmount;
}

void VFIServerTotals::SetTotalAmount(common::Amount totalAmount)
{
    this->totalAmount = totalAmount;
}

std::string VFIServerTotals::GetServerId()
{
    return serverId;
}

int VFIServerTotals::GetSaleCount()
{
    return saleCount;
}

int VFIServerTotals::GetTipCount()
{
    return tipCount;
}

int VFIServerTotals::GetTotalCount()
{
    return totalCount;
}

common::Amount VFIServerTotals::GetSaleAmount()
{
    return saleAmount;
}

common::Amount VFIServerTotals::GetTipAmount()
{
    return tipAmount;
}

common::Amount VFIServerTotals::GetTotalAmount()
{
    return totalAmount;
}
