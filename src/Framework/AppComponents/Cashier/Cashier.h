/*
 * Cashier.h
 *
 *  Created on: 4 Mar 2020
 *      Author: Eid
 */

#ifndef SRC_FRAMEWORK_APPCOMPONENTS_CASHIER_CASHIER_H_
#define SRC_FRAMEWORK_APPCOMPONENTS_CASHIER_CASHIER_H_

#include <string>

namespace cashier
{

enum CasherDataIndex
{
	CASHIER_DATA_REQ_TYPE,
	CASHIER_DATA_AMOUNT,
	CASHIER_DATA_RECEIPTNO,
	CASHIER_DATA_AUTHCODE,
	CASHIER_DATA_PAN,
	CASHIER_DATA_EXPIRY,
	CASHIER_DATA_REFERENCE_NUMBER
};
//--EMAD--070722--
enum CasherTrxType
{
	PURCHASE= 1,
	REFUND= 3,
	OFFLINE_SALE= 6,
	SETTLEMENT= 8,
	DUPLICATE= 12,
	PRINT_DETAILED,
	PRINT_SUMMARY,
	BATCH_HISTORY,
	PRINT_LAST_TRX= 17,
};

typedef struct tagCASHIERREQDATA
{
	char sReqType[5];
	char sAmount[20];
	char sReceiptNo[20];
	char sAuthCode[20];
	char sPan[25+1];
	char sExpiaryDate[10+1];
	char sReferenceNumber[22+1];
}CASHIERREQDATA;


extern CASHIERREQDATA g_cashierReqData;

class CashierMngr
{
private:
	CashierMngr();
public:
	static CashierMngr* GetInstance();

	bool Validate(char* msg,int size);
	int DsmRequest(char * a_buff, long a_bufSiz);
	int Execute();
	bool isCashierTxn(){return m_bCashierTxn;}
	void setCashiertxnFalse(){m_bCashierTxn = false;}
	std::string GetCashierData(CasherDataIndex index);
protected:
    ~CashierMngr();
private:
	static CashierMngr* obj;
	CASHIERREQDATA m_cashierReqData;
	char mPOSText[22];
	bool m_bCashierTxn;
	bool ConfirmAmount();
};

}//namespace



#endif /* SRC_FRAMEWORK_APPCOMPONENTS_CASHIER_CASHIER_H_ */
