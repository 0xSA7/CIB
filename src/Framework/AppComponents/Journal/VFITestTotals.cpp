/*
 * VFITestTotals.cpp
 *
 *  Created on: 04-Aug-2014
 *      Author: vinnoth_k1
 */

#ifdef _VRXEVO
#include <svc_net.h>
#endif

#include <stdio.h>
#include <log/liblog.h>

#include "VFIJournal.h"
#include "VFITestTotals.h"
#include "VFIHostTotals.h"
#include "VFIIssuerTotals.h"
#include "VFIBatchTotals.h"
#include "VFIServerTotals.h"
#include "VFIUserTotals.h"
#include "VFIJournalError.h"

using namespace journal;

VFITestTotals::VFITestTotals()
{
    // GetVFIJournalInstance() should not be called directly, Journal should be accessed only via getCustomer()->getJournal()
    // This is for temporary fix
    m_journal = dynamic_cast<VFIJournal*>(VFIJournal::GetVFIJournalInstance());
}

VFITestTotals::~VFITestTotals()
{

}

void VFITestTotals::TestIssuerTotals()
{
    int result;
    common::Amount amount;
    std::vector<VFIIssuerTotals> issuerTotals;

    if((result = m_journal->GetTotals(issuerTotals)) !=SUCCESS)
    {
        DBGF_TRACE("result: %d", result);
        return;
    }

    //Note: long long is collected in long, as there is an issue with DBGF_TRACE

    for(std::vector<VFIIssuerTotals>::iterator it = issuerTotals.begin(); it != issuerTotals.end(); it++)
    {
        DBGF_TRACE("Issuer label: %s", it->GetIssuerLabel().c_str());

        DBGF_TRACE("Sale count: %d", it->GetSaleCount());
        DBGF_TRACE("Tip count: %d", it->GetTipCount());
        DBGF_TRACE("Refund count: %d", it->GetRefundCount());
        DBGF_TRACE("Cash count: %d", it->GetCashBackCount());
        DBGF_TRACE("Surcharge count: %d", it->GetSurchargeCount());
        DBGF_TRACE("Void Sale count: %d", it->GetVoidSaleCount());
        DBGF_TRACE("Void Refund count: %d", it->GetVoidRefundCount());

        amount = it->GetSaleAmount();
        DBGF_TRACE("Sale amount: %s", amount.GetValue().c_str());

        amount = it->GetTipAmount();
        DBGF_TRACE("Tip amount: %s", amount.GetValue().c_str());

        amount = it->GetRefundAmount();
        DBGF_TRACE("Refund amount: %s", amount.GetValue().c_str());

        amount = it->GetCashBackAmount();
        DBGF_TRACE("Cash amount: %s", amount.GetValue().c_str());

        amount = it->GetSurchargeAmount();
        DBGF_TRACE("Surcharge amount: %s", amount.GetValue().c_str());

        amount = it->GetVoidSaleAmount();
        DBGF_TRACE("Surcharge amount: %s", amount.GetValue().c_str());

        amount = it->GetVoidRefundAmount();
        DBGF_TRACE("Surcharge amount: %s", amount.GetValue().c_str());

    }
}

void VFITestTotals::TestHostTotals()
{
    int result;
    common::Amount amount;
    VFIHostTotals hostTotals;

    if((result = m_journal->GetTotals(hostTotals)) != SUCCESS)
    {
        DBGF_TRACE("result: %d", result);
        return;
    }

    //Note: long long is collected in long, as there is an issue with DBGF_TRACE

    DBGF_TRACE("Credit count: %d", hostTotals.GetCreditCount());
    DBGF_TRACE("Credit reversal count: %d", hostTotals.GetCreditReversalCount());
    DBGF_TRACE("Debit count: %d", hostTotals.GetDebitCount());
    DBGF_TRACE("Debit reversal count: %d",hostTotals.GetDebitReversalCount());

    amount = hostTotals.GetCreditAmount();
    DBGF_TRACE("Credit amount: %s", amount.GetValue().c_str());

    amount = hostTotals.GetCreditReversalAmount();
    DBGF_TRACE("Credit reversal amount: %s", amount.GetValue().c_str());

    amount =hostTotals.GetDebitAmount();
    DBGF_TRACE("Debit amount: %s", amount.GetValue().c_str());

    amount = hostTotals.GetDebitReversalAmount();
    DBGF_TRACE("Debit reversal amount: %s", amount.GetValue().c_str());

    amount = hostTotals.GetNetAmount();
    DBGF_TRACE("Net amount: %s", amount.GetValue().c_str());

    amount = hostTotals.GetCreditFeeAmount();
    DBGF_TRACE("Credit Fee amount: %s", amount.GetValue().c_str());

    amount = hostTotals.GetDebitFeeAmount();
    DBGF_TRACE("Debit Fee amount: %s", amount.GetValue().c_str());
}

void VFITestTotals::TestBatchTotals()
{
    int result;
    common::Amount amount;
    VFIBatchTotals batchTotals;

    if((result = m_journal->GetTotals(batchTotals)) != SUCCESS)
    {
        DBGF_TRACE("result: %d", result);
        return;
    }

    //Note: long long is collected in long, as there is an issue with DBGF_TRACE

    DBGF_TRACE("Sale count: %d", batchTotals.GetSaleCount());
    DBGF_TRACE("Tip count: %d" ,batchTotals.GetTipCount());
    DBGF_TRACE("Refund count: %d", batchTotals.GetRefundCount());
    DBGF_TRACE("Cash count: %d", batchTotals.GetCashBackCount());
    DBGF_TRACE("Surcharge count: %d", batchTotals.GetSurchargeCount());
    DBGF_TRACE("Void Sale count: %d", batchTotals.GetVoidSaleCount());
    DBGF_TRACE("Void Refund count: %d", batchTotals.GetVoidRefundCount());

    amount = batchTotals.GetSaleAmount();
    DBGF_TRACE("Sale amount: %s", amount.GetValue().c_str());

    amount = batchTotals.GetTipAmount();
    DBGF_TRACE("Tip amount: %s", amount.GetValue().c_str());

    amount = batchTotals.GetRefundAmount();
    DBGF_TRACE("Refund amount: %s", amount.GetValue().c_str());

    amount = batchTotals.GetCashBackAmount();
    DBGF_TRACE("Cash amount: %s", amount.GetValue().c_str());

    amount = batchTotals.GetSurchargeAmount();
    DBGF_TRACE("Surcharge amount: %s", amount.GetValue().c_str());

    amount = batchTotals.GetVoidSaleAmount();
    DBGF_TRACE("Surcharge amount: %s", amount.GetValue().c_str());

    amount = batchTotals.GetVoidRefundAmount();
    DBGF_TRACE("Surcharge amount: %s", amount.GetValue().c_str());
}

void VFITestTotals::TestServerTotals()
{
    int result;
    common::Amount amount;
    std::vector<VFIServerTotals> serverTotals;

    if((result = m_journal->GetTotals(serverTotals)) != SUCCESS)
    {
        DBGF_TRACE("result: %d", result);
        return;
    }

    //Note: long long is collected in long, as there is an issue with DBGF_TRACE

    for(std::vector<VFIServerTotals>::iterator it = serverTotals.begin(); it != serverTotals.end(); it++)
    {
        DBGF_TRACE("Server Id: %s", it->GetServerId().c_str());

        DBGF_TRACE("Sale count: %d", it->GetSaleCount());
        DBGF_TRACE("Tip count: %d", it->GetTipCount());
        DBGF_TRACE("Total count: %d", it->GetTotalCount());

        amount = it->GetSaleAmount();
        DBGF_TRACE("Sale amount: %s", amount.GetValue().c_str());

        amount = it->GetTipAmount();
        DBGF_TRACE("Tip amount: %s", amount.GetValue().c_str());

        amount = it->GetTotalAmount();
        DBGF_TRACE("Total amount: %s", amount.GetValue().c_str());
    }
}

void VFITestTotals::TestUserTotals()
{
    int result;
    common::Amount amount;
    std::vector<VFIUserTotals> userTotals;

    if((result = m_journal->GetTotals(userTotals)) != SUCCESS)
    {
        DBGF_TRACE("result: %d", result);
        return;
    }

    //Note: long long is collected in long, as there is an issue with DBGF_TRACE

    for(std::vector<VFIUserTotals>::iterator it = userTotals.begin(); it != userTotals.end(); it++)
    {
        DBGF_TRACE("User Id: %d", it->GetUserId());
        DBGF_TRACE("Sale count: %d", it->GetSaleCount());
        DBGF_TRACE("Refund count: %d", it->GetRefundCount());
        DBGF_TRACE("Total count: %d", it->GetTotalCount());

        amount = it->GetSaleAmount();
        DBGF_TRACE("Sale amount: %s", amount.GetValue().c_str());

        amount = it->GetRefundAmount();
        DBGF_TRACE("Refund amount: %s", amount.GetValue().c_str());

        amount = it->GetTotalAmount();
        DBGF_TRACE("Total amount: %s", amount.GetValue().c_str());
    }
}
