/*
 * PrinterViewController.h
 *
 *  Created on: Apr 10, 2014
 *      Author: Artak Galstyan
 */

#ifndef PRINTERVIEWCONTROLLER_H_
#define PRINTERVIEWCONTROLLER_H_

#ifdef _VRXEVO
#include <svc_net.h>
#endif

#include <string>
#include "BViewController.h"
#include "Framework\AppComponents\Printer\PrintView.h"
#include "Framework\Core\Shared\GenericDataContainer.h"
#include "Framework\Presentation\UI\Translation.h"
#include "Framework\Presentation\UI\UIDefines.h"
#include "Framework\Core\Shared\TransactionInfo.h"
#include "Framework\AppComponents\Config\ConfigSQLite\ConfigManager.h"


#define __out 

//////////////////////////////////////////////////////////////////////////
//Abstract product
class PrinterView;

//////////////////////////////////////////////////////////////////////////

class PrinterViewController: public BViewController
{
public:
    PrinterViewController();
    virtual ~PrinterViewController();
	
	static vfiprt::PrtError getCurrentStatus();

	//ADKPrinter returns PrtError::PRT_OK even if there is no built-in printer.
	//so we need additional function for determining the printer availability, that uses OS API
	static bool isPrinterAvailable();
	void PrintPNGReceipt(std::string RcptName,std::string html);//aelshal
    virtual void execute();
    void PrintReceiptToPNG();
	void SetTransactionDataContainer(transaction::GenericDataContainer *pTDC);
	void SetDelayForFirstAttempt(int delay);
	void SetDisplayError(bool bSet) { m_bPopupErrorScreen = bSet; }
	void SetDisplayProgress(bool bSet) { m_bDisplayProgress = bSet; }

	void SetHeaderVisibile(bool bSet) { _showLogo = bSet; }
	void SetFooterVisibile(bool bSet) { _showFooter = bSet; }
	void SetMerchantInfoVisible(bool bSet) { _showMechantInfo = bSet; }

	void SetTransactionDetails(const std::map<std::string, std::string> &transDetails);
	virtual void UpdateFields();

	static std::string GetPrintErrorStr(int errorCode);
	static void ResetPrintingTime();
	static int64_t GetPrintingTime();
	void SetReceiptNamePNG(std::string RcptName);
protected:

	virtual bool OnBeforeBuild() { return true; }
	virtual bool OnAfterBuild() { return true; }

	virtual void BuildHeader();
	virtual void BuildMerchantDetails();
	virtual void BuildTransactionType(__out std::string &strTransactionName);
	virtual void GetTransactionType(__out int &strTransactionType);
	virtual void BuildBatchTime(__out std::string &strBatchOpenTime,__out std::string &strBatchLastTime);
	virtual void BuildTransactionDetails();

	virtual void BuildFinacialDetails() {}
	virtual void BuildTransactionTotals() {}
	virtual void BuildTransactionResult() {}
	virtual void BuildFooter();
	virtual bool DisplayProgress();

	virtual bool CreateNewReport();
	virtual bool ConstructReport();
	bool DestroyCurrentReport();

	void Reset();

	//////////////////////////////////////////////////////////////////////////
	void FormatDateTime(tm *dateTime);
	void FormatDateTime(tm *dateTime, std::string &mdate, std::string &mtime);
	void GetTransactionNameStr(transaction::GenericDataContainer &dc, std::string &str);

	//////////////////////////////////////////////////////////////////////////
	
	bool DisplayErrorAndAskPrintAgain(const std::string &strError);
	//////////////////////////////////////////////////////////////////////////
    /**
     * is called whenever EVENT_USER is received. the return code is taken from getCurrentViewRetcode.
     * @param[in] takes a retcode which is taken from current view by calling getCurrentViewRetcode
     */
    int handleUIEvent(int retcode);

    /**
	 * is called whenever EVENT_KBD is received. the return code is taken from getCurrentViewRetcode.
	 */
	int handleKeyboardEvent(int keycode);


	//////////////////////////////////////////////////////////////////////////
	typedef std::map<std::string, std::string> MapStr2Str;
	MapStr2Str _TransactionDetails;

	bool _showLogo;
	bool _showMechantInfo;
	bool _showSWVersion;
	bool _showFooter;

	MerchantPrintInfo _merchantPrintInfo;
	
	transaction::GenericDataContainer *m_pTxnDataCtr;

	PrinterView *_view;

	std::string m_strDate;
	std::string m_strTime;

	std::string m_batchOpenTime;
	std::string m_batchLastTime;
	int _firstPrintDelay;
	bool m_bPopupErrorScreen;
	bool m_bDisplayProgress;
protected:
	bool m_printStatus;
	static int64_t m_printingTime;
	std::string m_strCurrentTransactionName;
	std::string m_strRcptName;
};

#endif /* PRINTERVIEWCONTROLLER_H_ */
