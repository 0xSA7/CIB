/*
 * SettlementReceipt.h
 *
 *  Created on: Nov 10, 2018
 *      Author: Hisham Zaher
 */

#ifndef SRC_FRAMEWORK_APPCOMPONENTS_FINANCIALTRANSACTIONS_SETTLEMENTRECEIPT_H_
#define SRC_FRAMEWORK_APPCOMPONENTS_FINANCIALTRANSACTIONS_SETTLEMENTRECEIPT_H_


#include <string>

#include "Framework/AppComponents/FinancialTransactions/FinancialTransactionReceipt.h"
#include "Framework/Core/Card/Card.h"
#include "Framework/Core/Shared/Common.h"
#include "Framework\AppComponents\FinancialTransactions\Version.h"

class SettlementReceipt : public FinancialTransactionReceipt
{
public:
	SettlementReceipt(std::string aHTMLFile): FinancialTransactionReceipt(aHTMLFile){
		m_pIssuerTotals=NULL;
	};
    virtual ~SettlementReceipt(){};


    void SetIssuersTotals(std::vector<journal::VFIIssuerTotals> * aIssuerTotals){
    	m_pIssuerTotals=aIssuerTotals;
    };
protected:
    void BuildIssuersTotals(){

    	_view->SetGPNumner(m_strDate);

    	if(m_pIssuerTotals)
    	{
    		common::Amount amount;

    		for(std::vector<journal::VFIIssuerTotals>::iterator it = m_pIssuerTotals->begin(); it != m_pIssuerTotals->end(); it++)
    			{
    				DBGF_TRACE("Issuer label: %s", it->GetIssuerLabel().c_str());

    				DBGF_TRACE("Sale count: %d", it->GetSaleCount());
    				DBGF_TRACE("Sale DCC count: %d", it->GetSaleDCCCount());
    				DBGF_TRACE("Offline Sale count: %d", it->GetOfflineCount());
    				DBGF_TRACE("Offline Sale DCC count: %d", it->GetOfflineDCCCount());
    				DBGF_TRACE("Installment count: %d", it->GetInstallmentCount());
    				DBGF_TRACE("Tip count: %d", it->GetTipCount());
    				DBGF_TRACE("Refund count: %d", it->GetRefundCount());
    				DBGF_TRACE("Refund DCC count: %d", it->GetRefundDCCCount());
    				DBGF_TRACE("Cash count: %d", it->GetCashBackCount());
    				DBGF_TRACE("Surcharge count: %d", it->GetSurchargeCount());
    				DBGF_TRACE("Void Sale count: %d", it->GetVoidSaleCount());
    				DBGF_TRACE("Void Sale DCC count: %d", it->GetVoidSaleDCCCount());
    				DBGF_TRACE("Void Refund count: %d", it->GetVoidRefundCount());
    				DBGF_TRACE("Void Refund DCC count: %d", it->GetVoidRefundDCCCount());
    				DBGF_TRACE("Void Offline count: %d", it->GetVoidOfflineCount());
    				DBGF_TRACE("Void Offline DCC count: %d", it->GetVoidOfflineDCCCount());
    				DBGF_TRACE("Void Installment count: %d", it->GetVoidInstallmentCount());

    				amount = it->GetSaleAmount();
    				DBGF_TRACE("Sale amount: %s", amount.GetValue().c_str());

    				amount = it->GetSaleDCCAmount();
					DBGF_TRACE("Sale DCC amount: %s", amount.GetValue().c_str());

    				amount = it->GetOfflineAmount();
    				DBGF_TRACE("Offline Sale amount: %s", amount.GetValue().c_str());

    				amount = it->GetOfflineDCCAmount();
					DBGF_TRACE("Offline Sale DCC amount: %s", amount.GetValue().c_str());

    				amount = it->GetInstallmentAmount();
    				DBGF_TRACE("Installment amount: %s", amount.GetValue().c_str());


    				amount = it->GetTipAmount();
    				DBGF_TRACE("Tip amount: %s", amount.GetValue().c_str());

    				amount = it->GetRefundAmount();
    				DBGF_TRACE("Refund amount: %s", amount.GetValue().c_str());

    				amount = it->GetRefundDCCAmount();
					DBGF_TRACE("RefundDCC amount: %s", amount.GetValue().c_str());

    				amount = it->GetCashBackAmount();
    				DBGF_TRACE("Cash amount: %s", amount.GetValue().c_str());

    				amount = it->GetSurchargeAmount();
    				DBGF_TRACE("Surcharge amount: %s", amount.GetValue().c_str());

    				amount = it->GetVoidSaleAmount();
    				DBGF_TRACE("Void Sale amount: %s", amount.GetValue().c_str());

    				amount = it->GetVoidSaleDCCAmount();
					DBGF_TRACE("Void Sale DCC amount: %s", amount.GetValue().c_str());

    				amount = it->GetVoidRefundAmount();
    				DBGF_TRACE("Void Refund amount: %s", amount.GetValue().c_str());

    				amount = it->GetVoidRefundDCCAmount();
					DBGF_TRACE("Void Refund DCC amount: %s", amount.GetValue().c_str());

    				amount = it->GetVoidOfflineAmount();
    				DBGF_TRACE("Void Offline amount: %s", amount.GetValue().c_str());

    				amount = it->GetVoidOfflineDCCAmount();
					DBGF_TRACE("Void Offline DCC amount: %s", amount.GetValue().c_str());

    				amount = it->GetVoidInstallmentAmount();
    				DBGF_TRACE("Void Installment amount: %s", amount.GetValue().c_str());

    				_view->AddssuersTotals(*it);

    			}
    	}
    }

	bool ConstructReport(){
			if(m_pTxnDataCtr == NULL)
				return false;

			if(!CreateNewReport())
				return false;

			if(!OnBeforeBuild())
				return false;

		//Generate report
			BuildHeader();

			BuildMerchantDetails();

			if(m_strRcptName != "")
				_view->SetReceiptPNGname(m_strRcptName);

			//always set the date & time field
			_view->SetDateTime(m_strDate, m_strTime);

			_view->SetSoftwareVersion(VERSION);

			BuildTransactionType(m_strCurrentTransactionName);
			//All receipt/report names are in uppercase
			//utility::toUpper(m_strCurrentTransactionName);

			_view->SetTransactionType(m_strCurrentTransactionName);

			BuildIssuersTotals();

			BuildFooter();

			if(!OnAfterBuild())
				return false;

			return true;

	};
private:
	std::vector<journal::VFIIssuerTotals> * m_pIssuerTotals;
};




#endif /* SRC_FRAMEWORK_APPCOMPONENTS_FINANCIALTRANSACTIONS_SETTLEMENTRECEIPT_H_ */
