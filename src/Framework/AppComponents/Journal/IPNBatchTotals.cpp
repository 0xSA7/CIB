/*
 * IPNBatchTotals.cpp
 *
 *  Created on: Sep 3, 2024
 *      Author: MKK
 */

#ifndef UX_BUILD

#include "IPNBatchTotals.h"

namespace journal {

IPNBatchTotals::IPNBatchTotals() {
    Reset();
}

IPNBatchTotals::~IPNBatchTotals() {

}
int IPNBatchTotals::GetSaleCount(){
return saleCount;
}
int IPNBatchTotals::GetRefundCount(){
return refundCount;
}

common::Amount IPNBatchTotals::GetSaleAmount(){
    return saleAmount;
}
common::Amount IPNBatchTotals::GetRefundAmount(){
    return refundAmount;
}
common::Amount IPNBatchTotals::GetTerminalTotals(){
    return terminalTotals;
}

void IPNBatchTotals::Reset(){
	saleCount = 0;
	refundCount = 0;
	terminalTotals=0;
}

void IPNBatchTotals::SetSaleCount(int saleCount)
{
	this->saleCount = saleCount;
}
void IPNBatchTotals::SetRefundCount(int refundCount){
	this->refundCount = refundCount;
}


void IPNBatchTotals::SetSaleAmount(common::Amount saleAmount){
    this->saleAmount = saleAmount;
}
void IPNBatchTotals::SetRefundAmount(common::Amount refundAmount){
	  this->refundAmount = refundAmount;
}
void IPNBatchTotals::SetTerminalTotals(common::Amount terminalTotals){
    this->terminalTotals = terminalTotals;
}
} /* namespace journal */
#endif
