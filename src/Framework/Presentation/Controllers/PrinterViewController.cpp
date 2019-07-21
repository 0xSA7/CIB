/*
 * PrinterViewController.cpp
 *
 *  Created on: Apr 10, 2014
 *      Author: Artak Galstyan
 */
#include <string>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <log/liblog.h>
#include <string.h>
#include "Framework\Presentation\UI\Translation.h"
#include "PrinterViewController.h"
#include "Framework\Core\Shared\TransactionTags.h"
#include "Framework\AppComponents\Acquirer\AcquirerTags.h"
#include "Framework\AppComponents\Card\MerchantTags.h"
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Core\PlatformSpecific\PlatformDependencyOwner.h"
#include "Framework\Core\Utilities\component_info.h"
#include "StatusVC.h"
#include "Framework\Presentation\UI\UIDefines.h"
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Core\Utilities\SystemUtils.h"



//////////////////////////////////////////////////////////////////////////
//PrintTestView class

class PrintTestView : public PrinterView
{
public:
	PrintTestView()
	{
		htmlSourceFileName = "TestRcpt.html";
	}
	virtual ~PrintTestView() {}
protected:
};

//////////////////////////////////////////////////////////////////////////
//PrinterViewController class

//REGISTER_VC(PrinterViewController, view_controller::vcIDPrinter)

int64_t PrinterViewController::m_printingTime = 0;
PrinterViewController::PrinterViewController() :
    BViewController(view_controller::vcIDPrinter)
{
	_view = NULL;
	m_pTxnDataCtr = NULL;
	m_printStatus = false;

	Reset();
}

PrinterViewController::~PrinterViewController()
{
    Reset();
}

void PrinterViewController::Reset()
{
	DestroyCurrentReport();
	
	_TransactionDetails.clear();

	_merchantPrintInfo.Reset();

	_showLogo = true;
	_showMechantInfo = true;
	_showSWVersion = false;
	_showFooter = true;

	m_strDate.clear();
	m_strTime.clear();

	_firstPrintDelay = 0;
	m_bPopupErrorScreen = true;

	m_bDisplayProgress = false;
}

void PrinterViewController::PrintReceiptToPNG()
{
	if(_view == NULL)
		{
			if(!ConstructReport())
			{
				LOGF_ERROR("ConstructReport failed");
				return;
			}
		}

	_view->PrintToPNG();

	Reset();
}
void PrinterViewController::execute()
{
    uint64_t printBeginTime_t = utility::SystemUtils::GetUTCInMillisecs();

	if(!isPrinterAvailable())
		return;

	if(_view == NULL)
	{
		if(!ConstructReport())
		{
			LOGF_ERROR("ConstructReport failed");
			return;
		}
	}

	int nErr = 0;
	std::string strError;

	do
	{
		if(!_view->isAsyncMode())
		{
			if(m_bDisplayProgress)
				DisplayProgress();

			_view->show();

			nErr = _view->getLastError(strError);
		}
		else
		{
			_view->show();
			nErr = _view->getLastError(strError);

			if(_firstPrintDelay != 0)
			{
				platform::PlatformDependencyOwner::getStub().sleep(_firstPrintDelay * 1000);
				_firstPrintDelay = 0;
			}

            DisplayProgress();

			if(nErr == vfiprt::PRT_OK || nErr == vfiprt::PRT_BUSY)
			{
				_view->wait();
				nErr = _view->getLastError(strError);
			}
		}

		DBGF_WARN("Done. Err: %d. popup error ? %d", nErr, (int)m_bPopupErrorScreen);

		if(!m_bPopupErrorScreen)
			nErr = vfiprt::PRT_OK;

		if (nErr == vfiprt::PRT_OK)
		{
		    m_printStatus = true;
		    uint64_t printEndTime_t = utility::SystemUtils::GetUTCInMillisecs();
		    m_printingTime += (printEndTime_t - printBeginTime_t);
		}
		else
		{
		    m_printStatus = false;
		}

#if defined(_VATS)
		nErr = vfiprt::PRT_OK;     // Avoid print failure check for VATS
#endif

		if(nErr != vfiprt::PRT_OK)
		{
			if(!DisplayErrorAndAskPrintAgain(strError))
			{
			    m_pTxnDataCtr->SetDataString(TAG_TXN_PRINTER_ERROR_TEXT, GetPrintErrorStr(nErr));
				//user has canceled the printing
				//exiting...
				nErr = 0;
				setReturnType(VC_EVT_RET_CANCEL);
			}
			else
			{
				//user wants to try again
				DisplayProgress();
			}
		}
		else
		{
			setReturnType(VC_EVT_RET_YES);
		}


	} while (nErr != 0);

	Reset();
}

bool PrinterViewController::DisplayErrorAndAskPrintAgain(const std::string &strError)
{
#if 0
	generic::AlertVC txnSelectVC;
	txnSelectVC.setStyle(generic::TWO_BUTTONS);
	txnSelectVC.setFacing(generic::MERCHANT_FACING);
	txnSelectVC.setTitle(tr(UI_STR_PRINTER_ERROR_TITLE));
	txnSelectVC.setIconType(generic::CROSS_ICON);
	txnSelectVC.setTimeout(0);

	std::string strMsg = strError;
	strMsg += ". ";
	strMsg += tr(UI_STR_PRINTER_ERROR_TITLE2);
	txnSelectVC.setHeader(strMsg);

	txnSelectVC.setPositiveButtonCaption(tr(UI_STR_BUTTON_YES));
	txnSelectVC.setNegativeButtonCaption(tr(UI_STR_BUTTON_NO));

	txnSelectVC.execute();

	if(txnSelectVC.getReturnType() == VC_EVT_RET_VALUE)
	{
		if(txnSelectVC.getPressedButton() == generic::NEGATIVE_ALERT_BUTTON)
		{
			return true;
		}
	}
#endif

	return false;
}

bool PrinterViewController::DisplayProgress()
{
	if(!m_pTxnDataCtr)
		return false;

	generic::StatusVC printingVC;
	printingVC.setStyle(generic::WAIT_STYLE);

	std::string data;
	m_pTxnDataCtr->GetDataString(TAG_TXN_TRN_NAME, data);
	printingVC.setTitle(data);

	data = "";
	m_pTxnDataCtr->GetDataString(TAG_TXN_DISPLAY_STATUS_TEXT, data);
	printingVC.setHeader(data);

	printingVC.setMessage(tr(UI_STR_PRINTING_MESSAGE));
	printingVC.executeAsMessage();

    return true;
}

void PrinterViewController::SetTransactionDetails(const std::map<std::string, std::string> &transDetails)
{
	_TransactionDetails = transDetails;
}

void PrinterViewController::SetTransactionDataContainer(transaction::GenericDataContainer *pTDC)
{
	m_pTxnDataCtr = pTDC;
	UpdateFields();
}

void PrinterViewController::SetDelayForFirstAttempt(int delay)
{
	_firstPrintDelay = delay;
}


void PrinterViewController::UpdateFields()
{
	if(m_pTxnDataCtr)
	{
		transaction::TagStatus tagStat = transaction::TAG_NOTFOUND;

        // Receipt Header
        std::string header;
        m_pTxnDataCtr->GetDataString(TAG_TXN_RECEIPT_HEADER, header);
        utility::replaceStringInPlace(header, "/", "\n");
        _merchantPrintInfo._strName = header;

        //get terminal id
		m_pTxnDataCtr->GetDataString(TAG_ACQ_M_TID, _merchantPrintInfo._strTID);

		//merchant id
		m_pTxnDataCtr->GetDataString(TAG_ACQ_M_MID, _merchantPrintInfo._strMID);

		//Stan/INV
		long STAN = 0;
		tagStat = m_pTxnDataCtr->GetDataLong(TAG_ACQ_M_STAN, STAN);
		if(tagStat == transaction::TAG_FOUND)
		{
			_merchantPrintInfo._strStanINV = utility::intToPrintStr((int)STAN);
		}

		//BatchNumber
		long lBatchNum = 0;
		tagStat = m_pTxnDataCtr->GetDataLong(TAG_ACQ_M_BATCH_NUMBER, lBatchNum);
		if(tagStat == transaction::TAG_FOUND)
		{
			_merchantPrintInfo._strBatchNum = utility::intToPrintStr((int)lBatchNum);
		}

		//Transaction time
		tm dateTime = {0};
		m_pTxnDataCtr->GetDateTime(TAG_TXN_DATE_TIME, dateTime);
		FormatDateTime(&dateTime);

/*
		//Software version
		utility::component_info::getVersion(NULL, _merchantPrintInfo._strSWVersion, 
			utility::component_info::vcSoftwareVersion);

*/
//////////////////////////////////////////////////////////////////////////
	}
}

bool PrinterViewController::ConstructReport()
{
	if(m_pTxnDataCtr == NULL)
		return false;

	if(!CreateNewReport())
		return false;

	if(!OnBeforeBuild())
		return false;

//Generate report
	BuildHeader();

	BuildMerchantDetails();

	//always set the date & time field
	_view->SetDateTime(m_strDate, m_strTime);

	BuildTransactionType(m_strCurrentTransactionName);
	//All receipt/report names are in uppercase
	utility::toUpper(m_strCurrentTransactionName);
	
	_view->SetTransactionType(m_strCurrentTransactionName);

	BuildTransactionDetails();

	BuildTransactionTotals();

	BuildTransactionResult();

	BuildFooter();

	if(!OnAfterBuild())
		return false;

	return true;
}

void PrinterViewController::BuildHeader()
{
	_view->ShowLogo(_showLogo);
	_view->ShowMerchantInfo(_showMechantInfo);
}

void PrinterViewController::BuildMerchantDetails()
{
	if(!_showSWVersion)
	{
		_merchantPrintInfo._strSWVersion.clear();
	}
	else
	{
		std::string strFullText;
		strFullText = tr2(UI_STR_STAN_INV);
		strFullText.append(_merchantPrintInfo._strStanINV);
		_merchantPrintInfo._strStanINV = strFullText;

		strFullText = tr2(UI_STR_SW_VER);
		strFullText.append(_merchantPrintInfo._strSWVersion);
		_merchantPrintInfo._strSWVersion = strFullText;
	}

	_view->SetMerchantInfo(&_merchantPrintInfo);

}

void PrinterViewController::BuildTransactionType(std::string &strTransactionName)
{
    GetTransactionNameStr(*m_pTxnDataCtr, strTransactionName);
}

void PrinterViewController::BuildTransactionDetails()
{
	MapStr2Str::iterator it = _TransactionDetails.begin();

	while(it != _TransactionDetails.end())
	{
		_view->AddTransactionItem(it->first, it->second);
		it++;
	}


}


void PrinterViewController::BuildFooter()
{
	//_view->ShowFooterLogo(_showLogo);
	_view->ShowFooterLogo(false);
}

bool PrinterViewController::CreateNewReport()
{
	_view = new PrintTestView;

	if(_view == NULL)
		return false;

	return true;
}

bool PrinterViewController::DestroyCurrentReport()
{
	if(_view != NULL)
	{
		delete _view;
		_view = NULL;
	}

	return true;
}

void PrinterViewController::FormatDateTime(tm *dateTime)
{
    if (dateTime == 0)
    {
        DBGF_ERROR("Cannot build the date %d", dateTime);
        return;
    }

	char szTimeBuff[64];
	strftime(szTimeBuff, 64, "%H:%M:%S", dateTime);
	m_strTime = szTimeBuff;

	strftime(szTimeBuff, 64, "%d-%b-%Y", dateTime);
	m_strDate = szTimeBuff;

	utility::toUpper(m_strDate);
}

bool PrinterViewController::isPrinterAvailable()
{
#if defined(_VATS)
	return true;
#endif

	return platform::PlatformDependencyOwner::getCapChecker().hasInternalPrinter();
}

vfiprt::PrtError PrinterViewController::getCurrentStatus()
{
	int nState = 0;
	int err = vfiprt::prtGetPropertyInt(vfiprt::PRT_PROP_STATE, &nState);
	if(err != 0)
		return (vfiprt::PrtError)err;

	return (vfiprt::PrtError)nState;
}

void PrinterViewController::GetTransactionNameStr(transaction::GenericDataContainer &dc, std::string &str)
{
    int trType = 0;
    transaction::TagStatus tagStat = dc.GetDataInt(TAG_TXN_TRN_TYPE, trType);
	if(tagStat == transaction::TAG_NOTFOUND)
	{
		LOGF_ERROR("PVC::GetTransactionNameStr TAG_TXN_TRN_TYPE not Found");
	}

	switch(trType)
	{
        case common::PURCHASE:
        case common::VOUCHER_ENTRY_PURCHASE:
            str = tr2(UI_STR_TXN_NAME_PURCHASE);
            break;
        case common::CASH_OUT:
        {
            unsigned char accountType = common::DEFAULT;
            unsigned char pinStatus = common::PIN_NOT_PROMPTED;

            dc.GetDataChar(TAG_TXN_ACCOUNT_TYPE, accountType);
            dc.GetDataChar(TAG_TXN_PIN_STATUS, pinStatus);
            if((accountType == common::CREDIT) && (pinStatus == common::PIN_PROMPTED_AND_BYPASSED))
                str = tr2(UI_STR_TXN_NAME_CASH_ADVANCE);
            else
                str = tr2(UI_STR_TXN_NAME_CASH_OUT);
        }
            break;
        case common::REFUND:
        case common::VOUCHER_ENTRY_REFUND:
            str = tr2(UI_STR_TXN_NAME_REFUND);
            break;
        case common::MERCHANT_DEPOSIT:
            str = tr2(UI_STR_TXN_NAME_MERCHANT_DEP);
            break;
        case common::PRE_AUTH:
            str = tr2(UI_STR_TXN_NAME_PRE_AUTH);
            break;
        case common::COMPLETION:
            str = tr2(UI_STR_TXN_NAME_COMPLETION);
            break;
        case common::CANCELLATION:
            str = tr2(UI_STR_TXN_NAME_CANCELLATION);
            break;
        case common::TIP_ADJUST:
            str = tr2(UI_STR_TXN_NAME_TIP_ADJUST);
            break;
        case common::LOGON:
            str = tr2(UI_STR_TXN_NAME_LOGON);
            break;
        case common::RKI:
            str = tr2(UI_STR_TXN_NAME_RKI);
            break;
        case common::VOID:
        {
			//ADKRA-1969 Print "VOID" for all void transactions
			str = tr2(UI_STR_TXN_NAME_VOID);
			/*
            int txnType = 0;
            dc.GetDataInt(TAG_TXN_PARENT_TXN_TYPE, txnType);
            if(txnType == common::PURCHASE)
                str = tr2(UI_STR_TXN_NAME_VOID_PURCHASE);
            else if(txnType == common::TIP_ADJUST)
                str = tr2(UI_STR_TXN_NAME_VOID_TIP_ADJUST);
            else if(txnType == common::REFUND)
                str = tr2(UI_STR_TXN_NAME_VOID_REFUND);
            else
                str = tr2(UI_STR_TXN_NAME_VOID);
			*/
        }
            break;
        case common::MANUAL_SETTLEMENT:
        case common::AUTO_SETTLEMENT:
        case common::FORCED_SETTLEMENT:
        case common::MEMORY_FULL_SETTLEMENT:
            str = tr2(UI_STR_TXN_NAME_SETTLEMENT);
            break;
        case common::MANUAL_CONFIG_UPDATE:
            str = tr2(UI_STR_TXN_NAME_CONFIG_UPDATE);
            break;
        default:
            dc.GetDataString(TAG_TXN_TRN_NAME, str);
            break;
	}

	long receiptInfo = 0;
	dc.GetDataLong(TAG_TXN_RECEIPT_INFO, receiptInfo);
	if (receiptInfo & TXN_INFO_REVERSAL_RECEIPT)
	{
		str += " " + tr2(UI_STR_TXN_NAME_REVERSAL);
	}
	else if (receiptInfo & TXN_INFO_CLEAR_OFFLINE_RECEIPT)
	{
		str += " " + tr2(UI_STR_TXN_NAME_CLEARED);
	}
}

std::string PrinterViewController::GetPrintErrorStr(int errorCode)
{
    std::string errorStr = "Unknown";
    switch (errorCode)
    {
        case vfiprt::PRT_OK:
        {
            errorStr = "Success";
            break;
        }
        case vfiprt::PRT_BUSY:
        {
            errorStr = "Busy";
            break;
        }
        case vfiprt::PRT_PAPERJAM:
        {
            errorStr = "Paper Jam";
            break;
        }
        case vfiprt::PRT_HEADOPEN:
        {
            errorStr = "Head Open";
            break;
        }
        case vfiprt::PRT_PAPEREND:
        {
            errorStr = "No paper";
            break;
        }
        case vfiprt::PRT_OVERHEAT:
        {
            errorStr = "Overheat";
            break;
        }
        case vfiprt::PRT_OVERVOLTAGE:
        {
            errorStr = "Over Voltage";
            break;
        }
        case vfiprt::PRT_UNDERVOLTAGE:
        {
            errorStr = "Under Voltage";
            break;
        }
        case vfiprt::PRT_FAIL:
        {
            errorStr = "Failed";
            break;
        }
        case vfiprt::PRT_NO_PRINTER:
        {
            errorStr = "No printer";
            break;
        }
        case vfiprt::PRT_UNSUPPORTED:
        {
            errorStr = "Not supported";
            break;
        }
        case vfiprt::PRT_INVALID_PARAM:
        {
            errorStr = "Invalid Para";
            break;
        }
        case vfiprt::PRT_NO_RESOURCE:
        {
            errorStr = "No Resource";
            break;
        }
        case vfiprt::PRT_FILE_NOT_FOUND:
        {
            errorStr = "File Not Found";
            break;
        }
        case vfiprt::PRT_PROTOCOL:
        {
            errorStr = "Protocol";
            break;
        }
        case vfiprt::PRT_TIMEOUT:
        {
            errorStr = "Timeout";
            break;
        }
    }
    return errorStr;
}

void PrinterViewController::ResetPrintingTime()
{
    m_printingTime = 0;
}

int64_t PrinterViewController::GetPrintingTime()
{
    return m_printingTime;
}
