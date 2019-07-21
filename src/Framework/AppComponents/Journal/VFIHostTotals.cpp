/*
 * VFIHostTotals.cpp
 *
 *  Created on: 02-Aug-2014
 *      Author: vinnoth_k1
 */
#include "VFIHostTotals.h"

using namespace journal;

VFIHostTotals::VFIHostTotals()
{
    Reset();
}

VFIHostTotals::~VFIHostTotals()
{

}

void VFIHostTotals::Reset()
{
    creditCount = 0;
    creditReversalCount = 0;
    debitCount = 0;
    debitReversalCount = 0;
}

void VFIHostTotals::SetCreditCount(int creditCount)
{
    this->creditCount = creditCount;
}

void VFIHostTotals::SetCreditReversalCount(int creditReversalCount)
{
    this->creditReversalCount = creditReversalCount;
}

void VFIHostTotals::SetDebitCount(int debitCount)
{
    this->debitCount = debitCount;
}

void VFIHostTotals::SetDebitReversalCount(int debitReversalCount)
{
    this->debitReversalCount = debitReversalCount;
}

void VFIHostTotals::SetCreditAmount(common::Amount creditAmount)
{
    this->creditAmount = creditAmount;
}

void VFIHostTotals::SetCreditReversalAmount(common::Amount creditReversalAmount)
{
    this->creditReversalAmount = creditReversalAmount;
}

void VFIHostTotals::SetDebitAmount(common::Amount debitAmount)
{
    this->debitAmount = debitAmount;
}

void VFIHostTotals::SetDebitReversalAmount(common::Amount debitReversalAmount)
{
    this->debitReversalAmount = debitReversalAmount;
}

void VFIHostTotals::SetNetAmount(common::Amount netAmount)
{
    this->netAmount = netAmount;
}

void VFIHostTotals::SetCreditFeeAmount(common::Amount creditFeeAmount)
{
    this->creditFeeAmount = creditFeeAmount;
}

void VFIHostTotals::SetDebitFeeAmount(common::Amount debitFeeAmount)
{
    this->debitFeeAmount = debitFeeAmount;
}

int VFIHostTotals::GetCreditCount()
{
    return creditCount;
}

int VFIHostTotals::GetCreditReversalCount()
{
    return creditReversalCount;
}

int VFIHostTotals::GetDebitCount()
{
    return debitCount;
}

int VFIHostTotals::GetDebitReversalCount()
{
    return debitReversalCount;
}

common::Amount VFIHostTotals::GetCreditAmount()
{
    return creditAmount;
}

common::Amount VFIHostTotals::GetCreditReversalAmount()
{
    return creditReversalAmount;
}

common::Amount VFIHostTotals::GetDebitAmount()
{
    return debitAmount;
}

common::Amount VFIHostTotals::GetDebitReversalAmount()
{
    return debitReversalAmount;
}

common::Amount VFIHostTotals::GetNetAmount()
{
    return netAmount;
}

common::Amount VFIHostTotals::GetCreditFeeAmount()
{
    return creditFeeAmount;
}

common::Amount VFIHostTotals::GetDebitFeeAmount()
{
    return debitFeeAmount;
}
