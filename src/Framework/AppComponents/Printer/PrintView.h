#pragma once

#include <html/prt.h>
#include <map>
#include <string>

#include "Framework\Presentation\Views\BaseView.h"
#include "Framework\Presentation\Views\Common4Views.h"

using namespace generic;//for StringPairList

struct MerchantPrintInfo
{
	std::string _strName;

	std::string _strMID;
	std::string _strTID;
	std::string _strUserID;

	std::string _strStanINV;
	std::string _strSWVersion;
	std::string _strBatchNum;

	void Reset();

};

class PrinterView : public BaseView
{
public:
	PrinterView();
	virtual ~PrinterView();


	void show();
	void PrintToPNG();
	void wait();
	virtual int getLastError(std::string& errMsg);
	void setAsyncMode(bool set) { m_bAsync = set; }
	bool isAsyncMode() { return m_bAsync; }

//////////////////////////////////////////////////////////////////////////
	void SetMerchantInfo(MerchantPrintInfo *pInfo);
	void SetDateTime(const std::string &strDate, const std::string &strTime);
	void SetMerchantCustCopyIndicator(bool bMerchantCopy);
	void SetMerchantDetails();

	void SetServerID(const std::string &strServerID);

	void SetTransactionType(const std::string &strTT);

	void SetTransactionRes1(const std::string &strRes);
	void SetTransactionRes2(const std::string &strRes);
	void SetTransactionRes3(const std::string &strRes, bool invBkgrnd = false);
	void SetTotal1(const std::string &strName, const std::string &strVal);
	void SetTotal2(const std::string &strName, const std::string &strVal);
	void SetTotal3(const std::string &strName, const std::string &strVal);
	void ShowTipLine(bool bShow = true);
	void ShowTotalLine(bool bShow = true);
	void ShowSignLine(bool bShow = true);
	void ShowTotal3(bool bShow = true);
	
	void SetFooter(const std::string &strVal);

//////////////////////////////////////////////////////////////////////////

	void ShowLogo(bool bShow = true);
	void ShowFooterLogo(bool bShow = true);
	void ShowMerchantInfo(bool bShow = true);
	void ShowCopyIndicator(bool bShow = true);
	void ShowDuplicateCopyIndicator(bool bShow = true);

	void AddTransactionItem(const std::string &strName, const std::string &strVal);
	void AddEMVItem(const std::string &strName, const std::string &strVal);
	void DeletAllTransactionItems() { _transactionItems.clear(); }

protected:
	virtual void OnBeforePrint() {}
	virtual void OnAfterPrint() {}

	void ShowTag(bool bShow, const char *HeightVal, const char *OverflowVal);

	typedef std::map<std::string, std::string> HTMLValues;
	typedef std::map<std::string, std::string> Str2Str;
	HTMLValues _vls;

	bool _DoPrint(HTMLValues &vals, const std::string &strReportName);

	bool SaveHTMLVals(const char *fName, const HTMLValues &values);
	bool LoadHTMLVals(const char *fName, HTMLValues &values);

private:

	void InitDefVals(HTMLValues &vals);
	void DumpTransactionItems();

	StringPairList _transactionItems;
	StringPairList _EMVDataItems;

	bool m_bAsync;
	bool m_bLoaded;

protected:
	//the last value of prtURL
	int m_res;
};


