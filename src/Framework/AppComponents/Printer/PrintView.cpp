#include "PrintView.h"
#include "ReportValues.h"
#include "stdlib.h"
#include <html/gui.h>
#include <html/prt.h>
#include <log/liblog.h>
#include <sstream>
#include "Framework\Core\Utilities\SystemUtils.h"
#include "Framework\Core\Utilities\util.h"
#include "Framework/Core/Communication/FTP_Com_Util.h"
#include "Framework\Core\Shared\Common.h"
#include "Framework\AppComponents\Acquirer\AcquirerTags.h"
#include "Framework\Presentation\Controllers\scrollableImageController.h"
#include "Framework/Presentation/Controllers/AlertYesNoViewController.h"
#include "Framework\Presentation\Controllers\AlertMessageViewController.h"
#include <sysinfo/sysinfo.h>
#include "Framework\AppComponents\Config\keys.h"
#include "Framework\AppComponents\AppComponents.h"
#include <sstream>
#define VAR(id) ReportHTMLVars::GetInstance()->GetVarName(ReportHTMLVars::##id)

void MerchantPrintInfo::Reset() {
	_strName = "";

	_strMID = "";
	_strTID = "";
	_strStanINV = "";
	_strBatchNum = "";
	_str_MPGS_BatchNo = "";


}

//PrinterView::PrinterView()
//{
//	htmlSourceFileName = "QNB_TRX_RCPT.html";//"Purchase.html";
//	InitDefVals(_vls);
//}
PrinterView::PrinterView(std::string aHTMLFile) {
	htmlSourceFileName = aHTMLFile;
	InitDefVals(_vls);
}
PrinterView::~PrinterView(void) {
}

void PrinterView::show() {
	DumpTransactionItems();
	DumpTransactionDetails();
	DumpIPNTransactionDetails();
	DumpTransactionDetailsUPG();
	DumpIssuerTotalsItems();
	OnBeforePrint();
	_DoPrint(_vls, htmlSourceFileName);
	OnAfterPrint();
}

void PrinterView::PrintToPNG() {
	DumpTransactionItems();
	OnBeforePrint();

//	DBGF_TRACE("printing file %s", htmlSourceFileName.c_str());
//
////	std::string paths[10]={"share","usr1","sys1","sys2","sys3","sys4","sys6","sys7","sys12","sys13"};
//
//
//	std::string PNGfile ="/mnt/flash/userdata/share/r.png";
//	//std::string PNGfile ="/mnt/flash/logs/share/r.png";
////	PNGfile.append(_vls[RFC_MERCH_ID_VAL]);
////	PNGfile.append("_");
////	PNGfile.append(_vls[RFC_TERM_ID_VAL]);
////	PNGfile.append(".png");
//
//
//	m_res = vfiprt::prtURL2PNG(PNGfile,320,_vls,htmlSourceFileName,false);
//
////	m_res = vfigui::uiURL2PNG(PNGfile.c_str(),320,480,_vls,htmlSourceFileName);
//	DBGF_TRACE("vfiprt::prtURL PNGfile:%s return %d",PNGfile.c_str(), m_res);
//
////	for(int i=0;i<10;i++)
////	{
////		PNGfile = "/mnt/flash/logs/"+paths[i]+"/r.png";
////		m_res = vfiprt::prtURL2PNG(PNGfile,320,_vls,htmlSourceFileName,false);
////
////		DBGF_TRACE("vfiprt::prtURL PNGfile:%s return %d",PNGfile.c_str(), m_res);
////	}
//
//
//	stConfiguration config;
//
////	FTPcomUtil ftpUtil(&config);
////	int ret = ftpUtil.FTP_PutFile(PNGfile);
////	DBGF_TRACE("ftpUtil.FTP_PutFile return %d", ret);
	DBGF_TRACE("printing file2PNG %s", htmlSourceFileName.c_str());

	std::string PNGfile = "/mnt/flash/logs/share/r.png";
	std::string PNG64file = "./flash/r64.png";
	//m_res = vfigui::uiURL2PNG(PNGfile.c_str(),320,480,vals,strReportName);
	//m_res = vfigui::uiURL2PNG(PNGfile.c_str(),320,480,vals,"testScreen.html");
	m_res = vfiprt::prtURL2PNG(PNGfile, 350, _vls, htmlSourceFileName, false);//vfiprt::prtURL2PNG(PNGfile,320,"testScreen.html",false);//
	DBGF_TRACE("printing file2PNG:%s result :%d", PNGfile.c_str(), m_res);

	if (m_res == 0) {
		m_res = utility::util::PNG2base64(PNGfile, PNG64file);
		DBGF_TRACE("printing PNG2base64:%s result :%d", PNG64file.c_str(),
				m_res);

	}

	OnAfterPrint();
}

int PrinterView::getPrintReceiptMode(){

	std::string sVal="";
	if (AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_PRINT_RECEIPT, sVal)==true) {
		if(sVal =="" || sVal =="NA")
			return 2;
		std::stringstream ss(sVal);
		int iVal;
		ss>>iVal;
		if(ss.fail() && !ss.eof()){
			return 2;
		}
		if(iVal <0 || iVal >2)
			return 2;
		return iVal;
	}

	return 2;
}

bool PrinterView::askPrintCopy() {
	/*int isPrinterAvailable = 0;
	 vfisysinfo::sysGetPropertyInt(vfisysinfo::SYS_PROP_PRINTER_AVAILABLE ,&isPrinterAvailable);
	 if(isPrinterAvailable == 0){
	 return false;
	 }*/
	int iReceiptMode = getPrintReceiptMode();
	if (isMerchantCopy){

		if(iReceiptMode == 0){
			generic::AlertYesNoViewController vc;
			vc.setTitle("Confirm Print");
			vc.setHeader("Confirmation");
			vc.setMessage("Print a Merchant Copy?");
			vc.setTimeout(15);
			vc.execute();

			DBGF_TRACE("getReturnType:  %d", vc.getReturnType());
			if (vc.getReturnType() != VC_EVT_RET_YES
					&& vc.getReturnType() != VC_EVT_RET_TIMEOUT) {
				return false;
			}
		}
		return true;
	}

	if(iReceiptMode == 0 || iReceiptMode==1 )
		return false;
	generic::AlertYesNoViewController vc;
	vc.setTitle("Confirm Print");
	vc.setHeader("Confirmation");
	vc.setMessage("Print a Customer Copy?");
	vc.setTimeout(15);
	vc.execute();

	DBGF_TRACE("getReturnType:  %d", vc.getReturnType());
	if (vc.getReturnType() == VC_EVT_RET_YES
			|| vc.getReturnType() == VC_EVT_RET_TIMEOUT) {
		return true;
	}
	return false;
}
bool PrinterView::_DoPrint(HTMLValues &vals, const std::string &strReportName) {
	DBGF_TRACE("printing file2PNG %s", strReportName.c_str());

	std::string PNGfile = "/mnt/flash/logs/share/r.png";
	std::string PNG64file = "./flash/r64.png";
	std::string PNG64file1 = "./r64.png";

	//m_res = vfigui::uiURL2PNG(PNGfile.c_str(),320,480,vals,strReportName);
	//m_res = vfigui::uiURL2PNG(PNGfile.c_str(),320,480,vals,"testScreen.html");
	m_res = vfiprt::prtURL2PNG(PNGfile, 350, vals, strReportName, false);//vfiprt::prtURL2PNG(PNGfile,320,"testScreen.html",false);//
	DBGF_TRACE("printing file2PNG:%s result :%d", PNGfile.c_str(), m_res);

	if (m_res == 0) {
		m_res = utility::util::PNG2base64(PNGfile, PNG64file);
		m_res = utility::util::PNG2base64(PNGfile, PNG64file1);

		DBGF_TRACE("printing PNG2base64:%s result :%d", PNG64file.c_str(),
				m_res);

		//generic::scrollableImageController rv("/mnt/flash/logs/share/r.png",strReportName);
		//rv.execute();
		if (strReportName == "SETT_RCPT.html") {
			std::string batchHistoryLoc =
					utility::util::getBatchHistoryLocation();
			remove(
					/*"/mnt/flash/logs/share/BatchHistory.png"*/batchHistoryLoc.c_str());
			std::string tempTrxName = _vls[RFC_TRANS_TYPE];
			std::string tempGP = _vls[RFC_BATCH_GP_NUMBER];
			_vls[RFC_TRANS_TYPE] = "Batch History";
			_vls[RFC_BATCH_GP_NUMBER] = "";
			m_res = vfiprt::prtURL2PNG(
			/*"/mnt/flash/logs/share/BatchHistory.png"*/batchHistoryLoc.c_str(),
					350, vals, strReportName, false);
			_vls[RFC_TRANS_TYPE] = tempTrxName;
			_vls[RFC_BATCH_GP_NUMBER] = tempGP;
		}
	}
//	return true;
	if (strReportName == "TRX_RCPT.html"
			|| strReportName == "TRX_RCPT_DCC.html") {
		if (!askPrintCopy()) {
			return true;
		}
	}

	DBGF_TRACE("printing file %s", strReportName.c_str());
	m_res = vfiprt::prtURL(vals, strReportName);
	DBGF_TRACE("vfiprt::prtURL return %d", m_res);
	return (m_res == vfiprt::PRT_OK || m_res == vfiprt::PRT_BUSY);
	//return true ;
}

void PrinterView::wait() {
	m_res = vfiprt::prtWait();
}

int PrinterView::getLastError(std::string& errMsg) {
	if (m_res != vfiprt::PRT_OK) {
		switch (m_res) {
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

void PrinterView::SetMerchantInfo(MerchantPrintInfo *pInfo) {

	_vls[RFC_MRCH_NAME] = pInfo->_strName;

	_vls[RFC_MRCH_NAME_ONLY] = pInfo->_strMerchNameOnly; //--EMAD--171220--

	if (!pInfo->_strMID.empty())
		_vls[RFC_MERCH_ID_VAL] = pInfo->_strMID;

	if (!pInfo->_str_QR_MID.empty()) {
		_vls[RFC_QR_MERCH_ID_VAL] = pInfo->_str_QR_MID;
		_vls[RFC_QR_MERCH_DETAILS_OVERFLOW] = OVFL_VISIBLE;
	}

	if (!pInfo->_strTID.empty())
		_vls[RFC_TERM_ID_VAL] = pInfo->_strTID;

	if (!pInfo->_str_QR_TID.empty()) {
		_vls[RFC_QR_TERM_ID_VAL] = pInfo->_str_QR_TID;
		_vls[RFC_QR_MERCH_DETAILS_OVERFLOW] = OVFL_VISIBLE;
	}

	if (!pInfo->_strUserID.empty()) {
		_vls[RFC_USER_ID_OVERFLOW] = OVFL_VISIBLE;
		_vls[RFC_USER_ID_VAL] = pInfo->_strUserID;
	}
	if (!pInfo->_strBatchNum.empty()) {
			_vls[RFC_BATCH_NUM_VAL_OVERFLOW] = OVFL_VISIBLE;
			_vls[RFC_BATCH_NUM_VAL] = pInfo->_strBatchNum;
	}
	//--EMAD--290822-- MPGS
	std::string defaultTrx="0";
	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_DEFTRX,defaultTrx);
	if(defaultTrx =="2"){
	if (!pInfo->_str_MPGS_BatchNo.empty()) {
			_vls[RFC_MPGS_BATCH_NO_OVERFLOW] = OVFL_VISIBLE;
			_vls[RFC_MPGS_BATCH_NO_LBL]="MPGS BATCH NO";
			_vls[RFC_MPGS_BATCH_NO_VAL] = pInfo->_str_MPGS_BatchNo;
		}
	}


	if (pInfo->_strSWVersion.empty()) {
		_vls[RFC_STAN_INV_OVERFLOW] = OVFL_VISIBLE;
		_vls[RFC_STAN_INV_VAL] = pInfo->_strStanINV;
	} else {
		_vls[RFC_STAN_INV_SW_VER_OVERFLOW] = OVFL_VISIBLE;
		_vls[RFC_STAN_INV_NAMEVAL] = pInfo->_strStanINV;
		_vls[RFC_SW_VER_NAMEVAL] = pInfo->_strSWVersion;
	}
}

void PrinterView::SetServerID(const std::string &strServerID) {
	ShowTag(true, "", RFC_SRV_ID_OVERFLOW);
	_vls[RFC_SRV_ID_VAL] = strServerID;
}

void PrinterView::SetDateTime(const std::string &strDate,
		const std::string &strTime) {
	_vls[RFC_DATE_VAL] = strDate;
	_vls[RFC_TIME_VAL] = strTime;
}

void PrinterView::SetCurrneySymbole(const std::string &strSymbol) {
	_vls[RFC_CURRENCY_SYMBOL] = strSymbol;
}

void PrinterView::SetSoftwareVersion(const std::string &ver) {
	_vls[RFC_SOFTWARE_VERSION] = ver;
}

void PrinterView::SetGPNumner(const std::string &sGPNumber) {
	_vls[RFC_BATCH_GP_NUMBER] = "GB " + _vls[RFC_BATCH_NUM_VAL] + " ACCEPTED";
}
void PrinterView::SetCardNum(const std::string &strCardNum) {
	ShowTag(true, "", RFC_CARD_NUM_OVERFLOW);

	_vls[RFC_CARDNUM_VAL] = strCardNum;
}
void PrinterView::SetCadrName_Exp(const std::string &strCardName,
		const std::string &strExp) {
	ShowTag(true, "", RFC_CARD_NAME_EXP_OVERFLOW);
	_vls[RFC_CARDNAME_VAL] = strCardName;
	_vls[RFC_CARDEXP_VAL] = strExp;
}

void PrinterView::SetEnrtryMode(const std::string &strEntryMode) {
	ShowTag(true, "", RFC_ENTRYMODE_OVERFLOW);
	_vls[RFC_ENTRY_MODE_VAL] = strEntryMode;
}
void PrinterView::SetAuthCode(const std::string &strAuthCodeLbl,
		const std::string &strAuthCode) {
	ShowTag(true, "", RFC_AUTHCODE_OVERFLOW);
	_vls[RFC_AUTHCODE_LBL] = strAuthCodeLbl;
	_vls[RFC_AUTHCODE_VAL] = strAuthCode;
}
//--EMAD--130623--
void PrinterView::SetMPGSTrxID(const std::string &strMPGStrxid) {
	ShowTag(true, "", RFC_MPGS_TRX_ID_OVERFLOW);
	_vls[RFC_MPGS_TRX_ID_LBL] = "MPGS TRX ID";
	_vls[RFC_MPGS_TRX_ID_VAL] = strMPGStrxid;
}
void PrinterView::SetMPGSOrderID(const std::string &strMPGSordid) {
	ShowTag(true, "", RFC_MPGS_ORD_ID_OVERFLOW);
	_vls[RFC_MPGS_ORD_ID_LBL] = "MPGS ORDER ID";
	_vls[RFC_MPGS_ORD_ID_VAL] = strMPGSordid;
}

void PrinterView::SetMPGSRcptNO(const std::string &strMPGStrxid) {
	ShowTag(true, "", RFC_MPGS_RCPT_NO_OVERFLOW);
	_vls[RFC_MPGS_RCPT_NO_LBL] = "MPGS RCPT NO";
	_vls[RFC_MPGS_RCPT_NO_VAL] = strMPGStrxid;
}

void PrinterView::SetMPGSBatchNo(const std::string &strMPGStrxid) {
	ShowTag(true, "", RFC_MPGS_BATCH_NO_OVERFLOW);
	_vls[RFC_MPGS_BATCH_NO_LBL] = "MPGS BATCH NO";
	_vls[RFC_MPGS_BATCH_NO_VAL] = strMPGStrxid;
}


void PrinterView::SetCardHolderName(const std::string &strCardHolder) {
	ShowTag(true, "", RFC_CARDHOLDER_OVERFLOW);
	_vls[RFC_CARDHOLDER_VAL] = strCardHolder;
}

void PrinterView::SetInstallmentName(const std::string &strInstallmentName) {
	ShowTag(true, "", RFC_INSTALLMENT_OVERFLOW);
	_vls[RFC_CAMP_VAL] = strInstallmentName;
}

void PrinterView::SetInstallmentPeriod(
		const std::string &strInstallmentPeriod) {
	ShowTag(true, "", RFC_INSTALLMENT_OVERFLOW);
	_vls[RFC_INST_VAL] = strInstallmentPeriod;
}

void PrinterView::SetInstallmentCancellationFees(
		const std::string &strInstallmentCancellationFees) {
	ShowTag(true, "", RFC_INSTALLMENT_CANCEL_OVERFLOW);
	_vls[RFC_CANCEL_VAL] = strInstallmentCancellationFees;
}

void PrinterView::SetCustomerDisclaimer1(
		const std::string &strCustomerDisclaimer1) {
	ShowTag(true, "", RFC_CUSTOMER_DISCLAIMER_OVERFLOW1);
	_vls[RFC_CUSTOMER_DISCLAIMER1] = strCustomerDisclaimer1;
}

void PrinterView::SetCustomerDisclaimer2(
		const std::string &strCustomerDisclaimer2) {
	ShowTag(true, "", RFC_CUSTOMER_DISCLAIMER_OVERFLOW2);
	_vls[RFC_CUSTOMER_DISCLAIMER2] = strCustomerDisclaimer2;
}
void PrinterView::SetMerchantCustCopyIndicator(bool bMerchantCopy) {
	ShowTag(true, RFC_MRCH_CUST_COPY_HEIGHT, RFC_MRCH_CUST_COPY_OVERFLOW);
	_vls[RFC_MRCH_CUST_COPY] =
			bMerchantCopy ? "MERCHANT COPY" : "CUSTOMER COPY";
	DBGF_TRACE("copy :%s", _vls[RFC_MRCH_CUST_COPY].c_str());
	isMerchantCopy = bMerchantCopy;
}

void PrinterView::SetTransactionType(const std::string &strTT) {
	//ShowTag(true, RFC_TRANS_TYPE_HEIGHT, RFC_TRANS_TYPE_OVERFLOW);
	_vls[RFC_TRANS_TYPE] = strTT;
}

void PrinterView::SetBatchTime(const std::string &strTT,
		const std::string &strTL) {
	//ShowTag(true, RFC_TRANS_TYPE_HEIGHT, RFC_TRANS_TYPE_OVERFLOW);
	_vls[RFC_BATCH_OPEN_TIME] = "First: " + strTT;
	if (strTT != strTL)
		_vls[RFC_BATCH_LAST_TIME] = "Last: " + strTL;
	else
		_vls[RFC_BATCH_LAST_TIME] = "";
}

void PrinterView::SetTransactionRes1(const std::string &strRes) {
	ShowTag(true, RFC_TRANS_RES1_HEIGHT, RFC_TRANS_RES1_OVERFLOW);
	_vls[RFC_TRANS_RES1] = strRes;
}

void PrinterView::SetTransactionRes2(const std::string &strRes) {
	ShowTag(true, RFC_TRANS_RES2_HEIGHT, RFC_TRANS_RES2_OVERFLOW);
	_vls[RFC_TRANS_RES2] = strRes;
}

void PrinterView::SetTransactionRes3(const std::string &strRes,
		bool invBkgrnd) {
	ShowTag(true, "", RFC_TRANS_RES3_OVERFLOW);
	_vls[RFC_TRANS_RES3] = strRes;
	_vls[RFC_TRANS_RES3_CLASS] = invBkgrnd ? INV_STYLE_CLASS : DEF_RESULT_CLASS;
}

void PrinterView::SetDCC1(const std::string &exchange, const std::string fees,
		const std::string &currency) {
	ShowTag(true, RFC_TRANS_DCC1_HEIGHT, RFC_TRANS_DCC1_OVERFLOW);
	_vls[RFC_TRANS_EXCHANGE] = "EXCHANGE RATE:";
	_vls[RFC_TRANS_EXCHANGE_VAL] = exchange;

	_vls[RFC_TRANS_CURR_CONV] = "Currency Conversion Fee:";
	_vls[RFC_TRANS_CURR_CONV_VAL] = fees + " %";

	_vls[RFC_TRANS_CURR] = "Trasnaction Currency:";
	_vls[RFC_TRANS_CURR_VAL] = currency;

}

void PrinterView::SetDCC2(const std::string &footer1,
		const std::string footer1Common, const std::string footer2) {
	ShowTag(true, RFC_TRANS_DCC2_HEIGHT, RFC_TRANS_DCC2_OVERFLOW);
	_vls[RFC_TRANS_DCC_FOOTER1] = footer1;
	_vls[RFC_TRANS_DCC_FOOTER1_COMMON] = footer1Common;
	_vls[RFC_TRANS_DCC_FOOTER2] = footer2;

	//ShowTag(true, "", RFC_DCC_LOGO_OVERFLOW);
	//_vls[RFC_DCC_LOGO] = "DCC_Logo.png" ;
}

void PrinterView::SetTotal1(const std::string &strName,
		const std::string &strVal) {
	ShowTag(true, RFC_TRANS_TOTAL1_HEIGHT, RFC_TRANS_TOTAL1_OVERFLOW);
	_vls[RFC_TRANS_TOTAL1] = strName;
	_vls[RFC_TRANS_TOTAL1_VAL] = strVal;
}

void PrinterView::SetTotal2(const std::string &strName,
		const std::string &strVal) {
	ShowTag(true, RFC_TRANS_TOTAL2_HEIGHT, RFC_TRANS_TOTAL2_OVERFLOW);
	_vls[RFC_TRANS_TOTAL2] = strName;
	_vls[RFC_TRANS_TOTAL2_VAL] = strVal;
}

void PrinterView::SetTotal3(const std::string &strName,
		const std::string &strVal) {
	ShowTag(true, RFC_TRANS_TOTAL3_HEIGHT, RFC_TRANS_TOTAL3_OVERFLOW);
	_vls[RFC_TRANS_TOTAL3] = strName;
	_vls[RFC_TRANS_TOTAL3_VAL] = strVal;
}

void PrinterView::SetFooter(const std::string &strVal) {
	ShowTag(true, "", RFC_FOOTER_OVERFLOW);
	_vls[RFC_FOOTER] = strVal;

}

void PrinterView::ShowLogo(bool bShow) {
	ShowTag(bShow, RFC_LOGO_HEIGHT, RFC_LOGO_OVERFLOW);
}

void PrinterView::ShowFooterLogo(bool bShow) {
	ShowTag(bShow, "", RFC_FOOTER_LOGO_OVERFLOW);
}

void PrinterView::ShowTipLine(bool bShow) {
	ShowTag(bShow, "", RFC_TIPLINE_OVERFLOW);
}

void PrinterView::ShowTotalLine(bool bShow) {
	ShowTag(bShow, "", RFC_TOTAL_TIPLINE_OVERFLOW);
}

void PrinterView::ShowSignLine(bool bShow) {
	ShowTag(bShow, "", RFC_SIGNLINE_OVERFLOW);
}

void PrinterView::ShowSignCapLine(bool bShow) {
	ShowTag(bShow, "", RFC_SIGNCAPLINE_OVERFLOW);
}
void PrinterView::ShowTotal3(bool bShow) {
	ShowTag(bShow, "", RFC_TRANS_TOTAL3_OVERFLOW);
}

void PrinterView::ShowMerchantInfo(bool bShow) {
	//NAME AND ADDRESS
	ShowTag(bShow, RFC_MRCH_NAME_HEIGHT, RFC_MRCH_NAME_OVERFLOW);

	//DETAILS
//	ShowTag(bShow, RFC_MERCH_DETAILS_HEIGHT, RFC_MERCH_DETAILS_OVERFLOW);
}

void PrinterView::ShowCopyIndicator(bool bShow) {
	ShowTag(bShow, RFC_MRCH_CUST_COPY_HEIGHT, RFC_MRCH_CUST_COPY_OVERFLOW);
}

void PrinterView::ShowDuplicateCopyIndicator(bool bShow) {
	ShowTag(bShow, "", RFC_DUP_COPY_OVERFLOW);
}

void PrinterView::ShowTag(bool bShow, const char *HeightVal,
		const char *OverflowVal) {
	_vls[HeightVal] = bShow ? HEIGHT_AUTO : HEIGHT_ZERO;
	_vls[OverflowVal] = bShow ? OVFL_VISIBLE : OVFL_HIDDEN;
}

void PrinterView::AddTrxDetails(std::string receiptNum, std::string trxDateTime,
		std::string cardNum, std::string ExpDate, std::string TrxName,
		std::string amount, std::string ahuthCode, std::string RRN) {

	std::string stan = "";
	for (int i = receiptNum.size(); i < 6; i++)
		stan += "0";
	trxDetails.push_back(stan + receiptNum + " " + trxDateTime);
	cardNum.replace(6, 6, "******");

	ExpDate.replace(0, 2, "**");
	ExpDate.replace(2, 2, "**");

	std::string strOut = "";
	strOut.append(ExpDate, 2, 2);
	strOut.append("/");
	strOut.append(ExpDate, 0, 2);

	trxDetails.push_back(cardNum + " " + strOut);
	trxDetails.push_back(TrxName + " " + ahuthCode + " " + amount);
	trxDetails.push_back("RRN: " + RRN);
	trxDetails.push_back("<p align=\"center\">------------------------</p>");
}

void PrinterView::AddTrxDetails(const std::vector<std::string>& data) {

	for (int i = 0; i < data.size(); i++) {
		trxDetails.push_back(data[i]);
	}
	trxDetails.push_back("<p align=\"center\">------------------------</p>");
}

void PrinterView::AddConfigService(std::string service, bool addPadding) {

	trxDetails.push_back(service);
	if (addPadding)
		trxDetails.push_back("<br>");
}
void PrinterView::AddssuersTotals(journal::VFIIssuerTotals &aIssuerTotals) {
	common::Amount amount;
	StringStringPairList lIssuerData;
	StringStringPair lpair;
	std::string issuerLabel = aIssuerTotals.GetIssuerLabel();
	lpair = std::make_pair(aIssuerTotals.GetIssuerLabel(),
			std::make_pair("", ""));
	DBGF_TRACE("AddssuersTotals lpair 1:%s 2:%s 3:%s", lpair.first.c_str(),
			lpair.second.first.c_str(), lpair.second.second.c_str());

	lIssuerData.push_back(
			std::make_pair(aIssuerTotals.GetIssuerLabel(),
					std::make_pair("", "")));

	if (0 < aIssuerTotals.GetSaleCount() && issuerLabel != "DCC Grand Totals") {
		amount = aIssuerTotals.GetSaleAmount() - aIssuerTotals.GetDiscountAmount(common::PURCHASE);
		lIssuerData.push_back(
				std::make_pair("Sale",
						std::make_pair(
								utility::util::intToString(
										(int32_t) aIssuerTotals.GetSaleCount(),
										0),
								amount.GetFormattedValue(
										common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE))));

		lpair = std::make_pair("Sale",
				std::make_pair(
						utility::util::intToString(
								(int32_t) aIssuerTotals.GetSaleCount(), 0),
						amount.GetFormattedValue(
								common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE)));
		DBGF_TRACE("AddssuersTotals Sale lpair 1:%s 2:%s 3:%s",
				lpair.first.c_str(), lpair.second.first.c_str(),
				lpair.second.second.c_str());

	}

	if (0 < aIssuerTotals.GetSaleDCCCount() && issuerLabel != "Grand Totals") {
		amount = aIssuerTotals.GetSaleDCCAmount();
		lIssuerData.push_back(
				std::make_pair("SaleDCC",
						std::make_pair(
								utility::util::intToString(
										(int32_t) aIssuerTotals.GetSaleDCCCount(),
										0),
								amount.GetFormattedValue(
										common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE))));

		lpair = std::make_pair("SaleDCC",
				std::make_pair(
						utility::util::intToString(
								(int32_t) aIssuerTotals.GetSaleDCCCount(), 0),
						amount.GetFormattedValue(
								common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE)));
		DBGF_TRACE("AddssuersTotals SaleDCC lpair 1:%s 2:%s 3:%s",
				lpair.first.c_str(), lpair.second.first.c_str(),
				lpair.second.second.c_str());

	}

	if (0 < aIssuerTotals.GetVoidSaleCount()
			&& issuerLabel != "DCC Grand Totals") {
		long long amountValue = 0LL;
		aIssuerTotals.GetVoidSaleAmount().GetValue(amountValue);
		amount = common::Amount((long long) (-1) * amountValue);
		lIssuerData.push_back(
				std::make_pair("Void Sale",
						std::make_pair(
								utility::util::intToString(
										(int32_t) aIssuerTotals.GetVoidSaleCount(),
										0),
								amount.GetFormattedValue(
										common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE))));

		lpair =
				std::make_pair("Void Sale",
						std::make_pair(
								utility::util::intToString(
										(int32_t) aIssuerTotals.GetVoidSaleCount(),
										0),
								std::string("-")
										+ amount.GetFormattedValue(
												common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE)));
		DBGF_TRACE("AddssuersTotals Void Sale lpair 1:%s 2:%s 3:%s",
				lpair.first.c_str(), lpair.second.first.c_str(),
				lpair.second.second.c_str());

	}

	if (0 < aIssuerTotals.GetVoidSaleDCCCount()
			&& issuerLabel != "Grand Totals") {
		long long amountValue = 0LL;
		aIssuerTotals.GetVoidSaleDCCAmount().GetValue(amountValue);
		amount = common::Amount((long long) (-1) * amountValue);
		lIssuerData.push_back(
				std::make_pair("Void SaleDCC",
						std::make_pair(
								utility::util::intToString(
										(int32_t) aIssuerTotals.GetVoidSaleDCCCount(),
										0),
								amount.GetFormattedValue(
										common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE))));

		lpair =
				std::make_pair("Void SaleDCC",
						std::make_pair(
								utility::util::intToString(
										(int32_t) aIssuerTotals.GetVoidSaleDCCCount(),
										0),
								std::string("-")
										+ amount.GetFormattedValue(
												common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE)));
		DBGF_TRACE("AddssuersTotals Void SaleDCC lpair 1:%s 2:%s 3:%s",
				lpair.first.c_str(), lpair.second.first.c_str(),
				lpair.second.second.c_str());

	}

	if (0 < aIssuerTotals.GetOfflineCount()
			&& issuerLabel != "DCC Grand Totals") {
		amount = aIssuerTotals.GetOfflineAmount() - aIssuerTotals.GetDiscountAmount(common::PURCHASE_OFFLINE);
		lIssuerData.push_back(
				std::make_pair("Offline Sale",
						std::make_pair(
								utility::util::intToString(
										(int32_t) aIssuerTotals.GetOfflineCount(),
										0),
								amount.GetFormattedValue(
										common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE))));

		lpair = std::make_pair("Offline Sale",
				std::make_pair(
						utility::util::intToString(
								(int32_t) aIssuerTotals.GetOfflineCount(), 0),
						amount.GetFormattedValue(
								common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE)));
		DBGF_TRACE("AddssuersTotals Offline Sale lpair 1:%s 2:%s 3:%s",
				lpair.first.c_str(), lpair.second.first.c_str(),
				lpair.second.second.c_str());

	}

	if (0 < aIssuerTotals.GetOfflineDCCCount()
			&& issuerLabel != "Grand Totals") {
		amount = aIssuerTotals.GetOfflineDCCAmount();
		lIssuerData.push_back(
				std::make_pair("Offline SaleDCC",
						std::make_pair(
								utility::util::intToString(
										(int32_t) aIssuerTotals.GetOfflineDCCCount(),
										0),
								amount.GetFormattedValue(
										common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE))));

		lpair = std::make_pair("Offline SaleDCC",
				std::make_pair(
						utility::util::intToString(
								(int32_t) aIssuerTotals.GetOfflineDCCCount(),
								0),
						amount.GetFormattedValue(
								common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE)));
		DBGF_TRACE("AddssuersTotals Offline SaleDCC lpair 1:%s 2:%s 3:%s",
				lpair.first.c_str(), lpair.second.first.c_str(),
				lpair.second.second.c_str());

	}

	if (0 < aIssuerTotals.GetVoidOfflineCount()
			&& issuerLabel != "DCC Grand Totals") {
		long long amountValue = 0LL;
		aIssuerTotals.GetVoidOfflineAmount().GetValue(amountValue);
		amount = common::Amount((long long) (-1) * amountValue);
		lIssuerData.push_back(
				std::make_pair("Void Offline Sale",
						std::make_pair(
								utility::util::intToString(
										(int32_t) aIssuerTotals.GetVoidOfflineCount(),
										0),
								amount.GetFormattedValue(
										common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE))));

		lpair =
				std::make_pair("Void Offline Sale",
						std::make_pair(
								utility::util::intToString(
										(int32_t) aIssuerTotals.GetVoidOfflineCount(),
										0),
								std::string("-")
										+ amount.GetFormattedValue(
												common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE)));
		DBGF_TRACE("AddssuersTotals Void Offline Sale lpair 1:%s 2:%s 3:%s",
				lpair.first.c_str(), lpair.second.first.c_str(),
				lpair.second.second.c_str());
	}

	if (0 < aIssuerTotals.GetVoidOfflineDCCCount()
			&& issuerLabel != "Grand Totals") {
		long long amountValue = 0LL;
		aIssuerTotals.GetVoidOfflineDCCAmount().GetValue(amountValue);
		amount = common::Amount((long long) (-1) * amountValue);
		lIssuerData.push_back(
				std::make_pair("Void Offline SaleDCC",
						std::make_pair(
								utility::util::intToString(
										(int32_t) aIssuerTotals.GetVoidOfflineDCCCount(),
										0),
								amount.GetFormattedValue(
										common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE))));

		lpair =
				std::make_pair("Void Offline SaleDCC",
						std::make_pair(
								utility::util::intToString(
										(int32_t) aIssuerTotals.GetVoidOfflineDCCCount(),
										0),
								std::string("-")
										+ amount.GetFormattedValue(
												common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE)));
		DBGF_TRACE("AddssuersTotals Void Offline SaleDCC lpair 1:%s 2:%s 3:%s",
				lpair.first.c_str(), lpair.second.first.c_str(),
				lpair.second.second.c_str());
	}

	if (0 < aIssuerTotals.GetInstallmentCount()
			&& issuerLabel != "DCC Grand Totals") {
		amount = aIssuerTotals.GetInstallmentAmount();
		lIssuerData.push_back(
				std::make_pair("Installment",
						std::make_pair(
								utility::util::intToString(
										(int32_t) aIssuerTotals.GetInstallmentCount(),
										0),
								amount.GetFormattedValue(
										common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE))));

		lpair = std::make_pair("Installment",
				std::make_pair(
						utility::util::intToString(
								(int32_t) aIssuerTotals.GetInstallmentCount(),
								0),
						amount.GetFormattedValue(
								common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE)));
		DBGF_TRACE("AddssuersTotals Installment lpair 1:%s 2:%s 3:%s",
				lpair.first.c_str(), lpair.second.first.c_str(),
				lpair.second.second.c_str());

	}

	if (0 < aIssuerTotals.GetVoidInstallmentCount()
			&& issuerLabel != "DCC Grand Totals") {
		long long amountValue = 0LL;
		aIssuerTotals.GetVoidInstallmentAmount().GetValue(amountValue);
		amount = common::Amount((long long) (-1) * amountValue);
		lIssuerData.push_back(
				std::make_pair("Void Installment",
						std::make_pair(
								utility::util::intToString(
										(int32_t) aIssuerTotals.GetVoidInstallmentCount(),
										0),
								amount.GetFormattedValue(
										common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE))));

		lpair =
				std::make_pair("Void Installment",
						std::make_pair(
								utility::util::intToString(
										(int32_t) aIssuerTotals.GetVoidInstallmentCount(),
										0),
								std::string("-")
										+ amount.GetFormattedValue(
												common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE)));
		DBGF_TRACE("AddssuersTotals Void Installment lpair 1:%s 2:%s 3:%s",
				lpair.first.c_str(), lpair.second.first.c_str(),
				lpair.second.second.c_str());
	}

	//installment CID
	if (0 < aIssuerTotals.GetInstallmentCountCID()
			&& (issuerLabel != "DCC Grand Totals" && issuerLabel != "MASTERCARD"
					&& issuerLabel != "VISA" && issuerLabel != "MEEZA"
					&& issuerLabel != "AMEX" && issuerLabel != "DINERS")) {
		amount = aIssuerTotals.GetInstallmentAmountCID();
		lIssuerData.push_back(
				std::make_pair("Installment",
						std::make_pair(
								utility::util::intToString(
										(int32_t) aIssuerTotals.GetInstallmentCountCID(),
										0),
								amount.GetFormattedValue(
										common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE))));

		lpair =
				std::make_pair("Installment",
						std::make_pair(
								utility::util::intToString(
										(int32_t) aIssuerTotals.GetInstallmentCountCID(),
										0),
								amount.GetFormattedValue(
										common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE)));
		DBGF_TRACE("AddssuersTotals Installment lpair 1:%s 2:%s 3:%s",
				lpair.first.c_str(), lpair.second.first.c_str(),
				lpair.second.second.c_str());

		amount = aIssuerTotals.GetInstallmentFeesAmountCID();
		long long int amt =0;
		amount.GetValue(amt);
		if(amt != 0){

			lIssuerData.push_back(
					std::make_pair("Fees",
							std::make_pair(
									utility::util::intToString(
											(int32_t) aIssuerTotals.GetInstallmentFeesCountCID(),
											0),
									amount.GetFormattedValue(
											common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE))));

			lpair =
					std::make_pair("Fees",
							std::make_pair(
									utility::util::intToString(
											(int32_t) aIssuerTotals.GetInstallmentFeesCountCID(),
											0),
									amount.GetFormattedValue(
											common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE)));
			DBGF_TRACE("AddssuersTotals Installment Fees lpair 1:%s 2:%s 3:%s",
					lpair.first.c_str(), lpair.second.first.c_str(),
					lpair.second.second.c_str());
		}

	}

	if (0 < aIssuerTotals.GetVoidInstallmentCountCID()
			&& (issuerLabel != "DCC Grand Totals" && issuerLabel != "MASTERCARD"
					&& issuerLabel != "VISA" && issuerLabel != "MEEZA"
					&& issuerLabel != "AMEX" && issuerLabel != "DINERS")) {
		long long amountValue = 0LL;
		aIssuerTotals.GetVoidInstallmentAmountCID().GetValue(amountValue);
		amount = common::Amount((long long) (-1) * amountValue);
		lIssuerData.push_back(
				std::make_pair("Void Installment",
						std::make_pair(
								utility::util::intToString(
										(int32_t) aIssuerTotals.GetVoidInstallmentCountCID(),
										0),
								amount.GetFormattedValue(
										common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE))));

		lpair =
				std::make_pair("Void Installment",
						std::make_pair(
								utility::util::intToString(
										(int32_t) aIssuerTotals.GetVoidInstallmentCountCID(),
										0),
								std::string("-")
										+ amount.GetFormattedValue(
												common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE)));
		DBGF_TRACE("AddssuersTotals Void Installment lpair 1:%s 2:%s 3:%s",
				lpair.first.c_str(), lpair.second.first.c_str(),
				lpair.second.second.c_str());




		aIssuerTotals.GetVoidInstallmentFeesAmountCID().GetValue(amountValue);

		if(amountValue != 0){
			amount = common::Amount((long long) (-1) * amountValue);
			lIssuerData.push_back(
					std::make_pair("Void Fees",
							std::make_pair(
									utility::util::intToString(
											(int32_t) aIssuerTotals.GetVoidInstallmentFeesCountCID(),
											0),
									amount.GetFormattedValue(
											common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE))));

			lpair =
					std::make_pair("Void Fees",
							std::make_pair(
									utility::util::intToString(
											(int32_t) aIssuerTotals.GetVoidInstallmentFeesCountCID(),
											0),
									std::string("-")
											+ amount.GetFormattedValue(
													common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE)));
			DBGF_TRACE("AddssuersTotals Void Fees lpair 1:%s 2:%s 3:%s",
					lpair.first.c_str(), lpair.second.first.c_str(),
					lpair.second.second.c_str());
		}
	}


	//installment Refund CID
		if (0 < aIssuerTotals.GetInstallmentRefundCountCID()
				&& (issuerLabel != "DCC Grand Totals" && issuerLabel != "MASTERCARD"
						&& issuerLabel != "VISA" && issuerLabel != "MEEZA"
						&& issuerLabel != "AMEX" && issuerLabel != "DINERS")) {
			amount = aIssuerTotals.GetInstallmentRefundAmountCID();
			lIssuerData.push_back(
					std::make_pair("Refund",
							std::make_pair(
									utility::util::intToString(
											(int32_t) aIssuerTotals.GetInstallmentRefundCountCID(),
											0),
									amount.GetFormattedValue(
											common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE))));

			lpair =
					std::make_pair("Refund",
							std::make_pair(
									utility::util::intToString(
											(int32_t) aIssuerTotals.GetInstallmentRefundCountCID(),
											0),
									amount.GetFormattedValue(
											common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE)));
			DBGF_TRACE("AddssuersTotals Installment Refund lpair 1:%s 2:%s 3:%s",
					lpair.first.c_str(), lpair.second.first.c_str(),
					lpair.second.second.c_str());

			amount = aIssuerTotals.GetInstallmentRefundFeesAmountCID();
			long long int amt =0;
			amount.GetValue(amt);
			if(amt != 0){

				lIssuerData.push_back(
						std::make_pair("Refund Fees",
								std::make_pair(
										utility::util::intToString(
												(int32_t) aIssuerTotals.GetInstallmentRefundFeesCountCID(),
												0),
										amount.GetFormattedValue(
												common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE))));

				lpair =
						std::make_pair("Refund Fees",
								std::make_pair(
										utility::util::intToString(
												(int32_t) aIssuerTotals.GetInstallmentRefundFeesCountCID(),
												0),
										amount.GetFormattedValue(
												common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE)));
				DBGF_TRACE("AddssuersTotals Installment Refund Fees lpair 1:%s 2:%s 3:%s",
						lpair.first.c_str(), lpair.second.first.c_str(),
						lpair.second.second.c_str());
			}

		}

		if (0 < aIssuerTotals.GetVoidInstallmentRefundCountCID()
					&& (issuerLabel != "DCC Grand Totals" && issuerLabel != "MASTERCARD"
							&& issuerLabel != "VISA" && issuerLabel != "MEEZA"
							&& issuerLabel != "AMEX" && issuerLabel != "DINERS")) {
				long long amountValue = 0LL;
				aIssuerTotals.GetVoidInstallmentRefundAmountCID().GetValue(amountValue);
				amount = common::Amount((long long) (-1) * amountValue);
				lIssuerData.push_back(
						std::make_pair("Void Refund",
								std::make_pair(
										utility::util::intToString(
												(int32_t) aIssuerTotals.GetVoidInstallmentRefundCountCID(),
												0),
										amount.GetFormattedValue(
												common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE))));

				lpair =
						std::make_pair("Void Refund",
								std::make_pair(
										utility::util::intToString(
												(int32_t) aIssuerTotals.GetVoidInstallmentRefundCountCID(),
												0),
										std::string("-")
												+ amount.GetFormattedValue(
														common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE)));
				DBGF_TRACE("AddssuersTotals Void Installment lpair 1:%s 2:%s 3:%s",
						lpair.first.c_str(), lpair.second.first.c_str(),
						lpair.second.second.c_str());




				aIssuerTotals.GetVoidInstallmentRefundFeesAmountCID().GetValue(amountValue);

				if(amountValue != 0){
					amount = common::Amount((long long) (-1) * amountValue);
					lIssuerData.push_back(
							std::make_pair("Void R Fees",
									std::make_pair(
											utility::util::intToString(
													(int32_t) aIssuerTotals.GetVoidInstallmentRefundFeesCountCID(),
													0),
											amount.GetFormattedValue(
													common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE))));

					lpair =
							std::make_pair("Void R Fees",
									std::make_pair(
											utility::util::intToString(
													(int32_t) aIssuerTotals.GetVoidInstallmentRefundFeesCountCID(),
													0),
											std::string("-")
													+ amount.GetFormattedValue(
															common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE)));
					DBGF_TRACE("AddssuersTotals Void Fees lpair 1:%s 2:%s 3:%s",
							lpair.first.c_str(), lpair.second.first.c_str(),
							lpair.second.second.c_str());
				}
			}

	if (0 < aIssuerTotals.GetRefundCount()
			&& issuerLabel != "DCC Grand Totals") {
		long long amountValue = 0LL;
		aIssuerTotals.GetRefundAmount().GetValue(amountValue);
		amount = common::Amount((long long) (-1) * amountValue);
		lIssuerData.push_back(
				std::make_pair("Refund",
						std::make_pair(
								utility::util::intToString(
										(int32_t) aIssuerTotals.GetRefundCount(),
										0),
								amount.GetFormattedValue(
										common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE))));

		lpair = std::make_pair("Refund",
				std::make_pair(
						utility::util::intToString(
								(int32_t) aIssuerTotals.GetRefundCount(), 0),
						amount.GetFormattedValue(
								common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE)));
		DBGF_TRACE("AddssuersTotals lpair 1:%s 2:%s 3:%s", lpair.first.c_str(),
				lpair.second.first.c_str(), lpair.second.second.c_str());
	}
	if (0 < aIssuerTotals.GetRefundDCCCount()
			&& issuerLabel != "Grand Totals") {
		long long amountValue = 0LL;
		aIssuerTotals.GetRefundDCCAmount().GetValue(amountValue);
		amount = common::Amount((long long) (-1) * amountValue);
		lIssuerData.push_back(
				std::make_pair("RefundDCC",
						std::make_pair(
								utility::util::intToString(
										(int32_t) aIssuerTotals.GetRefundDCCCount(),
										0),
								amount.GetFormattedValue(
										common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE))));

		lpair = std::make_pair("RefundDCC",
				std::make_pair(
						utility::util::intToString(
								(int32_t) aIssuerTotals.GetRefundDCCCount(), 0),
						amount.GetFormattedValue(
								common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE)));
		DBGF_TRACE("AddssuersTotals lpair 1:%s 2:%s 3:%s", lpair.first.c_str(),
				lpair.second.first.c_str(), lpair.second.second.c_str());
	}
	if (0 < aIssuerTotals.GetVoidRefundCount()
			&& issuerLabel != "DCC Grand Totals") {
		amount = aIssuerTotals.GetVoidRefundAmount();
		lIssuerData.push_back(
				std::make_pair("Void Refund",
						std::make_pair(
								utility::util::intToString(
										(int32_t) aIssuerTotals.GetVoidRefundCount(),
										0),
								amount.GetFormattedValue(
										common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE))));

		lpair = std::make_pair("Void Refund",
				std::make_pair(
						utility::util::intToString(
								(int32_t) aIssuerTotals.GetVoidRefundCount(),
								0),
						amount.GetFormattedValue(
								common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE)));
		DBGF_TRACE("AddssuersTotals Void Refund lpair 1:%s 2:%s 3:%s",
				lpair.first.c_str(), lpair.second.first.c_str(),
				lpair.second.second.c_str());
	}

	if (0 < aIssuerTotals.GetVoidRefundDCCCount()
			&& issuerLabel != "Grand Totals") {
		amount = aIssuerTotals.GetVoidRefundDCCAmount();
		lIssuerData.push_back(
				std::make_pair("Void RefundDCC",
						std::make_pair(
								utility::util::intToString(
										(int32_t) aIssuerTotals.GetVoidRefundDCCCount(),
										0),
								amount.GetFormattedValue(
										common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE))));

		lpair = std::make_pair("Void RefundDCC",
				std::make_pair(
						utility::util::intToString(
								(int32_t) aIssuerTotals.GetVoidRefundDCCCount(),
								0),
						amount.GetFormattedValue(
								common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE)));
		DBGF_TRACE("AddssuersTotals Void RefundDCC lpair 1:%s 2:%s 3:%s",
				lpair.first.c_str(), lpair.second.first.c_str(),
				lpair.second.second.c_str());
	}
	int totalTransactions = 0;
	if (issuerLabel == "Grand Totals") {
		amount = (aIssuerTotals.GetSaleAmount()
				- aIssuerTotals.GetDiscountAmount(common::PURCHASE)
				+ aIssuerTotals.GetOfflineAmount()
				- aIssuerTotals.GetDiscountAmount(common::PURCHASE_OFFLINE)
				+ aIssuerTotals.GetInstallmentAmount()
				+ aIssuerTotals.GetVoidRefundAmount())
				- (aIssuerTotals.GetVoidSaleAmount()
						+ aIssuerTotals.GetVoidOfflineAmount()
						+ aIssuerTotals.GetVoidInstallmentAmount()
						+ aIssuerTotals.GetRefundAmount());

		totalTransactions = (aIssuerTotals.GetSaleCount()
				+ aIssuerTotals.GetOfflineCount()
				+ aIssuerTotals.GetInstallmentCount()
				+ aIssuerTotals.GetRefundCount())
				- (aIssuerTotals.GetVoidSaleCount()
						+ aIssuerTotals.GetVoidOfflineCount()
						+ aIssuerTotals.GetVoidInstallmentCount()
						+ aIssuerTotals.GetVoidRefundCount());
	} else if (issuerLabel == "DCC Grand Totals") {
		amount = (aIssuerTotals.GetSaleDCCAmount()
				+ aIssuerTotals.GetOfflineDCCAmount()
				+ aIssuerTotals.GetVoidRefundDCCAmount())
				- (aIssuerTotals.GetVoidSaleDCCAmount()
						+ aIssuerTotals.GetVoidOfflineDCCAmount()
						+ aIssuerTotals.GetRefundDCCAmount());

		totalTransactions = (aIssuerTotals.GetSaleDCCCount()
				+ aIssuerTotals.GetOfflineDCCCount()
				+ aIssuerTotals.GetRefundDCCCount())
				- (aIssuerTotals.GetVoidSaleDCCCount()
						+ aIssuerTotals.GetVoidOfflineDCCCount()
						+ aIssuerTotals.GetVoidRefundDCCCount());
	} else if (issuerLabel == "MASTERCARD" || issuerLabel == "VISA"
			|| issuerLabel == "MEEZA" || issuerLabel == "AMEX"
			|| issuerLabel == "DINERS"
			|| issuerLabel == "General Grand Totals") {
		amount = (aIssuerTotals.GetSaleAmount()
				- aIssuerTotals.GetDiscountAmount(common::PURCHASE)
				+ aIssuerTotals.GetSaleDCCAmount()
				+ aIssuerTotals.GetOfflineAmount()
				- aIssuerTotals.GetDiscountAmount(common::PURCHASE_OFFLINE)
				+ aIssuerTotals.GetOfflineDCCAmount()
				+ aIssuerTotals.GetInstallmentAmount()
				+ aIssuerTotals.GetVoidRefundAmount()
				+ aIssuerTotals.GetVoidRefundDCCAmount())
				- (aIssuerTotals.GetVoidSaleAmount()
						+ aIssuerTotals.GetVoidSaleDCCAmount()
						+ aIssuerTotals.GetVoidOfflineAmount()
						+ aIssuerTotals.GetVoidOfflineDCCAmount()
						+ aIssuerTotals.GetVoidInstallmentAmount()
						+ aIssuerTotals.GetRefundAmount()
						+ aIssuerTotals.GetRefundDCCAmount());

		totalTransactions = (aIssuerTotals.GetSaleCount()
				+ aIssuerTotals.GetSaleDCCCount()
				+ aIssuerTotals.GetOfflineCount()
				+ aIssuerTotals.GetOfflineDCCCount()
				+ aIssuerTotals.GetInstallmentCount()
				+ aIssuerTotals.GetRefundCount()
				+ aIssuerTotals.GetRefundDCCCount())
				- (aIssuerTotals.GetVoidSaleCount()
						+ aIssuerTotals.GetVoidSaleDCCCount()
						+ aIssuerTotals.GetVoidOfflineCount()
						+ aIssuerTotals.GetVoidOfflineDCCCount()
						+ aIssuerTotals.GetVoidInstallmentCount()
						+ aIssuerTotals.GetVoidRefundCount()
						+ aIssuerTotals.GetVoidRefundDCCCount());
	} else {
		amount = (aIssuerTotals.GetInstallmentFeesAmountCID())
				- (aIssuerTotals.GetVoidInstallmentFeesAmountCID()) - (aIssuerTotals.GetInstallmentRefundFeesAmountCID())
				+ (aIssuerTotals.GetVoidInstallmentRefundFeesAmountCID());

		totalTransactions = (aIssuerTotals.GetInstallmentCountCID())
				- (aIssuerTotals.GetVoidInstallmentCountCID())+ (aIssuerTotals.GetInstallmentRefundCountCID())
				- (aIssuerTotals.GetVoidInstallmentRefundCountCID());


		long long int totalFees=0;
		amount.GetValue(totalFees);
		if(totalFees != 0){
			lIssuerData.push_back(
					std::make_pair("total Fees",
							std::make_pair(
									utility::util::intToString(
											(int32_t) totalTransactions, 0),
									amount.GetFormattedValue(
											common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE))));

			lpair = std::make_pair("Total Fees",
					std::make_pair(
							utility::util::intToString((int32_t) totalTransactions, 0),
							amount.GetFormattedValue(
									common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE)));
		}


		//////////////////

		amount = (aIssuerTotals.GetInstallmentAmountCID() )
						- (aIssuerTotals.GetVoidInstallmentAmountCID() )- (aIssuerTotals.GetInstallmentRefundAmountCID() )
						+ (aIssuerTotals.GetVoidInstallmentRefundAmountCID() );

				totalTransactions = (aIssuerTotals.GetInstallmentCountCID())
						- (aIssuerTotals.GetVoidInstallmentCountCID())+ (aIssuerTotals.GetInstallmentRefundCountCID())
						- (aIssuerTotals.GetVoidInstallmentRefundCountCID());
	}

	lIssuerData.push_back(
			std::make_pair("total",
					std::make_pair(
							utility::util::intToString(
									(int32_t) totalTransactions, 0),
							amount.GetFormattedValue(
									common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE))));

	lpair = std::make_pair("Total",
			std::make_pair(
					utility::util::intToString((int32_t) totalTransactions, 0),
					amount.GetFormattedValue(
							common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE)));
	DBGF_TRACE("AddssuersTotals lpair 1:%s 2:%s 3:%s", lpair.first.c_str(),
			lpair.second.first.c_str(), lpair.second.second.c_str());

	_IssuersTotalsItems.push_back(lIssuerData);
}
void PrinterView::AddTransactionItem(const std::string &strName,
		const std::string &strVal) {
	_transactionItems.push_back(std::make_pair(strName, strVal));
}

void PrinterView::AddEMVItem(const std::string &strName,
		const std::string &strVal) {
	_EMVDataItems.push_back(std::make_pair(strName, strVal));
}
void PrinterView::DumpTransactionDetails() {
	if (trxDetails.empty())
		return;

	using namespace vfigui;

	ShowTag(true, RFC_ALL_TRANS_DETAILS_HEIGHT, RFC_ALL_TRANS_DETAILS_OVERFLOW);

	JSObject trans_objAll;
	int ind = 0;
	for (int i = 0; i < trxDetails.size(); i++) {
		JSObject trans_obj;

		trans_obj(RFC_ALL_TRANS_ITEM_NAME) = trxDetails[i];
		trans_objAll[ind++] = trans_obj;
	}

	_vls[RFC_ALL_TRANS_DETAILS_OBJ] = trans_objAll.dump();
}
void PrinterView::DumpTransactionDetailsUPG() {
	if (trxDetailsUPG.empty())
		return;

	using namespace vfigui;

	ShowTag(true, RFC_ALL_TRANS_DETAILS_HEIGHT, RFC_ALL_TRANS_DETAILS_OVERFLOW);

	JSObject trans_objAll;
	int ind = 0;
	for (int i = 0; i < trxDetailsUPG.size(); i++) {
//		JSObject trans_obj;
//		JSObject trans_lines_item_obj;

		singleTrxDetails lsingleTrxDetails = trxDetailsUPG[i];
		JSObject single_trans_obj;
		single_trans_obj.clear();
		for (int j = 0; j < lsingleTrxDetails.size(); j++) {
			JSObject trans_line_obj;
			trans_line_obj.clear();
			for (int k = 0; k < lsingleTrxDetails[j].size(); k++) {
				//	JSObject trans_line_item_obj;
				//	trans_line_item_obj.clear();
				//    trans_line_item_obj("val") = lsingleTrxDetails[j][k];
				trans_line_obj[k] = lsingleTrxDetails[j][k];//trans_line_item_obj;
			}
			single_trans_obj[j] = trans_line_obj;
		}
		trans_objAll[ind++] = single_trans_obj;
//		trans_obj(RFC_ALL_TRANS_ITEM_NAME) = trxDetails[i];
//		trans_objAll[ind++] = trans_obj;
	}

	DBGF_TRACE("DumpTransactionDetails trans_objAll : %s",
			trans_objAll.dump().c_str());
	_vls[RFC_ALL_TRANS_DETAILS_OBJ] = trans_objAll.dump();
}
void PrinterView::DumpTransactionItems() {
	if (_transactionItems.empty())
		return;

	using namespace vfigui;

	ShowTag(true, RFC_TRANS_DETAILS_HEIGHT, RFC_TRANS_DETAILS_OVERFLOW);

	JSObject trans_objAll;
	int ind = 0;
	for (StringPairList::const_iterator it = _transactionItems.begin();
			it != _transactionItems.end(); it++) {
		JSObject trans_obj;

		trans_obj(RFC_TRANS_ITEM_NAME) = it->first;
		trans_obj(RFC_TRANS_ITEM_VAL) = it->second;

		trans_objAll[ind++] = trans_obj;
	}

	_vls[RFC_TRANS_DETAILS_OBJ] = trans_objAll.dump();
//////////////////////////////////////////////////////////////////////////

	//Now fill in the EMV data if available

	if (_EMVDataItems.empty())
		return;

	ShowTag(true, "", RFC_EMV_DATA_OVERFLOW);

	JSObject emv_dataAll;
	ind = 0;
	for (StringPairList::const_iterator it = _EMVDataItems.begin();
			it != _EMVDataItems.end(); it++) {
		JSObject data_obj;

		data_obj(RFC_DATA_ITEM_NAME) = it->first;
		data_obj(RFC_DATA_ITEM_VAL) = it->second;

		emv_dataAll[ind++] = data_obj;
	}

	_vls[RFC_EMV_DATA_OBJ] = emv_dataAll.dump();
}
void PrinterView::DumpIssuerTotalsItems() {
	if (_IssuersTotalsItems.empty())
		return;

	using namespace vfigui;

	ShowTag(true, RFC_ISSUERTOTALS_DETAILS_HEIGHT,
	RFC_ISSUERTOTALS_DETAILS_OVERFLOW);

	JSObject Issuer_objAll;
	JSObject Issuer_obj;
	int ind = 0;
	for (std::vector<StringStringPairList>::const_iterator it =
			_IssuersTotalsItems.begin(); it != _IssuersTotalsItems.end();
			it++) {
		JSObject Issuer_obj;

		JSObject Issuer_container_obj;

		int ind_Issuer = 0;
		for (StringStringPairList::const_iterator it_issuer = it->begin();
				it_issuer != it->end(); it_issuer++) {

			JSObject trans_obj;

			trans_obj(RFC_ISSUERTOTALS_TRANS_ITEM_NAME) = it_issuer->first;
			if (it_issuer != it->begin()) {

				trans_obj(RFC_ISSUERTOTALS_TRANS_ITEM_COUNT) =
						it_issuer->second.first;

				trans_obj(RFC_ISSUERTOTALS_TRANS_ITEM_AMOUNT) =
						it_issuer->second.second;
			} else {
				trans_obj(RFC_ISSUERTOTALS_TRANS_ITEM_COUNT) = "";
				trans_obj(RFC_ISSUERTOTALS_TRANS_ITEM_AMOUNT) = "";

			}
			Issuer_obj[ind_Issuer++] = trans_obj;
		}

		Issuer_container_obj(RFC_ISSUERTOTALS_ISSUER_ITEM_NAME) = Issuer_obj;
		Issuer_objAll[ind++] = Issuer_container_obj;
		//Issuer_objAll[ind++] = Issuer_obj;
	}

	DBGF_TRACE("Issuer_objAll %s", Issuer_objAll.dump().c_str());
	_vls[RFC_ISSUERTOTALS_DETAILS_OBJ] = Issuer_objAll.dump();
}
void PrinterView::InitDefVals(HTMLValues &vals) {
	vals[RFC_LOGO_HEIGHT] = HEIGHT_ZERO;
	vals[RFC_LOGO_OVERFLOW] = OVFL_HIDDEN;
	vals[RFC_MRCH_NAME_HEIGHT] = HEIGHT_ZERO;
	vals[RFC_MRCH_NAME_OVERFLOW] = OVFL_HIDDEN;
	vals[RFC_MRCH_NAME] = "";

	vals[RFC_MRCH_NAME_ONLY] = "";  //--EMAD--171220--

	vals[RFC_MRCH_CUST_COPY] = "";
	vals[RFC_IS_DUPLICATE] = "";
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
	vals[RFC_SIGNCAPLINE_OVERFLOW] = OVFL_HIDDEN;

	vals[RFC_TRANS_RES1_HEIGHT] = HEIGHT_ZERO;
	vals[RFC_TRANS_RES1_OVERFLOW] = OVFL_HIDDEN;
	vals[RFC_TRANS_RES1] = "";

	vals[RFC_TRANS_RES2_HEIGHT] = HEIGHT_ZERO;
	vals[RFC_TRANS_RES2_OVERFLOW] = OVFL_HIDDEN;
	vals[RFC_TRANS_RES2] = "";

	vals[RFC_FOOTER_OVERFLOW] = OVFL_HIDDEN;
	vals[RFC_FOOTER] = "";

	vals[RFC_FOOTER_LOGO_OVERFLOW] = OVFL_HIDDEN;

	vals[RFC_AUTHCODE_OVERFLOW] = OVFL_HIDDEN;

	vals[RFC_CARD_NUM_OVERFLOW] = OVFL_HIDDEN;
	vals[RFC_CARD_NAME_EXP_OVERFLOW] = OVFL_HIDDEN;
	vals[RFC_CARDHOLDER_OVERFLOW] = OVFL_HIDDEN;	//cardholder name section
	vals[RFC_CUSTOMER_DISCLAIMER_OVERFLOW1] = OVFL_HIDDEN;
	vals[RFC_CUSTOMER_DISCLAIMER_OVERFLOW2] = OVFL_HIDDEN;

	vals[RFC_PAYER_NAME_OVERFLOW] = OVFL_HIDDEN;
	vals[RFC_CUSTOMER_REF_NO_OVERFLOW] = OVFL_HIDDEN;

}
void PrinterView::PrintPNGReceipt(std::string RcptName, std::string hmtl) {
	//if(askPrintCopy()){
	_vls["btpng"] = RcptName;

	m_res = vfiprt::prtURL(_vls, hmtl);
	DBGF_TRACE("vfiprt::prtURL return %d", m_res);
	//}
}
void PrinterView::SetDuplicate(bool isDuplicate) {
	//ShowTag(true, RFC_MRCH_CUST_COPY_HEIGHT, RFC_MRCH_CUST_COPY_OVERFLOW);
	_vls[RFC_IS_DUPLICATE] = isDuplicate ? "Duplicate" : "";
}
//UPG
void PrinterView::SetSysRef(const std::string &strVal) {
	ShowTag(true, "", RFC_SYSTEM_REF_OVERFLOW);
	_vls[RFC_SYSTEM_REF_VAL] = strVal;

}
void PrinterView::SetPayerNum(const std::string &strVal) {
	ShowTag(true, "", RFC_PAYER_NUM_OVERFLOW);
	_vls[RFC_PAYER_NUM_VAL] = strVal;

}
void PrinterView::SetPaidThrough(const std::string &strVal) {
	ShowTag(true, "", RFC_PAIDTRHOUGH_OVERFLOW);
	_vls[RFC_PAID_THROUGH_VAL] = strVal;

}
void PrinterView::SetRef(const std::string &strVal) {
	ShowTag(true, "", RFC_REF_OVERFLOW);
	_vls[RFC_REF_VAL] = strVal;

}
void PrinterView::SetPayerName(const std::string &strVal) {
	if (strVal.length() > 0) {
		ShowTag(true, "", RFC_PAYER_NAME_OVERFLOW);
		_vls[RFC_PAYER_NAME_VAL] = strVal;
	}

}
//////////////////////////////////////////////////////////////////////////////////////
//TO print Refund ID //--EMAD--171220--
void PrinterView::SetToRefund(const std::string &strVal) {
	ShowTag(true, "", RFC_TOREFUND_OVERFLOW);
	_vls[RFC_TOREFUND] = strVal;

}
//To Print Orginal Ref ID which has been written on the terminal to refund //--EMAD--171220--
void PrinterView::SetOrginalRefID(const std::string &strVal) {
	ShowTag(true, "", RFC_ORGINAL_REF_ID_OVERFLOW);
	_vls[RFC_ORGINAL_REF_ID] = strVal;

}
//To Print Refund Ref ID in refund trx //--EMAD--171220--
void PrinterView::SetRefundRefID(const std::string &strVal) {
	ShowTag(true, "", RFC_REFUND_REF_ID_OVERFLOW);
	_vls[RFC_REFUND_REF_ID] = strVal;

}

void PrinterView::SetToRefundFalse() {
	ShowTag(false, "", RFC_TOREFUND_OVERFLOW);
}

void PrinterView::SetOrginalRefIDFalse() {
	ShowTag(false, "", RFC_ORGINAL_REF_ID_OVERFLOW);
}

void PrinterView::SetRefundRefIDFalse() {
	ShowTag(false, "", RFC_REFUND_REF_ID_OVERFLOW);
}

void PrinterView::SetRefFalse() {
	ShowTag(false, "", RFC_REF_OVERFLOW);
}
void PrinterView::SetDigtalRefIDfalse() {
	ShowTag(false, "", RFC_SYSTEM_REF_OVERFLOW);
}
///////////////////////////////////////////////////////////////////////////////////

void PrinterView::SetPayerNameFalse() {
	ShowTag(false, "", RFC_PAYER_NAME_OVERFLOW);
}
void PrinterView::SetPayerNumFalse() {
	ShowTag(false, "", RFC_PAYER_NUM_OVERFLOW);
}
void PrinterView::SetMeezaTRXID(const std::string &strVal) {
	if (strVal.length() > 0) {
		ShowTag(true, "", RFC_MEEZA_TRX_ID_OVERFLOW);
		_vls[RFC_MEEZA_TRX_ID_VAL] = strVal;
	}
}
//UPG
void PrinterView::AddUPGTotals(journal::UPGBatchTotals &aBatchTotals) {
	common::Amount amount;
	StringStringPairList lIssuerData;
	StringStringPair lpair;
	lpair = std::make_pair(aBatchTotals.GetTotalsLabel(),
			std::make_pair("", ""));
	DBGF_TRACE("AddssuersTotals lpair 1:%s 2:%s 3:%s", lpair.first.c_str(),
			lpair.second.first.c_str(), lpair.second.second.c_str());

	lIssuerData.push_back(
			std::make_pair(aBatchTotals.GetTotalsLabel(),
					std::make_pair("", "")));

	if (0 < aBatchTotals.GetSaleCount()) {
		amount = aBatchTotals.GetSaleAmount();
		lIssuerData.push_back(
				std::make_pair("Sale",
						std::make_pair(
								utility::util::intToString(
										(int32_t) aBatchTotals.GetSaleCount(),
										0),
								amount.GetFormattedValue(
										common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE))));

		lpair = std::make_pair("Sale",
				std::make_pair(
						utility::util::intToString(
								(int32_t) aBatchTotals.GetSaleCount(), 0),
						amount.GetFormattedValue(
								common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE)));
		DBGF_TRACE("AddssuersTotals Sale lpair 1:%s 2:%s 3:%s",
				lpair.first.c_str(), lpair.second.first.c_str(),
				lpair.second.second.c_str());

	}

	if (0 < aBatchTotals.GetRefundCount()) {
		long long amountValue = 0LL;
		aBatchTotals.GetRefundAmount().GetValue(amountValue);
		amount = common::Amount((long long) (-1) * amountValue);
		lIssuerData.push_back(
				std::make_pair("Refund",
						std::make_pair(
								utility::util::intToString(
										(int32_t) aBatchTotals.GetRefundCount(),
										0),
								amount.GetFormattedValue(
										common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE))));

		lpair = std::make_pair("Refund",
				std::make_pair(
						utility::util::intToString(
								(int32_t) aBatchTotals.GetRefundCount(), 0),
						amount.GetFormattedValue(
								common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE)));
		DBGF_TRACE("AddssuersTotals lpair 1:%s 2:%s 3:%s", lpair.first.c_str(),
				lpair.second.first.c_str(), lpair.second.second.c_str());
	}

	amount = (aBatchTotals.GetSaleAmount()) - (aBatchTotals.GetRefundAmount());
	int totalTransactions = (aBatchTotals.GetSaleCount())
			+ (aBatchTotals.GetRefundCount());
	lIssuerData.push_back(
			std::make_pair("total",
					std::make_pair(
							utility::util::intToString(
									(int32_t) totalTransactions, 0),
							amount.GetFormattedValue(
									common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE))));

	lpair = std::make_pair("total",
			std::make_pair(
					utility::util::intToString((int32_t) totalTransactions, 0),
					amount.GetFormattedValue(
							common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE)));
	DBGF_TRACE("AddssuersTotals lpair 1:%s 2:%s 3:%s", lpair.first.c_str(),
			lpair.second.first.c_str(), lpair.second.second.c_str());

	_IssuersTotalsItems.push_back(lIssuerData);
}
void PrinterView::SetBatchName(const std::string &strCardNum) {
	_vls[RFC_BATCH_NAME_VAL] = strCardNum;
}
void PrinterView::AddUPGTrxDetails(std::string aPayerNum,std::string aPaiedthrough,std::string aTrxDateTime,std::string aTrxName,std::string aAmount,std::string aUPG_QR_TXN_SystemReference,std::string aUPG_SystemReference,std::string aUPG_PayerName,std::string aTrxId,int lTrxID){

	singleTrxDetails l_singleTrxDetails;
	std::vector<std::string> l_singleLine;
	l_singleLine.clear();

    l_singleLine.push_back(aTrxName);
	//l_singleLine.push_back(aPaiedthrough);//not required anymore //--EMAD--171220--
	l_singleTrxDetails.push_back(l_singleLine);
	//trxDetails.push_back(stan+receiptNum + " "+ trxDateTime);



	    l_singleLine.clear();
	    l_singleLine.push_back("Date-Time: ");
	    l_singleLine.push_back(aTrxDateTime);
	    l_singleTrxDetails.push_back(l_singleLine);


	        if(aTrxId.length()>0)
	         {
	             l_singleLine.clear();
	     		l_singleLine.push_back("meeza Digital REF ID: "); //Replace Tawhweel Ref ID to Meeza Digital //--EMAD--171220--
	             l_singleLine.push_back(aTrxId);
	             l_singleTrxDetails.push_back(l_singleLine);
	         }


	      if (lTrxID != common::UPG_REFUND) {
	      		if (aUPG_QR_TXN_SystemReference.length() > 0) {
	      			l_singleLine.clear();
	      			l_singleLine.push_back("To Refund Use: ");
	      			l_singleLine.push_back(aUPG_QR_TXN_SystemReference);
	      			l_singleTrxDetails.push_back(l_singleLine);
	      		}
	      	} else {
	      		if (aUPG_QR_TXN_SystemReference.length() > 0) {
	      			l_singleLine.clear();
	      			l_singleLine.push_back("Trx REF ID: ");
	      			l_singleLine.push_back(aUPG_QR_TXN_SystemReference);
	      			l_singleTrxDetails.push_back(l_singleLine);
	      		}
	      	}

	      l_singleLine.clear();
	      l_singleLine.push_back("Amount: ");
	      l_singleLine.push_back(aAmount);
	      l_singleTrxDetails.push_back(l_singleLine);


	l_singleLine.clear();


	 if(aPayerNum.length() >8){
		 l_singleLine.push_back("Payer Number: ");

		 //need to mask
		 std::string lMaskedPayerNum;
		 lMaskedPayerNum=aPayerNum.substr(0,5);
		 lMaskedPayerNum+="***";
		 lMaskedPayerNum+=aPayerNum.substr(5+3);
	 l_singleLine.push_back(lMaskedPayerNum);
	 l_singleTrxDetails.push_back(l_singleLine);
	 }
	 else {
		 l_singleLine.push_back("Payer Number: ");
		 l_singleTrxDetails.push_back(l_singleLine);

	 }

	/* if(aUPG_PayerName.length() ){                    //Not needed anymore //--EMAD--171220--
		 l_singleLine.clear();
		 l_singleLine.push_back("Payer Name: ");
		 l_singleLine.push_back(aUPG_PayerName);
		 l_singleTrxDetails.push_back(l_singleLine);
	 }*/


  /*  if(aUPG_SystemReference.length()>0)
    {
    l_singleLine.clear();
    l_singleLine.push_back("Systerm REF ID: ");
    l_singleLine.push_back(aUPG_SystemReference);
    l_singleTrxDetails.push_back(l_singleLine);
    }*/



	l_singleLine.clear();
	l_singleLine.push_back("<br>");
	l_singleTrxDetails.push_back(l_singleLine);
	trxDetailsUPG.push_back(l_singleTrxDetails);
	//trxDetails.push_back("<br>");
}

void PrinterView::AddUPGFilterTrxDetails(UPGFilterTrxDetails& aUPGFilterTrxDetails){
	singleTrxDetails l_singleTrxDetails;
	std::vector<std::string> l_singleLine;
	l_singleLine.clear();

    l_singleLine.push_back(aUPGFilterTrxDetails._TrxName);
	//l_singleLine.push_back(aUPGFilterTrxDetails._Paidthrough);
	l_singleTrxDetails.push_back(l_singleLine);
	//trxDetails.push_back(stan+receiptNum + " "+ trxDateTime);

    l_singleLine.clear();
    l_singleLine.push_back(aUPGFilterTrxDetails._TrxDateTime);
    l_singleTrxDetails.push_back(l_singleLine);

    if(aUPGFilterTrxDetails._TrxId.length()>0)
    {
        l_singleLine.clear();
        l_singleLine.push_back("MEEZA Digital REF ID: ");
        l_singleLine.push_back(aUPGFilterTrxDetails._TrxId);
        l_singleTrxDetails.push_back(l_singleLine);
    }

    if(aUPGFilterTrxDetails._UPG_SystemReference.length()>0)
    {
    l_singleLine.clear();
    l_singleLine.push_back("To refund use: ");
    l_singleLine.push_back(aUPGFilterTrxDetails._UPG_SystemReference);
    l_singleTrxDetails.push_back(l_singleLine);
    }


    if(aUPGFilterTrxDetails._UPG_QR_TXN_SystemReference.length()>0)
    {
    l_singleLine.clear();
    l_singleLine.push_back("TRX Ref ID: ");
    l_singleLine.push_back(aUPGFilterTrxDetails._UPG_QR_TXN_SystemReference);
    l_singleTrxDetails.push_back(l_singleLine);
    }

	/* if(aUPGFilterTrxDetails._UPG_Original_SystemReference.length()&&("null"!=aUPGFilterTrxDetails._UPG_Original_SystemReference))
	 {

		    l_singleLine.clear();
		    l_singleLine.push_back("Original transaction reference: ");
		    l_singleLine.push_back(aUPGFilterTrxDetails._UPG_Original_SystemReference);
		    l_singleTrxDetails.push_back(l_singleLine);
	 }*/
    l_singleLine.clear();
    l_singleLine.push_back("Amount: ");
    l_singleLine.push_back(aUPGFilterTrxDetails._Amount);
    l_singleTrxDetails.push_back(l_singleLine);

	l_singleLine.clear();

	 if(aUPGFilterTrxDetails._PayerNum.length()>8){
		 //need to mask
		 std::string lMaskedPayerNum;
		 lMaskedPayerNum=aUPGFilterTrxDetails._PayerNum.substr(0,5);
		 lMaskedPayerNum+="***";
		 lMaskedPayerNum+=aUPGFilterTrxDetails._PayerNum.substr(5+3);
		 l_singleLine.push_back("Payer Num.:");
	 l_singleLine.push_back(lMaskedPayerNum);
	 }
//	 if(aUPGFilterTrxDetails._UPG_PayerName.length()&&("null"!=aUPGFilterTrxDetails._UPG_PayerName))
//	 {
//		l_singleLine.push_back(aUPGFilterTrxDetails._UPG_PayerName);
//
//	 }
		l_singleTrxDetails.push_back(l_singleLine);


		l_singleLine.clear();
			l_singleLine.push_back("<br>");
			l_singleTrxDetails.push_back(l_singleLine);
			trxDetailsUPG.push_back(l_singleTrxDetails);
			//trxDetails.push_back("<br>");
}

void PrinterView::SetMerRef(const std::string &strVal){
	ShowTag(true, "", RFC_MERCH_REF_NO_OVERFLOW);
	_vls[RFC_MERCH_REF_NO] = strVal;
}
void PrinterView::SetCustRef(const std::string &strVal){
	ShowTag(true, "", RFC_CUSTOMER_REF_NO_OVERFLOW);
	_vls[RFC_CUSTOMER_REF_NO] = strVal;
}

void PrinterView::AddIPNTotals(journal::IPNBatchTotals  &aBatchTotals){
#ifndef UX_BUILD
	common::Amount amount;
	StringStringPairList lIssuerData;
	StringStringPair lpair;
	lpair=std::make_pair(aBatchTotals.GetTotalsLabel(),std::make_pair("",
            ""));
	DBGF_TRACE("AddssuersTotals lpair 1:%s 2:%s 3:%s",lpair.first.c_str(),lpair.second.first.c_str(),lpair.second.second.c_str() );

	lIssuerData.push_back(std::make_pair(aBatchTotals.GetTotalsLabel(),std::make_pair("","")));

	if(0<aBatchTotals.GetSaleCount())
	{
	amount = aBatchTotals.GetSaleAmount();
	lIssuerData.push_back(std::make_pair("Sale",std::make_pair(utility::util::intToString((int32_t)aBatchTotals.GetSaleCount(),0),
			                                     amount.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE))));

	lpair=std::make_pair("Sale",std::make_pair(utility::util::intToString((int32_t)aBatchTotals.GetSaleCount(),0),
            									amount.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE)));
	DBGF_TRACE("AddssuersTotals Sale lpair 1:%s 2:%s 3:%s",lpair.first.c_str(),lpair.second.first.c_str(),lpair.second.second.c_str() );

	}

	if(0<aBatchTotals.GetRefundCount())
	{
		long long amountValue=0LL;
		aBatchTotals.GetRefundAmount().GetValue(amountValue);
		amount = common::Amount((long long) (-1) * amountValue);
		lIssuerData.push_back(std::make_pair("Refund",std::make_pair(utility::util::intToString((int32_t)aBatchTotals.GetRefundCount(),0),
				                                                     amount.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE))));

		lpair=std::make_pair("Refund",std::make_pair(utility::util::intToString((int32_t)aBatchTotals.GetRefundCount(),0),amount.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE)));
		DBGF_TRACE("AddssuersTotals lpair 1:%s 2:%s 3:%s",lpair.first.c_str(),lpair.second.first.c_str(),lpair.second.second.c_str() );
	}



	amount =(aBatchTotals.GetSaleAmount()) - (aBatchTotals.GetRefundAmount());
	int totalTransactions=(aBatchTotals.GetSaleCount()) + (aBatchTotals.GetRefundCount());
	lIssuerData.push_back(std::make_pair("total",std::make_pair(utility::util::intToString((int32_t)totalTransactions,0),amount.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE))));

	lpair=std::make_pair("total",std::make_pair(utility::util::intToString((int32_t)totalTransactions,0),amount.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL_AND_SPACE)));
	DBGF_TRACE("AddssuersTotals lpair 1:%s 2:%s 3:%s",lpair.first.c_str(),lpair.second.first.c_str(),lpair.second.second.c_str() );

	_IssuersTotalsItems.push_back(lIssuerData);

#endif
}

void PrinterView::AddIPNTrxDetails(std::string aPayerNum,std::string aPaiedthrough,std::string aTrxDateTime,std::string aTrxName,std::string aAmount,std::string aIPN_QR_TXN_SystemReference,std::string aIPN_SystemReference,std::string aIPN_PayerName){
#ifndef UX_BUILD
	singleTrxDetails l_singleTrxDetails;
	std::vector<std::string> l_singleLine;
	l_singleLine.clear();

	l_singleLine.push_back(aTrxName);
	l_singleLine.push_back(aPaiedthrough);
	l_singleTrxDetails.push_back(l_singleLine);
	//trxDetails.push_back(stan+receiptNum + " "+ trxDateTime);


    l_singleLine.clear();
    l_singleLine.push_back("01023456786");
    l_singleLine.push_back(aIPN_PayerName);
    l_singleTrxDetails.push_back(l_singleLine);


    l_singleLine.clear();
    l_singleLine.push_back("Amount: ");
    l_singleLine.push_back(aAmount);
    l_singleTrxDetails.push_back(l_singleLine);


    if(aIPN_QR_TXN_SystemReference.length()>0)
    {
    l_singleLine.clear();
    l_singleLine.push_back("System refrence: ");
    l_singleLine.push_back(aIPN_QR_TXN_SystemReference);
    l_singleTrxDetails.push_back(l_singleLine);
    }

    if(aIPN_SystemReference.length()>0)
    {
    l_singleLine.clear();
    l_singleLine.push_back("Ref. num: ");
    l_singleLine.push_back(aIPN_SystemReference);
    l_singleTrxDetails.push_back(l_singleLine);
    }

	l_singleLine.clear();
	l_singleLine.push_back("<br>");
	l_singleTrxDetails.push_back(l_singleLine);
	ipnSingleTrxDetails.push_back(l_singleTrxDetails);
	//trxDetails.push_back("<br>");
#endif
}

void PrinterView::AddIPNTrxDetails(IpnTxnDetails& txnDetails)
{
#ifndef UX_BUILD
	singleTrxDetails l_singleTrxDetails;
	std::vector<std::string> l_singleLine;
	l_singleLine.clear();

	l_singleLine.push_back(txnDetails.TxnName);
	l_singleTrxDetails.push_back(l_singleLine);

	l_singleLine.clear();
	l_singleLine.push_back(txnDetails.Date);
	l_singleLine.push_back(txnDetails.Time);
	l_singleTrxDetails.push_back(l_singleLine);

    l_singleLine.clear();
    if(txnDetails.MerchantRefNum.length() > 0){
		l_singleLine.push_back("Merchant Ref:");
		l_singleLine.push_back(txnDetails.MerchantRefNum);
		l_singleTrxDetails.push_back(l_singleLine);
    }

    l_singleLine.clear();
    if(txnDetails.CustomerRefNum.length() > 0){
    	l_singleLine.push_back("Customer Ref:");
		l_singleLine.push_back(txnDetails.CustomerRefNum);
		l_singleTrxDetails.push_back(l_singleLine);
    }

    l_singleLine.clear();
	if(txnDetails.PayerAdress.length() > 0){
		l_singleLine.push_back("Consumer IPA:");
		l_singleLine.push_back(txnDetails.PayerAdress);
		l_singleTrxDetails.push_back(l_singleLine);
	}

    l_singleLine.clear();
    l_singleLine.push_back("Amount: ");
    l_singleLine.push_back(txnDetails.Amount);
    l_singleTrxDetails.push_back(l_singleLine);

	if (txnDetails.tipped){
		l_singleLine.clear();
		l_singleLine.push_back("Tips: ");
		l_singleLine.push_back(txnDetails.TipsAmount);
		l_singleTrxDetails.push_back(l_singleLine);
	}

	l_singleLine.clear();
	l_singleLine.push_back("<br>");
	l_singleTrxDetails.push_back(l_singleLine);
	ipnSingleTrxDetails.push_back(l_singleTrxDetails);
#endif
}

void PrinterView::DumpIPNTransactionDetails()
{
	if(ipnSingleTrxDetails.empty())
		return;

	using namespace vfigui;

	ShowTag(true, RFC_ALL_TRANS_DETAILS_HEIGHT, RFC_ALL_TRANS_DETAILS_OVERFLOW);

	JSObject trans_objAll;
	int ind = 0;
	for(int i=0;i <ipnSingleTrxDetails.size();i++){
		singleTrxDetails lsingleTrxDetails = ipnSingleTrxDetails[i];
		JSObject single_trans_obj;
		single_trans_obj.clear();
		for(int j=0;j <lsingleTrxDetails.size();j++)
		{
			JSObject trans_line_obj;
			trans_line_obj.clear();
			for(int k=0;k<lsingleTrxDetails[j].size();k++){
				trans_line_obj[k] = lsingleTrxDetails[j][k];
			}
			single_trans_obj[j]=trans_line_obj;
		}
		trans_objAll[ind++]=single_trans_obj;
	}


	DBGF_TRACE("DumpTransactionDetails trans_objAll : %s", trans_objAll.dump().c_str());
	_vls[RFC_ALL_TRANS_DETAILS_OBJ] = trans_objAll.dump();
}
