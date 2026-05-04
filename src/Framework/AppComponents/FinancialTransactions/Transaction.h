/*
 * FinancialTransaction.h
 *
 *  Created on: Feb 18, 2015
 *      Author: gssdev
 */

#ifndef FINANCIAL_TRANSACTION_H_
#define FINANCIAL_TRANSACTION_H_

#include "IFinancialTransaction.h"
#include "Framework\Core\Card\Card.h"
#include "Framework\Core\Shared\Amount.h"
#include "Framework\Core\Shared\Common.h"
#include "Framework\Core\Shared\GenericDataContainer.h"
#include "emv/EMV_CT_Interface.h"
#include "Framework\Core\Shared\TransactionInfo.h"
#include "Framework\Core\Utilities\util.h"

#ifndef SUCCESS
#define SUCCESS 0x00000000
#endif


namespace vfiafc {

class TransactionParams {
public:
	TransactionParams& operator=(const TransactionParams& other) {
		if (this != &other) {
		    type = other.type;
		    name = other.name;
			merchantId = other.merchantId;
			merchantName = other.merchantName;
			merchantAddress = other.merchantAddress;
			businessDay = other.businessDay;
			batchNumber = other.batchNumber;
			txnNumber= other.txnNumber;
			txnReceiptHeader = other.txnReceiptHeader;
			txnReceiptFooter = other.txnReceiptFooter;
			currencyName = other.currencyName;

			// Amount
			baseAmount = other.baseAmount;
			tipAmount = other.tipAmount;
			discountAmount = other.discountAmount;
			cashoutAmount = other.cashoutAmount;
			totalAmount = other.totalAmount;

			//User
			userId = other.userId;

			// Card details
			accountType     = other.accountType;
			//cardType        = other.cardType;
			cardEntryMode   = other.cardEntryMode;
			cardPAN         = other.cardPAN;
			cardExpiryDate  = other.cardExpiryDate;
			cardCVV         = other.cardCVV;
			cvvBypassReason = other.cvvBypassReason;
			manualEntryType = other.manualEntryType;
			track2Data      = other.track2Data;
			track2DataLen   = other.track2DataLen;
			TransactionId   =other.TransactionId;
			OrderId         =other.OrderId;
		}
		return *this;
	}
	TransactionParams()
	{
		businessDay = "1231";
		type = common::UNDEFINED;
		name = "UNDEFINED";
	}
public:
	common::TransactionType type;
	std::string name;

	// Merchant stuff
	int merchantId; //TAG_MER_NUMBER
	std::string merchantName; //TAG_MER_NAME //NOT USED IN Acquirer
	std::string merchantAddress; //TAG_MER_ADDRESS //NOT USED IN Acquirer
	std::string merchantCity; //TAG_MER_ADDRESS //NOT USED IN Acquirer
	std::string merchantCountry; //TAG_MER_ADDRESS //NOT USED IN Acquirer
	std::string businessDay; // TAG_ACQ_HOST_BUSINESS_DAY //This could be hardcoded to "0000" (xml value is this)
	int batchNumber; //TAG_ACQ_M_BATCH_NUMBER // Is this incremental?
	uint64_t txnNumber; //TODO should be separated from the STAN

	std::string txnReceiptHeader; //TAG_TXN_RECEIPT_HEADER //Not used
	std::string txnReceiptFooter; //TAG_TXN_RECEIPT_FOOTER //Not used
	std::string currencyName; //TAG_TXN_CURRENCY_NAME //Not used

	// Amount
	common::Amount baseAmount; //TAG_TXN_BASE_AMT
	common::Amount tipAmount; //TAG_TXN_TIP_AMOUNT
	common::Amount discountAmount; //TAG_TXN_DISCOUNT_AMOUNT
	common::Amount cashoutAmount; //TAG_TXN_CASHBACK_AMT
	common::Amount totalAmount; //TAG_TXN_TOTAL_AMT // Calculate this. Remove this from here.

	// User
	int userId; //TAG_TXN_USER_ID //Hard code this?


	// Card details
	common::AccountType accountType; //TAG_TXN_ACCOUNT_TYPE
	//common::CardType cardType; //TAG_CARD_CARD_TYPE
	card::ICard::CardEntryMode cardEntryMode; //TAG_CARD_ENTRY_MODE
	std::string cardPAN; //TAG_CARD_PAN // If Manual
	std::string cardExpiryDate; //TAG_CARD_EXPIRY_DATE //What is the date format?
	std::string cardCVV; //TAG_CARD_CVV
	card::ICard::CardCvvBypassReason cvvBypassReason; // TAG_CARD_CVV_BYPASS_REASON - If no cvv given
	card::ICard::ManualEntryType manualEntryType; //TAG_CARD_MANUAL_ENTRY_TYPE

	//unsigned char* T_5F34_PANSequenceNo; // TAG_CARD_5F34_PAN_SEQ_NO //EMV_CT_Interface.h
	//EMV_CT_TRACK2_TYPE track2Data; //TAG_CARD_TRACK2_DATA and TAG_CARD_TRACK2_LENGTH
	std::string track2Data;
	int track2DataLen;
	//TODO: More CTLS and Contact card info to be added here.
	std::string TransactionId; //TODO TransactionId for MPGS
	std::string OrderId; //TODO OrderId for MPGS
};

class Transaction : public IFinancialTransaction {
public:
	Transaction(const TransactionParams& params);
	Transaction(const TransactionParams& params,transaction::GenericDataContainer * dataContainer);//--HSHM--071117--
	virtual ~Transaction();

	bool PrintDuplicate();
	void PrintMerchantCopy();
	bool PrintCustomerCopy();

	int GetTotals(common::Amount &purchases, common::Amount &refunds, common::Amount &TerminalTotals);
	int DeleteJrn();

	virtual bool execute(int& extendedError) { return false; }
	virtual bool registerOffline(const std::string &strAuthCode);

	bool RequiresSignature();
	bool AcceptSignature(bool bAccept);

protected:
	virtual bool PrintDuplicate(transaction::GenericDataContainer *transactionDataParam);
	virtual bool PrintMerchantCopy(transaction::GenericDataContainer *transactionDataParam);
	virtual bool PrintCustomerCopy(transaction::GenericDataContainer *transactionDataParam);
	bool UpdateTxnInfo();

	transaction::GenericDataContainer *m_pTxnDC;

	TransactionParams mParams;
private:
	virtual void InitDataContainer();
	void InitDataContainer(transaction::GenericDataContainer * dataContainer);//--HSHM--071117-- added
	void GenerateTransactionID(std::string &txnId);

	bool ownsDataContainer;//--HSHM--071117--

};

} /* namespace vfiafc */
#endif /* FINANCIAL_TRANSACTION_H_ */
