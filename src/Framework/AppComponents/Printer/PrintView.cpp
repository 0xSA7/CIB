
#include "PrintView.h"
#include "ReportValues.h"
#include <html/gui.h>
#include <html/prt.h>
#include <log/liblog.h>
#include <sstream>
#include "Framework\Core\Utilities\SystemUtils.h"
#include "Framework/Core/Communication/FTP_Com_Util.h"

#define VAR(id) ReportHTMLVars::GetInstance()->GetVarName(ReportHTMLVars::##id)


void MerchantPrintInfo::Reset()
{
	_strName = "";

	_strMID = "";
	_strTID = "";
	_strStanINV = "";
	_strBatchNum = "";

}

PrinterView::PrinterView()
{
	htmlSourceFileName = "Purchase.html";
	InitDefVals(_vls);
}

PrinterView::~PrinterView(void)
{
}

void PrinterView::show()
{
	DumpTransactionItems();
	OnBeforePrint();
	_DoPrint(_vls, htmlSourceFileName);	
	OnAfterPrint();
}

void PrinterView::PrintToPNG()
{
	DumpTransactionItems();
	OnBeforePrint();

	DBGF_TRACE("printing file %s", htmlSourceFileName.c_str());

	std::string PNGfile = "/mnt/flash/logs/share/Rcpt_";
	PNGfile.append(_vls[RFC_MERCH_ID_VAL]);
	PNGfile.append("_");
	PNGfile.append(_vls[RFC_TERM_ID_VAL]);
	PNGfile.append(".png");


	m_res = vfiprt::prtURL2PNG(PNGfile,320,_vls,htmlSourceFileName,false);

	DBGF_TRACE("vfiprt::prtURL return %d", m_res);


	stConfiguration config;

	FTPcomUtil ftpUtil(&config);
	int ret = ftpUtil.FTP_PutFile(PNGfile);
	DBGF_TRACE("ftpUtil.FTP_PutFile return %d", ret);


	OnAfterPrint();
}

bool PrinterView::_DoPrint(HTMLValues &vals, const std::string &strReportName)
{
	DBGF_TRACE("printing file %s", strReportName.c_str());
	m_res = vfiprt::prtURL(vals, strReportName);
	DBGF_TRACE("vfiprt::prtURL return %d", m_res);

	return (m_res == vfiprt::PRT_OK || m_res == vfiprt::PRT_BUSY);
}

void PrinterView::wait()
{
	m_res = vfiprt::prtWait();
}

int PrinterView::getLastError(std::string& errMsg)
{
	if(m_res != vfiprt::PRT_OK)
	{
		switch (m_res)
		{
		case vfiprt::PRT_PAPERJAM:
			errMsg = "Paper jam";
			break;
		case vfiprt::PRT_HEADOPEN:
			errMsg = "Head open"; //Terminator 2 ?
			break;
		case vfiprt::PRT_PAPEREND:
			errMsg = "Out of paper";
			break;
		case vfiprt::PRT_OVERHEAT:
			errMsg = "Head too hot";
			break;
		case vfiprt::PRT_OVERVOLTAGE:
			errMsg = "Head over voltage";
			break;
		default:
			std::stringstream ss;
			ss << "System error " << m_res;
			errMsg = ss.str();
			break;
		}
	}
	return m_res;
}

void PrinterView::SetMerchantInfo(MerchantPrintInfo *pInfo)
{
	_vls[RFC_MRCH_NAME] = pInfo->_strName;

	if(!pInfo->_strMID.empty())
		_vls[RFC_MERCH_ID_VAL] = pInfo->_strMID;

	if(!pInfo->_strTID.empty())
		_vls[RFC_TERM_ID_VAL] = pInfo->_strTID; 

	if(!pInfo->_strUserID.empty())
	{
		_vls[RFC_USER_ID_OVERFLOW] = OVFL_VISIBLE; 
		_vls[RFC_USER_ID_VAL] = pInfo->_strUserID; 
	}

	_vls[RFC_BATCH_NUM_VAL] = pInfo->_strBatchNum;

	if(pInfo->_strSWVersion.empty())
	{
		_vls[RFC_STAN_INV_OVERFLOW] = OVFL_VISIBLE;
		_vls[RFC_STAN_INV_VAL] = pInfo->_strStanINV;
	}
	else
	{
		_vls[RFC_STAN_INV_SW_VER_OVERFLOW] = OVFL_VISIBLE;
		_vls[RFC_STAN_INV_NAMEVAL] = pInfo->_strStanINV;
		_vls[RFC_SW_VER_NAMEVAL] = pInfo->_strSWVersion;
	}
}

void PrinterView::SetServerID(const std::string &strServerID)
{
	ShowTag(true, "", RFC_SRV_ID_OVERFLOW);
	_vls[RFC_SRV_ID_VAL] = strServerID;
}

void PrinterView::SetDateTime(const std::string &strDate, const std::string &strTime)
{
	_vls[RFC_DATE_VAL] = strDate;
	_vls[RFC_TIME_VAL] = strTime;
}

void PrinterView::SetMerchantCustCopyIndicator(bool bMerchantCopy)
{
	ShowTag(true, RFC_MRCH_CUST_COPY_HEIGHT, RFC_MRCH_CUST_COPY_OVERFLOW);
	_vls[RFC_MRCH_CUST_COPY] = bMerchantCopy ? "MERCHANT COPY" : "CUSTOMER COPY";
}


void PrinterView::SetTransactionType(const std::string &strTT)
{
	//ShowTag(true, RFC_TRANS_TYPE_HEIGHT, RFC_TRANS_TYPE_OVERFLOW);
	_vls[RFC_TRANS_TYPE] = strTT;
}

void PrinterView::SetTransactionRes1(const std::string &strRes)
{
	ShowTag(true, RFC_TRANS_RES1_HEIGHT, RFC_TRANS_RES1_OVERFLOW);
	_vls[RFC_TRANS_RES1] = strRes;
}

void PrinterView::SetTransactionRes2(const std::string &strRes)
{
	ShowTag(true, RFC_TRANS_RES2_HEIGHT, RFC_TRANS_RES2_OVERFLOW);
	_vls[RFC_TRANS_RES2] = strRes;
}

void PrinterView::SetTransactionRes3(const std::string &strRes, bool invBkgrnd)
{
	ShowTag(true, "", RFC_TRANS_RES3_OVERFLOW);
	_vls[RFC_TRANS_RES3] = strRes;
	_vls[RFC_TRANS_RES3_CLASS] = invBkgrnd ? INV_STYLE_CLASS : DEF_RESULT_CLASS;
}

void PrinterView::SetTotal1(const std::string &strName, const std::string &strVal)
{
	ShowTag(true, RFC_TRANS_TOTAL1_HEIGHT, RFC_TRANS_TOTAL1_OVERFLOW);
	_vls[RFC_TRANS_TOTAL1] = strName;
	_vls[RFC_TRANS_TOTAL1_VAL] = strVal;
}

void PrinterView::SetTotal2(const std::string &strName, const std::string &strVal)
{
	ShowTag(true, RFC_TRANS_TOTAL2_HEIGHT, RFC_TRANS_TOTAL2_OVERFLOW);
	_vls[RFC_TRANS_TOTAL2] = strName;
	_vls[RFC_TRANS_TOTAL2_VAL] = strVal;
}

void PrinterView::SetTotal3(const std::string &strName, const std::string &strVal)
{
	ShowTag(true, RFC_TRANS_TOTAL3_HEIGHT, RFC_TRANS_TOTAL3_OVERFLOW);
	_vls[RFC_TRANS_TOTAL3] = strName;
	_vls[RFC_TRANS_TOTAL3_VAL] = strVal;
}

void PrinterView::SetFooter(const std::string &strVal)
{
	ShowTag(true, "", RFC_FOOTER_OVERFLOW);
	_vls[RFC_FOOTER] = strVal;

}

void PrinterView::ShowLogo(bool bShow)
{
	ShowTag(bShow, RFC_LOGO_HEIGHT, RFC_LOGO_OVERFLOW);
}

void PrinterView::ShowFooterLogo(bool bShow)
{
	ShowTag(bShow, "", RFC_FOOTER_LOGO_OVERFLOW);
}

void PrinterView::ShowTipLine(bool bShow)
{
	ShowTag(bShow, "", RFC_TIPLINE_OVERFLOW);
}

void PrinterView::ShowTotalLine(bool bShow)
{
	ShowTag(bShow, "", RFC_TOTAL_TIPLINE_OVERFLOW);
}

void PrinterView::ShowSignLine(bool bShow)
{
	ShowTag(bShow, "", RFC_SIGNLINE_OVERFLOW);
}

void PrinterView::ShowTotal3(bool bShow)
{
    ShowTag(bShow, "", RFC_TRANS_TOTAL3_OVERFLOW);
}

void PrinterView::ShowMerchantInfo(bool bShow)
{
	//NAME AND ADDRESS
	ShowTag(bShow, RFC_MRCH_NAME_HEIGHT, RFC_MRCH_NAME_OVERFLOW);

	//DETAILS
//	ShowTag(bShow, RFC_MERCH_DETAILS_HEIGHT, RFC_MERCH_DETAILS_OVERFLOW);
}

void PrinterView::ShowCopyIndicator(bool bShow)
{
	ShowTag(bShow, RFC_MRCH_CUST_COPY_HEIGHT, RFC_MRCH_CUST_COPY_OVERFLOW);
}

void PrinterView::ShowDuplicateCopyIndicator(bool bShow)
{
	ShowTag(bShow, "", RFC_DUP_COPY_OVERFLOW);
}

void PrinterView::ShowTag(bool bShow, const char *HeightVal, const char *OverflowVal)
{
	_vls[HeightVal] = bShow ? HEIGHT_AUTO : HEIGHT_ZERO;
	_vls[OverflowVal] = bShow ? OVFL_VISIBLE : OVFL_HIDDEN;
}

void PrinterView::AddTransactionItem(const std::string &strName, const std::string &strVal)
{
	_transactionItems.push_back(std::make_pair(strName, strVal));
}

void PrinterView::AddEMVItem(const std::string &strName, const std::string &strVal)
{
	_EMVDataItems.push_back(std::make_pair(strName, strVal));
}

void PrinterView::DumpTransactionItems()
{
	if(_transactionItems.empty())
		return;

	using namespace vfigui;

	ShowTag(true, RFC_TRANS_DETAILS_HEIGHT, RFC_TRANS_DETAILS_OVERFLOW);

	JSObject trans_objAll;
	int ind = 0;
	for(StringPairList::const_iterator it = _transactionItems.begin(); it != _transactionItems.end(); it++)
	{
		JSObject trans_obj;

		trans_obj(RFC_TRANS_ITEM_NAME) = it->first;
		trans_obj(RFC_TRANS_ITEM_VAL) = it->second;

		trans_objAll[ind++] = trans_obj;
	}

	_vls[RFC_TRANS_DETAILS_OBJ] = trans_objAll.dump();
//////////////////////////////////////////////////////////////////////////
	//Now fill in the EMV data if available

	if(_EMVDataItems.empty())
		return;

	ShowTag(true, "", RFC_EMV_DATA_OVERFLOW);

	JSObject emv_dataAll;
	ind = 0;
	for(StringPairList::const_iterator it = _EMVDataItems.begin(); it != _EMVDataItems.end(); it++)
	{
		JSObject data_obj;

		data_obj(RFC_DATA_ITEM_NAME) = it->first;
		data_obj(RFC_DATA_ITEM_VAL) = it->second;

		emv_dataAll[ind++] = data_obj;
	}

	_vls[RFC_EMV_DATA_OBJ] = emv_dataAll.dump();
}

void PrinterView::InitDefVals(HTMLValues &vals)
{
	vals[RFC_LOGO_HEIGHT] = HEIGHT_ZERO;
	vals[RFC_LOGO_OVERFLOW] = OVFL_HIDDEN;
	vals[RFC_MRCH_NAME_HEIGHT] = HEIGHT_ZERO;
	vals[RFC_MRCH_NAME_OVERFLOW] = OVFL_HIDDEN;
	vals[RFC_MRCH_NAME] = "";

	vals[RFC_MRCH_CUST_COPY] = "";
	vals[RFC_MRCH_CUST_COPY_HEIGHT] = HEIGHT_ZERO;
	vals[RFC_MRCH_CUST_COPY_OVERFLOW] = OVFL_HIDDEN;

	vals[RFC_DUP_COPY_HEIGHT] = HEIGHT_ZERO;
	vals[RFC_DUP_COPY_OVERFLOW] = OVFL_HIDDEN;
	vals[RFC_DEMO_COPY_HEIGHT] = HEIGHT_ZERO;
	vals[RFC_DEMO_COPY_OVERFLOW] = OVFL_HIDDEN;

	//vals[RFC_MERCH_DETAILS_HEIGHT] = HEIGHT_ZERO;
	//vals[RFC_MERCH_DETAILS_OVERFLOW] = OVFL_HIDDEN;
	vals[RFC_MERCH_ID_VAL] = "";
	vals[RFC_TERM_ID_VAL] = ""; 
	vals[RFC_BATCH_NUM_VAL] = "";
	vals[RFC_STAN_INV_OVERFLOW] = OVFL_HIDDEN;
	vals[RFC_STAN_INV_VAL] = "";
	vals[RFC_STAN_INV_SW_VER_OVERFLOW] = OVFL_HIDDEN;
	vals[RFC_STAN_INV_NAMEVAL] = "";
	vals[RFC_SW_VER_NAMEVAL] = "";
	vals[RFC_USER_ID_OVERFLOW] = OVFL_HIDDEN;
	vals[RFC_SRV_ID_OVERFLOW] = OVFL_HIDDEN;

	//vals[RFC_TRANS_TYPE_HEIGHT] = HEIGHT_ZERO;
	//vals[RFC_TRANS_TYPE_OVERFLOW] = OVFL_HIDDEN;
	//vals[RFC_TRANS_TYPE] = "";

	vals[RFC_OFFLINE_HEIGHT] = HEIGHT_ZERO;
	vals[RFC_OFFLINE_OVERFLOW] = OVFL_HIDDEN;

	vals[RFC_TRANS_DETAILS_HEIGHT] = HEIGHT_ZERO;
	vals[RFC_TRANS_DETAILS_OVERFLOW] = OVFL_HIDDEN;
	vals[RFC_TRANS_DETAILS_OBJ] = "";
	vals[RFC_TRANS_ITEM_NAME] = "";
	vals[RFC_TRANS_ITEM_VAL] = "";

	vals[RFC_EMV_DATA_OVERFLOW] = OVFL_HIDDEN;
	vals[RFC_EMV_DATA_OBJ] = "";
	vals[RFC_DATA_ITEM_NAME] = "";
	vals[RFC_DATA_ITEM_VAL] = "";

	vals[RFC_TRANS_TOTAL1_HEIGHT] = HEIGHT_ZERO;
	vals[RFC_TRANS_TOTAL1_OVERFLOW] = OVFL_HIDDEN;
	vals[RFC_TRANS_TOTAL1] = "";
	vals[RFC_TRANS_TOTAL1_VAL] = "";

	vals[RFC_TRANS_TOTAL2_HEIGHT] = HEIGHT_ZERO;
	vals[RFC_TRANS_TOTAL2_OVERFLOW] = OVFL_HIDDEN;
	vals[RFC_TRANS_TOTAL2] = "";
	vals[RFC_TRANS_TOTAL2_VAL] = "";


	vals[RFC_TRANS_TOTAL3_HEIGHT] = HEIGHT_ZERO;
	vals[RFC_TRANS_TOTAL3_OVERFLOW] = OVFL_HIDDEN;
	vals[RFC_TRANS_TOTAL3] = "";
	vals[RFC_TRANS_TOTAL3_VAL] = "";


	vals[RFC_TIPLINE_OVERFLOW] = OVFL_HIDDEN;
	vals[RFC_TOTAL_TIPLINE_OVERFLOW] = OVFL_HIDDEN;
	vals[RFC_SIGNLINE_OVERFLOW] = OVFL_HIDDEN;


	vals[RFC_TRANS_RES1_HEIGHT] = HEIGHT_ZERO;
	vals[RFC_TRANS_RES1_OVERFLOW] = OVFL_HIDDEN;
	vals[RFC_TRANS_RES1] = "";

	vals[RFC_TRANS_RES2_HEIGHT] = HEIGHT_ZERO;
	vals[RFC_TRANS_RES2_OVERFLOW] = OVFL_HIDDEN;
	vals[RFC_TRANS_RES2] = "";

	vals[RFC_FOOTER_OVERFLOW] = OVFL_HIDDEN;
	vals[RFC_FOOTER] = "";

	vals[RFC_FOOTER_LOGO_OVERFLOW] = OVFL_HIDDEN;

}
