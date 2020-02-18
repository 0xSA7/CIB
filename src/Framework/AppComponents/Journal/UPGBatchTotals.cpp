/*
 * UPGBatchTotals.cpp
 *
 *  Created on: Sep 18, 2019
 *      Author: Lenovo
 */

#include "UPGBatchTotals.h"

namespace journal {

UPGBatchTotals::UPGBatchTotals() {
    Reset();

}

UPGBatchTotals::~UPGBatchTotals() {

}
int UPGBatchTotals::GetSaleCount(){
return saleCount;
}
int UPGBatchTotals::GetRefundCount(){
return refundCount;
}

common::Amount UPGBatchTotals::GetSaleAmount(){
    return saleAmount;
}
common::Amount UPGBatchTotals::GetRefundAmount(){
    return refundAmount;
}
common::Amount UPGBatchTotals::GetTerminalTotals(){
    return terminalTotals;
}

void UPGBatchTotals::Reset(){
	saleCount = 0;
	refundCount = 0;
	terminalTotals=0;
}

void UPGBatchTotals::SetSaleCount(int saleCount)
{
	this->saleCount = saleCount;
}
void UPGBatchTotals::SetRefundCount(int refundCount){
	this->refundCount = refundCount;
}


void UPGBatchTotals::SetSaleAmount(common::Amount saleAmount){
    this->saleAmount = saleAmount;
}
void UPGBatchTotals::SetRefundAmount(common::Amount refundAmount){
	  this->refundAmount = refundAmount;
}
void UPGBatchTotals::SetTerminalTotals(common::Amount terminalTotals){
    this->terminalTotals = terminalTotals;
}
} /* namespace journal */
