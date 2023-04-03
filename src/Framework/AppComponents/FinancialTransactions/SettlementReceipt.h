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
#include "version.h"
#include "Framework/AppComponents/Network/SerialComm.h"
#include "Framework/AppComponents/Cashier/Cashier.h"
#include "Framework\AppComponents\AppComponents.h"
#include "Framework/AppComponents/Config/keys_config.h"

using namespace cashier;
using namespace netutils;
class SettlementReceipt : public FinancialTransactionReceipt
{
public:
	SettlementReceipt(std::string aHTMLFile): FinancialTransactionReceipt(aHTMLFile){
		message ="";
		m_pIssuerTotals=NULL;
		isAmricana= false;
		std::string cashierOn = "";
		AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CASHIERON,cashierOn);
		if(cashierOn == "1"){
			CashierMngr* cashierMgr = CashierMngr::GetInstance();
			if(cashierMgr->isCashierTxn()){

				 std::string isEncryptEnabled = "";
				 AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CASHIERENC,isEncryptEnabled);
				 if(isEncryptEnabled == "1"){
					 isAmricana = true;
				 }

				//SerialComm* lSerCom = SerialComm::GetInstance();
				//lSerCom->SendOKResponse();
			}
		}
	};
    virtual ~SettlementReceipt(){};


    void SetIssuersTotals(std::vector<journal::VFIIssuerTotals> * aIssuerTotals){
    	m_pIssuerTotals=aIssuerTotals;
    };

//    void SetMessage(char* msg){
//    	message = msg;
//    }

protected:
    void BuildIssuersTotals(){

    	_view->SetGPNumner(m_strDate);

    	if(m_pIssuerTotals)
    	{
    		common::Amount amount;

    		int index=0;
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
					//--EMAD--070722-- Send transactions to Cashier
    				if(isAmricana){
						jsonObject("TOTALS")[index]("ISSNAME") = it->GetIssuerLabel();
						if("Grand Totals"== it->GetIssuerLabel())
							{
						jsonObject("TOTALS")[index]("SALECOUNT") = it->GetSaleCount();
						jsonObject("TOTALS")[index]("SALEAMOUNT") = it->GetSaleAmount();

						jsonObject("TOTALS")[index]("VOSALECOUNT") = it->GetVoidSaleCount();
						jsonObject("TOTALS")[index]("VOSALEAMOUNT") = it->GetVoidSaleAmount();


						jsonObject("TOTALS")[index]("OFFSALECOUNT") = it->GetOfflineCount();
						jsonObject("TOTALS")[index]("OFFSALEAMOUNT") = it->GetOfflineAmount();

						jsonObject("TOTALS")[index]("VOOFFCOUNT") = it->GetVoidOfflineCount();
						jsonObject("TOTALS")[index]("VOOFFAMOUNT") = it->GetVoidOfflineAmount();

						jsonObject("TOTALS")[index]("REFUNDCOUNT") = it->GetRefundCount();
						jsonObject("TOTALS")[index]("REFUNDAMOUNT") = it->GetRefundAmount();


						jsonObject("TOTALS")[index]("VOREFUNDCOUNT") = it->GetVoidRefundCount();
						jsonObject("TOTALS")[index]("VOREFUNDAMOUNT") = it->GetVoidRefundAmount();
							}
						else if ("DCC Grand Totals"==it->GetIssuerLabel())
						{
						jsonObject("TOTALS")[index]("SALEDCCCOUNT") = it->GetSaleDCCCount();
						jsonObject("TOTALS")[index]("SALEDCCAMOUNT") = it->GetSaleDCCAmount();

						jsonObject("TOTALS")[index]("VOSALEDCCCOUNT") = it->GetVoidSaleDCCCount();
						jsonObject("TOTALS")[index]("VOSALEDCCAMOUNT") = it->GetVoidSaleDCCAmount();

						jsonObject("TOTALS")[index]("OFFSALEDCCCOUNT") = it->GetOfflineDCCCount();
						jsonObject("TOTALS")[index]("OFFSALEDCCAMOUNT") = it->GetOfflineDCCAmount();

						jsonObject("TOTALS")[index]("VOOFFSALEDCCCOUNT") = it->GetVoidOfflineDCCCount();
						jsonObject("TOTALS")[index]("VOOFFSALEDCCAMOUNT") = it->GetVoidOfflineDCCAmount();

						jsonObject("TOTALS")[index]("VOREFUNDDCCCOUNT") = it->GetVoidRefundDCCCount();
						jsonObject("TOTALS")[index]("VOREFUNDDCCAMOUNT") = it->GetVoidRefundDCCAmount();
						}
						else
						{
							jsonObject("TOTALS")[index]("SALECOUNT") = it->GetSaleCount();
							jsonObject("TOTALS")[index]("SALEAMOUNT") = it->GetSaleAmount();

							jsonObject("TOTALS")[index]("VOSALECOUNT") = it->GetVoidSaleCount();
							jsonObject("TOTALS")[index]("VOSALEAMOUNT") = it->GetVoidSaleAmount();


							jsonObject("TOTALS")[index]("OFFSALECOUNT") = it->GetOfflineCount();
							jsonObject("TOTALS")[index]("OFFSALEAMOUNT") = it->GetOfflineAmount();

							jsonObject("TOTALS")[index]("VOOFFCOUNT") = it->GetVoidOfflineCount();
							jsonObject("TOTALS")[index]("VOOFFAMOUNT") = it->GetVoidOfflineAmount();

							jsonObject("TOTALS")[index]("REFUNDCOUNT") = it->GetRefundCount();
							jsonObject("TOTALS")[index]("REFUNDAMOUNT") = it->GetRefundAmount();

							jsonObject("TOTALS")[index]("VOREFUNDCOUNT") = it->GetVoidRefundCount();
							jsonObject("TOTALS")[index]("VOREFUNDAMOUNT") = it->GetVoidRefundAmount();

							jsonObject("TOTALS")[index]("SALEDCCCOUNT") = it->GetSaleDCCCount();
							jsonObject("TOTALS")[index]("SALEDCCAMOUNT") = it->GetSaleDCCAmount();

							jsonObject("TOTALS")[index]("VOSALEDCCCOUNT") = it->GetVoidSaleDCCCount();
							jsonObject("TOTALS")[index]("VOSALEDCCAMOUNT") = it->GetVoidSaleDCCAmount();

							jsonObject("TOTALS")[index]("OFFSALEDCCCOUNT") = it->GetOfflineDCCCount();
							jsonObject("TOTALS")[index]("OFFSALEDCCAMOUNT") = it->GetOfflineDCCAmount();

							jsonObject("TOTALS")[index]("VOOFFSALEDCCCOUNT") = it->GetVoidOfflineDCCCount();
							jsonObject("TOTALS")[index]("VOOFFSALEDCCAMOUNT") = it->GetVoidOfflineDCCAmount();

							jsonObject("TOTALS")[index]("VOREFUNDDCCCOUNT") = it->GetVoidRefundDCCCount();
							jsonObject("TOTALS")[index]("VOREFUNDDCCAMOUNT") = it->GetVoidRefundDCCAmount();

						}
						if("Grand Totals"== it->GetIssuerLabel()||"DCC Grand Totals"== it->GetIssuerLabel()
								||"General Grand Totals"== it->GetIssuerLabel())
						{
							if("DCC Grand Totals"== it->GetIssuerLabel())
							{

							}
							else
							{
						jsonObject("TOTALS")[index]("INSTALLMENTCOUNT") = it->GetInstallmentCount();
						jsonObject("TOTALS")[index]("INSTALLMENTAMOUNT") = it->GetInstallmentAmount();

						jsonObject("TOTALS")[index]("VOINSTALLMENTCOUNT") = it->GetVoidInstallmentCount();
						jsonObject("TOTALS")[index]("VOINSTALLMENTAMOUNT") = it->GetVoidInstallmentAmount();
							}
						}
						else{
						jsonObject("TOTALS")[index]("INSTALLMENTCOUNT") = it->GetInstallmentCountCID()+it->GetInstallmentCount();
						jsonObject("TOTALS")[index]("INSTALLMENTAMOUNT") = it->GetInstallmentAmountCID()+it->GetInstallmentAmount();

						jsonObject("TOTALS")[index]("VOINSTALLMENTCOUNT") = it->GetVoidInstallmentCountCID()+it->GetVoidInstallmentCount();
						jsonObject("TOTALS")[index]("VOINSTALLMENTAMOUNT") = it->GetVoidInstallmentAmountCID()+it->GetVoidInstallmentAmount();
						}

						index++;
					}
    				_view->AddssuersTotals(*it);

    			}
    	}

    	if(isAmricana){
    				DBGF_TRACE("Serial Settlement Dump %s", jsonObject.dump().c_str());
    				//SerialComm* lSerCom = SerialComm::GetInstance();

    				//lSerCom->SendMessage(jsonObject.dump());
    				if(message==""){
    					//strcpy(message, jsonObject.dump().c_str());
    					message = jsonObject.dump();

    						SerialComm* lSerCom = SerialComm::GetInstance();
    						lSerCom->SendMessage(message.c_str(),true);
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
			if(isAmricana){
				jsonObject("DATE") = m_strDate;
				jsonObject("TIME") = m_strTime;
				jsonObject("MID") = _merchantPrintInfo._strMID;
				jsonObject("TID") = _merchantPrintInfo._strTID;
				jsonObject("BID") = _merchantPrintInfo._strBatchNum;
			}

			_view->SetSoftwareVersion(SOFTWARE_VERSION);
			std::string DefTrx="";
		AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_TERMINAL_DEFTRX), DefTrx);
		if (DefTrx == "2") {
			std::string MpgsBatchNo="";
				AppComponents::getInstance()->getConfig()->get(config::CONFIG_HOST_MERCHANT_CONFIG_MPGS_BATCH_NO, MpgsBatchNo);
				if(!MpgsBatchNo.empty())
				_view->SetMPGSBatchNo(MpgsBatchNo);
		}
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
	//char *message;

	vfiipc::JSObject jsonObject;

	std::string message;

	bool isAmricana;
};




#endif /* SRC_FRAMEWORK_APPCOMPONENTS_FINANCIALTRANSACTIONS_SETTLEMENTRECEIPT_H_ */
