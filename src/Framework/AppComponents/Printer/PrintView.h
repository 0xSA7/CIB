#pragma once

#include <html/prt.h>
#include <map>
#include <string>

#include "Framework\Presentation\Views\BaseView.h"
#include "Framework\Presentation\Views\Common4Views.h"

#include "Framework\AppComponents\Journal\VFIIssuerTotals.h"
#include "Framework\AppComponents\Journal\UPGBatchTotals.h"
#include "Framework\AppComponents\Journal\IPNBatchTotals.h"
using namespace generic;//for StringPairList

struct MerchantPrintInfo
{
	std::string _strName;

	std::string _strMerchNameOnly; //adding this string to use it in QR as needed Merch name only without Address //EMAD--171220--

	std::string _strMID;
	std::string _strTID;
	std::string _strUserID;

	std::string _strStanINV;
	std::string _strSWVersion;
	std::string _strBatchNum;

	std::string _str_QR_MID;
	std::string _str_QR_TID;
	//MPGS
	//--EMAD--290822--
	std::string _str_MPGS_BatchNo;
	void Reset();

};

struct UPGFilterTrxDetails
{
	std::string _PayerNum;
	std::string _Paidthrough;
	std::string _TrxDateTime;
	std::string _TrxName;
	std::string _Amount;
	std::string _UPG_QR_TXN_SystemReference;
	std::string _UPG_SystemReference;
	std::string _UPG_Original_SystemReference;
	std::string _UPG_PayerName;
	std::string _TrxId;
};

struct IpnTxnDetails
{
	bool tipped;
	std::string TxnName;
	std::string Date;
	std::string Time;
	std::string MerchantRefNum;
	std::string CustomerRefNum;
	std::string Amount;
	std::string TipsAmount;
	std::string PayerAdress;

};

class PrinterView : public BaseView
{
public:
	//PrinterView();

	PrinterView(std::string aHTMLFile);
	virtual ~PrinterView();


	void show();
	void PrintToPNG();
	void wait();
	virtual int getLastError(std::string& errMsg);
	void setAsyncMode(bool set) { m_bAsync = set; }
	bool isAsyncMode() { return m_bAsync; }

	void SetBatchName(const std::string &strCardNum);
//////////////////////////////////////////////////////////////////////////
	void SetMerchantInfo(MerchantPrintInfo *pInfo);
	void SetDateTime(const std::string &strDate, const std::string &strTime);

	void SetCurrneySymbole(const std::string &strSymbol);
	void SetSoftwareVersion(const std::string &ver);

	void SetGPNumner(const std::string &sGPNumber);

	void SetCardNum(const std::string &strCardNum);

	void SetCadrName_Exp(const std::string &strCardName, const std::string &strExp);
	void SetEnrtryMode(const std::string &strEntryMode);
	void SetAuthCode(const std::string &strAuthCodeLbl,const std::string &strAuthCode);
	void SetCardHolderName(const std::string &strCardHolder);
	void SetInstallmentName(const std::string &strCardHolder);
	void SetInstallmentPeriod(const std::string &strCardHolder);
	void SetInstallmentCancellationFees(const std::string &strInstallmentCancellationFees);
	void SetCustomerDisclaimer1(const std::string &strCustomerDisclaimer1);
	void SetCustomerDisclaimer2(const std::string &strCustomerDisclaimer2);
	void SetMerchantCustCopyIndicator(bool bMerchantCopy);
	void SetMerchantDetails();

	void SetServerID(const std::string &strServerID);

	void SetTransactionType(const std::string &strTT);

	void SetBatchTime(const std::string &strTT,const std::string &strTL);
	void SetMPGSOrderID(const std::string &MPGSordID);  //MPGS
	void SetMPGSTrxID(const std::string &MPGStrxID);  //MPGS //--EMAD--160323--

	//--EMAD--290822--
	void SetMPGSRcptNO(const std::string &MPGStrxID);  //MPGS
	void SetMPGSBatchNo(const std::string &MPGBatchNo);  //MPGS

	void SetTransactionRes1(const std::string &strRes);
	void SetTransactionRes2(const std::string &strRes);
	void SetTransactionRes3(const std::string &strRes, bool invBkgrnd = false);

	void SetDCC1(const std::string &exchange, const std::string fees, const std::string &currency);

	void SetDCC2(const std::string &footer1,const std::string footer1Common, const std::string footer2);

	void SetTotal1(const std::string &strName, const std::string &strVal);
	void SetTotal2(const std::string &strName, const std::string &strVal);
	void SetTotal3(const std::string &strName, const std::string &strVal);
	void ShowTipLine(bool bShow = true);
	void ShowTotalLine(bool bShow = true);
	void ShowSignLine(bool bShow = true);
	void ShowSignCapLine(bool bShow = true);
	void ShowTotal3(bool bShow = true);
	
	void SetFooter(const std::string &strVal);

//////////////////////////////////////////////////////////////////////////

	void ShowLogo(bool bShow = true);
	void ShowFooterLogo(bool bShow = true);
	void ShowMerchantInfo(bool bShow = true);
	void ShowCopyIndicator(bool bShow = true);
	void ShowDuplicateCopyIndicator(bool bShow = true);

	void AddssuersTotals(journal::VFIIssuerTotals&  aIssuerTotals);
	void AddUPGTotals(journal::UPGBatchTotals  &m_pBatchTotals);
	void AddTrxDetails(std::string receiptNum,std::string trxDateTime,std::string cardNum,std::string ExpDate,std::string TrxName,std::string amount,std::string ahuthCode,std::string RRN);
	void AddTrxDetails(const std::vector<std::string>& data);
	void AddUPGTrxDetails(std::string apayername,std::string apaiedthrough,std::string atrxDateTime,std::string aTrxName,std::string aAmount,std::string aUPG_QR_TXN_SystemReference,std::string aUPG_SystemReference,std::string aUPG_PayerName,std::string aTrxID,int lTrxID);
	void AddConfigService(std::string service,bool addPadding= false);
	void AddTransactionItem(const std::string &strName, const std::string &strVal);
	void AddEMVItem(const std::string &strName, const std::string &strVal);
	void DeletAllTransactionItems() { _transactionItems.clear(); }
	void PrintPNGReceipt(std::string RcptName,std::string html);
	void SetReceiptPNGname(std::string RcptName){m_RcptPNG = RcptName;}
	void SetDuplicate(bool isDuplicate);

	//UPG
	void SetSysRef(const std::string &strVal);
	void SetPayerNum(const std::string &strVal);
	void SetPaidThrough(const std::string &strVal);
	void SetRef(const std::string &strVal);

	void SetPayerName(const std::string &strVal);
	void SetMeezaTRXID(const std::string &strVal);
	//--EMAD--171220--
	/////////////////////////////
	void SetRefFalse();
	void SetToRefund(const std::string &strVal);
	void SetToRefundFalse();
	void SetOrginalRefID(const std::string &strVal);
	void SetOrginalRefIDFalse();
	void SetRefundRefID(const std::string &strVal);
	void SetRefundRefIDFalse();
	void SetDigtalRefIDfalse();

////////////////////////////////

	void SetPayerNameFalse();
	void SetPayerNumFalse();
	/////////////////////////////////////////////////////
	void AddUPGFilterTrxDetails(UPGFilterTrxDetails& aUPGFilterTrxDetails);
	//UPG end

	void SetMerRef(const std::string &strVal);
	void SetCustRef(const std::string &strVal);

	void AddIPNTotals(journal::IPNBatchTotals  &m_pBatchTotals);
	void AddIPNTrxDetails(std::string aPayerNum,std::string aPaiedthrough,std::string aTrxDateTime,std::string aTrxName,std::string aAmount,std::string aIPN_QR_TXN_SystemReference,std::string aIPN_SystemReference,std::string aIPN_PayerName);
	void AddIPNTrxDetails(IpnTxnDetails& txnDetails);
	void DumpIPNTransactionDetails();

protected:
	virtual void OnBeforePrint() {}
	virtual void OnAfterPrint() {}

	void ShowTag(bool bShow, const char *HeightVal, const char *OverflowVal);

	typedef std::map<std::string, std::string> HTMLValues;
	typedef std::map<std::string, std::string> Str2Str;
	HTMLValues _vls;
	int getPrintReceiptMode();
	bool askPrintCopy();
	bool _DoPrint(HTMLValues &vals, const std::string &strReportName);

	bool SaveHTMLVals(const char *fName, const HTMLValues &values);
	bool LoadHTMLVals(const char *fName, HTMLValues &values);


private:

	void InitDefVals(HTMLValues &vals);
	void DumpTransactionItems();
	void DumpIssuerTotalsItems();
	void DumpTransactionDetails();
	void DumpTransactionDetailsUPG();
	StringPairList _transactionItems;
	StringPairList _EMVDataItems;
	std::vector<StringStringPairList> _IssuersTotalsItems;
	std:: vector<std::string> trxDetails;
	bool m_bAsync;
	bool m_bLoaded;
	std::string m_RcptPNG;
	bool isMerchantCopy;
	typedef std:: vector<std:: vector<std::string> > singleTrxDetails;
	std:: vector<singleTrxDetails> trxDetailsUPG;
	
	std:: vector<singleTrxDetails> ipnSingleTrxDetails;
protected:
	//the last value of prtURL
	int m_res;
};


