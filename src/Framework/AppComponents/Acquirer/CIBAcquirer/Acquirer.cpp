#include <log/liblog.h>
#include <stdio.h>
#include <iomanip>
#include<iostream>
#include <sstream>
#include <cstdlib>
#include <stdlib.h>
#include<algorithm>

#include "Acquirer.h"
#include "Framework\Core\Utilities\bcd_utils.h"
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Core\Utilities\util.h"
#include "Framework\Presentation\UI\Translation.h"
#include "Framework\AppComponents\Config\IConfigProvider.h"
#include "Framework\AppComponents\MessagePacker\IMessagePackerFactory.h"
#include "Framework\AppComponents\Acquirer\CIBAcquirerMessageData.h"
#include "Framework\AppComponents\MessagePacker\ISO8583MessagePacker.h"
#include "Framework\AppComponents\MessagePacker\JSONMessagePacker.h"
#include "Framework\Core\Shared\AppException.h"
#include "Framework\Core\Shared\TransactionTags.h"
#include "Framework\Core\Card\CardTags.h"
#include "Framework\AppComponents\Journal\JournalError.h"
#include "Framework\Core\Shared\GenericDataContainer.h"
#include "Framework\Core\Shared\TransactionInfo.h"
#include "Framework\AppComponents\Card\MerchantTags.h"

#include "Framework\AppComponents\AppComponents.h"
#include "Framework\AppComponents\Journal\VFIJournal.h"
#include "Framework\AppComponents\Journal\UPGBatchTotals.h"
#include "Framework\AppComponents\Journal\UPGJournal.h"
#include "Framework/AppComponents/Journal/IPNBatchTotals.h"
#include "Framework/AppComponents/Journal/IPNJournal.h"
#include "Framework\AppComponents\Config\ConfigSQLite\ConfigManager.h"
#include "Framework/Presentation/Controllers/AlertMessageViewController.h"
#include "Framework\Presentation\Controllers\SelectCurrencyViewController.h"
#include "Framework\AppComponents\FinancialTransactions\ReportReceipt.h"
#include "Framework\AppComponents\FinancialTransactions\NoBatch.h"
#include "Framework\AppComponents\FinancialTransactions\Transaction.h"
#include "Framework\Presentation\Controllers\StatusVC.h"
#include "Framework\AppComponents\Acquirer\UPG_Tags.h"
#include "Framework/AppComponents/Acquirer/IPN_Tags.h"
#include "Framework/AppComponents/Network/SerialComm.h"
#include "curl/curl.h"
#include <com/libcom.h>
#include <fstream>
#include <istream>
#include <iterator>
#include <iostream>
#include <string>
#include <sysinfo/sysbar.h>
#include <bitset>

#ifdef _VRXEVO
#include <sys/time.h>
#endif
#include <sysinfo/sysinfo.h>
//#include "Journal/VFI/VFIJournal.h"
using namespace std;
using namespace config;
using namespace journal;

#define MSG_HEADER_LENGTH			5



using namespace netutils;
using namespace config;
using namespace utility;
using namespace bcd;
using namespace _protocol;
using namespace generic;


static DL_ISO8583_MSG_FIELD_DEF _fields0904_DCC[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
{   2  , 0, com_verifone_TLVLite::ConstData("\xDF\x02", 2) }, // Primary Account Number (PAN)						//F2 C Card Number
{   3  , 1, com_verifone_TLVLite::ConstData("\xDF\x03", 2) }, // Processing code									//F3 M Processing Code
{   4  , 1, com_verifone_TLVLite::ConstData("\xDF\x04", 2) }, // Transaction amount									//F4 M Transaction Amount
{   37 , 1, com_verifone_TLVLite::ConstData("\xDF\x37", 2)  }, // Retrieval reference number					    //F37 M Retrieval Reference Number
{   42 , 1, com_verifone_TLVLite::ConstData("\xDF\x42", 2)  }, // Card acceptor ID (CAID)							//F42 M Merchant ID
{   48 , 1, com_verifone_TLVLite::ConstData("\xDF\x48", 2)  }
};

static DL_ISO8583_MSG_FIELD_DEF _fields0914_DCC[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
{   3  , 1, com_verifone_TLVLite::ConstData("\xDF\x03", 2) }, // Processing code								//F3 R
{   5 ,  0, com_verifone_TLVLite::ConstData("\xDF\x05", 2)  },
{   37 , 0, com_verifone_TLVLite::ConstData("\xDF\x37", 2)  },
{   39 , 1, com_verifone_TLVLite::ConstData("\xDF\x39", 2)  },
{   44 , 0, com_verifone_TLVLite::ConstData("\xDF\x44", 2)  },
{   50 , 0, com_verifone_TLVLite::ConstData("\xDF\x50", 2)  },
{   55 , 0, com_verifone_TLVLite::ConstData("\xDF\x55", 2)  },
{   56 , 0, com_verifone_TLVLite::ConstData("\xDF\x53", 2)  },
{   57 , 0, com_verifone_TLVLite::ConstData("\xDF\x57", 2)  },
{   58 , 0, com_verifone_TLVLite::ConstData("\xDF\x58", 2)  },
{   59 , 0, com_verifone_TLVLite::ConstData("\xDF\x59", 2)  },
{   60 , 0, com_verifone_TLVLite::ConstData("\xDF\x60", 2)  }
};

static DL_ISO8583_MSG_FIELD_DEF _fields0200_Void[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
{   2  , 0, com_verifone_TLVLite::ConstData("\xDF\x02", 2) }, // Primary Account Number (PAN)						//F2 C Card Number

{   3  , 1, com_verifone_TLVLite::ConstData("\xDF\x03", 2) }, // Processing code									//F3 M Processing Code
																														//02A000=Void Sale Transaction
																														//22A000=Void Refund Transaction
																														//28A000=Void Deposit/Payment Transaction
																															//A is the account type selected at the terminal
																																//Value 0=default account or no selection supported
																																//Value 1=savings account																																//Value 2=checking account																																//Value 3=credit account
{   4  , 1, com_verifone_TLVLite::ConstData("\xDF\x04", 2) }, // Transaction amount									//F4 M Transaction Amount
{   5  , 0, com_verifone_TLVLite::ConstData("\xDF\x05", 2) }, // Transaction amount									//F4 M Transaction Amount
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  },// Trace Audit Number									//F11 M Systems Trace Audit Number
																														//This value accompanies the transaction and should be
																														//used in any subsequent cancellations or reversals.
{   11 , 0, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, // Local transaction date and time					//F12 M Local Time

{   12 , 1, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time					//F12 M Local Time

{   13 , 1, com_verifone_TLVLite::ConstData("\xDF\x13", 2)  }, // Local transaction date and time					//F13 M Local Date

{   14 , 0, com_verifone_TLVLite::ConstData("\xDF\x14", 2)  }, // Expiry date										//F14 C Expiration Date
{   22 , 1, com_verifone_TLVLite::ConstData("\xDF\x22", 2)  }, // POS data											//F22 M POS Entry Mode
																														//See section 10 for values
{   24 , 1, com_verifone_TLVLite::ConstData("\xDF\x24", 2)  }, // NII												//F24 M Acquirer ID
{   25 , 1, com_verifone_TLVLite::ConstData("\xDF\x25", 2)  }, // Message Reason Code								//F25 M POS Condition Code
																														//See section 10 for values
//{   35 , 0, com_verifone_TLVLite::ConstData("\xDF\x35", 2)  }, // Track 2 data										//F35 C Track 2 Data
{   37 , 1, com_verifone_TLVLite::ConstData("\xDF\x37", 2)  }, // Retrieval reference number					    //F37 M Retrieval Reference Number
																														//FDH assigned reference number for the transaction.
{   38 , 1, com_verifone_TLVLite::ConstData("\xDF\x38", 2)  }, // Auth. Id. Response
																														//Must be retained by the terminal
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID)		//F41 M Terminal ID
{   42 , 1, com_verifone_TLVLite::ConstData("\xDF\x42", 2)  }, // Card acceptor ID (CAID)							//F42 M Merchant ID
{   49 , 0, com_verifone_TLVLite::ConstData("\xDF\x49", 2)  }, // Transaction currency code							//F49 M Currency Code
{   55 , 0, com_verifone_TLVLite::ConstData("\xDF\x55", 2)  }, // ICC data											//F55 C See section 10
{   60 , 0, com_verifone_TLVLite::ConstData("\xDF\x60", 2)  },
{   62 , 1, com_verifone_TLVLite::ConstData("\xDF\x62", 2)  }														//F62 M See section 10
};

static DL_ISO8583_MSG_FIELD_DEF _fields0210_Void[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
{   3  , 1, com_verifone_TLVLite::ConstData("\xDF\x03", 2) }, // Processing code								//F3 R
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  },// Trace Audit Number								//F11 R
{   12 , 1, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time				//F12 M Local Time
{   13 , 1, com_verifone_TLVLite::ConstData("\xDF\x13", 2)  }, // Local transaction date and time				//F13 M Local Date
{   24 , 1, com_verifone_TLVLite::ConstData("\xDF\x24", 2)  }, // NII											//F24 R
{   37 , 1, com_verifone_TLVLite::ConstData("\xDF\x37", 2)  }, // Retrieval reference number				    //F37 M Retrieval Reference Number
																													//FDH assigned reference number for the transaction.
																													//Must be retained by the terminal
{   38 , 0, com_verifone_TLVLite::ConstData("\xDF\x38", 2)  }, // Approval Code									//F38 C Authorisation Code
{   39 , 1, com_verifone_TLVLite::ConstData("\xDF\x39", 2)  }, // Action code									//F39 M Response Code
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID) //F41 R
{   55 , 0, com_verifone_TLVLite::ConstData("\xDF\x55", 2)  }, // ICC data										//F55 C See section 10
{   62 , 0, com_verifone_TLVLite::ConstData("\xDF\x63", 2)  }													//F63 C See section 10
};

static DL_ISO8583_MSG_FIELD_DEF _fields0200_INSTALLMENT[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
//{   2  , 0, com_verifone_TLVLite::ConstData("\xDF\x02", 2) }, // Primary Account Number (PAN)						//F2 C Card Number

{   3  , 1, com_verifone_TLVLite::ConstData("\xDF\x03", 2) }, // Processing code									//F3 M Processing Code
																														//02A000=Void Sale Transaction
																														//22A000=Void Refund Transaction
																														//28A000=Void Deposit/Payment Transaction
																															//A is the account type selected at the terminal
																																//Value 0=default account or no selection supported
																																//Value 1=savings account																																//Value 2=checking account																																//Value 3=credit account
{   4  , 1, com_verifone_TLVLite::ConstData("\xDF\x04", 2) }, // Transaction amount									//F4 M Transaction Amount
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  },// Trace Audit Number									//F11 M Systems Trace Audit Number
																														//This value accompanies the transaction and should be
																														//used in any subsequent cancellations or reversals.
//{   12 , 1, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time					//F12 M Local Time

//{   13 , 1, com_verifone_TLVLite::ConstData("\xDF\x13", 2)  }, // Local transaction date and time					//F13 M Local Date

//{   14 , 0, com_verifone_TLVLite::ConstData("\xDF\x14", 2)  }, // Expiry date										//F14 C Expiration Date
{   22 , 1, com_verifone_TLVLite::ConstData("\xDF\x22", 2)  }, // POS data											//F22 M POS Entry Mode
																														//See section 10 for values
{   24 , 1, com_verifone_TLVLite::ConstData("\xDF\x24", 2)  }, // NII												//F24 M Acquirer ID
{   25 , 1, com_verifone_TLVLite::ConstData("\xDF\x25", 2)  }, // Message Reason Code								//F25 M POS Condition Code
																														//See section 10 for values
{   35 , 0, com_verifone_TLVLite::ConstData("\xDF\x35", 2)  }, // Track 2 data										//F35 C Track 2 Data
//{   37 , 1, com_verifone_TLVLite::ConstData("\xDF\x37", 2)  }, // Retrieval reference number					    //F37 M Retrieval Reference Number
																														//FDH assigned reference number for the transaction.
//{   38 , 1, com_verifone_TLVLite::ConstData("\xDF\x38", 2)  }, // Auth. Id. Response
																														//Must be retained by the terminal
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID)		//F41 M Terminal ID
{   42 , 1, com_verifone_TLVLite::ConstData("\xDF\x42", 2)  }, // Card acceptor ID (CAID)							//F42 M Merchant ID
{   52 , 0, com_verifone_TLVLite::ConstData("\xDF\x52", 2)  }, // Transaction currency code							//F49 M Currency Code
{   55 , 0, com_verifone_TLVLite::ConstData("\xDF\x55", 2)  }, // ICC data											//F55 C See section 10
//{   60 , 0, com_verifone_TLVLite::ConstData("\xDF\x60", 2)  },
{   62 , 1, com_verifone_TLVLite::ConstData("\xDF\x62", 2)  },														//F62 M See section 10
{   63 , 1, com_verifone_TLVLite::ConstData("\xDF\x63", 2)  }														//F62 M See section 10
};

static DL_ISO8583_MSG_FIELD_DEF _fields0210_INSTALLMENT[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
{   3  , 1, com_verifone_TLVLite::ConstData("\xDF\x03", 2) }, // Processing code								//F3 R
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  },// Trace Audit Number								//F11 R
{   12 , 1, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time				//F12 M Local Time
{   13 , 1, com_verifone_TLVLite::ConstData("\xDF\x13", 2)  }, // Local transaction date and time				//F13 M Local Date
{   24 , 1, com_verifone_TLVLite::ConstData("\xDF\x24", 2)  }, // NII											//F24 R
{   37 , 1, com_verifone_TLVLite::ConstData("\xDF\x37", 2)  }, // Retrieval reference number				    //F37 M Retrieval Reference Number
																													//FDH assigned reference number for the transaction.
																													//Must be retained by the terminal
{   38 , 0, com_verifone_TLVLite::ConstData("\xDF\x38", 2)  }, // Approval Code									//F38 C Authorisation Code
{   39 , 1, com_verifone_TLVLite::ConstData("\xDF\x39", 2)  }, // Action code									//F39 M Response Code
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID) //F41 R
{   55 , 0, com_verifone_TLVLite::ConstData("\xDF\x55", 2)  }, // ICC data										//F55 C See section 10
{   62 , 0, com_verifone_TLVLite::ConstData("\xDF\x63", 2)  }													//F63 C See section 10
};
//aelshal PreAuth
static DL_ISO8583_MSG_FIELD_DEF _fields0100_PreAuth[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
//{   1  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // secondary bitmap
//{   2  , 0, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Primary Account Number (PAN)
{   3  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Processing code
{   4  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Transaction amount
//{   7  , 1, com_verifone_TLVLite::ConstData("\xDF\x07", 2)  }, // Transmission date and time
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, // System Trace Audit Number (STAN)
//{   12 , 0, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time
//{   13 , 0, com_verifone_TLVLite::ConstData("\xDF\x13", 2)  }, // Local transaction date and time
//{   14 , 0, com_verifone_TLVLite::ConstData("\xDF\x14", 2)  }, // Expiry date
//{   19 , 0, com_verifone_TLVLite::ConstData("\xDF\x19", 2)  }, // NII
{   22 , 1, com_verifone_TLVLite::ConstData("\xDF\x22", 2)  }, // POS data
//{   23 , 0, com_verifone_TLVLite::ConstData("\xDF\x23", 2)  }, // PAN Sequence Number
{   24 , 1, com_verifone_TLVLite::ConstData("\xDF\x24", 2)  }, // NII
{   25 , 0, com_verifone_TLVLite::ConstData("\xDF\x25", 2)  }, // Message Reason Code
//{   32 , 0, com_verifone_TLVLite::ConstData("\xDF\x32", 2)  }, // Acquiring Institution Identification Code (AIIC)
{   35 , 0, com_verifone_TLVLite::ConstData("\xDF\x35", 2)  }, // Track 2 data
//{   37 , 0, com_verifone_TLVLite::ConstData("\xDF\x37", 2)  }, // Retrieval reference number
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID)
{   42 , 1, com_verifone_TLVLite::ConstData("\xDF\x42", 2)  }, // Card acceptor ID (CAID)
//{   46 , 0, com_verifone_TLVLite::ConstData("\xDF\x46", 2)  }, // Amounts fee
//{   48 , 0, com_verifone_TLVLite::ConstData("\xDF\x48", 2)  }, // Additional data Private
//{   49 , 0, com_verifone_TLVLite::ConstData("\xDF\x49", 2)  }, // Transaction currency code
{   52 , 0, com_verifone_TLVLite::ConstData("\xDF\x52", 2)  }, // Personal Identification Number (PIN) data
//{   54 , 0, com_verifone_TLVLite::ConstData("\xDF\x54", 2)  }, // Additional amounts (sale + cash out)
{   55 , 0, com_verifone_TLVLite::ConstData("\xDF\x55", 2)  }, // ICC data
{   62 , 0, com_verifone_TLVLite::ConstData("\xDF\x62", 2)  } // INVOICE
};

// CIB - 0210 - Financial transaction response

static DL_ISO8583_MSG_FIELD_DEF _fields0110_PreAuth[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
//{   1  , 0, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // secondary bitmap
{   3  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Processing code
{   4  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Transaction amount
//{   7  , 1, com_verifone_TLVLite::ConstData("\xDF\x07", 2)  }, // Transmission date and time
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, // System Trace Audit Number (STAN)
{   12 , 1, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time
{   13 , 0, com_verifone_TLVLite::ConstData("\xDF\x13", 2)  }, // Local transaction date and time
//{   18 , 0, com_verifone_TLVLite::ConstData("\xDF\x18", 2)  }, // Reconciliation date
{   24 , 0, com_verifone_TLVLite::ConstData("\xDF\x24", 2)  }, // NII
{   37 , 1, com_verifone_TLVLite::ConstData("\xDF\x37", 2)  }, // Retrieval reference number
{   38 , 0, com_verifone_TLVLite::ConstData("\xDF\x38", 2)  }, // Approval Code
{   39 , 1, com_verifone_TLVLite::ConstData("\xDF\x39", 2)  }, // Action code
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID)
//{   42 , 1, com_verifone_TLVLite::ConstData("\xDF\x42", 2)  }, // Card acceptor ID (CAID)
{   49 , 0, com_verifone_TLVLite::ConstData("\xDF\x49", 2)  }, //
{   51 , 0, com_verifone_TLVLite::ConstData("\xDF\x51", 2)  }, //
{   54 , 0, com_verifone_TLVLite::ConstData("\xDF\x54", 2)  }, //
{   55 , 0, com_verifone_TLVLite::ConstData("\xDF\x55", 2)  }, // ICC data
//{   60 , 0, com_verifone_TLVLite::ConstData("\xDF\x60", 2)  }, // Network management data
//{   64 , 0, com_verifone_TLVLite::ConstData("\xDF\x64\x25", 3)  }, // Message Authentication Code
//{   68 , 0, com_verifone_TLVLite::ConstData("\xDF\x68\x25", 3)  }, // Configuration Action code
//{   70 , 0, com_verifone_TLVLite::ConstData("\xDF\x70\x25", 3)  }, // Network Management Information Code
//{   128  , 0, com_verifone_TLVLite::ConstData("\xDF\x1\x2\x8\x25", 4)  } // Message Authentication Code
};
//end aelshal PreAuth

static DL_ISO8583_MSG_FIELD_DEF _fields0200_REFUND[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
//{   1  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // secondary bitmap
//{   2  , 0, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Primary Account Number (PAN)
{   3  , 1, com_verifone_TLVLite::ConstData("\xDF\x03", 2) }, // Processing code
{   4  , 1, com_verifone_TLVLite::ConstData("\xDF\x04", 2) }, // Transaction amount
{   5  , 0, com_verifone_TLVLite::ConstData("\xDF\x05", 5) }, // Transaction amount
//{   7  , 1, com_verifone_TLVLite::ConstData("\xDF\x07", 2)  }, // Transmission date and time
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, // System Trace Audit Number (STAN)
//{   12 , 0, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time
//{   13 , 0, com_verifone_TLVLite::ConstData("\xDF\x13", 2)  }, // Local transaction date and time
//{   14 , 0, com_verifone_TLVLite::ConstData("\xDF\x14", 2)  }, // Expiry date
//{   19 , 0, com_verifone_TLVLite::ConstData("\xDF\x19", 2)  }, // NII
{   22 , 1, com_verifone_TLVLite::ConstData("\xDF\x22", 2)  }, // POS data
//{   23 , 0, com_verifone_TLVLite::ConstData("\xDF\x23", 2)  }, // PAN Sequence Number
{   24 , 1, com_verifone_TLVLite::ConstData("\xDF\x24", 2)  }, // NII
{   25 , 0, com_verifone_TLVLite::ConstData("\xDF\x25", 2)  }, // Message Reason Code
//{   32 , 0, com_verifone_TLVLite::ConstData("\xDF\x32", 2)  }, // Acquiring Institution Identification Code (AIIC)
{   35 , 0, com_verifone_TLVLite::ConstData("\xDF\x35", 2)  }, // Track 2 data
//{   37 , 0, com_verifone_TLVLite::ConstData("\xDF\x37", 2)  }, // Retrieval reference number
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID)
{   42 , 1, com_verifone_TLVLite::ConstData("\xDF\x42", 2)  }, // Card acceptor ID (CAID)
//{   46 , 0, com_verifone_TLVLite::ConstData("\xDF\x46", 2)  }, // Amounts fee
//{   48 , 0, com_verifone_TLVLite::ConstData("\xDF\x48", 2)  }, // Additional data Private
{   49 , 0, com_verifone_TLVLite::ConstData("\xDF\x49", 2)  }, // Transaction currency code
{   50 , 0, com_verifone_TLVLite::ConstData("\xDF\x50", 2)  }, // Transaction currency code
{   52 , 0, com_verifone_TLVLite::ConstData("\xDF\x52", 2)  }, // Personal Identification Number (PIN) data
//{   54 , 0, com_verifone_TLVLite::ConstData("\xDF\x54", 2)  }, // Additional amounts (sale + cash out)
{   55 , 0, com_verifone_TLVLite::ConstData("\xDF\x55", 2)  }, // ICC data
{   62 , 0, com_verifone_TLVLite::ConstData("\xDF\x62", 2)  } // INVOICE
};

// NBE - 0210 - Financial transaction response

static DL_ISO8583_MSG_FIELD_DEF _fields0210_REFUND[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
//{   1  , 0, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // secondary bitmap
{   3  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Processing code
{   4  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Transaction amount
//{   7  , 1, com_verifone_TLVLite::ConstData("\xDF\x07", 2)  }, // Transmission date and time
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, // System Trace Audit Number (STAN)
{   12 , 1, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time
{   13 , 0, com_verifone_TLVLite::ConstData("\xDF\x13", 2)  }, // Local transaction date and time
//{   18 , 0, com_verifone_TLVLite::ConstData("\xDF\x18", 2)  }, // Reconciliation date
{   24 , 0, com_verifone_TLVLite::ConstData("\xDF\x24", 2)  }, // NII
{   37 , 1, com_verifone_TLVLite::ConstData("\xDF\x37", 2)  }, // Retrieval reference number
{   38 , 0, com_verifone_TLVLite::ConstData("\xDF\x38", 2)  }, // Approval Code
{   39 , 1, com_verifone_TLVLite::ConstData("\xDF\x39", 2)  }, // Action code
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID)
//{   42 , 1, com_verifone_TLVLite::ConstData("\xDF\x42", 2)  }, // Card acceptor ID (CAID)
{   49 , 0, com_verifone_TLVLite::ConstData("\xDF\x49", 2)  }, //
{   51 , 0, com_verifone_TLVLite::ConstData("\xDF\x51", 2)  }, //
{   54 , 0, com_verifone_TLVLite::ConstData("\xDF\x54", 2)  }, //
{   55 , 0, com_verifone_TLVLite::ConstData("\xDF\x55", 2)  }, // ICC data
//{   60 , 0, com_verifone_TLVLite::ConstData("\xDF\x60", 2)  }, // Network management data
//{   64 , 0, com_verifone_TLVLite::ConstData("\xDF\x64\x25", 3)  }, // Message Authentication Code
//{   68 , 0, com_verifone_TLVLite::ConstData("\xDF\x68\x25", 3)  }, // Configuration Action code
//{   70 , 0, com_verifone_TLVLite::ConstData("\xDF\x70\x25", 3)  }, // Network Management Information Code
//{   128  , 0, com_verifone_TLVLite::ConstData("\xDF\x1\x2\x8\x25", 4)  } // Message Authentication Code
};
// aelshal Refund

static DL_ISO8583_MSG_FIELD_DEF _fields0220[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
{   2  , 0, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Primary Account Number (PAN)
{   3  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Processing code
{   4  , 1, com_verifone_TLVLite::ConstData("\xDF\x04", 2) }, // Transaction amount
{   5  , 0, com_verifone_TLVLite::ConstData("\xDF\x05", 2) }, // Transaction amount
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, // System Trace Audit Number (STAN)
{   12 , 0, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time
{   13 , 0, com_verifone_TLVLite::ConstData("\xDF\x13", 2)  }, // Local transaction date and time
{   14 , 0, com_verifone_TLVLite::ConstData("\xDF\x14", 2)  }, // Expiry date
{   22 , 1, com_verifone_TLVLite::ConstData("\xDF\x22", 2)  }, // POS data
{   24 , 1, com_verifone_TLVLite::ConstData("\xDF\x24", 2)  }, // NII
{   25 , 0, com_verifone_TLVLite::ConstData("\xDF\x25", 2)  }, // Message Reason Code
{   38 , 0, com_verifone_TLVLite::ConstData("\xDF\x38", 2)  }, // Approval Code
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID)
{   42 , 1, com_verifone_TLVLite::ConstData("\xDF\x42", 2)  }, // Card acceptor ID (CAID)
{   49 , 0, com_verifone_TLVLite::ConstData("\xDF\x49", 2)  },
{   50 , 0, com_verifone_TLVLite::ConstData("\xDF\x50", 2)  },
{   55 , 0, com_verifone_TLVLite::ConstData("\xDF\x55", 2)  }, // ICC data
{   62 , 0, com_verifone_TLVLite::ConstData("\xDF\x62", 2)  } // INVOICE
};

// NBE - 0230 - offline sale response  //bitmap 001800000A800002

static DL_ISO8583_MSG_FIELD_DEF _fields0230[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
{   12 , 1, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time
{   13 , 0, com_verifone_TLVLite::ConstData("\xDF\x13", 2)  }, // Local transaction date and time
{   37 , 1, com_verifone_TLVLite::ConstData("\xDF\x37", 2)  }, // Retrieval reference number
{   39 , 1, com_verifone_TLVLite::ConstData("\xDF\x39", 2)  }, // Action code
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID)
{   63 , 1, com_verifone_TLVLite::ConstData("\xDF\x63", 2)  } // Batch Totals
};


static DL_ISO8583_MSG_FIELD_DEF _fields0220_COMPLETION[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
{   2  , 0, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Primary Account Number (PAN)
{   3  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Processing code
{   4  , 1, com_verifone_TLVLite::ConstData("\xDF\x04", 2) }, // Transaction amount
{   5  , 0, com_verifone_TLVLite::ConstData("\xDF\x05", 2) }, // Transaction amount
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, // System Trace Audit Number (STAN)
{   12 , 0, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time
{   13 , 0, com_verifone_TLVLite::ConstData("\xDF\x13", 2)  }, // Local transaction date and time
{   14 , 0, com_verifone_TLVLite::ConstData("\xDF\x14", 2)  }, // Expiry date
{   22 , 1, com_verifone_TLVLite::ConstData("\xDF\x22", 2)  }, // POS data
{   24 , 1, com_verifone_TLVLite::ConstData("\xDF\x24", 2)  }, // NII
{   25 , 0, com_verifone_TLVLite::ConstData("\xDF\x25", 2)  }, // Message Reason Code
{   38 , 0, com_verifone_TLVLite::ConstData("\xDF\x38", 2)  }, // Approval Code
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID)
{   42 , 1, com_verifone_TLVLite::ConstData("\xDF\x42", 2)  }, // Card acceptor ID (CAID)
{   49 , 0, com_verifone_TLVLite::ConstData("\xDF\x49", 2)  },
{   50 , 0, com_verifone_TLVLite::ConstData("\xDF\x50", 2)  },
{   55 , 0, com_verifone_TLVLite::ConstData("\xDF\x55", 2)  }, // ICC data
{   62 , 0, com_verifone_TLVLite::ConstData("\xDF\x62", 2)  } // INVOICE
};

// NBE - 0230 - offline sale response  //bitmap 001800000A800002

static DL_ISO8583_MSG_FIELD_DEF _fields0230_COMPLETION[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
{   12 , 1, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time
{   13 , 0, com_verifone_TLVLite::ConstData("\xDF\x13", 2)  }, // Local transaction date and time
{   37 , 1, com_verifone_TLVLite::ConstData("\xDF\x37", 2)  }, // Retrieval reference number
{   39 , 1, com_verifone_TLVLite::ConstData("\xDF\x39", 2)  }, // Action code
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID)
{   63 , 1, com_verifone_TLVLite::ConstData("\xDF\x63", 2)  } // Batch Totals
};

// SPS - 1800 - Network Management Logon request
static DL_ISO8583_MSG_FIELD_DEF _fields1800[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
{   1  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // secondary bitmap
{   7  , 1, com_verifone_TLVLite::ConstData("\xDF\x07", 2)  }, // Transmission date and time
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, // System Trace Audit Number (STAN)
{   12 , 1, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time
{   19 , 0, com_verifone_TLVLite::ConstData("\xDF\x19", 2)  }, // NII
{   32 , 0, com_verifone_TLVLite::ConstData("\xDF\x32", 2)  }, // Acquiring Institution Identification Code (AIIC)
{   41 , 0, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID)
{   42 , 1, com_verifone_TLVLite::ConstData("\xDF\x42", 2)  }, // Card acceptor ID (CAID)
{   60 , 1, com_verifone_TLVLite::ConstData("\xDF\x60\x25", 3)  }, // National use Network management data
{   70 , 1, com_verifone_TLVLite::ConstData("\xDF\x70\x25", 3)  }, // Network management information code
{   72 , 0, com_verifone_TLVLite::ConstData("\xDF\x72\x25", 3)  }, // Data record
};

// SPS - 1810 - Network Management Logon response
static DL_ISO8583_MSG_FIELD_DEF _fields1810[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
{   1  , 0, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // secondary bitmap
{   7  , 1, com_verifone_TLVLite::ConstData("\xDF\x07", 2)  }, // Transmission date and time
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, // System Trace Audit Number (STAN)
{   12 , 1, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time
{   19 , 0, com_verifone_TLVLite::ConstData("\xDF\x19", 2)  }, // NII
{   32 , 0, com_verifone_TLVLite::ConstData("\xDF\x32", 2)  }, // Acquiring Institution Identification Code (AIIC)
{   39 , 1, com_verifone_TLVLite::ConstData("\xDF\x39", 2)  }, // Action code
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID)
{   42 , 1, com_verifone_TLVLite::ConstData("\xDF\x42", 2)  }, // Card acceptor ID (CAID)
{   60 , 1, com_verifone_TLVLite::ConstData("\xDF\x60\x25", 3)  }, // National use Network management data
{   68 , 0, com_verifone_TLVLite::ConstData("\xDF\x68\x25", 3)  }, // Configuration Action code
{   70 , 1, com_verifone_TLVLite::ConstData("\xDF\x70\x25", 3)  }, // Network management information code
};

// SPS - 1820 - Network Management Key change advice request
static DL_ISO8583_MSG_FIELD_DEF _fields1820[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
{   1  , 0, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // secondary bitmap
{   7  , 1, com_verifone_TLVLite::ConstData("\xDF\x07", 2)  }, // Transmission date and time
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, //System Trace Audit Number (STAN)
{   12 , 1, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time
{   19 , 0, com_verifone_TLVLite::ConstData("\xDF\x19", 2)  }, // NII
{   32 , 0, com_verifone_TLVLite::ConstData("\xDF\x32", 2)  }, // Acquiring Institution Identification Code (AIIC)
{   41 , 0, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID)
{   42 , 0, com_verifone_TLVLite::ConstData("\xDF\x42", 2)  }, // Card acceptor ID (CAID)
{   60 , 1, com_verifone_TLVLite::ConstData("\xDF\x60\x25", 3)  }, // National use Network management data
{   70 , 1, com_verifone_TLVLite::ConstData("\xDF\x70\x25", 3)  }, // Network management information code
};

// SPS - 1830 - Network Management Key change advice response
static DL_ISO8583_MSG_FIELD_DEF _fields1830[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
{   1  , 0, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // secondary bitmap
{   7  , 1, com_verifone_TLVLite::ConstData("\xDF\x07", 2)  }, // Transmission date and time
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, //System Trace Audit Number (STAN)
{   12 , 1, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time
{   19 , 0, com_verifone_TLVLite::ConstData("\xDF\x19", 2)  }, // NII
{   32 , 0, com_verifone_TLVLite::ConstData("\xDF\x32", 2)  }, // Acquiring Institution Identification Code (AIIC)
{   39 , 0, com_verifone_TLVLite::ConstData("\xDF\x39", 2)  }, // Action code
{   41 , 0, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID)
{   42 , 0, com_verifone_TLVLite::ConstData("\xDF\x42", 2)  }, // Card acceptor ID (CAID)
{   60 , 1, com_verifone_TLVLite::ConstData("\xDF\x60\x25", 3)  }, // National use Network management data
{   68 , 1, com_verifone_TLVLite::ConstData("\xDF\x68\x25", 3)  }, // Configuration Action code
{   70 , 1, com_verifone_TLVLite::ConstData("\xDF\x70\x25", 3)  }, // Network management information code
};

// SPS - 9820 - Private Network Management advice

static DL_ISO8583_MSG_FIELD_DEF _fields9820[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
{   1  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // secondary bitmap
{   7  , 1, com_verifone_TLVLite::ConstData("\xDF\x07", 2)  }, // Transmission date and time
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, // System Trace Audit Number (STAN)
{   12 , 1, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time
{   19 , 0, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // NII
{   32 , 0, com_verifone_TLVLite::ConstData("\xDF\x32", 2)  }, // Acquiring Institution Identification Code (AIIC)
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID)
{   42 , 0, com_verifone_TLVLite::ConstData("\xDF\x42", 2)  }, // Card acceptor ID (CAID)
{   60 , 1, com_verifone_TLVLite::ConstData("\xDF\x60\x25", 3)  }, // National use Network management data
{   70 , 1, com_verifone_TLVLite::ConstData("\xDF\x70\x25", 3)  }, // Network management information code
};

// SPS - 9830 - Private Network Management advice response

static DL_ISO8583_MSG_FIELD_DEF _fields9830[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
{   1  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // secondary bitmap
{   7  , 1, com_verifone_TLVLite::ConstData("\xDF\x07", 2)  }, // Transmission date and time
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, // System Trace Audit Number (STAN)
{   12 , 1, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time
{   19 , 0, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // NII
{   39 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, // Action code
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID)
{   42 , 0, com_verifone_TLVLite::ConstData("\xDF\x42", 2)  }, // Card acceptor ID (CAID)
{   60 , 1, com_verifone_TLVLite::ConstData("\xDF\x60\x25", 3)  }, // National use Network management data
{   70 , 1, com_verifone_TLVLite::ConstData("\xDF\x70\x25", 3)  }, // Network management information code
};

// SPS - 1100 - Pre-Authorisation Request

static DL_ISO8583_MSG_FIELD_DEF _fields1100[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
{   1  , 0, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // secondary bitmap
{   2  , 0, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Primary Account Number (PAN)
{   3  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Processing code
{   4  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Transaction amount
{   7  , 1, com_verifone_TLVLite::ConstData("\xDF\x07", 2)  }, // Transmission date and time
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, // System Trace Audit Number (STAN)
{   12 , 1, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time
{   14 , 0, com_verifone_TLVLite::ConstData("\xDF\x14", 2)  }, // Expiry date
{   19 , 0, com_verifone_TLVLite::ConstData("\xDF\x19", 2)  }, // NII
{   22 , 1, com_verifone_TLVLite::ConstData("\xDF\x22", 2)  }, // POS data
{   23 , 0, com_verifone_TLVLite::ConstData("\xDF\x23", 2)  }, // PAN Sequence Number
{   25 , 0, com_verifone_TLVLite::ConstData("\xDF\x25", 2)  }, // Message Reason Code
{   32 , 0, com_verifone_TLVLite::ConstData("\xDF\x32", 2)  }, // Acquiring Institution Identification Code (AIIC)
{   35 , 0, com_verifone_TLVLite::ConstData("\xDF\x35", 2)  }, // Track 2 data
{   37 , 0, com_verifone_TLVLite::ConstData("\xDF\x37", 2)  }, // Retrieval reference number
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID)
{   42 , 1, com_verifone_TLVLite::ConstData("\xDF\x42", 2)  }, // Card acceptor ID (CAID)
{   46 , 0, com_verifone_TLVLite::ConstData("\xDF\x46", 2)  }, // Amounts fee
{   48 , 0, com_verifone_TLVLite::ConstData("\xDF\x48", 2)  }, // Additional data Private
{   49 , 0, com_verifone_TLVLite::ConstData("\xDF\x49", 2)  }, // Transaction currency code
{   52 , 0, com_verifone_TLVLite::ConstData("\xDF\x52", 2)  }, // Personal Identification Number (PIN) data
{   55 , 0, com_verifone_TLVLite::ConstData("\xDF\x55", 2)  }, // ICC data
{   64  , 0, com_verifone_TLVLite::ConstData("\xDF\x60\x25", 3)  } // Message Authentication Code
};

// SPS - 1110 - Pre-Authorisation Response

static DL_ISO8583_MSG_FIELD_DEF _fields1110[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
{   1  , 0, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // secondary bitmap
{   3  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Processing code
{   4  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Transaction amount
{   7  , 1, com_verifone_TLVLite::ConstData("\xDF\x07", 2)  }, // Transmission date and time
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, // System Trace Audit Number (STAN)
{   12 , 1, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time
{   18 , 0, com_verifone_TLVLite::ConstData("\xDF\x18", 2)  }, // Reconciliation date
{   19 , 0, com_verifone_TLVLite::ConstData("\xDF\x19", 2)  }, // NII
{   37 , 1, com_verifone_TLVLite::ConstData("\xDF\x37", 2)  }, // Retrieval reference number
{   38 , 0, com_verifone_TLVLite::ConstData("\xDF\x38", 2)  }, // Approval Code
{   39 , 1, com_verifone_TLVLite::ConstData("\xDF\x39", 2)  }, // Action code
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID)
{   42 , 1, com_verifone_TLVLite::ConstData("\xDF\x42", 2)  }, // Card acceptor ID (CAID)
{   46 , 0, com_verifone_TLVLite::ConstData("\xDF\x46", 2)  }, // Amounts fee
{   55 , 0, com_verifone_TLVLite::ConstData("\xDF\x55", 2)  }, // ICC data
{   60 , 1, com_verifone_TLVLite::ConstData("\xDF\x60", 2)  }, // Network management data
{   64 , 0, com_verifone_TLVLite::ConstData("\xDF\x64\x25", 3)  }, // Message Authentication Code
{   68 , 0, com_verifone_TLVLite::ConstData("\xDF\x68\x25", 3)  }, // Configuration Action code
{   70 , 0, com_verifone_TLVLite::ConstData("\xDF\x70\x25", 3)  }, // Network Management Information Code
{   128  , 0, com_verifone_TLVLite::ConstData("\xDF\x1\x2\x8\x25", 4)  } // Message Authentication Code
};


// SPS - 1200 - Financial transaction request

static DL_ISO8583_MSG_FIELD_DEF _fields1200[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
//{   1  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // secondary bitmap
//{   2  , 0, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Primary Account Number (PAN)
{   3  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Processing code
{   4  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Transaction amount
//{   7  , 1, com_verifone_TLVLite::ConstData("\xDF\x07", 2)  }, // Transmission date and time
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, // System Trace Audit Number (STAN)
//{   12 , 1, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time
//{   14 , 0, com_verifone_TLVLite::ConstData("\xDF\x14", 2)  }, // Expiry date
//{   19 , 0, com_verifone_TLVLite::ConstData("\xDF\x19", 2)  }, // NII
{   22 , 1, com_verifone_TLVLite::ConstData("\xDF\x22", 2)  }, // POS data
//{   23 , 0, com_verifone_TLVLite::ConstData("\xDF\x23", 2)  }, // PAN Sequence Number
{   24 , 1, com_verifone_TLVLite::ConstData("\xDF\x24", 2)  }, // NII
{   25 , 0, com_verifone_TLVLite::ConstData("\xDF\x25", 2)  }, // Message Reason Code
//{   32 , 0, com_verifone_TLVLite::ConstData("\xDF\x32", 2)  }, // Acquiring Institution Identification Code (AIIC)
{   35 , 0, com_verifone_TLVLite::ConstData("\xDF\x35", 2)  }, // Track 2 data
//{   37 , 0, com_verifone_TLVLite::ConstData("\xDF\x37", 2)  }, // Retrieval reference number
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID)
{   42 , 1, com_verifone_TLVLite::ConstData("\xDF\x42", 2)  }, // Card acceptor ID (CAID)
//{   46 , 0, com_verifone_TLVLite::ConstData("\xDF\x46", 2)  }, // Amounts fee
//{   48 , 0, com_verifone_TLVLite::ConstData("\xDF\x48", 2)  }, // Additional data Private
//{   49 , 0, com_verifone_TLVLite::ConstData("\xDF\x49", 2)  }, // Transaction currency code
{   52 , 0, com_verifone_TLVLite::ConstData("\xDF\x52", 2)  }, // Personal Identification Number (PIN) data
//{   54 , 0, com_verifone_TLVLite::ConstData("\xDF\x54", 2)  }, // Additional amounts (sale + cash out)
{   55 , 0, com_verifone_TLVLite::ConstData("\xDF\x55", 2)  }, // ICC data
{   62 , 0, com_verifone_TLVLite::ConstData("\xDF\x62", 2)  }
};

// SPS - 1210 - Financial transaction response

static DL_ISO8583_MSG_FIELD_DEF _fields1210[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
//{   1  , 0, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // secondary bitmap
{   3  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Processing code
{   4  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Transaction amount
//{   7  , 1, com_verifone_TLVLite::ConstData("\xDF\x07", 2)  }, // Transmission date and time
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, // System Trace Audit Number (STAN)
{   12 , 1, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time
{   13 , 0, com_verifone_TLVLite::ConstData("\xDF\x13", 2)  }, // Local transaction date and time
//{   18 , 0, com_verifone_TLVLite::ConstData("\xDF\x18", 2)  }, // Reconciliation date
{   24 , 0, com_verifone_TLVLite::ConstData("\xDF\x24", 2)  }, // NII
{   37 , 1, com_verifone_TLVLite::ConstData("\xDF\x37", 2)  }, // Retrieval reference number
//{   38 , 0, com_verifone_TLVLite::ConstData("\xDF\x38", 2)  }, // Approval Code
{   39 , 1, com_verifone_TLVLite::ConstData("\xDF\x39", 2)  }, // Action code
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID)
//{   42 , 1, com_verifone_TLVLite::ConstData("\xDF\x42", 2)  }, // Card acceptor ID (CAID)
{   49 , 0, com_verifone_TLVLite::ConstData("\xDF\x49", 2)  }, //
{   51 , 0, com_verifone_TLVLite::ConstData("\xDF\x51", 2)  }, //
{   54 , 0, com_verifone_TLVLite::ConstData("\xDF\x54", 2)  }, //
{   55 , 0, com_verifone_TLVLite::ConstData("\xDF\x55", 2)  }, // ICC data

//{   60 , 0, com_verifone_TLVLite::ConstData("\xDF\x60", 2)  }, // Network management data
//{   64 , 0, com_verifone_TLVLite::ConstData("\xDF\x64\x25", 3)  }, // Message Authentication Code
//{   68 , 0, com_verifone_TLVLite::ConstData("\xDF\x68\x25", 3)  }, // Configuration Action code
//{   70 , 0, com_verifone_TLVLite::ConstData("\xDF\x70\x25", 3)  }, // Network Management Information Code
//{   128  , 0, com_verifone_TLVLite::ConstData("\xDF\x1\x2\x8\x25", 4)  } // Message Authentication Code
};

// SPS - 1304 - File upload

static DL_ISO8583_MSG_FIELD_DEF _fields1304[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
{   1  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // secondary bitmap
{   7  , 1, com_verifone_TLVLite::ConstData("\xDF\x07", 2)  }, // Transmission date and time
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, // Amount, Txn
{   12 , 1, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Systems Trace Audit Number
{   19 , 0, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Systems Trace Audit Number
{   39 , 0, com_verifone_TLVLite::ConstData("\xDF\x39", 2)  }, // Action Code
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Id
{   72 , 1, com_verifone_TLVLite::ConstData("\xDF\x72\x25", 3)  }, // Reserved for Private use
{   101 , 1, com_verifone_TLVLite::ConstData("\xDF\x01\x01\x25", 4)  } // Reserved for Private use
};

// SPS - 1314 - File upload response

static DL_ISO8583_MSG_FIELD_DEF _fields1314[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
{   1  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // secondary bitmap
{   7  , 1, com_verifone_TLVLite::ConstData("\xDF\x07", 2)  }, // Primary Account Number
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, // Amount, Txn
{   12 , 1, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Systems Trace Audit Number
{   19 , 0, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Systems Trace Audit Number
{   39 , 1, com_verifone_TLVLite::ConstData("\xDF\x39", 2)  }, // Action Code
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Id
{   68 , 0, com_verifone_TLVLite::ConstData("\xDF\x68", 2)  } // Configuration Action code
};

//Rerversal
static DL_ISO8583_MSG_FIELD_DEF _fields0400[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
{   3  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Processing code
{   4  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Transaction amount
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, // System Trace Audit Number (STAN)
{   22 , 1, com_verifone_TLVLite::ConstData("\xDF\x22", 2)  }, // POS data
{   24 , 1, com_verifone_TLVLite::ConstData("\xDF\x24", 2)  }, // NII
{   25 , 0, com_verifone_TLVLite::ConstData("\xDF\x25", 2)  }, // Message Reason Code
{   35 , 0, com_verifone_TLVLite::ConstData("\xDF\x35", 2)  }, // Track 2 data
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID)
{   42 , 1, com_verifone_TLVLite::ConstData("\xDF\x42", 2)  }, // Card acceptor ID (CAID)
{   52 , 0, com_verifone_TLVLite::ConstData("\xDF\x52", 2)  }, // Personal Identification Number (PIN) data
{   55 , 0, com_verifone_TLVLite::ConstData("\xDF\x55", 2)  }, // ICC data
{   62 , 0, com_verifone_TLVLite::ConstData("\xDF\x62", 2)  } // INVOICE
};

//Rerversal Installment
static DL_ISO8583_MSG_FIELD_DEF _fields0400_Installment[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
{   3  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Processing code
{   4  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Transaction amount
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, // System Trace Audit Number (STAN)
{   22 , 1, com_verifone_TLVLite::ConstData("\xDF\x22", 2)  }, // POS data
{   24 , 1, com_verifone_TLVLite::ConstData("\xDF\x24", 2)  }, // NII
{   25 , 0, com_verifone_TLVLite::ConstData("\xDF\x25", 2)  }, // Message Reason Code
{   35 , 0, com_verifone_TLVLite::ConstData("\xDF\x35", 2)  }, // Track 2 data
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID)
{   42 , 1, com_verifone_TLVLite::ConstData("\xDF\x42", 2)  }, // Card acceptor ID (CAID)
{   52 , 0, com_verifone_TLVLite::ConstData("\xDF\x52", 2)  }, // Personal Identification Number (PIN) data
{   55 , 0, com_verifone_TLVLite::ConstData("\xDF\x55", 2)  }, // ICC data
{   62 , 0, com_verifone_TLVLite::ConstData("\xDF\x62", 2)  }, // INVOICE
{   63 , 0, com_verifone_TLVLite::ConstData("\xDF\x63", 2)  } //
};

// CIB - 0210 - Financial transaction response

static DL_ISO8583_MSG_FIELD_DEF _fields0410[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
{   3  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Processing code
{   4  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Transaction amount
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, // System Trace Audit Number (STAN)
{   12 , 1, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time
{   13 , 0, com_verifone_TLVLite::ConstData("\xDF\x13", 2)  }, // Local transaction date and time
{   24 , 0, com_verifone_TLVLite::ConstData("\xDF\x24", 2)  }, // NII
{   37 , 1, com_verifone_TLVLite::ConstData("\xDF\x37", 2)  }, // Retrieval reference number
{   39 , 1, com_verifone_TLVLite::ConstData("\xDF\x39", 2)  }, // Action code
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  } // Card Acceptor Terminal Identification (CATID)
};


// SPS - 1430 - Transaction reversal advice response

static DL_ISO8583_MSG_FIELD_DEF _fields1430[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
{   1  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // secondary bitmap
{   3  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Processing code
{   4  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Transaction amount
{   7  , 1, com_verifone_TLVLite::ConstData("\xDF\x07", 2)  }, // Transmission date and time
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, // System Trace Audit Number (STAN)
{   12 , 1, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time
{   19 , 0, com_verifone_TLVLite::ConstData("\xDF\x19", 2)  }, // NII
{   37 , 1, com_verifone_TLVLite::ConstData("\xDF\x37", 2)  }, // Retrieval reference number
{   38 , 1, com_verifone_TLVLite::ConstData("\xDF\x38", 2)  }, // Approval Code
{   39 , 0, com_verifone_TLVLite::ConstData("\xDF\x39", 2)  }, // Action Code
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID)
{   42 , 1, com_verifone_TLVLite::ConstData("\xDF\x42", 2)  }, // Card acceptor ID (CAID)
{   55 , 0, com_verifone_TLVLite::ConstData("\xDF\x55", 2)  }, // ICC data
{   60 , 1, com_verifone_TLVLite::ConstData("\xDF\x60", 2)  }, // Network management data
{   64 , 0, com_verifone_TLVLite::ConstData("\xDF\x64\x25", 3)  }, // Message Authentication Code
{   68 , 0, com_verifone_TLVLite::ConstData("\xDF\x68\x25", 3)  }, // Configuration Action code
{   70 , 0, com_verifone_TLVLite::ConstData("\xDF\x70\x25", 3)  }, // Network Management Information Code
{   128  , 0, com_verifone_TLVLite::ConstData("\xDF\x1\x2\x8\x25", 4)  } // Message Authentication Code
};

// SPS - 1220/1221 - Transaction advice

static DL_ISO8583_MSG_FIELD_DEF _fields1220[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
{   1  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // secondary bitmap
{   2  , 0, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Primary Account Number (PAN)
{   3  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Processing code
{   4  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Transaction amount
{   7  , 1, com_verifone_TLVLite::ConstData("\xDF\x07", 2)  }, // Transmission date and time
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, // System Trace Audit Number (STAN)
{   12 , 1, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time
{   14 , 0, com_verifone_TLVLite::ConstData("\xDF\x14", 2)  }, // Expiry date
{   19 , 0, com_verifone_TLVLite::ConstData("\xDF\x19", 2)  }, // NII
{   22 , 1, com_verifone_TLVLite::ConstData("\xDF\x22", 2)  }, // POS data
{   23 , 0, com_verifone_TLVLite::ConstData("\xDF\x23", 2)  }, // PAN Sequence Number
{   24 , 0, com_verifone_TLVLite::ConstData("\xDF\x24", 3)  }, // Function Code
{   30 , 0, com_verifone_TLVLite::ConstData("\xDF\x30", 2)  }, // Original amount
{   32 , 0, com_verifone_TLVLite::ConstData("\xDF\x32", 2)  }, // Acquiring Institution Identification Code (AIIC)
{   35 , 0, com_verifone_TLVLite::ConstData("\xDF\x35", 2)  }, // Track 2 data
{   37 , 0, com_verifone_TLVLite::ConstData("\xDF\x37", 2)  }, // Retrieval reference number
{   38 , 0, com_verifone_TLVLite::ConstData("\xDF\x38", 2)  }, // Approval Code
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID)
{   42 , 1, com_verifone_TLVLite::ConstData("\xDF\x42", 2)  }, // Card acceptor ID (CAID)
{   49 , 0, com_verifone_TLVLite::ConstData("\xDF\x49", 2)  }, // Transaction currency code
{   54 , 0, com_verifone_TLVLite::ConstData("\xDF\x54", 2)  }, // Additional amounts (sale + cash out)
{   55 , 0, com_verifone_TLVLite::ConstData("\xDF\x55", 2)  }, // ICC data
{   56 , 0, com_verifone_TLVLite::ConstData("\xDF\x56", 2)  }, // Original data elements
{   64 , 0, com_verifone_TLVLite::ConstData("\xDF\x64\x25", 3)  }, // Message Authentication Code
{   66 , 0, com_verifone_TLVLite::ConstData("\xDF\x66\x25", 3)  }, // Amounts, original fees
{   128  , 0, com_verifone_TLVLite::ConstData("\xDF\x1\x2\x8\x25", 4)  } // Message Authentication Code
};


// SPS - 1230 - Transaction advice response

static DL_ISO8583_MSG_FIELD_DEF _fields1230[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
{   1  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // secondary bitmap
{   3  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Processing code
{   4  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Transaction amount
{   7  , 1, com_verifone_TLVLite::ConstData("\xDF\x07", 2)  }, // Transmission date and time
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, // System Trace Audit Number (STAN)
{   12 , 1, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time
{   19 , 0, com_verifone_TLVLite::ConstData("\xDF\x19", 2)  }, // NII
{   37 , 1, com_verifone_TLVLite::ConstData("\xDF\x37", 2)  }, // Retrieval reference number
{   38 , 1, com_verifone_TLVLite::ConstData("\xDF\x38", 2)  }, // Approval Code
{   39 , 0, com_verifone_TLVLite::ConstData("\xDF\x39", 2)  }, // Action Code
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID)
{   42 , 1, com_verifone_TLVLite::ConstData("\xDF\x42", 2)  }, // Card acceptor ID (CAID)
{   55 , 0, com_verifone_TLVLite::ConstData("\xDF\x55", 2)  }, // ICC data
{   60 , 1, com_verifone_TLVLite::ConstData("\xDF\x60", 2)  }, // Network management data
{   64 , 0, com_verifone_TLVLite::ConstData("\xDF\x64\x25", 3)  }, // Message Authentication Code
{   68 , 0, com_verifone_TLVLite::ConstData("\xDF\x68\x25", 3)  }, // Configuration Action code
{   70 , 0, com_verifone_TLVLite::ConstData("\xDF\x70\x25", 3)  }, // Network Management Information Code
{   128  , 0, com_verifone_TLVLite::ConstData("\xDF\x1\x2\x8\x25", 4)  } // Message Authentication Code
};

// SPS - 1520/1521 - Settlement advice request

static DL_ISO8583_MSG_FIELD_DEF _fields1520[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
{   1  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // secondary bitmap
{   7  , 1, com_verifone_TLVLite::ConstData("\xDF\x07", 2)  }, // Transmission date and time
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, // System Trace Audit Number (STAN)
{   12 , 1, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time
{   18 , 1, com_verifone_TLVLite::ConstData("\xDF\x18", 2)  }, // Reconciliation date
{   19 , 0, com_verifone_TLVLite::ConstData("\xDF\x19", 2)  }, // NII
{   32 , 0, com_verifone_TLVLite::ConstData("\xDF\x32", 2)  }, // Acquiring Institution Identification Code (AIIC)
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID)
{   42 , 1, com_verifone_TLVLite::ConstData("\xDF\x42", 2)  }, // Card acceptor ID (CAID)
{   74 , 0, com_verifone_TLVLite::ConstData("\xDF\x74\x25", 3)  }, // Credits, number
{   75 , 0, com_verifone_TLVLite::ConstData("\xDF\x75\x25", 3)  }, // Credits, reversal number
{   76 , 0, com_verifone_TLVLite::ConstData("\xDF\x76\x25", 3)  }, // Debits, number
{   77 , 0, com_verifone_TLVLite::ConstData("\xDF\x77\x25", 3)  }, // Debits, reversal number
{   86 , 0, com_verifone_TLVLite::ConstData("\xDF\x86\x25", 3)  }, // Credits, amount
{   87 , 0, com_verifone_TLVLite::ConstData("\xDF\x87\x25", 3)  }, // Credits, reversal amount
{   88 , 0, com_verifone_TLVLite::ConstData("\xDF\x88\x25", 3)  }, // Debits, amount
{   89 , 0, com_verifone_TLVLite::ConstData("\xDF\x89\x25", 3)  }, // Debits, reversal amount
{   97 , 1, com_verifone_TLVLite::ConstData("\xDF\x97\x25", 3)  }, // Amount, net settlement
{   109 , 0, com_verifone_TLVLite::ConstData("\xDF\x1\x0\x9\x25", 4)  }, // Credits, fee amount
{   110 , 0, com_verifone_TLVLite::ConstData("\xDF\x1\x1\x0\x25", 4)  }, // Debits fee amount
{   128 , 1, com_verifone_TLVLite::ConstData("\xDF\x1\x2\x8\x25", 4)  } // Message Authentication Code
};

// SPS - 1530 - Settlement advice response

static DL_ISO8583_MSG_FIELD_DEF _fields1530[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
{   1  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // secondary bitmap
{   3  , 0, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Processing code
{   7  , 1, com_verifone_TLVLite::ConstData("\xDF\x07", 2)  }, // Transmission date and time
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, // System Trace Audit Number (STAN)
{   12 , 1, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time
{   18 , 1, com_verifone_TLVLite::ConstData("\xDF\x18", 2)  }, // Reconciliation date
{   19 , 0, com_verifone_TLVLite::ConstData("\xDF\x19", 2)  }, // NII
{   32 , 0, com_verifone_TLVLite::ConstData("\xDF\x32", 2)  }, // Acquiring Institution Identification Code (AIIC)
{   39 , 1, com_verifone_TLVLite::ConstData("\xDF\x39", 2)  }, // Action code
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID)
{   42 , 1, com_verifone_TLVLite::ConstData("\xDF\x42", 2)  }, // Card acceptor ID (CAID)
{   50 , 0, com_verifone_TLVLite::ConstData("\xDF\x50", 2)  }, // Reconciliation currency code
{   74 , 0, com_verifone_TLVLite::ConstData("\xDF\x74\x25", 3)  }, // Credits, number
{   75 , 0, com_verifone_TLVLite::ConstData("\xDF\x75\x25", 3)  }, // Credits, reversal number
{   76 , 0, com_verifone_TLVLite::ConstData("\xDF\x76\x25", 3)  }, // Debits, number
{   77 , 0, com_verifone_TLVLite::ConstData("\xDF\x77\x25", 3)  }, // Debits, reversal number
{   86 , 0, com_verifone_TLVLite::ConstData("\xDF\x86\x25", 3)  }, // Credits, amount
{   87 , 0, com_verifone_TLVLite::ConstData("\xDF\x87\x25", 3)  }, // Credits, reversal amount
{   88 , 0, com_verifone_TLVLite::ConstData("\xDF\x88\x25", 3)  }, // Debits, amount
{   89 , 0, com_verifone_TLVLite::ConstData("\xDF\x89\x25", 3)  }, // Debits, reversal amount
{   97 , 1, com_verifone_TLVLite::ConstData("\xDF\x97\x25", 3)  }, // Amount, net settlement
{   109 , 0, com_verifone_TLVLite::ConstData("\xDF\x1\x0\x9\x25", 4)  }, // Credits, fee amount
{   110 , 0, com_verifone_TLVLite::ConstData("\xDF\x1\x1\x0\x25", 4)  }, // Debits fee amount
{   128 , 1, com_verifone_TLVLite::ConstData("\xDF\x1\x2\x8\x25", 4)  } // Message Authentication Code
};
//------------------------------------------------------- CIB Financial transactions -----------------------------------------//
// CIB - 0200 - Financial transaction request

static DL_ISO8583_MSG_FIELD_DEF _fields0200[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
//{   1  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // secondary bitmap
{   2  , 0, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Primary Account Number (PAN) // 05082019 aelshal remove FIELD 2 PAN From Sale Message
{   3  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Processing code
{   4  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Transaction amount
{   5  , 0, com_verifone_TLVLite::ConstData("\xDF\x05", 2) }, // Transaction amount
//{   7  , 1, com_verifone_TLVLite::ConstData("\xDF\x07", 2)  }, // Transmission date and time
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, // System Trace Audit Number (STAN)
//{   12 , 0, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time
//{   13 , 0, com_verifone_TLVLite::ConstData("\xDF\x13", 2)  }, // Local transaction date and time
{   14 , 0, com_verifone_TLVLite::ConstData("\xDF\x14", 2)  }, // Expiry date
//{   19 , 0, com_verifone_TLVLite::ConstData("\xDF\x19", 2)  }, // NII
{   22 , 1, com_verifone_TLVLite::ConstData("\xDF\x22", 2)  }, // POS data
//{   23 , 0, com_verifone_TLVLite::ConstData("\xDF\x23", 2)  }, // PAN Sequence Number
{   24 , 1, com_verifone_TLVLite::ConstData("\xDF\x24", 2)  }, // NII
{   25 , 0, com_verifone_TLVLite::ConstData("\xDF\x25", 2)  }, // Message Reason Code
//{   32 , 0, com_verifone_TLVLite::ConstData("\xDF\x32", 2)  }, // Acquiring Institution Identification Code (AIIC)
{   35 , 0, com_verifone_TLVLite::ConstData("\xDF\x35", 2)  }, // Track 2 data
//{   37 , 0, com_verifone_TLVLite::ConstData("\xDF\x37", 2)  }, // Retrieval reference number
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID)
{   42 , 1, com_verifone_TLVLite::ConstData("\xDF\x42", 2)  }, // Card acceptor ID (CAID)
//{   46 , 0, com_verifone_TLVLite::ConstData("\xDF\x46", 2)  }, // Amounts fee
//{   48 , 0, com_verifone_TLVLite::ConstData("\xDF\x48", 2)  }, // Additional data Private
{   49 , 0, com_verifone_TLVLite::ConstData("\xDF\x49", 2)  }, // Transaction currency code
{   50 , 0, com_verifone_TLVLite::ConstData("\xDF\x50", 2)  }, // Transaction currency code
{   52 , 0, com_verifone_TLVLite::ConstData("\xDF\x52", 2)  }, // Personal Identification Number (PIN) data
//{   54 , 0, com_verifone_TLVLite::ConstData("\xDF\x54", 2)  }, // Additional amounts (sale + cash out)
{   55 , 0, com_verifone_TLVLite::ConstData("\xDF\x55", 2)  }, // ICC data
{   62 , 0, com_verifone_TLVLite::ConstData("\xDF\x62", 2)  } // INVOICE
};

// CIB - 0210 - Financial transaction response

static DL_ISO8583_MSG_FIELD_DEF _fields0210[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
//{   1  , 0, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // secondary bitmap
{   3  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Processing code
{   4  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Transaction amount
//{   7  , 1, com_verifone_TLVLite::ConstData("\xDF\x07", 2)  }, // Transmission date and time
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, // System Trace Audit Number (STAN)
{   12 , 1, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time
{   13 , 0, com_verifone_TLVLite::ConstData("\xDF\x13", 2)  }, // Local transaction date and time
//{   18 , 0, com_verifone_TLVLite::ConstData("\xDF\x18", 2)  }, // Reconciliation date
{   24 , 0, com_verifone_TLVLite::ConstData("\xDF\x24", 2)  }, // NII
{   37 , 1, com_verifone_TLVLite::ConstData("\xDF\x37", 2)  }, // Retrieval reference number
{   38 , 0, com_verifone_TLVLite::ConstData("\xDF\x38", 2)  }, // Approval Code
{   39 , 1, com_verifone_TLVLite::ConstData("\xDF\x39", 2)  }, // Action code
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID)
//{   42 , 1, com_verifone_TLVLite::ConstData("\xDF\x42", 2)  }, // Card acceptor ID (CAID)
{   49 , 0, com_verifone_TLVLite::ConstData("\xDF\x49", 2)  }, //
{   51 , 0, com_verifone_TLVLite::ConstData("\xDF\x51", 2)  }, //
{   54 , 0, com_verifone_TLVLite::ConstData("\xDF\x54", 2)  }, //
{   55 , 0, com_verifone_TLVLite::ConstData("\xDF\x55", 2)  }, // ICC data
//{   60 , 0, com_verifone_TLVLite::ConstData("\xDF\x60", 2)  }, // Network management data
//{   64 , 0, com_verifone_TLVLite::ConstData("\xDF\x64\x25", 3)  }, // Message Authentication Code
//{   68 , 0, com_verifone_TLVLite::ConstData("\xDF\x68\x25", 3)  }, // Configuration Action code
//{   70 , 0, com_verifone_TLVLite::ConstData("\xDF\x70\x25", 3)  }, // Network Management Information Code
//{   128  , 0, com_verifone_TLVLite::ConstData("\xDF\x1\x2\x8\x25", 4)  } // Message Authentication Code
};

// CIB - 0500 - Settlement advice request

static DL_ISO8583_MSG_FIELD_DEF _fields0500[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
//{   1  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // secondary bitmap
{   3  , 1, com_verifone_TLVLite::ConstData("\xDF\x03", 2) }, // Processing code
//{   7  , 1, com_verifone_TLVLite::ConstData("\xDF\x07", 2)  }, // Transmission date and time
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, // System Trace Audit Number (STAN)
//{   12 , 1, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time
//{   18 , 1, com_verifone_TLVLite::ConstData("\xDF\x18", 2)  }, // Reconciliation date
//{   19 , 0, com_verifone_TLVLite::ConstData("\xDF\x19", 2)  }, // NII
{   24 , 0, com_verifone_TLVLite::ConstData("\xDF\x24", 2)  }, // NII
//{   32 , 0, com_verifone_TLVLite::ConstData("\xDF\x32", 2)  }, // Acquiring Institution Identification Code (AIIC)
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID)
{   42 , 1, com_verifone_TLVLite::ConstData("\xDF\x42", 2)  }, // Card acceptor ID (CAID)
{   60 , 1, com_verifone_TLVLite::ConstData("\xDF\x60", 2)  },// Batch number
{   63 , 1, com_verifone_TLVLite::ConstData("\xDF\x63", 2)  } // Batch Totals
//{   74 , 0, com_verifone_TLVLite::ConstData("\xDF\x74\x25", 3)  }, // Credits, number
//{   75 , 0, com_verifone_TLVLite::ConstData("\xDF\x75\x25", 3)  }, // Creditss, reversal number
//{   76 , 0, com_verifone_TLVLite::ConstData("\xDF\x76\x25", 3)  }, // Debits, number
//{   77 , 0, com_verifone_TLVLite::ConstData("\xDF\x77\x25", 3)  }, // Debits, reversal number
//{   86 , 0, com_verifone_TLVLite::ConstData("\xDF\x86\x25", 3)  }, // Credits, amount
//{   87 , 0, com_verifone_TLVLite::ConstData("\xDF\x87\x25", 3)  }, // Credits, reversal amount
//{   88 , 0, com_verifone_TLVLite::ConstData("\xDF\x88\x25", 3)  }, // Debits, amount
//{   89 , 0, com_verifone_TLVLite::ConstData("\xDF\x89\x25", 3)  }, // Debits, reversal amount
//{   97 , 1, com_verifone_TLVLite::ConstData("\xDF\x97\x25", 3)  }, // Amount, net settlement
//{   109 , 0, com_verifone_TLVLite::ConstData("\xDF\x1\x0\x9\x25", 4)  }, // Credits, fee amount
//{   110 , 0, com_verifone_TLVLite::ConstData("\xDF\x1\x1\x0\x25", 4)  }, // Debits fee amount
//{   128 , 1, com_verifone_TLVLite::ConstData("\xDF\x1\x2\x8\x25", 4)  } // Message Authentication Code
};


// CIB - 0510 - Settlement advice request

static DL_ISO8583_MSG_FIELD_DEF _fields0510[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
//{   1  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // secondary bitmap
{   3  , 1, com_verifone_TLVLite::ConstData("\xDF\x03", 2) }, // Processing code
//{   7  , 1, com_verifone_TLVLite::ConstData("\xDF\x07", 2)  }, // Transmission date and time
//{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, // System Trace Audit Number (STAN)
//{   12 , 1, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time
//{   18 , 1, com_verifone_TLVLite::ConstData("\xDF\x18", 2)  }, // Reconciliation date
//{   19 , 0, com_verifone_TLVLite::ConstData("\xDF\x19", 2)  }, // NII
{   24 , 0, com_verifone_TLVLite::ConstData("\xDF\x24", 2)  }, // NII
//{   32 , 0, com_verifone_TLVLite::ConstData("\xDF\x32", 2)  }, // Acquiring Institution Identification Code (AIIC)
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID)
{   42 , 1, com_verifone_TLVLite::ConstData("\xDF\x42", 2)  }, // Card acceptor ID (CAID)
{   60 , 1, com_verifone_TLVLite::ConstData("\xDF\x60", 2)  },// Batch number
{   63 , 1, com_verifone_TLVLite::ConstData("\xDF\x63", 2)  } // Batch Totals
//{   74 , 0, com_verifone_TLVLite::ConstData("\xDF\x74\x25", 3)  }, // Credits, number
//{   75 , 0, com_verifone_TLVLite::ConstData("\xDF\x75\x25", 3)  }, // Creditss, reversal number
//{   76 , 0, com_verifone_TLVLite::ConstData("\xDF\x76\x25", 3)  }, // Debits, number
//{   77 , 0, com_verifone_TLVLite::ConstData("\xDF\x77\x25", 3)  }, // Debits, reversal number
//{   86 , 0, com_verifone_TLVLite::ConstData("\xDF\x86\x25", 3)  }, // Credits, amount
//{   87 , 0, com_verifone_TLVLite::ConstData("\xDF\x87\x25", 3)  }, // Credits, reversal amount
//{   88 , 0, com_verifone_TLVLite::ConstData("\xDF\x88\x25", 3)  }, // Debits, amount
//{   89 , 0, com_verifone_TLVLite::ConstData("\xDF\x89\x25", 3)  }, // Debits, reversal amount
//{   97 , 1, com_verifone_TLVLite::ConstData("\xDF\x97\x25", 3)  }, // Amount, net settlement
//{   109 , 0, com_verifone_TLVLite::ConstData("\xDF\x1\x0\x9\x25", 4)  }, // Credits, fee amount
//{   110 , 0, com_verifone_TLVLite::ConstData("\xDF\x1\x1\x0\x25", 4)  }, // Debits fee amount
//{   128 , 1, com_verifone_TLVLite::ConstData("\xDF\x1\x2\x8\x25", 4)  } // Message Authentication Code
};

//CIB - 800 Working Key Request
static DL_ISO8583_MSG_FIELD_DEF _fields0800[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
{   3  , 1, com_verifone_TLVLite::ConstData("\xDF\x03", 2) }, // Processing code
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, // System Trace Audit Number (STAN)
{   24 , 0, com_verifone_TLVLite::ConstData("\xDF\x24", 2)  }, // NII
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID)
{   42 , 1, com_verifone_TLVLite::ConstData("\xDF\x42", 2)  } // Card acceptor ID (CAID)
};

// CIB - 810 Working Key response
static DL_ISO8583_MSG_FIELD_DEF _fields0810[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
{   7  , 1, com_verifone_TLVLite::ConstData("\xDF\x07", 2)  }, // Transmission date and time
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, //System Trace Audit Number (STAN)
{   12 , 1, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time
{   19 , 0, com_verifone_TLVLite::ConstData("\xDF\x19", 2)  }, // NII
{   39 , 1, com_verifone_TLVLite::ConstData("\xDF\x39", 2)  }, // Action code
//{   42 , 1, com_verifone_TLVLite::ConstData("\xDF\x42", 2)  }, // Card acceptor ID (CAID)
{   62 , 0, com_verifone_TLVLite::ConstData("\xDF\x62", 2)  }
};

// CIB - 0320 - Advice request

static DL_ISO8583_MSG_FIELD_DEF _fields0320[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
{   2  , 0, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Primary Account Number (PAN)
{   3  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Processing code
{   4  , 1, com_verifone_TLVLite::ConstData("\xDF\x04", 2) }, // Transaction amount
{   5  , 0, com_verifone_TLVLite::ConstData("\xDF\x05", 2) }, // Transaction amount
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, // System Trace Audit Number (STAN)
{   12 , 0, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time
{   13 , 0, com_verifone_TLVLite::ConstData("\xDF\x13", 2)  }, // Local transaction date and time
{   14 , 0, com_verifone_TLVLite::ConstData("\xDF\x14", 2)  }, // Expiry date
{   22 , 1, com_verifone_TLVLite::ConstData("\xDF\x22", 2)  }, // POS data
{   24 , 1, com_verifone_TLVLite::ConstData("\xDF\x24", 2)  }, // NII
{   25 , 0, com_verifone_TLVLite::ConstData("\xDF\x25", 2)  }, // Message Reason Code
//{   35 , 0, com_verifone_TLVLite::ConstData("\xDF\x35", 2)  }, // Track 2 data
{   37 , 0, com_verifone_TLVLite::ConstData("\xDF\x37", 2)  }, // Retrieval reference number
{   38 , 0, com_verifone_TLVLite::ConstData("\xDF\x38", 2)  },
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID)
{   42 , 1, com_verifone_TLVLite::ConstData("\xDF\x42", 2)  }, // Card acceptor ID (CAID)
{   49 , 0, com_verifone_TLVLite::ConstData("\xDF\x49", 2)  },
{   50 , 0, com_verifone_TLVLite::ConstData("\xDF\x50", 2)  },
{   55 , 0, com_verifone_TLVLite::ConstData("\xDF\x55", 2)  }, // ICC data
{   60 , 1, com_verifone_TLVLite::ConstData("\xDF\x60", 2)  },// Batch number
{   62 , 0, com_verifone_TLVLite::ConstData("\xDF\x62", 2)  } // INVOICE
};

// CIB - 0330 - advice response

static DL_ISO8583_MSG_FIELD_DEF _fields0330[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
//{   1  , 0, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // secondary bitmap
{   3  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Processing code
{   4  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Transaction amount
//{   7  , 1, com_verifone_TLVLite::ConstData("\xDF\x07", 2)  }, // Transmission date and time
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, // System Trace Audit Number (STAN)
{   12 , 1, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time
{   13 , 0, com_verifone_TLVLite::ConstData("\xDF\x13", 2)  }, // Local transaction date and time
//{   18 , 0, com_verifone_TLVLite::ConstData("\xDF\x18", 2)  }, // Reconciliation date
{   24 , 0, com_verifone_TLVLite::ConstData("\xDF\x24", 2)  }, // NII
{   37 , 1, com_verifone_TLVLite::ConstData("\xDF\x37", 2)  }, // Retrieval reference number
{   38 , 0, com_verifone_TLVLite::ConstData("\xDF\x38", 2)  }, // Approval Code
{   39 , 1, com_verifone_TLVLite::ConstData("\xDF\x39", 2)  }, // Action code
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID)
//{   42 , 1, com_verifone_TLVLite::ConstData("\xDF\x42", 2)  }, // Card acceptor ID (CAID)
{   49 , 0, com_verifone_TLVLite::ConstData("\xDF\x49", 2)  }, //
{   51 , 0, com_verifone_TLVLite::ConstData("\xDF\x51", 2)  }, //
{   54 , 0, com_verifone_TLVLite::ConstData("\xDF\x54", 2)  }, //
{   55 , 0, com_verifone_TLVLite::ConstData("\xDF\x55", 2)  }, // ICC data
//{   60 , 0, com_verifone_TLVLite::ConstData("\xDF\x60", 2)  }, // Network management data
//{   64 , 0, com_verifone_TLVLite::ConstData("\xDF\x64\x25", 3)  }, // Message Authentication Code
//{   68 , 0, com_verifone_TLVLite::ConstData("\xDF\x68\x25", 3)  }, // Configuration Action code
//{   70 , 0, com_verifone_TLVLite::ConstData("\xDF\x70\x25", 3)  }, // Network Management Information Code
//{   128  , 0, com_verifone_TLVLite::ConstData("\xDF\x1\x2\x8\x25", 4)  } // Message Authentication Code
};

DL_MSG_PARAM CIBReqParams[] = {
    {0000, "0000000000000000", _fields1800, (sizeof(_fields1800)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
	{200,  "7824058020C0D204", _fields0200, (sizeof(_fields0200)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},// 05082019 aelshal remove FIELD 2 PAN From Sale Message
	{500,  "2020010000C00012", _fields0500, (sizeof(_fields0500)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
	{800,  "2020010000C00000", _fields0800, (sizeof(_fields0800)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
	{400,  "7024058020C01204", _fields0400, (sizeof(_fields0400)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
	{320,  "783C05800CC0C214", _fields0320, (sizeof(_fields0320)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
	{200,  "783C05800CC0C214", _fields0200_Void, (sizeof(_fields0200_Void)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},//--aelshal Void
	{100,  "7024058020C00204", _fields0100_PreAuth, (sizeof(_fields0100_PreAuth)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},//--aelshal PreAuth
	{200,  "7824058020C0D204", _fields0200_REFUND, (sizeof(_fields0200_REFUND)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},//--aelshal REFUND
	{220,  "783C058004C0C204", _fields0220, (sizeof(_fields0220)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
	{220,  "783C058004C0C204", _fields0220_COMPLETION, (sizeof(_fields0220_COMPLETION)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
	{200,  "7024058020C01206", _fields0200_INSTALLMENT, (sizeof(_fields0200_INSTALLMENT)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
	{904,  "7000000008410000", _fields0904_DCC, (sizeof(_fields0904_DCC)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
	{400,  "7024058020C01206", _fields0400_Installment, (sizeof(_fields0400_Installment)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {0000, "0000000000000000", _fields1800, (sizeof(_fields1800)/sizeof(DL_ISO8583_MSG_FIELD_DEF))}
};

DL_MSG_PARAM CIBRspParams[] = {
    {0000, "0000000000000000", _fields1810, (sizeof(_fields1810)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {210,  "0000000000000000", _fields0210, (sizeof(_fields0210)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
	{510, "0000000000000000", _fields0510, (sizeof(_fields0510)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
	{810, "0000000000000000", _fields0810, (sizeof(_fields0810)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
	{410, "0000000000000000", _fields0410, (sizeof(_fields0410)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
	{330,  "0000000000000000", _fields0330, (sizeof(_fields0330)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
	{210,  "0000000000000000", _fields0210_Void, (sizeof(_fields0210_Void)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},//--aelshal Void
	{110,  "0000000000000000", _fields0110_PreAuth, (sizeof(_fields0110_PreAuth)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},//--aelshal PreAuth
	{210,  "0000000000000000", _fields0210_REFUND, (sizeof(_fields0210_REFUND)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},//--aelshal REFUND
	{230,  "0000000000000000", _fields0230, (sizeof(_fields0230)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
	{230,  "0000000000000000", _fields0230_COMPLETION, (sizeof(_fields0230_COMPLETION)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
	{210,  "0000000000000000", _fields0210_INSTALLMENT, (sizeof(_fields0210_INSTALLMENT)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
	{914,  "0000000000000000", _fields0914_DCC, (sizeof(_fields0914_DCC)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
	{410, "0000000000000000", _fields0410, (sizeof(_fields0410)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {0000, "0000000000000000", _fields1810, (sizeof(_fields1810)/sizeof(DL_ISO8583_MSG_FIELD_DEF))}
};

//MPGS
// MPGS Requests
// MPGS Sale
static DL_JSON_MSG_FIELD_DEF _CIBfields_MPGS_Sale_req[] = {
		{MPGS_apiOperation, 1 },
		{ MPGS_order, 1 },
		{ MPGS_sourceOfFunds, 1 },
		{ MPGS_posTerminal, 1 }

};
static DL_JSON_MSG_FIELD_DEF _CIBfields_MPGS_Void_req[] = {
		{MPGS_apiOperation, 1 },
		{ MPGS_transaction, 1 }
};
static DL_JSON_MSG_FIELD_DEF _CIBfields_MPGS_Refund_req[] = {
		{MPGS_apiOperation, 1 },
		{ MPGS_transaction, 1 },
		{ MPGS_sourceOfFunds, 0 },
		{ MPGS_posTerminal, 1 }

};
//--EMAD--230822-- Add Instalment transaction
static DL_JSON_MSG_FIELD_DEF _CIBfields_MPGS_Instalment_req[] = {
		{MPGS_apiOperation, 1 },
		{ MPGS_order, 1 },
		{ MPGS_sourceOfFunds, 1 },
		{ MPGS_posTerminal, 1 },
		{ MPGS_airline, 1 },
};
static DL_JSON_MSG_FIELD_DEF _CIBfields_MPGS_PreAuth_req[] = {
		{MPGS_apiOperation, 1 },
		{ MPGS_order, 1 },
		{ MPGS_sourceOfFunds, 1 },
		{ MPGS_posTerminal, 1 }

};
static DL_JSON_MSG_FIELD_DEF _CIBfields_MPGS_SaleComp_req[] = {
		{MPGS_apiOperation, 1 },
		{ MPGS_transaction, 1 },
		{ MPGS_sourceOfFunds, 1 },
		{ MPGS_posTerminal, 1 }

};
static DL_JSON_MSG_FIELD_DEF _CIBfields_MPGS_Retrieve_req[] = {


};
//MPGS RESPONES
//MPGS Sale
static DL_JSON_MSG_FIELD_DEF _CIBfields_MPGS_Sale_res[] = {
		{ MPGS_error, 0 },
		{ MPGS_response, 0 },
		{ MPGS_result, 0 },
		{ MPGS_sourceOfFunds, 0 },
		{ MPGS_order, 0 },
		{ MPGS_transaction, 0 }

};

static DL_JSON_MSG_FIELD_DEF _CIBfields_MPGS_Void_res[] = {
		{ MPGS_error, 0 },
		{ MPGS_response, 0 },
		{ MPGS_result, 0 },
		{ MPGS_posTerminal, 0 },
		{ MPGS_sourceOfFunds, 0 },
		{ MPGS_order, 0 },
		{ MPGS_transaction, 0 }

};
static DL_JSON_MSG_FIELD_DEF _CIBfields_MPGS_Refund_res[] = {
		{ MPGS_error, 0 },
		{ MPGS_response, 0 },
		{ MPGS_result, 0 },
		{ MPGS_posTerminal, 0 },
		{ MPGS_sourceOfFunds, 0 },
		{ MPGS_order, 0 },
		{ MPGS_transaction, 0 }
};
static DL_JSON_MSG_FIELD_DEF _CIBfields_MPGS_Instalment_res[] = {
		{ MPGS_error, 0 },
		{ MPGS_response, 0 },
		{ MPGS_result, 0 },
		{ MPGS_posTerminal, 0 },
		{ MPGS_sourceOfFunds, 0 },
		{ MPGS_order, 0 },
		{ MPGS_transaction, 0 }
};

static DL_JSON_MSG_FIELD_DEF _CIBfields_MPGS_PreAuth_res[] = {
		{ MPGS_error, 0 },
		{ MPGS_response, 0 },
		{ MPGS_result, 0 },
		{ MPGS_posTerminal, 0 },
		{ MPGS_sourceOfFunds, 0 },
		{ MPGS_order, 0 },
		{ MPGS_transaction, 0 }
};
static DL_JSON_MSG_FIELD_DEF _CIBfields_MPGS_SaleComp_res[] = {
		{ MPGS_error, 0 },
		{ MPGS_response, 0 },
		{ MPGS_result, 0 },
		{ MPGS_posTerminal, 0 },
		{ MPGS_sourceOfFunds, 0 },
		{ MPGS_order, 0 },
		{ MPGS_transaction, 0 }
};
static DL_JSON_MSG_FIELD_DEF _CIBfields_MPGS_Retrieve_res[] = {
		{ MPGS_error, 0 },
		{ MPGS_response, 0 },
		{ MPGS_result, 0 },
		{ MPGS_posTerminal, 0 },
		{ MPGS_sourceOfFunds, 0 },
		{ MPGS_order, 0 },
		{ MPGS_transaction, 0 }
};
//RM
//RM Request
static DL_JSON_MSG_FIELD_DEF _CIBfields_RM_GEO_req[] ={
		   {RM_AppData,1},
		   {RM_CellTowersData,1},
		   {RM_Firmware_LUDT,1},
		   {RM_Firmware_Ver,1},
		   {RM_SimData,1},
		   {RM_Software_LUDT,1},
		   {RM_Software_UTD,1},
		   {RM_Software_Ver,1},
		   {RM_StatMsgInterval,1},
		   {RM_TChoosed,1},
		   {RM_TEnquiry,1},
   		   {RM_TNeeded,1},
		   {RM_TVisit,1},
		   {RM_TVisitorId,1},
		   {RM_TermSerial,1},
		   {RM_TermType,1},
		   {RM_TicketID,1},
		   {RM_Vendor,1}

		   //{RM_Firmware_UTD,1},
		   //{RM_AutoTicket,1},


};

// RM Response
static DL_JSON_MSG_FIELD_DEF _CIBfields_RM_GEO_res[] ={
		   {RM_Vendor,0}
};


///UPG

static DL_JSON_MSG_FIELD_DEF _CIBfields_UPG_GenerateQR_req[] =
{ 		{ QR_AmountTrxn, 1 },		    /*
										  AmountTrxn Integer 1-15 M The amount in piasters to be
																	encoded at QR data and should
																	be greater than zero
										 */
		 { QR_Currency, 1 }, 			/*
											Currency Integer 3-3 M The Transaction Currency shall
																conform to [ISO 4217] and shall
																contain the 3-digit numeric
																representation of the currency.
																For example, EGP is
																represented by the value "818"
										  */
		{ QR_MerchantReference, 0 },	/*
									 	 * MerchantReference String 0-300 O Merchant Reference for this
																	transaction
									 	 */

		{ QR_TahweelQR, 1 },			/*
										TahweelQR Boolean 4-5 M QR to contain Tahweel
												merchant data
										*/
		{ QR_mVisaQR, 1 },				/*
							 	 	 	 * mVisaQR Boolean 4-5 M QR to contain mVisa merchant
							 	 	 	 * 						 data
							 	 	 	 */
		{ QR_MerchantId, 1 },			/*
							 	 	 	 * MerchantId String 11-18 M The UPG merchant ID
							 	 	 	 */
		{ QR_TerminalId, 1 },			/*TerminalId String 6-8 M The UPG terminal ID*/
		{ QR_DateTimeLocalTrxn, 1 },	/*DateTimeLocalTrxn String 12-12 M The request execution date and
																 time with format
																â€œYYMMDDHHMMSSâ€� and it
																should be unique per terminal
																requests*/
		{ QR_Validity, 0 },				/*Validity String 0-15 O Transaction validity in minutes.
															If not provided, defaults to
															system default configuration
															ConsumerMobileNumber String 0-25 O Encode consumer mobile
															number at QR data. To prompt
															the consumer for this value,
															please set field value with
															"***".
															*/
		{ QR_LoyaltyNumber, 0 },		/*LoyaltyNumber String 0-25 O Encode loyalty number at QR
										data. To prompt the consumer
										for this value, please set field
										value with "***".
										*/
		{ QR_CustomerLabel, 0 },		/*CustomerLabel String 0-25 O Encode customer label at QR
											data. To prompt the consumer
											for this value, please set field
											value with "***".*/
		{ QR_PurposeOfTransaction, 0 },/*PurposeOfTransaction String 0-25 O Encode purpose of transaction
											at QR data. To prompt the
											consumer for this value, please
											set field value with "***".*/
		{ QR_BillNumber, 0 },			/*BillNumber String 0-25 O Encode bill number at QR data.
											To prompt the consumer for
											this value, please set field value
											with "***".*/
		{ QR_Tip, 0 },       			/*Tip Boolean 4-5 C Encode special value at QR to
											have mobile application to
											prompt the consumer to input
											tip amount. Absent if the
											request has
											ConvenienceFeeFixed or
											ConvenienceFeePercentage*/
		{ QR_ConvenienceFeeFixed, 0 },	/*ConvenienceFeeFixed Decimal 1-15 C The convenience fee fixed
											amount in piasters to be
											encoded at QR data. Absent if
											the request Tip enabled or has
											ConvenienceFeePercentage*/
		{ QR_ConvenienceFeePercentage, 0 },/*ConvenienceFeePercentage Decimal 1-5 C The convenience fee
												percentage to be encoded at
												QR data. Only two decimal
												places allowed. Absent if the
												request Tip enabled or has
												ConvenienceFeeFixed*/
		{ QR_SecureHash, 1 },/*
											SecureHash String 20-250 M A keyed hash message
																		authorization code (HMAC) is a
																		specific type of message
																		authorization code (MAC)
																		involving a cryptographic hash
																		function and a secret
																		cryptographic key. It is used to
																		verify both the data integrity
																		and the authorization of a
																		message.
											*/

  };
//check payment status request
static DL_JSON_MSG_FIELD_DEF _CIBfields_UPG_CheckPaymentStatus_req[] =
{ 		{ QR_SystemReference, 1 },/*SystemReference Integer 1-10 M The initiated UPG transaction
																	ID from generate QR
																	response*/
		{ QR_MerchantReference, 0 },/*MerchantReference String 0-300 O Merchant Reference for the
																		transaction*/
		{ QR_SecureHash, 1 },/*SecureHash String 20-250 M A keyed hash message
															authorization code (HMAC) is
															a specific type of message
															authorization code (MAC)
															involving a cryptographic
															hash function and a secret
															cryptographic key. It is used
															to verify both the data
															integrity and the
															authorization of a message.
															-Crypto key is created per
															merchant.
															For more information on
															how to generate secure hash
															read Appendix C*/
		{ QR_DateTimeLocalTrxn, 1 },/*DateTimeLocalTrxn String 12-12 M The request execution date
									                                   and time with format
									                                   â€œYYMMDDHHMMSSâ€� and it
																	  should be unique per
																	  terminal requests*/
		{ QR_MerchantId, 1 },        /*MerchantId String 11-18 M The UPG merchant ID*/
		{ QR_TerminalId, 1 }  	  	 /*TerminalId string 6-8 M The UPG terminal ID*/
};
// Refund QR request
static DL_JSON_MSG_FIELD_DEF _CIBfields_UPG_Refund_req[] =
{ 		{ QR_NetworkReference, 0 },	/*NetworkReference String 10-36 M Tahweel transaction ID in case of
																	   original transaction is Tahweel
																	 	 transaction. Or mVisa reference
																		number in case of original
																		transaction is mVisa transaction.
																		Absent if the request includes value
																		for TxnId*/
		{ QR_MerchantReference, 0 },/*MerchantReference String 0-300 O Merchant Reference for this
																		transaction*/
		{ QR_SystemReference, 1 },	/*SystemReference Integer 1-10 C The original UPG transaction ID to be
																			refunded, Absent if the request
																			includes value for NetworkReference
																			(Refund transaction must me
																			originated by the same merchant
																			who as submitted the Original
																			transaction)*/
		{ QR_AmountTrxn, 1 },		/*AmountTrxn Integer 1-15 M The refund amount in piasters.
																Amount must be less or equal to the
																original transaction amount*/
		{ QR_RefundReason, 0 },		/*RefundReason String 0-250 O The refund reason*/
		{ QR_MerchantId, 1 },		/*MerchantId String 11-18 M The UPG merchant ID*/
		{ QR_TerminalId, 1 },		/*TerminalId String 6-8 M The UPG terminal ID*/
		{ QR_DateTimeLocalTrxn, 1 },/*DateTimeLocalTrxn String 12-12 M The request execution date and time
																		with format â€œYYMMDDHHMMSSâ€�
																		and it should be unique per terminal
																		requests*/
		{ QR_SecureHash, 1 }		/*SecureHash String 20-250	M A keyed hash message authorization
																	code (HMAC) is a specific type of
																	message authorization code (MAC)
																	involving a cryptographic hash
																	function and a secret cryptographic
																	key. It is used to verify both the data
																	integrity and the authorization of a
																	message.
																	-Crypto key is created per merchant.*/
};
// Req2Pay QR request
static DL_JSON_MSG_FIELD_DEF _CIBfields_UPG_Req2Pay_req[] =
{ 		{ QR_AmountTrxn, 1 },		/*AmountTrxn Integer 1-15 M The refund amount in piasters.
																Amount must be less or equal to the
																original transaction amount*/
		{ QR_ConvenienceFeeFixed, 0 },	/*ConvenienceFeeFixed Decimal 1-15 C The convenience fee fixed
											amount in piasters to be
											encoded at QR data. Absent if
											the request Tip enabled or has
											ConvenienceFeePercentage*/
		{ QR_ConvenienceFeePercentage, 0 },/*ConvenienceFeePercentage Decimal 1-5 C The convenience fee
												percentage to be encoded at
												QR data. Only two decimal
												places allowed. Absent if the
												request Tip enabled or has
												ConvenienceFeeFixed*/
		 { QR_Currency, 1 }, 			/*
													Currency Integer 3-3 M The Transaction Currency shall
																		conform to [ISO 4217] and shall
																		contain the 3-digit numeric
																		representation of the currency.
																		For example, EGP is
																		represented by the value "818"
												  */

		{ QR_DateTimeLocalTrxn, 1 },/*DateTimeLocalTrxn String 12-12 M The request execution date and time
																				with format â€œYYMMDDHHMMSSâ€�
																				and it should be unique per terminal
																				requests*/
		{ QR_ISOQR, 1 },			/*ISOQR String 150-500 M The QR code formatted in ISO.*/

		{ QR_MerchantId, 1 },		/*MerchantId String 11-18 M The UPG merchant ID*/

		{QR_MobileNumber, 1},/*ReceiverAccountNumber String 9-14 O Registered
																					Consumer/Merchant Mobile
																					Number or Merchant Id for
																					Tahweel transactions and
																					masked mVisa card number
																					for mVisa transactions*/

		{ QR_SecureHash, 1 },		/*SecureHash String 20-250	M A keyed hash message authorization
																			code (HMAC) is a specific type of
																			message authorization code (MAC)
																			involving a cryptographic hash
																			function and a secret cryptographic
																			key. It is used to verify both the data
																			integrity and the authorization of a
																			message.
																			-Crypto key is created per merchant.*/
		{ QR_SystemReference, 1 },	/*SystemReference Integer 1-10 C The original UPG transaction ID to be
																	refunded, Absent if the request
																	includes value for NetworkReference
																	(Refund transaction must me
																	originated by the same merchant
																	who as submitted the Original
																	transaction)*/


		{ QR_TahweelQR, 1 },			/*
												TahweelQR Boolean 4-5 M QR to contain Tahweel
														merchant data
												*/


		{ QR_TerminalId, 1 },		/*TerminalId String 6-8 M The UPG terminal ID*/
		{ QR_Tip, 0 },       			/*Tip Boolean 4-5 C Encode special value at QR to
													have mobile application to
													prompt the consumer to input
													tip amount. Absent if the
													request has
													ConvenienceFeeFixed or
													ConvenienceFeePercentage*/
		{ QR_mVisaQR, 1 }				/*
										 * mVisaQR Boolean 4-5 M QR to contain mVisa merchant
										 * 						 data
										 */

};


// Filter QR request
static DL_JSON_MSG_FIELD_DEF _CIBfields_UPG_Filter_req[] =
{

		{ QR_TerminalId, 1 },  	  	 /*TerminalId string 6-8 M The UPG terminal ID*/

		{ QR_MerchantId, 1 },        /*MerchantId String 11-18 M The UPG merchant ID*/

		{ QR_FetchType,1},          /*FetchType string 1-1 * 0 = Fetch by Transaction Number
                                                           * 1 = Fetch for Merchant
                                                           * 2 = Fetch within dates range
                                                           */

		{ QR_DisplayLength, 1 },        /*DisplayLength String 1-5 M Number of Transactions
		                                                      required to be returned for the request*/

		{ QR_DisplayStart, 1 },     /*DisplayStart String 1-5 M The index to start fetch data from*/


		{ QR_DateTimeLocalTrxn, 1 },/*DateTimeLocalTrxn String 12-12 M The request execution date
											                                   and time with format
											                                   â€œYYMMDDHHMMSSâ€� and it
																			  should be unique per
																			  terminal requests*/

		{ QR_SecureHash, 1 },  /*SecureHash String 20-250 M A keyed hash message
															authorization code (HMAC) is
															a specific type of message
															authorization code (MAC)
															involving a cryptographic
															hash function and a secret
															cryptographic key. It is used
															to verify both the data
															integrity and the
															authorization of a message.
															-Crypto key is created per
															merchant.
															For more information on
															how to generate secure hash
															read Appendix C*/

		{ QR_FromDate, 1 },/*DateFrom String 12-12 M The transaction execution date and time with format
		                                                                “yyyyMMdd” to start search from*/

		{ QR_ToDate, 1 }/*DateTo String 12-12 M The transaction execution date and time with format
		                                                                   “yyyyMMdd” to end search to*/


};


static DL_JSON_MSG_FIELD_DEF _CIBfields_UPG_GenerateQR_res[] = {
		{QR_Message, 1 },			/*Message String 0-250 M The message describes the
																transaction execution result
																TxnDate String 12-12 O The QR transaction initiation
																datetime*/
		 { QR_Success, 1 },			/*Success Boolean 4-5 M True, if the QR transaction initiated
																successfully*/
		  { QR_ISOQR, 1 },			/*ISOQR String 150-500 M The QR code formatted in ISO.*/
		  {QR_MName,1},				/*MName String 1-250 M The UPG merchant name*/
		  { QR_SystemReference, 1 },/*SystemReference Integer 1-10 M QR initiated UPG transaction ID.
																	This fields will be used at check
																	payment status request so that in
																	success payment it enables you to
																	replace QR with transaction
																	receipt. Also, this field value is
																	encoded at QR data as Reference
																	label and consumer mobile
																	application send it back to backend
																	server for transaction
																	confirmation.*/
		   { QR_IsTahweelQR, 1 },		/*IsTahweelQR Boolean 4-5 M True if the returned QR contain
																	Tahweel block*/
		   { QR_IsmVisaQR, 1 },		//IsmVisaQR Boolean 4-5 M True if the returned QR contain
		   	   	   	   	   	   	   //							mVisa block
		  { QR_Validity, 0 }		/*Validity String 0-15 O Transaction validity in minutes. If
															not provided, defaults to system
															default configuration
															MerchantReference String 0-300 O Merchant Reference for this
															transaction
									*/
};

//Check payment status res
static DL_JSON_MSG_FIELD_DEF _CIBfields_UPG_CheckPaymentStatus_res[] = {
		{QR_Message, 1 },			/*Message String 0-250 M The message describes the
															transaction execution
															status*/
		{QR_Success, 1 },			/*Success Boolean 4-5 M True, if the transaction
															initiated successfully*/
		{QR_IsPaid, 1 },			/*IsPaid Boolean 4-5 M Transaction payment
															status*/
		{QR_PaidThrough, 1 },		/*PaidThrough String 4-50 M The source of transaction
													execution (Card, Tahweel,
													mVisa)*/
		{QR_SystemReference, 1 },	/*SystemReference Integer 1-10 M The UPG Transactions ID*/
		{QR_NetworkReference, 1 },	/*NetworkReference String 10-36 M Tahweel reference number
																in case of a Tahweel
																transaction. mVisa
																reference in case of mVisa
																Transaction.*/
		{QR_MerchantReference, 0 },	/*MerchantReference String 0-300 O Merchant Reference for
																	this transaction*/
		{QR_Payer, 0 },				/*Payer String 9-16 O Masked card number in
																	case of (card or mVisa)
																	transaction or (mobile
																	number or Tahweel
																	merchant ID) in case of
																	Tahweel transaction*/
		{QR_PayerName, 0 },			/*PayerName String 0-100 O payer name that
																confirmed/paid the
																transaction*/
		{QR_Scheme, 0 },			/*Scheme String 3-20 O payer Tahweel Scheme
																Name for Tahweel
																transactions*/
		{QR_TxnDate, 0 },			/*TxnDate String 12-12 O The transaction execution
															date and time with format
															â€œYYMMDDHHMMSSâ€�*/
		{QR_AmountTrxn, 0 },		/*AmountTrxn Integer 1-15 O The transaction amount in
													 	 	 	 piasters.*/
		{QR_SystemTxnId, 0 }		/*SystemTxnId String 10-14 O The transaction Id in UPG.*/
};
// Refund QR response
static DL_JSON_MSG_FIELD_DEF _CIBfields_UPG_Refund_res[] = {
		{QR_Success, 1 },		  		/*Success Boolean 4-5 M True, if the transaction
																	executed successfully*/
		{QR_Message, 1 },		  		/*Message String 0-250 M The message describes the
												  	  	  	  	  	  	  transaction execution result*/
		{QR_NetworkReference, 1 },		/*NetworkReference String 10-36 M Refund Tahweel transaction
																		ID in case of Tahweel
																		transaction. Or refund mVisa
																		reference number in case of
																		mVisa transaction.*/
		{QR_SystemReference, 0 }, 	   /*SystemReference Integer 1-10 O The UPG Transactions ID*/
		{QR_TxnDate, 1 },		  	   /*TxnDate String 12-12 M The original transaction
																execution date and time with
																format â€œYYMMDDHHMMSSâ€�*/
		{QR_ReceiverAccountNumber, 0 },/*ReceiverAccountNumber String 9-14 O Registered
																			Consumer/Merchant Mobile
																			Number or Merchant Id for
																			Tahweel transactions and
																			masked mVisa card number
																			for mVisa transactions*/
		{QR_ReceiverName, 0 },			/*ReceiverName String 1-64 O Receiver consumer name as
																	per receiver scheme response
																	for Tahweel transactions or
																	receiver name for mVisa
																	transactions*/
		{QR_ReceiverScheme, 0 },		/*ReceiverScheme String 3-20 O Receiver Tahweel Scheme
																				Name*/
		{QR_MerchantReference, 0 }		/*MerchantReference String 0-300 O Merchant Reference for this
																			transaction*/
};
// Req2Pay QR response
static DL_JSON_MSG_FIELD_DEF _CIBfields_UPG_Req2Pay_res[] = {
		{QR_Success, 1 },		  		/*Success Boolean 4-5 M True, if the transaction
																	executed successfully*/
		{QR_Message, 1 },		  		/*Message String 0-250 M The message describes the
												  	  	  	  	  	  	  transaction execution result*/
		{QR_SystemReference, 0 }, 	   /*SystemReference Integer 1-10 O The UPG Transactions ID*/
		{QR_TxnDate, 1 },		  	   /*TxnDate String 12-12 M The original transaction
																execution date and time with
																format â€œYYMMDDHHMMSSâ€�*/
		{QR_ReceiverAccountNumber, 0 },/*ReceiverAccountNumber String 9-14 O Registered
																			Consumer/Merchant Mobile
																			Number or Merchant Id for
																			Tahweel transactions and
																			masked mVisa card number
																			for mVisa transactions*/
		{QR_ReceiverName, 0 },			/*ReceiverName String 1-64 O Receiver consumer name as
																	per receiver scheme response
																	for Tahweel transactions or
																	receiver name for mVisa
																	transactions*/
		{QR_ReceiverScheme, 0 },		/*ReceiverScheme String 3-20 O Receiver Tahweel Scheme
																				Name*/
		{QR_MerchantReference, 0 }		/*MerchantReference String 0-300 O Merchant Reference for this
																			transaction*/
};
/////
//RM res

// Filter QR response
static DL_JSON_MSG_FIELD_DEF _CIBfields_UPG_Filter_res[] = {



		{QR_Message, 1 },		  		/*Message String 0-250 M The message describes the
												  	  	  	  	  	  	  transaction execution result*/

		{QR_Success, 1 },		  		/*Success Boolean 4-5 M True, if the transaction
																			executed successfully*/

		{QR_TotalCountAllTransaction,0},


		{QR_Transactions, 1 },		  		/**/

//		{QR_SystemReference, 0 }, 	   /*SystemReference Integer 1-10 O The UPG Transactions ID*/
//		{QR_TxnDate, 0},		  	   /*TxnDate String 12-12 M The original transaction
//																execution date and time with
//																format â€œYYMMDDHHMMSSâ€�*/
//		{QR_MobileNumber, 1 },/*MobileNumber String 9-14 O Registered																		Consumer/Merchant Mobile
//																			Number or Merchant Id for
//																			Tahweel transactions and
//																			masked mVisa card number
//																			for mVisa transactions*/
//		{QR_ReceiverName, 0 },			/*ReceiverName String 1-64 O Receiver consumer name as
//																	per receiver scheme response
//																	for Tahweel transactions or
//																	receiver name for mVisa
//																	transactions*/
//
//		{QR_MerchantReference, 0 },		/*MerchantReference String 0-300 O Merchant Reference for this
//																			transaction*/
//		{QR_TxnDateTime, 1 },
//
//		{QR_IsRefund,1},


};

//////////////
DL_JSON_MSG_PARAM JSONReqParams[] =
		{ { _CIBfields_UPG_GenerateQR_req, (sizeof(_CIBfields_UPG_GenerateQR_req)
						/ sizeof(DL_JSON_MSG_FIELD_DEF)) },
		{ _CIBfields_UPG_CheckPaymentStatus_req, (sizeof(_CIBfields_UPG_CheckPaymentStatus_req)
					    	/ sizeof(DL_JSON_MSG_FIELD_DEF)) },
		{ _CIBfields_UPG_Refund_req, (sizeof(_CIBfields_UPG_Refund_req)
				     		/ sizeof(DL_JSON_MSG_FIELD_DEF))},
		{_CIBfields_UPG_Req2Pay_req, (sizeof(_CIBfields_UPG_Req2Pay_req)
							/ sizeof(DL_JSON_MSG_FIELD_DEF))},
		{_CIBfields_UPG_Filter_req, (sizeof(_CIBfields_UPG_Filter_req)
						  	/ sizeof(DL_JSON_MSG_FIELD_DEF))},
		{_CIBfields_RM_GEO_req, (sizeof(_CIBfields_RM_GEO_req)
						  	/ sizeof(DL_JSON_MSG_FIELD_DEF))},
		{_CIBfields_MPGS_Sale_req,(sizeof(_CIBfields_MPGS_Sale_req)
						/ sizeof(DL_JSON_MSG_FIELD_DEF)) },
		{_CIBfields_MPGS_Void_req,(sizeof(_CIBfields_MPGS_Void_req)
							/ sizeof(DL_JSON_MSG_FIELD_DEF)) },
		{_CIBfields_MPGS_Refund_req,(sizeof(_CIBfields_MPGS_Refund_req)
							/ sizeof(DL_JSON_MSG_FIELD_DEF)) },
		{_CIBfields_MPGS_Instalment_req,(sizeof(_CIBfields_MPGS_Instalment_req)
							   / sizeof(DL_JSON_MSG_FIELD_DEF)) },
		{_CIBfields_MPGS_PreAuth_req,(sizeof(_CIBfields_MPGS_PreAuth_req)
							/ sizeof(DL_JSON_MSG_FIELD_DEF)) },
		{_CIBfields_MPGS_SaleComp_req,(sizeof(_CIBfields_MPGS_SaleComp_req)
									/ sizeof(DL_JSON_MSG_FIELD_DEF)) },
		{_CIBfields_MPGS_Retrieve_req,(sizeof(_CIBfields_MPGS_Retrieve_req)
									/ sizeof(DL_JSON_MSG_FIELD_DEF)) }

};

DL_JSON_MSG_PARAM JSONRspParams[] =
		{ { _CIBfields_UPG_GenerateQR_res, (sizeof(_CIBfields_UPG_GenerateQR_res)
						/ sizeof(DL_JSON_MSG_FIELD_DEF)) },
		{ _CIBfields_UPG_CheckPaymentStatus_res, (sizeof(_CIBfields_UPG_CheckPaymentStatus_res)
						/ sizeof(DL_JSON_MSG_FIELD_DEF)) },
		{ _CIBfields_UPG_Refund_res, (sizeof(_CIBfields_UPG_Refund_res)
						/ sizeof(DL_JSON_MSG_FIELD_DEF)) },
		{ _CIBfields_UPG_Req2Pay_res, (sizeof(_CIBfields_UPG_Req2Pay_res)
								/ sizeof(DL_JSON_MSG_FIELD_DEF)) },
		{ _CIBfields_UPG_Filter_res, (sizeof(_CIBfields_UPG_Filter_res)
									/ sizeof(DL_JSON_MSG_FIELD_DEF)) },
		{ _CIBfields_RM_GEO_res, (sizeof(_CIBfields_RM_GEO_res)
								/ sizeof(DL_JSON_MSG_FIELD_DEF)) },
		{_CIBfields_MPGS_Sale_res,(sizeof(_CIBfields_MPGS_Sale_res)
						       / sizeof(DL_JSON_MSG_FIELD_DEF)) },
		{_CIBfields_MPGS_Void_res,(sizeof(_CIBfields_MPGS_Void_res)
							/ sizeof(DL_JSON_MSG_FIELD_DEF)) },
		{_CIBfields_MPGS_Refund_res,(sizeof(_CIBfields_MPGS_Refund_res)
									/ sizeof(DL_JSON_MSG_FIELD_DEF)) },
		{_CIBfields_MPGS_Instalment_res,(sizeof(_CIBfields_MPGS_Instalment_res)
									/ sizeof(DL_JSON_MSG_FIELD_DEF)) },
		{_CIBfields_MPGS_PreAuth_res,(sizeof(_CIBfields_MPGS_PreAuth_res)
							/ sizeof(DL_JSON_MSG_FIELD_DEF)) },
		{_CIBfields_MPGS_SaleComp_res,(sizeof(_CIBfields_MPGS_SaleComp_res)
									/ sizeof(DL_JSON_MSG_FIELD_DEF)) },
		{_CIBfields_MPGS_Retrieve_res,(sizeof(_CIBfields_MPGS_Retrieve_res)
										/ sizeof(DL_JSON_MSG_FIELD_DEF)) }

};

static CIBJSONBitmapDef JSONBitmapDef[] = {

		{ CIBJSONMSGID_GENERATEQR,
		&JSONReqParams[CIBJSONMSGID_GENERATEQR - 1],
		&JSONRspParams[CIBJSONMSGID_GENERATEQR - 1] },

		{CIBJSONMSGID_CHCKPAYSTATUS,
		&JSONReqParams[CIBJSONMSGID_CHCKPAYSTATUS- 1],
		&JSONRspParams[CIBJSONMSGID_CHCKPAYSTATUS - 1] },

		{CIBJSONMSGID_REFUND,
		&JSONReqParams[CIBJSONMSGID_REFUND - 1],
		&JSONRspParams[CIBJSONMSGID_REFUND - 1] },

		{CIBJSONMSGID_R2PAY,
		&JSONReqParams[CIBJSONMSGID_R2PAY - 1],
		&JSONRspParams[CIBJSONMSGID_R2PAY - 1] },

		{CIBJSONMSGID_FILTER,
		&JSONReqParams[CIBJSONMSGID_FILTER - 1],
		&JSONRspParams[CIBJSONMSGID_FILTER - 1] },

		{CIBJSONMSGID_RM_GEO,
		&JSONReqParams[CIBJSONMSGID_RM_GEO - 1],
		&JSONRspParams[CIBJSONMSGID_RM_GEO - 1]},

		{CIBJSONMSGID_MPGS_PAY,
		&JSONReqParams[CIBJSONMSGID_MPGS_PAY - 1],
		&JSONRspParams[CIBJSONMSGID_MPGS_PAY - 1] },

		{CIBJSONMSGID_MPGS_VOID,
		&JSONReqParams[CIBJSONMSGID_MPGS_VOID - 1],
		&JSONRspParams[CIBJSONMSGID_MPGS_VOID - 1]},

		{CIBJSONMSGID_MPGS_REFUND,
		&JSONReqParams[CIBJSONMSGID_MPGS_REFUND - 1],
		&JSONRspParams[CIBJSONMSGID_MPGS_REFUND - 1] },

		{CIBJSONMSGID_MPGS_INSTALMENT,
		&JSONReqParams[CIBJSONMSGID_MPGS_INSTALMENT - 1],
		&JSONRspParams[CIBJSONMSGID_MPGS_INSTALMENT - 1] },

		{CIBJSONMSGID_MPGS_PREAUTH,
		&JSONReqParams[CIBJSONMSGID_MPGS_PREAUTH - 1],
		&JSONRspParams[CIBJSONMSGID_MPGS_PREAUTH - 1] },

		{CIBJSONMSGID_MPGS_COMPLETION,
		&JSONReqParams[CIBJSONMSGID_MPGS_COMPLETION - 1],
		&JSONRspParams[CIBJSONMSGID_MPGS_COMPLETION - 1] },

		{CIBJSONMSGID_MPGS_RETRIEVE,
		&JSONReqParams[CIBJSONMSGID_MPGS_RETRIEVE - 1],
		&JSONRspParams[CIBJSONMSGID_MPGS_RETRIEVE - 1] }


};
/////


static CIBBitmapDef CIB[] = {
	{CIBMSGID_0200,        	  	CIBReqParams + CIBMSGID_0200,				CIBRspParams + CIBMSGID_0200,        	  "0000000000000000", "000", false,  false},
	{CIBMSGID_0500,        	  	CIBReqParams + CIBMSGID_0500,        	  	CIBRspParams + CIBMSGID_0500,        	  "0000000000000000", "000", false,  false},
	{CIBMSGID_0800,        	  	CIBReqParams + CIBMSGID_0800,        	  	CIBRspParams + CIBMSGID_0800,        	  "0000000000000000", "000", false,  false},
	{CIBMSGID_0400,        	  	CIBReqParams + CIBMSGID_0400,        	  	CIBRspParams + CIBMSGID_0400,        	  "0000000000000000", "000", false,  false},
	{CIBMSGID_0320,        	  	CIBReqParams + CIBMSGID_0320,        	  	CIBRspParams + CIBMSGID_0320,        	  "0000000000000000", "000", false,  false},
	{CIBMSGID_0200_VOID,      	CIBReqParams + CIBMSGID_0200_VOID,        	CIBReqParams + CIBMSGID_0200_VOID,        "0000000000000000", "000", false,  false},//--aelshal Void
	{CIBMSGID_0100_PREAUTH,   	CIBReqParams + CIBMSGID_0100_PREAUTH,   	CIBReqParams + CIBMSGID_0100_PREAUTH,     "0000000000000000", "000", false,  false},//--aelshal PreAuth
	{CIBMSGID_0200_REFUND,    	CIBReqParams + CIBMSGID_0200_REFUND,    	CIBReqParams + CIBMSGID_0200_VOID,        "0000000000000000", "000", false,  false},//--aelshal REFUND
	{CIBMSGID_0220,        	  	CIBReqParams + CIBMSGID_0220,        	  	CIBRspParams + CIBMSGID_0220,        	  "0000000000000000", "000", false,  false}, // advice
	{CIBMSGID_0220_COMPLETTION,	CIBReqParams + CIBMSGID_0220_COMPLETTION,   CIBRspParams + CIBMSGID_0220_COMPLETTION, "0000000000000000", "000", false,  false}, // completeion
	{CIBMSGID_0200_INSTALLMENT,	CIBReqParams + CIBMSGID_0200_INSTALLMENT,   CIBRspParams + CIBMSGID_0200_INSTALLMENT, "0000000000000000", "000", false,  false}, // INSTALLMENT
	{CIBMSGID_0904_DCC,			CIBReqParams + CIBMSGID_0904_DCC,		    CIBRspParams + CIBMSGID_0904_DCC, 		  "0000000000000000", "000", false,  false}, // DCC
	{CIBMSGID_0400_INSTALLMENT, CIBReqParams + CIBMSGID_0400_INSTALLMENT,   CIBRspParams + CIBMSGID_0400,        	  "0000000000000000", "000", false,  false}
};


//IPN

static DL_IPN_MSG_FIELD_DEF _CIBfields_IPN_CreateKey_req[] =	{
	
	{IPN_api_key,1},
	{IPN_terminal_id,1},
	{IPN_merchant_id,1},
	{IPN_currency,1},
	{IPN_amount_cents,1},
	{IPN_gateway_type,1},
	{IPN_integration_type,1},
	{IPN_terminal_integration,1},
	{IPN_additional_reference, 0}
};

static DL_IPN_MSG_FIELD_DEF _CIBfields_IPN_GeneratePaymentOrder_req[] =	{
	{IPN_source,1},
	{IPN_payment_token,1},
	{IPN_additional_reference, 0}
};

static DL_IPN_MSG_FIELD_DEF _CIBfields_IPN_paymentOrderNotifications_req[] =	{
	{IPN_transaction,1},
	{IPN_payment_token,1},
	{IPN_additional_reference, 0}
};

// Refund IPN request
static DL_IPN_MSG_FIELD_DEF _CIBfields_IPN_refund_req[] =	{
	{IPN_transaction_id,1},
	{IPN_api_key,1},
	{IPN_amount_cents,1},
	{IPN_merchant_reference,1},
	{IPN_additional_reference, 0}
};
//Order Cancellation request
static DL_IPN_MSG_FIELD_DEF _CIBfields_IPN_orderCancellation_req[] =	{
	{IPN_api_key,1},
	{IPN_transaction,1},
	{IPN_payment_token,1},
	{IPN_additional_reference, 0}
};

//Transaction Force Closure request
static DL_IPN_MSG_FIELD_DEF _CIBfields_IPN_transactionForceClosure_req[] =	{
	{IPN_transaction,1},
	{IPN_payment_token,1},
	{IPN_additional_reference, 0}
};

// Refund inquiry IPN request
static DL_IPN_MSG_FIELD_DEF _CIBfields_IPN_refundInq_req[] =	{
	{IPN_transaction,0},
	{IPN_api_key,1},
	{IPN_merchant_reference,0},
	{IPN_original_transaction,0},
	{IPN_additional_reference, 0}
};

//IPN Responses

static DL_IPN_MSG_FIELD_DEF _CIBfields_IPN_CreateKey_res[] =	{
	{IPN_payment_token,1},
};

static DL_IPN_MSG_FIELD_DEF _CIBfields_IPN_GeneratePaymentOrder_res[] =	{
	{IPN_id,1},
	{IPN_message,1},
	{IPN_qr_code,1},
	{IPN_data,0},
};

static DL_IPN_MSG_FIELD_DEF _CIBfields_IPN_paymentOrderNotifications_res[] = { // to be edited
	{IPN_id,1},
	{IPN_success,1},
	{IPN_message,1},
	{IPN_data,0},
	{IPN_pending,0},
};


static DL_IPN_MSG_FIELD_DEF _CIBfields_IPN_refund_res[] = {
	{IPN_id,0},
	{IPN_success,0},
	{IPN_message,0},
	{IPN_data,0},
	{IPN_pending,0},
};

static DL_IPN_MSG_FIELD_DEF _CIBfields_IPN_orderCancellation_res[] = {
	{IPN_id,0},
	{IPN_success,0},
	{IPN_message,1},
	{IPN_data,0},
};

static DL_IPN_MSG_FIELD_DEF _CIBfields_IPN_transactionForceClosure_res[] = {
	{IPN_id,1},
	{IPN_success,1},
	{IPN_message,1},
	{IPN_data,0},
};

static DL_IPN_MSG_FIELD_DEF _CIBfields_IPN_refundInq_res[] = {
	{IPN_id,0},
	{IPN_success,0},
	{IPN_message,0},
	{IPN_data,0},
	{IPN_pending,0},
};

/////
DL_IPN_MSG_PARAM IPNReqParams[] = {
	{ _CIBfields_IPN_CreateKey_req, (sizeof(_CIBfields_IPN_CreateKey_req)
		/ sizeof(DL_IPN_MSG_FIELD_DEF)) },
	{ _CIBfields_IPN_GeneratePaymentOrder_req, (sizeof(_CIBfields_IPN_GeneratePaymentOrder_req)
		/ sizeof(DL_IPN_MSG_FIELD_DEF)) },
	{ _CIBfields_IPN_paymentOrderNotifications_req, (sizeof(_CIBfields_IPN_paymentOrderNotifications_req)
		/ sizeof(DL_IPN_MSG_FIELD_DEF)) },
	{ _CIBfields_IPN_refund_req, (sizeof(_CIBfields_IPN_refund_req)
		/ sizeof(DL_IPN_MSG_FIELD_DEF)) },
	{ _CIBfields_IPN_orderCancellation_req, (sizeof(_CIBfields_IPN_orderCancellation_req)
		/ sizeof(DL_IPN_MSG_FIELD_DEF)) },
	{ _CIBfields_IPN_transactionForceClosure_req, (sizeof(_CIBfields_IPN_transactionForceClosure_req)
		/ sizeof(DL_IPN_MSG_FIELD_DEF)) },
	{ _CIBfields_IPN_refundInq_req, (sizeof(_CIBfields_IPN_refundInq_req)
			/ sizeof(DL_IPN_MSG_FIELD_DEF)) }

};

DL_IPN_MSG_PARAM IPNRspParams[] = {
		{ _CIBfields_IPN_CreateKey_res, (sizeof(_CIBfields_IPN_CreateKey_res)
				/ sizeof(DL_IPN_MSG_FIELD_DEF)) },
		{ _CIBfields_IPN_GeneratePaymentOrder_res, (sizeof(_CIBfields_IPN_GeneratePaymentOrder_res)
				/ sizeof(DL_IPN_MSG_FIELD_DEF)) },
		{ _CIBfields_IPN_paymentOrderNotifications_res, (sizeof(_CIBfields_IPN_paymentOrderNotifications_res)
				/ sizeof(DL_IPN_MSG_FIELD_DEF)) },
		{ _CIBfields_IPN_refund_res, (sizeof(_CIBfields_IPN_refund_res)
				/ sizeof(DL_IPN_MSG_FIELD_DEF)) },
		{ _CIBfields_IPN_orderCancellation_res, (sizeof(_CIBfields_IPN_orderCancellation_res)
				/ sizeof(DL_IPN_MSG_FIELD_DEF)) },
		{ _CIBfields_IPN_transactionForceClosure_res, (sizeof(_CIBfields_IPN_transactionForceClosure_res)
				/ sizeof(DL_IPN_MSG_FIELD_DEF)) },
		{ _CIBfields_IPN_refundInq_res, (sizeof(_CIBfields_IPN_refundInq_res)
					/ sizeof(DL_IPN_MSG_FIELD_DEF)) }
};



static CIBIPNBitmapDef IPNBitmapDef[] = {
	
		{ CIBIPNMSGID_CREATEKEY,
				&IPNReqParams[CIBIPNMSGID_CREATEKEY - 1],
				&IPNRspParams[CIBIPNMSGID_CREATEKEY - 1] },
		{ CIBIPNMSGID_GENERATEPAYORDER,
				&IPNReqParams[CIBIPNMSGID_GENERATEPAYORDER - 1],
				&IPNRspParams[CIBIPNMSGID_GENERATEPAYORDER - 1] },
		{ CIBIPNMSGID_PAYORDERNOTFICATION,
				&IPNReqParams[CIBIPNMSGID_PAYORDERNOTFICATION - 1],
				&IPNRspParams[CIBIPNMSGID_PAYORDERNOTFICATION - 1] },
		{ CIBIPNMSGID_REFUND,
				&IPNReqParams[CIBIPNMSGID_REFUND - 1],
				&IPNRspParams[CIBIPNMSGID_REFUND - 1] },
		{ CIBIPNMSGID_ORDERCANCEL,
				&IPNReqParams[CIBIPNMSGID_ORDERCANCEL - 1],
				&IPNRspParams[CIBIPNMSGID_ORDERCANCEL - 1] },
		{ CIBIPNMSGID_FORCECLOSURE,
				&IPNReqParams[CIBIPNMSGID_FORCECLOSURE - 1],
				&IPNRspParams[CIBIPNMSGID_FORCECLOSURE - 1] },
		{ CIBIPNMSGID_REFUNDINQUIRY,
				&IPNReqParams[CIBIPNMSGID_REFUNDINQUIRY - 1],
				&IPNRspParams[CIBIPNMSGID_REFUNDINQUIRY - 1] }
};


bool Acquirer::SecInitialized=false;

//vector<int> cIsoController::Bitmap;

Acquirer* Acquirer::ptrAcquirerInstance = NULL;

struct AttachNetworkData{
	com_NetworkHandle* mNetworkHandle=NULL;
	std::string mNetworkProfile;
};
std::map <int,AttachNetworkData> Acquirer::m_AttachedNetworks;



//--HSHM--190418--
int AcquirerConfigParams::FetchAcquirerConfigParams()
{

	IConfigProvider* configProvider = AppComponents::getInstance()->getConfig();
	if(!configProvider)
	{
		DBGF_TRACE("Instance of configManager is not available");
		ERROR_RETURN(NULL);
	}

	std::string strConfigParam;
	int iConfigParam=0;
	long lConfigParam=0L;





	strConfigParam.clear();
	if ((configProvider->get(config::CONFIG_ACQUIRER_CONNECT_PROFILE_PATH, strConfigParam)==true) && (strConfigParam != "NA"))
	{
	   this->connectionProfilePath=strConfigParam;//CONFIG_ACQUIRER_CONNECT_PROFILE_PATH = "com/con/SPS/"
	}
	strConfigParam.clear();
	if ((configProvider->get(config::CONFIG_ACQUIRER_NETWORK_PROFILE_PATH, strConfigParam)==true) && (strConfigParam != "NA"))
	{
		this->networkProfilePath=strConfigParam; //CONFIG_ACQUIRER_NETWORK_PROFILE_PATH = "com/networks/SPS/"
	}
	strConfigParam.clear();
	if ((configProvider->get(config::CONFIG_TERMINAL_TRANSACTION_TIMEOUT, iConfigParam)==true) && (strConfigParam != "NA"))
	{
		this->hostRspTimeout=iConfigParam; //CONFIG_TERMINAL_TRANSACTION_TIMEOUT = 30
	}
	strConfigParam.clear();
	if ((configProvider->get(config::CONFIG_HOST_MERCHANT_CONFIG_FIRST_LOGON_TIME, strConfigParam)==true) && (strConfigParam != "NA"))
	{
		this->firstLogonTime=strConfigParam;//CONFIG_HOST_MERCHANT_CONFIG_FIRST_LOGON_TIME = ""
	}
	strConfigParam.clear();

	strConfigParam.clear();
	if ((configProvider->get(config::CONFIG_ACQUIRER_ACTIVE_MEDIA, strConfigParam)==true) && (strConfigParam != "NA"))
	{
		this->media=strConfigParam; //CONFIG_ACQUIRER_ACTIVE_MEDIA = "";
	}
	strConfigParam.clear();

	if ((configProvider->get(config::CONFIG_HOST_MERCHANT_CONFIG_BATCH_NUMBER, lConfigParam)==true))
	{
		this->batchNumber=lConfigParam; //CONFIG_HOST_MERCHANT_CONFIG_BATCH_NUMBER = 1
	}
	//--EMAD--290822-- to
	if ((configProvider->get(config::CONFIG_HOST_MERCHANT_CONFIG_MPGS_BATCH_NO, strConfigParam)==true))
	{
		this->MPGSBatchNo=strConfigParam; //CONFIG_HOST_MERCHANT_CONFIG_MPGS_BATCH_NO = NA
	}

	if ((configProvider->get(config::CONFIG_HOST_MERCHANT_CONFIG_BUSINESS_DAY_TERMINAL, strConfigParam)==true) && (strConfigParam != "NA"))
	{
		this->terminalBusinessDate=strConfigParam; //CONFIG_HOST_MERCHANT_CONFIG_BUSINESS_DAY_TERMINAL = "0000"
	}
	strConfigParam.clear();

	if ((configProvider->get(config::CONFIG_HOST_MERCHANT_CONFIG_BUSINESS_DAY_HOST, strConfigParam)==true) && (strConfigParam != "NA"))
	{
		this->hostBusinessDate=strConfigParam; ////CONFIG_BUSINESS_DAY_HOST = "0000"
	}
	strConfigParam.clear();

	if ((configProvider->get(config::CONFIG_HOST_MERCHANT_CONFIG_CARD_ACCEPTOR_ID, strConfigParam)==true) && (strConfigParam != "NA"))
	{
		this->cardAcceptorId=strConfigParam; //CONFIG_HOST_MERCHANT_CONFIG_CARD_ACCEPTOR_ID = "123456789123456"
	}
	strConfigParam.clear();

	if ((configProvider->get(config::CONFIG_ACQUIRER_TERMINAL_ID, strConfigParam)==true) && (strConfigParam != "NA"))
	{
		this->acquirerId=strConfigParam; //CONFIG_ACQUIRER_TERMINAL_ID = "123"
	}
	strConfigParam.clear();


	if ((configProvider->get(config::CONFIG_ACQUIRER_NII, strConfigParam)==true) && (strConfigParam != "NA"))
	{
		this->nii=strConfigParam; // CONFIG_ACQUIRER_NII = "524" - "Network International Identifier"
	}
	strConfigParam.clear();

	if ((configProvider->get(config::CONFIG_ACQUIRER_KEY_EXCHANGE_STATE, iConfigParam)==true))
	{
		this->keyExchangeState=iConfigParam; //CONFIG_ACQUIRER_KEY_EXCHANGE_STATE = 7
	}

	if ((configProvider->get(config::CONFIG_MERCHANT_LOGON_STATE, iConfigParam)==true))
	{
		this->logonState=iConfigParam; //CONFIG_MERCHANT_LOGON_STATE = 5
	}


	if ((configProvider->get(config::CONFIG_ACQUIRER_STAN, lConfigParam)==true))
	{
		this->stan=lConfigParam;//CONFIG_ACQUIRER_STAN
	}

	if ((configProvider->get(config::CONFIG_TERMINAL_CURRENCY_CODE, strConfigParam)==true) && (strConfigParam != "NA"))
	{
		this->currencyCode=strConfigParam;			// CONFIG_TERMINAL_CURRENCY_CODE = "36" // Looks like Australia currency.
	}
	strConfigParam.clear();


	if ((configProvider->get(config::CONFIG_MERCHANT_LAST_SETTLEMENT_INFO, lConfigParam)==true))
	{
		this->lastSettlementInfo=lConfigParam; //CONFIG_MERCHANT_LAST_SETTLEMENT_INFO = 0
	}


	if ((configProvider->get(config::CONFIG_MERCHANT_LAST_AUTO_SETTLE_DATE, strConfigParam)==true) && (strConfigParam != "NA"))
	{
		this->lastAutoSettleDate=strConfigParam; //CONFIG_MERCHANT_LAST_AUTO_SETTLE_DATE = ""
	}

	if ((configProvider->get(config::CONFIG_MERCHANT_SETTLEMENT_STATE, iConfigParam)==true))
	{
		this->settlementState=iConfigParam; // CONFIG_MERCHANT_SETTLEMENT_STATE = 0
	}


	if ((configProvider->get(config::CONFIG_TERMINAL_UMT_OFFSET_ACTION, iConfigParam)==true))
	{
		this->umtOffsetAction=iConfigParam;				// CONFIG_TERMINAL_UMT_OFFSET_ACTION = "0"
	}

	if ((configProvider->get(config::CONFIG_TERMINAL_UMT_OFFSET_IN_MINUTES, iConfigParam)==true))
	{
		this->umtOffsetInMinutes=iConfigParam;				// CONFIG_TERMINAL_UMT_OFFSET_IN_MINUTES = "0"
	}



	strConfigParam.clear();



	if ((configProvider->get(config::CONFIG_MERCHANT_CONFIG_IMPL_INDICATOR, iConfigParam)==true))
	{
		this->configImplIndicator=iConfigParam; //CONFIG_IMPL_INDICATOR = 0
	}


	strConfigParam.clear();
	if ((configProvider->get(config::CONFIG_MERCHANT_MERCHANT_NAME, strConfigParam)==true) && (strConfigParam != "NA"))
	{
		this->merchantName=strConfigParam; // CONFIG_MERCHANT_MERCHANT_NAME = "Dr Max Payne"

	}
	strConfigParam.clear();
	if ((configProvider->get(config::CONFIG_MERCHANT_MERCHANT_ADDRESS, strConfigParam)==true) && (strConfigParam != "NA"))
	{

		this->merchantAddress=strConfigParam; // CONFIG_MERCHANT_MERCHANT_ADDRESS = "Nile Tower"

	}
	strConfigParam.clear();
	if ((configProvider->get(config::CONFIG_MERCHANT_CITY, strConfigParam)==true))
	{

		this->merchantCity=strConfigParam; // CONFIG_MERCHANT_MERCHANT_ADDRESS = "Nile Tower"

	}
	strConfigParam.clear();
	if ((configProvider->get(config::CONFIG_MERCHANT_COUNTRY_AMEX, strConfigParam)==true))
	{

		this->merchantCountry=strConfigParam; // CONFIG_MERCHANT_MERCHANT_ADDRESS = "Nile Tower"

	}
	strConfigParam.clear();


	if ((configProvider->get(config::CONFIG_ACQUIRER_TERMINAL_ID, strConfigParam)==true) && (strConfigParam != "NA"))
	{
		this->terminalID=strConfigParam;//CONFIG_ACQUIRER_TERMINAL_ID
	}
/*	strConfigParam.clear();

	if ((configProvider->get(config::CONFIG_SPS_PARAMETERS_STATUS, strConfigParam)==true) && (strConfigParam != "NA"))
	{
		this->spsParametersStatus=strConfigParam; //CONFIG_SPS_PARAMETERS_STATUS = "I"
	}*/
	strConfigParam.clear();

	std::string masterKey1 ="", masterKey2 ="", masterKey3 ="";

	if ((configProvider->get(config::CONFIG_ACQUIRER_MASTER_KEY1, masterKey1)==true) &&
		(configProvider->get(config::CONFIG_ACQUIRER_MASTER_KEY2, masterKey2)==true) &&
		(configProvider->get(config::CONFIG_ACQUIRER_MASTER_KEY3, masterKey3)==true) &&
		  masterKey1 != "" && masterKey2 != "" && masterKey3 != "")
	{
		string masterKey = "";
		masterKey = utility::util::generateMasterKey(masterKey1,masterKey2,masterKey3);
		if(masterKey.size() > 0 ){
			if(configProvider->set(config::CONFIG_ACQUIRER_MASTER_KEY, masterKey)){
				//generic::AlertMessageViewController::displayNotification("MK", "Success to set MK.");
				configProvider->set(config::CONFIG_ACQUIRER_MASTER_KEY1, "");
				configProvider->set(config::CONFIG_ACQUIRER_MASTER_KEY2, "");
				configProvider->set(config::CONFIG_ACQUIRER_MASTER_KEY3, "");
			}

		}else{
			//generic::AlertMessageViewController::displayError("MK", "Failed to set MK.");
		}
	}

	return SUCCESS;
}
//--HSHM--190418--
int AcquirerConfigParams::CommitAcquirerConfigParams()
{

	IConfigProvider* configProvider = AppComponents::getInstance()->getConfig();
	if(!configProvider)
	{
		DBGF_TRACE("Instance of configManager is not available");
		ERROR_RETURN(NULL);
	}

	if (configProvider->set(config::CONFIG_HOST_MERCHANT_CONFIG_BATCH_NUMBER, batchNumber)==false)
	{
		//CONFIG_HOST_MERCHANT_CONFIG_BATCH_NUMBER = 1
		DBGF_TRACE("Failed to set CONFIG_HOST_MERCHANT_CONFIG_BATCH_NUMBER  batchNumber: %d",this->batchNumber);
	}

	if (configProvider->set(config::CONFIG_ACQUIRER_KEY_EXCHANGE_STATE, keyExchangeState)==false)
	{
		//CONFIG_ACQUIRER_KEY_EXCHANGE_STATE = 7
		DBGF_TRACE("Failed to set CONFIG_ACQUIRER_KEY_EXCHANGE_STATE  keyExchangeState: %d",this->keyExchangeState);
	}

	if (configProvider->set(config::CONFIG_ACQUIRER_STAN, stan)==false)
	{
		//CONFIG_ACQUIRER_STAN
		DBGF_TRACE("Failed to set CONFIG_ACQUIRER_STAN  stan: %d",this->stan);
	}
	return SUCCESS;

}

Acquirer* Acquirer::getInstance(IMessagePackerFactory *factory, const AcquirerConfigParams& configParams)
{
	if (!ptrAcquirerInstance)		// Only allow one instance of class to be generated.
		ptrAcquirerInstance = new Acquirer(factory, configParams);
	return ptrAcquirerInstance;
}

void Acquirer::DestroyInstance() {
	if (ptrAcquirerInstance) // Only allow one instance of class to be generated.
		{
		delete ptrAcquirerInstance ;
		ptrAcquirerInstance=NULL;
		}
}
bool Acquirer::GetTerminalID(std::string& Value)
{
    bool result = false;

	Value.clear();
	Value = m_configParams.terminalID;
	result = true;

    if(!result)
    {
        DBGF_TRACE("GetTerminalID failed");
    	return result;
    }

	DBGF_TRACE("GetTerminalID Success. TID:%s",Value.c_str());
    return result;
}

bool Acquirer::GetMerchantID(std::string& Value)
{
    bool result = false;

	Value = m_configParams.cardAcceptorId;
	result = true;
    if(!result)
    {
        DBGF_TRACE("GetMerchantID Failed");
    	return result;
    }

	DBGF_TRACE("GetMerchantID TerminalID Success. MID:%s",Value.c_str());
    return result;
}
bool Acquirer::GetBatchNumber(long& Value)
{
    bool result = false;

	Value = m_configParams.batchNumber;
	result = true;
    if(!result)
    {
        DBGF_TRACE("GetBatchNumber Failed");
    	return result;
    }

	DBGF_TRACE("GetBatchNumber Success. BatchNumber:%l",Value);
    return result;
}
Acquirer::Acquirer(IMessagePackerFactory *factory, const AcquirerConfigParams& configParams):IAcquirer(factory)
{
	m_configParams = configParams;

	TransactionType = common::UNDEFINED;

	ptrMsgPacker = ( _MessagePacker::ISO8583MessagePacker *)getMessagePackerFactory()->createMessagePacker("ISO8583");


	AcquirerMessageDataConfigParams defaultConfigParams; // Sets default config data in constructor
	defaultConfigParams.FetchAcquirerMessageDataConfigParams();//--HSHM--190418--
	ptrAcqMsgData = new CIBAcquirerMessageData(defaultConfigParams);

	if(ptrMsgPacker != NULL)
	        ptrMsgPacker->SetAcquirerMessageData(ptrAcqMsgData);
	    else
	        DBGF_TRACE("CIB Acquirer failure - NULL message packer");


	Host = Protocol::GetInstance();
	Host->HostInit();


	journal = AppComponents::getInstance()->getJournal();
	kiReady=false;

	//InitializeSEC();

	InitalizeCIBResponseCodeTable();

	ConnectionProfilePath = m_configParams.connectionProfilePath;
	NetworkProfilePath = m_configParams.networkProfilePath;

	HostRspTimeout = m_configParams.hostRspTimeout;
	if(HostRspTimeout <= 0)
		HostRspTimeout = DefaultTimeout;

	//--EMAD--281221-- //--EMAD--070722--its an indicator to be used bellow
	isAmricana= false;
	std::string isEncryptEnabled = "";
	AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_CASHIERENC, isEncryptEnabled);
	if (isEncryptEnabled == "1") {
		isAmricana = true;
	}

	//LogonFlowCallBack = NULL;
//TODO --HSHM-- this parameter should be read from config and acquirer should update the config after every transaction
	ConnectionProfile = "infosvc@"+AppComponents::getInstance()->getConfig()->getDB_File_Name_Comm() +"@"+ConnectionProfilePath;
	//--HSHM--190418--
//	m_configParams.connectionProfilePath = "com/con/SPS/";
//	    m_configParams.networkProfilePath = "com/networks/SPS/";
//	    m_configParams.hostRspTimeout = 30;
//	    m_configParams.firstLogonTime = "";
//	    m_configParams.sslEnabled = "0";
//	    m_configParams.media = "";
//	    m_configParams.rkiState = 1;
//	    m_configParams.batchNumber = 1;
//	    m_configParams.terminalBusinessDate = "1231";//"0000";
//	    m_configParams.hostBusinessDate = "1231";//"0000";
//	    m_configParams.cardAcceptorId = "229300";
//	    m_configParams.acquirerId = "123";
//	    m_configParams.nii = "003";
//	    m_configParams.privacyLevel = "N"; // F is default
//	    m_configParams.trickelFeedLimit = 1;
//	    m_configParams.keyExchangeState = STATE_KEY_EXCHANGE_COMPLETE;
//	    m_configParams.logonState = 5;
//	    m_configParams.stan = 1;
//	    m_configParams.currencyCode = "818";
//	    m_configParams.lastSettlementInfo = 0;
//	    m_configParams.lastAutoSettleDate = "";
//	    m_configParams.failedSettlementRetryCount = 3;
//	    m_configParams.settlementState = 0;
//	    m_configParams.umtOffsetAction = 0;
//	    m_configParams.umtOffsetInMinutes = 0;
//	    m_configParams.configUpdateType = "0";
//	    m_configParams.configImplIndicator = 0;
//	    m_configParams.configUpdateState = 0;
//	    m_configParams.terminalConfigRequired = 1;
//	    m_configParams.merchantName = "Test Merchant";
//	    m_configParams.terminalID = "22930008";
//	    m_configParams.spsParametersStatus = "I";

	    DBGF_TRACE("params:");
	    DBGF_TRACE("  connectionProfilePath: %s", m_configParams.connectionProfilePath.c_str());
	    DBGF_TRACE("  networkProfilePath: %s", m_configParams.networkProfilePath.c_str());
	    DBGF_TRACE("  hostRspTimeout: %d", m_configParams.hostRspTimeout);
	    DBGF_TRACE("  firstLogonTime: %s", m_configParams.firstLogonTime.c_str());
	    DBGF_TRACE("  sslEnabled: %s", m_configParams.sslEnabled.c_str());
	    DBGF_TRACE("  media: %s", m_configParams.media.c_str());
	    DBGF_TRACE("  rkiState: %d", m_configParams.rkiState);
	    DBGF_TRACE("  batchNumber: %d", m_configParams.batchNumber);
	    DBGF_TRACE("  terminalBusinessDate: %s", m_configParams.terminalBusinessDate.c_str());
	    DBGF_TRACE("  hostBusinessDate: %s", m_configParams.hostBusinessDate.c_str());
	    DBGF_TRACE("  cardAcceptorId: %s", m_configParams.cardAcceptorId.c_str());
	    DBGF_TRACE("  acquirerId: %s", m_configParams.acquirerId.c_str());
	    DBGF_TRACE("  nii: %s", m_configParams.nii.c_str());
	    DBGF_TRACE("  privacyLevel: %s", m_configParams.privacyLevel.c_str());
	    DBGF_TRACE("  trickelFeedLimit: %d", m_configParams.trickelFeedLimit);
	    DBGF_TRACE("  keyExchangeState: %d", m_configParams.keyExchangeState);
	    DBGF_TRACE("  logonState: %d", m_configParams.logonState);
	    DBGF_TRACE("  stan: %d", m_configParams.stan);
	    DBGF_TRACE("  currencyCode: %s", m_configParams.currencyCode.c_str());
	    DBGF_TRACE("  lastSettlementInfo: %d", m_configParams.lastSettlementInfo);
	    DBGF_TRACE("  lastAutoSettleDate:%s ", m_configParams.lastAutoSettleDate.c_str());
	    DBGF_TRACE("  failedSettlementRetryCount: %d", m_configParams.failedSettlementRetryCount);
	    DBGF_TRACE("  settlementState: %d", m_configParams.settlementState);
	    DBGF_TRACE("  umtOffsetAction: %d", m_configParams.umtOffsetAction);
	    DBGF_TRACE("  umtOffsetInMinutes: %d", m_configParams.umtOffsetInMinutes);
	    DBGF_TRACE("  configUpdateType: %s", m_configParams.configUpdateType.c_str());
	    DBGF_TRACE("  umtOffsetInMinutes: %d", m_configParams.configImplIndicator);
	    DBGF_TRACE("  configUpdateState: %d", m_configParams.configUpdateState);
	    DBGF_TRACE("  terminalConfigRequired: %d", m_configParams.terminalConfigRequired);
	    DBGF_TRACE("  merchantName: %s", m_configParams.merchantName.c_str());
	    DBGF_TRACE("  terminalID: %s", m_configParams.terminalID.c_str());
	 //   DBGF_TRACE("  spsParametersStatus: %s", m_configParams.spsParametersStatus.c_str());
}
int Acquirer::InitializeSEC(void)
{

    DBGF_TRACE("CIB InitializeSEC entry");
	int result;
	unsigned char errCode = 0;
	DBGF_TRACE("Sec Init. DEBUG RESULT. RetVal");
	result = InitializeSecModule();
	DBGF_TRACE("Sec Init. DEBUG RESULT. RetVal:%d ",result);

	if(result != 0)
	{
	    DBGF_TRACE("Failed to initialize SEC module %d", result);
		ERROR_RETURN(SEC_INIT_ERROR);
	}
	DBGF_TRACE("Sec Init. Success. RetVal:%d ",result);

	result = com_verifone_seccmd::Sec_SelectHostConf( ptrAcqMsgData->HostID, &errCode, ptrAcqMsgData->SC_APITimeOut);
	if(result != 0 || errCode != 0)
	{
	    DBGF_TRACE("Sec_SelectHostConf failed. res %d err %d", result, errCode);
	    //ERROR_RETURN(SPS_SEC_HOST_CONFIG_ERROR);
	    kiReady = false;
	}
	else
	{
	    DBGF_TRACE("KI should be ready to use");
	    kiReady = true;
	}

	DBGF_TRACE("Sec_SelectHostConf. Success. RetVal:%d ErrCode:%d",result, errCode);

	DBGF_TRACE("InitializeSEC done");
	return SUCCESS;

}
int Acquirer::InitializeSecModule()
{
    DBGF_TRACE("InitializeSecModule entry");
    if(!SecInitialized)
	{
		int ErrorCode=com_verifone_seccmd::SC_ERROR;

		DBGF_TRACE("Sec_Init...");
		ErrorCode=com_verifone_seccmd::Sec_Init();
		if(com_verifone_seccmd::SC_SUCCESS == ErrorCode)
		{
			SecInitialized=true;
		}
		LOGF_ERROR("CIB Aqurier::  Security Dependency  Error code %d" ,ErrorCode);

		std::string versions;
		uint8_t errCode;
		DBGF_TRACE("Sec_GetVersions...");
		int retcode = com_verifone_seccmd::Sec_GetVersions(&versions, &errCode, 1000);
		DBGF_TRACE("Sec_GetVersions returned code %d error %d version %s", retcode, errCode, versions.c_str());

		return ErrorCode;
	}

    DBGF_TRACE("InitializeSecModule done");
	return SUCCESS;
}

Acquirer::~Acquirer()
{
	if(Host){
	 Protocol::DestroyProtocol();
	 Host =NULL;
	}
	if(ptrMsgPacker)
	{
		delete ptrMsgPacker;
		ptrMsgPacker=NULL;
	}
	if(ptrAcqMsgData)
	{
		delete ptrAcqMsgData;
		ptrAcqMsgData=NULL;
	}
//	if(ptrAcqMsgData != NULL)
//		delete ptrAcqMsgData;

    //delete ptrMsgPacker;
}

int Acquirer::ProcessPayment(GenericDataContainer& /*[in,out]*/TxnDataContainer)
{
	DBGF_TRACE("CIB ProcessSale entry");



	string M_ID="";
	if(false == GetMerchantID(M_ID))
		{
		    DBGF_TRACE("Get M_ID failed");
			ERROR_RETURN(MERCHANT_CONFIG_ERROR);
		}

		TxnDataContainer.SetDataString(TAG_ACQ_M_MID, M_ID);

	DL_UINT16 ReqMsgSize = 0;
    int RespMsgSize = 0;

	DL_UINT8 RequestMessage[MSG_SIZE] = { 0 };
	DL_UINT8 ResponseMessage[MSG_SIZE] = { 0 };

	int result = 0;
	long Stan = 0;
	CIBMessageID MsgID;

    //--HSHM-- set batch number in TRX data container
	TxnDataContainer.SetDataLong(TAG_ACQ_M_BATCH_NUMBER, m_configParams.batchNumber);

	// As reversal will use only parent STAN, we have to increment here.
	if ((result = GetStan(Stan)) != SUCCESS)
		ERROR_RETURN(result);

	//Increment STAN for next transaction
	if ((result = IncrementStan()) != SUCCESS)
	    ERROR_RETURN(result);

	//Processing Rerversal //???  // for recieve error txns
    if((result = ProcessReversal(TxnDataContainer)) != SUCCESS)//payment
        ERROR_RETURN(result);
	//

	TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATE, common::HOST_COMM_IN_PROGRESS);
	ptrAcqMsgData->setTransactionDataContainer(&TxnDataContainer);

	DBGF_TRACE("msg data initialize");
	ptrAcqMsgData->Initialize();

	//--aelshal
		int txnType = common::UNDEFINED;

		TxnDataContainer.GetDataInt(TAG_TXN_TRN_TYPE, txnType);
		if(common::VOID==txnType)
		   ptrAcqMsgData->setJournalReference(journal);
	//

	memset(RequestMessage, 0, sizeof(RequestMessage));
	memset(ResponseMessage, 0, sizeof(ResponseMessage));

	if(common::VOID!=txnType)
		TxnDataContainer.SetDataLong(TAG_ACQ_M_STAN, Stan);

	DBGF_TRACE("GetTransactionMsgID");
	if ((result = GetTransactionMsgID(TxnDataContainer, MsgID)) != SUCCESS)
	{
		DBGF_TRACE("Cant get msgId");
	    ERROR_RETURN(result);
	}
	DBGF_TRACE("MsgID %d", MsgID);

	DBGF_TRACE("CIB BuildMessage");
	if ((result = BuildMessage(MsgID, RequestMessage, ReqMsgSize, TxnDataContainer)) != SUCCESS)
	{
	   DBGF_TRACE("Cant build a message");
	   ERROR_RETURN(result);
	}

	DBGF_TRACE("FullMessageISO8583 - MessageSize %d  Message : %s", ReqMsgSize, (char*)RequestMessage);

	DBGF_TRACE("msg size %d", ReqMsgSize);
	if (ReqMsgSize <= 0)
	   ERROR_RETURN(MSG_PACK_ERROR);



	// Set Reversal flag
	    long txnInfo = 0L;
	    TxnDataContainer.GetDataLong(TAG_TXN_INFO, txnInfo);
	    txnInfo |= TXN_INFO_REVERSAL;
	    TxnDataContainer.SetDataLong(TAG_TXN_INFO, txnInfo);



	    if(txnType != common::PRE_AUTH){
	    	if((result = journal->Update(TxnDataContainer)) != SUCCESS)
				ERROR_RETURN(result);
	    }

	if ((result = Host->PostMessage((char *) RequestMessage, ReqMsgSize, (char*) ResponseMessage, RespMsgSize, HostRspTimeout)) != SUCCESS)
	    {
	       if (result == HOST_COMM_SEND_ERROR)
	        {
	            long txnInfo = 0L;
	            TxnDataContainer.GetDataLong(TAG_TXN_INFO, txnInfo);

	            // Reset reversal flag
	            txnInfo &= ~TXN_INFO_REVERSAL;

	            TxnDataContainer.SetDataLong(TAG_TXN_INFO, txnInfo);
	        }

	        ProcessProtocolException(TxnDataContainer, result);
	        ERROR_RETURN(result);
	    }

	/*std::ifstream file("./flash/RESPONSE.TXT", ios::in | ios::out | ios::binary);
	file.read((char*)ResponseMessage,62);
	file.close();
    RespMsgSize = 62;*/

		DBGF_TRACE("CIB ParseResponse");
	    if ((result = ParseResponse(MsgID, ResponseMessage, RespMsgSize)) != SUCCESS)
	        ERROR_RETURN(result);

	    //   DBGF_TRACE("AnalysePaymentResponse");

	   if ((result = AnalysePaymentResponse(TxnDataContainer)) != SUCCESS)
	   {
		   DBGF_TRACE("CIB AnalysePaymentResponse failed ");
		   TxnDataContainer.SetDataString(TAG_TXN_HOST_RESPONSE_DISPLAY_TEXT, "TRANSACTION DECLINED");
		   TxnDataContainer.SetDataString(TAG_TXN_HOST_RESPONSE_RECEIPT_TEXT, "TRANSACTION DECLINED");
		   ERROR_RETURN(result);
	   }

	   DBGF_TRACE("CIB ProcessPayment done");


	return SUCCESS;
}
int Acquirer::AnalysePaymentResponse(GenericDataContainer& /*[out]*/TxnDataContainer)
{
	int result = 0;
	std::map<int, std::string>::iterator respIter;

	DBGF_TRACE("CIB AnalyseBaseResponse...");
	if((result = AnalyseBaseResponse(TxnDataContainer)) != SUCCESS)
	{
		DBGF_TRACE("AnalyseBaseResponse failed");
		ERROR_RETURN(result);
	}

	if((respIter= ReqData.find(MSG_ID_TAG)) == ReqData.end())
	{
		DBGF_TRACE("ReqData.find(MSG_ID_TAG)");
		ERROR_RETURN(BASE_RESPONSE_VALIDATION_ERROR);
	}

	short MsgID = atoi(respIter->second.c_str());

	int txnType=0;

	TxnDataContainer.GetDataInt(TAG_TXN_TRN_TYPE,txnType);



	if((respIter= RespData.find(FIELD_12_TAG)) != ReqData.end())
	{
		if(respIter->second.length()>0){
			TxnDataContainer.SetDataString(TAG_TXN_FIELD_12,respIter->second);
		}
	}

	if((respIter= RespData.find(FIELD_13_TAG)) != ReqData.end())
		{
			if(respIter->second.length()>0){
				TxnDataContainer.SetDataString(TAG_TXN_FIELD_13,respIter->second);
			}
		}

#ifndef _DEBUG
	if(txnType == common::PURCHASE){
		if((respIter= RespData.find(FIELD_12_TAG)) != ReqData.end())
			{
				//DBGF_TRACE("ReqData.find(MSG_ID_TAG)");
				//ERROR_RETURN(BASE_RESPONSE_VALIDATION_ERROR);

				if(respIter->second.size()>0){
					std::string dateTime = "";
					char date[20];
					memset(date, 0, sizeof(date));
					vfisysinfo::sysGetPropertyString(vfisysinfo::SYS_PROP_RTC, date,sizeof(date));
					//if()
					memcpy(date + 8, respIter->second.c_str(), 6);
					vfisysinfo::sysSetPropertyString(vfisysinfo::SYS_PROP_RTC,
							date);
				}
			}
			if((respIter= RespData.find(FIELD_13_TAG)) != ReqData.end())
			{
				//DBGF_TRACE("ReqData.find(MSG_ID_TAG)");
				//ERROR_RETURN(BASE_RESPONSE_VALIDATION_ERROR);

				if(respIter->second.size()>0){
					std::string dateTime = "";
					char date[20];
					memset(date, 0, sizeof(date));
					vfisysinfo::sysGetPropertyString(vfisysinfo::SYS_PROP_RTC, date,sizeof(date));
					//if()
					memcpy(date + 4, respIter->second.c_str(), 4);
					vfisysinfo::sysSetPropertyString(vfisysinfo::SYS_PROP_RTC,
							date);
				}
			}
			time_t t = time(0);
			struct tm *dateTime = ::localtime(&t);
			TxnDataContainer.SetDateTime(TAG_TXN_DATE_TIME, *dateTime);

	}
#endif
	if((respIter = RespData.find(FIELD_39_TAG)) == RespData.end())
	{
		DBGF_TRACE("ReqData.find(MSG_ID_TAG)");
		ERROR_RETURN(INVALID_RESPONSE_ERROR);
	}

	//int iRespCode = atoi(respIter->second.c_str());
	std::string sRespCode = "";
	sRespCode = respIter->second;
	TxnDataContainer.SetDataString(TAG_TXN_HOST_RESPONSE_CODE, respIter->second);
	if( respIter->second != "00" /*&& respIter->second != "01"*/)
		TxnDataContainer.SetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT, respIter->second + " " + trResponse(respIter->second.c_str()));


	if ((respIter = RespData.find(FIELD_55_TAG)) != RespData.end())
	{
		DBGF_TRACE("RespData.find(FIELD_55_TAG)");
		TxnDataContainer.SetDataBinary(TAG_TXN_HOST_ICC_RESPONSE, respIter->second.length(), (const char *)respIter->second.c_str());
		utility::util::printHexLog((unsigned char *)respIter->second.c_str(), respIter->second.length());
	}

	DBGF_TRACE("In AnalyseTransactionResponse with Msg Id:%d Resp Code:%s",MsgID,sRespCode.c_str());

	if(MsgID == (CIBReqParams[CIBMSGID_0200].msgId) || MsgID == (CIBReqParams[CIBMSGID_0220_COMPLETTION].msgId)
			|| MsgID == (CIBReqParams[CIBMSGID_0100_PREAUTH].msgId))
	{
		DBGF_TRACE("check MsgID == MSGID_200");
		if(sRespCode == "00"){
			DBGF_TRACE("case 00");
			TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_APPROVED); 	//Success
			TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::APPROVED);
		}/*else if(sRespCode == "01"){
			DBGF_TRACE("case 01,");
			TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, PROCESS_SIGNATURE); //Proceed for Signature Capture
			TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::APPROVED);
		}*/else if(sRespCode == "81"){
			DBGF_TRACE("case 81 Invalid PinBlock");
			TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_DECLINED);	//Failure
			TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::DECLINED);
			m_configParams.keyExchangeState = STATE_KEY_EXCHANGE_REQUIRED;
		}else{
			DBGF_TRACE("default");
			TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_DECLINED);	//Failure
			TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::DECLINED);
		}
	}

	//UpdateConfigState();

	//UpdateRKILogonState();

	int txnStatus = common::UNKNOWN;
	TxnDataContainer.GetDataInt(TAG_TXN_TRN_STATUS,txnStatus);
bool failed= false;
	//For Successful transaction, Update host business date
	if(txnStatus == common::DECLINED)
	{
		failed = true;
	}

	 // Reset reversal flag
	long txnInfo = 0L;
	TxnDataContainer.GetDataLong(TAG_TXN_INFO, txnInfo);

	 txnInfo &= ~TXN_INFO_REVERSAL;
	 TxnDataContainer.SetDataLong(TAG_TXN_INFO, txnInfo);

	TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATE,common::HOST_COMM_COMPLETE);

	if(failed)
		return 3;

	return SUCCESS;
}
int Acquirer::AnalyseBaseResponse(GenericDataContainer& /*[out]*/TxnDataContainer)
{
	int ReqMsgID, RespMsgID, result;

	std::map<int, std::string>::iterator reqIter;
	std::map<int, std::string>::iterator respIter;

	if(ptrAcqMsgData == NULL)
	{
	    DBGF_TRACE("Oops. CIBAcquirer is null");
		ERROR_RETURN(GET_RESPONSE_DATA_ERROR);
	}

	ptrAcqMsgData->GetRequestData(ReqData);
	ptrAcqMsgData->GetResponseData(RespData);

	//Finding and Comparing the Message ID to and from HOST
	if((respIter = RespData.find(MSG_ID_TAG)) == RespData.end())
	{
	    DBGF_TRACE("Cannot find MSG_ID_TAG in response");
	    ERROR_RETURN(BASE_RESPONSE_VALIDATION_ERROR);
	}

	if((reqIter = ReqData.find(MSG_ID_TAG)) == ReqData.end())
	{
	    DBGF_TRACE("Cannot find MSG_ID_TAG in request");
	    ERROR_RETURN(BASE_RESPONSE_VALIDATION_ERROR);
	}

	ReqMsgID = atoi(reqIter->second.c_str());
	RespMsgID = atoi(respIter->second.c_str());

	DBGF_TRACE("CIB Request ID %d Response ID %d", ReqMsgID, RespMsgID);

	//Muni_R1 This Needs to Enhanced
	if((ReqMsgID + 10 != RespMsgID) && (ReqMsgID + 9 != RespMsgID))
	{
	    DBGF_TRACE("Seems like request id does not match response id");
	    ERROR_RETURN(BASE_RESPONSE_VALIDATION_ERROR);
	}

	if((result = ValidateField(FIELD_3_TAG)) != SUCCESS)
	{
	    DBGF_TRACE("Cannot find FIELD_3_TAG");
		ERROR_RETURN(result);
	}
/*
	if((result = ValidateField(FIELD_11_TAG)) != SUCCESS)
	{
	    DBGF_TRACE("Cannot find FIELD_11_TAG");
		ERROR_RETURN(result);
	}
*/
    if ((respIter = RespData.find(FIELD_37_TAG)) != RespData.end())
    {
        TxnDataContainer.SetDataString(TAG_ACQ_M_RRN, respIter->second);
    }
    else
    {
        DBGF_TRACE("Cannot find FIELD_37_TAG");
    }


    if ((respIter = RespData.find(FIELD_38_TAG)) != RespData.end())
    {
        TxnDataContainer.SetDataString(TAG_ACQ_M_AUTH_CODE,respIter->second);
    }
    else
    {
        DBGF_TRACE("Cannot find FIELD_38_TAG");
    }

	if((result = ValidateField(FIELD_41_TAG)) != SUCCESS)
	{
	    DBGF_TRACE("Cannot find FIELD_41_TAG");
		ERROR_RETURN(result);
	}
/*
	if((result = ValidateField(FIELD_42_TAG)) != SUCCESS)
	{
	    DBGF_TRACE("Cannot find FIELD_42_TAG");
		ERROR_RETURN(result);
	}
*/
    //Checking Field 39 Presence and Setting Transaction Data Container
    if((respIter = RespData.find(FIELD_39_TAG)) == RespData.end())
    {
        DBGF_TRACE("Cannot find FIELD_39_TAG");
        ERROR_RETURN(INVALID_RESPONSE_ERROR);
    }

    DBGF_TRACE("Response code %s", respIter->second.c_str());
	TxnDataContainer.SetDataString(TAG_TXN_HOST_RESPONSE_CODE, respIter->second.c_str());
	TxnDataContainer.SetDataString(TAG_CARD_8A_RESP_CODE, respIter->second.c_str());

	SetHostResponseText(TxnDataContainer, respIter->second);

	return SUCCESS;
}
void Acquirer::UpdateConfigState(void)
{
#if 0
	std::map<int, std::string>::iterator respIter;

	//Checking if Config Download Needs to be performed
	if((respIter = RespData.find(FIELD_68_TAG)) != RespData.end())
	{
		transaction::GenericDataContainer *transactionData = getTransactionManager()->getTransactionDataContrainer();
		int CfgActionCode = atoi(respIter->second.c_str());
		{
			m_configParams.configUpdateState = CfgActionCode;
			m_configParams.terminalConfigRequired = 1;

		}

		if (CfgActionCode == common::FORCE)
		{
			DBGF_TRACE("Setting CONFIG_MERCHANT_SETTLEMENT_STATE to common::FORCED_CONFIG_SETTLEMENT");
			m_configParams.settlementState = common::FORCED_CONFIG_SETTLEMENT;
		}
	}
#endif
}

void Acquirer::UpdateConfigType(void)
{
#if 0
	DBGF_TRACE("UpdateConfigType");
	std::map<int, std::string>::iterator respIter;

	//Checking if Config Download Needs to be performed
	if((respIter = RespData.find(FIELD_101_TAG)) != RespData.end())
	{
		transaction::GenericDataContainer *transactionData = getTransactionManager()->getTransactionDataContrainer();
		DBGF_TRACE(" typr is is [%s]",respIter->second.c_str());
		std::string CfgActionCode = respIter->second.c_str();
		m_configParams.configUpdateType = CfgActionCode;
	}
#endif
}

int Acquirer::ValidateField(int FieldId)
{

	std::map<int, std::string>::iterator reqIter;
	std::map<int, std::string>::iterator respIter;

	if((respIter = RespData.find(FieldId)) == RespData.end())
	{
		DBGF_TRACE("Mandatory %x Not Found in the response", FieldId);
		return SUCCESS;
	}

	if((reqIter = ReqData.find(FieldId)) == ReqData.end())
	{
		DBGF_TRACE("Mandatory %d Not Found in the request", FieldId);
		return SUCCESS;
	}

	/*if(reqIter->second != respIter->second)
	{
		DBGF_TRACE("Field %x req:<%s> != resp:<%s>", FieldId, reqIter->second.c_str(), respIter->second.c_str());
		ERROR_RETURN(INVALID_RESPONSE_ERROR);
	}*/

	return SUCCESS;

}
CIBResponseCodeStatus Acquirer::GetSPSResponseCode(const std::string rc, ResponseCode &responseCode)
{
    std::map<const std::string, ResponseCode>::const_iterator itResponseCode;

    itResponseCode = CIBRespCodeTable.find(rc);

    if(itResponseCode == CIBRespCodeTable.end())
        return CIB_RESPONSE_CODE_NOTFOUND;

    responseCode = itResponseCode->second;
    return CIB_RESPONSE_CODE_FOUND;
}
int Acquirer::SetHostResponseText(GenericDataContainer& /*[out]*/TxnDataContainer, std::string RespCode)
{
	std::string responseMessage ="";
	responseMessage = trResponse(RespCode.c_str());
    //ResponseCode responseCode;

    //if(GetSPSResponseCode(RespCode, responseCode) != CIB_RESPONSE_CODE_FOUND)
    {
        std::string data = tr(UI_STR_SWITCH_RESPONSE_MSG) + " " + RespCode;
        TxnDataContainer.SetDataString(TAG_TXN_HOST_RESPONSE_DISPLAY_TEXT, responseMessage);
        TxnDataContainer.SetDataString(TAG_TXN_HOST_RESPONSE_RECEIPT_TEXT, responseMessage);
        TxnDataContainer.SetDataString(TAG_TXN_ISO_RESPONSE_CODE, RespCode);

        if(RespCode != "00" /*&& RespCode != "01"*/)
        	TxnDataContainer.SetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT,RespCode + " "+ responseMessage);
    }
    /*else
	{
        TxnDataContainer.SetDataString(TAG_TXN_HOST_RESPONSE_DISPLAY_TEXT, responseCode.GetResponseDisplayText());
        TxnDataContainer.SetDataString(TAG_TXN_HOST_RESPONSE_RECEIPT_TEXT, responseCode.GetResponseReceiptText());
        TxnDataContainer.SetDataString(TAG_TXN_ISO_RESPONSE_CODE, responseCode.GetISOResponseCode());
	}*/


	return SUCCESS;
}

int Acquirer::ParseResponse(CIBMessageID ID, DL_UINT8* MessageBuf, DL_UINT16 MessageSize)
{
	int result = 0;
	CIBBitmapDef* BmpDef = NULL;
	bool EncryptionEnabled = false;

	if((MessageBuf == NULL) || (ptrMsgPacker == NULL) ||(ptrAcqMsgData == NULL))
	{
	    DBGF_TRACE("Parse Response Failure - NULL pointer");
	    ERROR_RETURN(MSG_BUFFER_NULL_ERROR);
	}

	if((result = GetBitmapDef(ID, &BmpDef)) != SUCCESS)
		ERROR_RETURN(result);

	std::string privacyLevel = "N";
	privacyLevel = m_configParams.privacyLevel;
	if ("F" == privacyLevel)
	{
	    EncryptionEnabled = true;
	}

	EncryptionEnabled &= BmpDef->EncryptionEnabled;

	/*((EncryptionEnabled) &&((result = DecryptData(MessageBuf, MessageSize)) != SUCCESS))
		ERROR_RETURN(result);
*/
	DBGF_TRACE("Message After Decryption: %d",MessageSize);
	utility::util::printHexLog((unsigned char*)MessageBuf, MessageSize);
/*
	if (!kiReady)
	{
		DBGF_WARN("Missing KI. Skip verifying MAC...");
	}
	else
	{
		DBGF_TRACE("Verifying MAC...");
		if((BmpDef->MACEnabled) &&
			((result = VerifyMAC(&MessageBuf[MSG_HEADER_LENGTH], MessageSize - MSG_HEADER_LENGTH)) !=SUCCESS))
			ERROR_RETURN(result);
	}
*/
	if((result = ptrMsgPacker->UnPack(*BmpDef->RspParams, &MessageBuf[MSG_HEADER_LENGTH], MessageSize - MSG_HEADER_LENGTH)) !=SUCCESS)
		ERROR_RETURN(result);


    return SUCCESS;
}

void Acquirer::ProcessProtocolException(GenericDataContainer& /*[in, out]*/TxnDataContainer, int result)
{
    long acqInfo = 0;
    TxnDataContainer.GetDataLong(TAG_ACQ_INFO, acqInfo);

    switch(result)
    {
        case HOST_COMM_CONNECT_ERROR:
            acqInfo |=TXN_INFO_COMMS_FAILURE | TXN_INFO_ONLINE_ATTEMPTED | TXN_INFO_CONNECT_FAILED;
            break;

        case HOST_COMM_SOCKET_ERROR:
            acqInfo |= TXN_INFO_COMMS_FAILURE | TXN_INFO_ONLINE_ATTEMPTED | TXN_INFO_SOCKET_ERROR;
            break;

        case HOST_COMM_SEND_ERROR:
            acqInfo |= TXN_INFO_COMMS_FAILURE | TXN_INFO_ONLINE_ATTEMPTED | TXN_INFO_SEND_FAILED;
            break;

        case HOST_COMM_RECV_ERROR:
            acqInfo |= TXN_INFO_COMMS_FAILURE | TXN_INFO_ONLINE_ATTEMPTED | TXN_INFO_RECEIVE_FAILED;
            break;

        case HOST_COMM_DISCONNECT_ERROR:
            acqInfo |= TXN_INFO_COMMS_FAILURE | TXN_INFO_ONLINE_ATTEMPTED | TXN_INFO_DISCONNECT_FAILED;
            break;

        case HOST_COMM_NO_CABLE_ERROR:
        	acqInfo |= TXN_INFO_COMMS_FAILURE | TXN_INFO_ONLINE_ATTEMPTED | TXN_INFO_NO_CABLE_ERROR;
        	break;

        default:
            acqInfo |= TXN_INFO_COMMS_FAILURE | TXN_INFO_ONLINE_ATTEMPTED;
            break;
    }

    TxnDataContainer.SetDataLong(TAG_ACQ_INFO, acqInfo);
    TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS, common::DECLINED);

    return;
}

int Acquirer::BuildMessage(CIBMessageID ID, DL_UINT8* MessageBuf, DL_UINT16& MessageSize, GenericDataContainer& /*[in,out]*/TxnDataContainer)
{
	DBGF_TRACE("inside CIB BuildMessage");
	/*cIsoController::Bitmap.push_back(ISO_PROCESSING_CODE);
	cIsoController::Bitmap.push_back(ISO_STAN);
	cIsoController::Bitmap.push_back(ISO_POS_ENTRY_MODE);
	cIsoController::Bitmap.push_back(ISO_CONDITION_CODE);
	cIsoController::Bitmap.push_back(ISO_TID);
	cIsoController::Bitmap.push_back(ISO_MID);
	cIsoController::Bitmap.push_back(ISO_TXN_AMOUNT);
	cIsoController::Bitmap.push_back(ISO_PAN);
	cIsoController::Bitmap.push_back(ISO_TRACK2_DATA);
	cIsoController::Bitmap.push_back(ISO_ICC_DATA);
	cIsoController::Bitmap.push_back(ISO_NII);
	cIsoController::Bitmap.push_back(ISO_CVV2);

	cIsoController::packMSG(TxnDataContainer);
	*/
	MessageParams MessageDef;
	CIBBitmapDef* BmpDef = NULL;
	int result = 0;
	DL_UINT16 HeaderSize = 0;
	bool EncryptionEnabled = false;

	if((MessageBuf == NULL) || (ptrMsgPacker == NULL) ||(ptrAcqMsgData == NULL))
	{
		DBGF_TRACE("Build Message Failure - NULL pointer");
		ERROR_RETURN(MSG_BUFFER_NULL_ERROR);
	}

	DBGF_TRACE("GetBitmapDef...");
	if ((result = GetBitmapDef(ID, &BmpDef)) != SUCCESS)
	{
		DBGF_TRACE("GetBitmapDef failed");
		ERROR_RETURN(result);
	}
	// for purhcase BmpDef points to
// {MSGID_1200,              CIBReqParams + MSGID_1200,               CIBRspParams + MSGID_1200,               "0000000000000000", "000", true,  true },

	std::string privacyLevel = "N";
	privacyLevel = m_configParams.privacyLevel;
	if ("F" == privacyLevel)
	{
		EncryptionEnabled = true;
	}

	MessageDef.SecondaryBitmap = BmpDef->SecondaryBitmap;
	MessageDef.NMIC = BmpDef->NMIC;
	ptrAcqMsgData->setMessageParams(&MessageDef);
	EncryptionEnabled &= BmpDef->EncryptionEnabled;

	DBGF_TRACE("GetMessageHeader...");
	if ((result = GetMessageHeader(MessageBuf, HeaderSize, EncryptionEnabled, TxnDataContainer)) != SUCCESS)
	{
		DBGF_TRACE("GetMessageHeader failed");
		ERROR_RETURN(result);
	}

	DBGF_TRACE("Pack... msgId %d", BmpDef->ReqParams->msgId);
	// for purchase reqParams will point on this
	// {1200, "7234068120C59601", _fields1200, (sizeof(_fields1200)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
	result = ptrMsgPacker->Pack(*BmpDef->ReqParams, &MessageBuf[HeaderSize], &MessageSize);
	if( result != SUCCESS)
	{
		DBGF_TRACE("Pack failed");
		MessageSize = 0;
		ERROR_RETURN(result);
	}

	MessageSize += HeaderSize;



   ofstream myFile ("data.txt", ios::out | ios::binary);
   myFile.write ((char*)MessageBuf, MessageSize);
   myFile.close();
/*
   char Buff[1024];
   char len[10];
   char *ptr;
   memset(Buff,0,sizeof(Buff));
   memset(len, 0, sizeof(len));
   Buff[0] = 0x00;
   sprintf(len, "%x", MessageSize);
   long ret = strtoul(len, &ptr, 16);
   unsigned char t = (unsigned char)ret;
   Buff[1] = (char)t;

   memcpy(Buff + 2, (char*)MessageBuf, MessageSize);
   memset(MessageBuf, 0, sizeof(MessageBuf));
   memcpy((char*)MessageBuf,Buff , MessageSize);
*/
   /*std::string fullMessage ="";

		fullMessage = int_to_hex(MessageSize);

		fullMessage.append((char*)MessageBuf);
		memset(MessageBuf,0,sizeof(MessageBuf));

		strcpy((char*)MessageBuf,fullMessage.c_str());*/
/*
	    if (!kiReady)
	    {
	        DBGF_WARN("Missing KI. Skip generating MAC...");
	    }
	    else
	    {
	        DBGF_TRACE("Generating MAC...");
	        if((BmpDef->MACEnabled) &&
	            ((result = GenerateMAC(&MessageBuf[HeaderSize], MessageSize - HeaderSize)) != SUCCESS))
	        {
	            DBGF_TRACE("GenerateMac failed");
	            ERROR_RETURN(result);
	        }
	    }
*/
	/*
		DBGF_TRACE("Message Before Encryption: %d",MessageSize);
		utility::util::printHexLog((unsigned char*)MessageBuf, MessageSize);

		DBGF_TRACE("EncryptData...");
		if((EncryptionEnabled) &&
	 		((result = EncryptData(MessageBuf, MessageSize)) != SUCCESS))
		{
		    DBGF_TRACE("EncryptData failed");
			ERROR_RETURN(result);
		}

*/


	return SUCCESS;
}
int Acquirer::GetMessageHeader(DL_UINT8*  /*[out]*/MessageHeader, DL_UINT16& /*[out]*/ HeaderLength, bool EncryptionEnabled, transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer)
{
    std::string fieldValue = "";
    std::ostringstream strm;
	std::string messageHeader;

    // Clear destination buffer
    messageHeader.clear();

    // TPDU header

    // Important: protocol is hardcoded temporary
    messageHeader += "60";

    int trxType = common::UNDEFINED;
    TxnDataContainer.GetDataInt(TAG_TXN_TRN_TYPE,trxType);
    if(trxType == common::DCC){
    	IConfigProvider* configProvider = AppComponents::getInstance()->getConfig();
    	if(!configProvider)
    	{
    		DBGF_TRACE("Instance of configManager is not available");
    		ERROR_RETURN(NULL);
    	}

    	std::string niiDCC= "";

    	if ((configProvider->get(config::CONFIG_ACQUIRER_NII_DCC, niiDCC)==true))
    	{
    		fieldValue = niiDCC;
    	}
    }else{
    	// Source address
    		fieldValue = m_configParams.nii;
    }



    strm.clear();
    strm << std::setw(4) << std::setfill('0') << std::right << fieldValue;
    messageHeader += strm.str();

    // Destination address
    messageHeader += "0000";

    // Encoding Indicator

  /*  if(EncryptionEnabled)
        messageHeader += "45";
    else
        messageHeader += "42";
*/

    // STAN
  /*  strm.str(std::string());
    strm.clear();
    long stan;
   if (TxnDataContainer.GetDataLong(TAG_ACQ_M_STAN,stan) == transaction::TAG_NOTFOUND)
      ERROR_RETURN(ACQUIRER_CONFIG_ERROR);

   DBGF_TRACE("STAN : %d", (int)stan) ;
   strm << std::setw(6) << std::setfill('0') << std::right << (int)stan;
   messageHeader += strm.str();
*/
    // CATID
  /*  fieldValue.clear();
    if(TxnDataContainer.GetDataString(TAG_ACQ_M_TID, fieldValue) == transaction::TAG_NOTFOUND)
		ERROR_RETURN(ACQUIRER_CONFIG_ERROR);

	DBGF_TRACE("CATID : %s", fieldValue.c_str()) ;
    strm.str(std::string());
    strm.clear();
    strm << std::setw(8) << std::setfill('0') << std::right << fieldValue;
    messageHeader += utility::bytes_to_hex((const unsigned char*)strm.str().c_str(), strm.str().length());
*/
    DBGF_TRACE("MessageHeader : %s", messageHeader.c_str()) ;
    DBGF_TRACE("MessageHeader : %d", messageHeader.length());

	int headerLength = messageHeader.length()/2;
	if(messageHeader.length()%2 != 0)
		headerLength++;

	if (string_to_bcd(messageHeader, MessageHeader,headerLength, 0) == false)
	{
		DBGF_TRACE("Conversion of the message Header is failed. Returning");
		ERROR_RETURN(MSG_HDR_CONVERSION_ERROR);
	}

	HeaderLength = headerLength;

	return SUCCESS;
}

int Acquirer::GetBitmapDef(CIBMessageID /*[in]*/ ID, CIBBitmapDef **BmpDef )
{
    int index= 0;

	if(&CIB[index] == NULL)
		ERROR_RETURN(BITMAP_NOT_DEFINED_ERROR);

	DBGF_TRACE("GetBitmapDef searching for MsgID %d", ID);
    while(&CIB[index] != NULL)
    {
        if((ID == CIB[index].MsgID))
        {
            *BmpDef = &CIB[index];
            DBGF_TRACE("Found on index %d", index);
			return SUCCESS;
        }
        index++;
    }
    ERROR_RETURN(MSG_ID_NOT_SUPPORTED_ERROR);
}
int Acquirer::GetBitmapDef(CIBJSONMessageID /*[in]*/ID,
		CIBJSONBitmapDef **BmpDef) {
	int index = 0;

	if (&JSONBitmapDef[index] == NULL)
		ERROR_RETURN(BITMAP_NOT_DEFINED_ERROR);

	DBGF_TRACE("GetBitmapDef searching for MsgID %d", ID);
	while (&JSONBitmapDef[index] != NULL) {
		if ((ID == JSONBitmapDef[index].MsgID)) {
			*BmpDef = &JSONBitmapDef[index];
			DBGF_TRACE("Found on index %d", index);
			return SUCCESS;
		}
		index++;
	}
	ERROR_RETURN(MSG_ID_NOT_SUPPORTED_ERROR);
}
int Acquirer::GetTransactionMsgID(GenericDataContainer /*[in]*/TxnDataContainer, CIBMessageID &ID)
{
	int txnType = common::UNDEFINED;
	TxnDataContainer.GetDataInt(TAG_TXN_TRN_TYPE, txnType);
	switch(txnType)
	{
	case common::DCC :
		ID = CIBMSGID_0904_DCC;
		break;
	case common::VOID :
		ID = CIBMSGID_0200_VOID;
		break;
	case common::INSTALLMENT :
			ID = CIBMSGID_0200_INSTALLMENT;
			break;
	case common::COMPLETION :
			ID = CIBMSGID_0220_COMPLETTION;
			break;
	case common::PRE_AUTH :
			ID = CIBMSGID_0100_PREAUTH;
			break;
		case common::PURCHASE:
		case common::REFUND:
		case common::CASH_OUT:
		case common::MERCHANT_DEPOSIT:	ID = CIBMSGID_0200;
										break;


		default:						ERROR_RETURN(MSG_ID_NOT_SUPPORTED_ERROR);
	}

	return SUCCESS;
}


int Acquirer::IncrementStan(void)
{
	int result = -1;
	long Stan = 0L;

	if((result = GetStan(Stan))!= SUCCESS)
		ERROR_RETURN(result);

	if(Stan>=9999) Stan=0;//--HSHM--130518--
	if((result = SetStan(++Stan))!= SUCCESS)
		ERROR_RETURN(result);

	return SUCCESS;
}

int Acquirer::GetStan(long& Value)
{
	Value = m_configParams.stan;
    return SUCCESS;
}


int Acquirer::SetStan(long Value)
{
	m_configParams.stan = Value;
    return SUCCESS;
}
int Acquirer::Connect(GenericDataContainer& /*[in,out]*/TxnDataContainer)
{
    DBGF_TRACE("Connect entry");
    int retVal = -1;

    std::string media;
    media = m_configParams.media;

    InitConnectParams();

    //Append with Media to get full path infosvc@comms.Config.db@com/con/SPS/media
//    if((retVal = SPSHost->HostConnect(ConnectionProfile+media)) != common::commSuccess)
    DBGF_TRACE("HostConnect...");
    if ((retVal = Host->HostConnect(m_configParams.strConnectionString)) != common::commSuccess)
    {
        DBGF_TRACE("HostConnect failed");
        ProcessProtocolException(TxnDataContainer, retVal);
        ERROR_RETURN(retVal);
    }

    DBGF_TRACE("Connect done");
    return SUCCESS;
}

int Acquirer::ConnectAsync(GenericDataContainer& /*[out]*/TxnDataContainer)
{
    DBGF_TRACE("ConnectAsync entry");
    int retVal = -1;

    DBGF_TRACE("HostConnectAsync...");
    if ((retVal = Host->HostConnectAsync(m_configParams.strConnectionString)) != common::commSuccess)
    {
        DBGF_TRACE("HostConnectAsync failed");
        ProcessProtocolException(TxnDataContainer, retVal);
        ERROR_RETURN(retVal);
    }

    DBGF_TRACE("ConnectAsync done");
    return SUCCESS;
}

int Acquirer::ConnectWait(GenericDataContainer& /*[out]*/TxnDataContainer)
{
    DBGF_TRACE("ConnectWait entry");
    int retVal = -1;

    DBGF_TRACE("HostConnectWait...");
    if ((retVal = Host->HostConnectWait()) != common::commSuccess)
    {
        DBGF_TRACE("HostConnectWait failed");
        ProcessProtocolException(TxnDataContainer, retVal);
        ERROR_RETURN(retVal);
    }
    DBGF_TRACE("ConnectWait done");
    return SUCCESS;
}


int Acquirer::ConnectAsyncWait(GenericDataContainer& /*[out]*/TxnDataContainer,common::ActiveMediaModes atciveMode){
	int result = -1;
	std::string media;
	InitConnectParamsDynamic(media,atciveMode);
	std::string profile ="";
	profile = AppComponents::getInstance()->getNetworkProfile()->ApplyProfile(atciveMode);

	generic::StatusVC::displayWaitingStatus("Connecting",tr(UI_STR_PLEASE_WAIT),tr(UI_STR_PROCESSING_MESSAGE));
	if(media.find("ETH") != std::string::npos){
		result = ConnectAsync(TxnDataContainer);
		result = ConnectWait(TxnDataContainer);
		DBGF_TRACE("ConnectWait %d", result);
		return result;
	}


	int selectedSIM =-1;
	com_ErrorCodes com_errno;

	result = com_GetDevicePropertyInt(COM_PROP_SELECT_SIM_SLOT ,&selectedSIM,&com_errno);
	DBGF_TRACE("Current SIM %d, %d",selectedSIM,com_errno);

	//--EMAD--041223-- in case of MPGS application we need to prevent SIM switch
		 ConfigManager* configManager = ConfigManager::getInstance();
		 std::string defTrx="";
		configManager->get(config::CONFIG_TERMINAL_DEFTRX, defTrx);
		if (defTrx == "2") {
			std::string forceSIM = "";
			configManager->get(config::CONFIG_TERMINAL_FORCE_SIM, forceSIM);
			if(((atciveMode == common::ActiveMediaModes::TMSAPP
					||atciveMode == common::ActiveMediaModes::TMS)
					&&(utility::inttostr(selectedSIM)==forceSIM))
					||
					(atciveMode != common::ActiveMediaModes::TMSAPP
							&&atciveMode != common::ActiveMediaModes::TMS
							&&utility::inttostr(selectedSIM)!=forceSIM))
			{

					if(!AppComponents::getInstance()->getNetworkProfile()->SwitchSIM(profile,selectedSIM)){
						DBGF_TRACE("Failed to Switch");
						return result;
					}
					vfisysinfo::sysRefreshStatusBar(1);
					platform::PlatformDependencyOwner::getStub().sleep(3000);
					generic::StatusVC::displayWaitingStatus("Connecting",tr(UI_STR_PLEASE_WAIT),tr(UI_STR_PROCESSING_MESSAGE));
						profile = AppComponents::getInstance()->getNetworkProfile()->ApplyProfile(atciveMode);

						AppComponents::getInstance()->getNetworkProfile()->WaitForSIMState();

						com_AttachNetwork(AppComponents::getInstance()->getNetworkProfile()->gitProfileProp(profile,common::ProfileProps::NETWORK).c_str(),&com_errno);

						vfisysinfo::sysRefreshStatusBar(1);
						platform::PlatformDependencyOwner::getStub().sleep(5000);


						ConnectAsync(TxnDataContainer);
						DBGF_TRACE("Try to connect wait");
						result = ConnectWait(TxnDataContainer);
						DBGF_TRACE("ConnectWait %d", result);
						if(result == common::commSuccess){
							TxnDataContainer.SetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT, "");
							return result;
						}
						return result;


			}
		}
		//////////////////////////////////////////////////////////////////////////////////////

	if(!utility::util::checkSIMBar()){
		ConnectAsync(TxnDataContainer);
		DBGF_TRACE("Try to connect wait");
		result = ConnectWait(TxnDataContainer);
		DBGF_TRACE("ConnectWait %d", result);
		if(result == common::commSuccess){
			TxnDataContainer.SetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT, "");
			return result;
		}
	}
	if (defTrx == "2") {
		return result;
	}
	if(!AppComponents::getInstance()->getNetworkProfile()->SwitchSIM(profile,selectedSIM)){
		DBGF_TRACE("Failed to Switch");
		return result;
	}
	generic::StatusVC::displayWaitingStatus("Connecting",tr(UI_STR_PLEASE_WAIT),tr(UI_STR_PROCESSING_MESSAGE));
	profile = AppComponents::getInstance()->getNetworkProfile()->ApplyProfile(atciveMode);

	AppComponents::getInstance()->getNetworkProfile()->WaitForSIMState();

	com_AttachNetwork(AppComponents::getInstance()->getNetworkProfile()->gitProfileProp(profile,common::ProfileProps::NETWORK).c_str(),&com_errno);

	vfisysinfo::sysRefreshStatusBar(1);
	platform::PlatformDependencyOwner::getStub().sleep(3000);


	ConnectAsync(TxnDataContainer);
	DBGF_TRACE("Try to connect wait");
	result = ConnectWait(TxnDataContainer);
	DBGF_TRACE("ConnectWait %d", result);
	if(result == common::commSuccess){
		TxnDataContainer.SetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT, "");
		return result;
	}
	return result;
}
int Acquirer::Disconnect(void)
{
	int retVal;
	if((retVal= Host->HostDisconnect("CIB")) != common::commSuccess)
	{
		DBGF_TRACE("Disconnect Failed %d", retVal);
		ERROR_RETURN(retVal);
   	}else{
   		DBGF_TRACE("Disconnect Success %d", retVal);
   		return SUCCESS;
   	}
}

void Acquirer::InitConnectParams()
{
	std::string media;

	media = m_configParams.media;

	if(media == MEDIA_DIAL)
		Host->SetSSLStatus(false);
	else
	{
		/*std::string sslEnabled;
		sslEnabled = m_configParams.sslEnabled;
		Host->SetSSLStatus(std::atoi(sslEnabled.c_str()));*/

		if(m_configParams.media.find("SSL") != std::string::npos || m_configParams.media.find("TLS") != std::string::npos){
			Host->SetSSLStatus(true);
		}else{
			Host->SetSSLStatus(false);
		}
	}
}
void Acquirer::InitConnectParamsDynamic(std::string &media,common::ActiveMediaModes Mode)
{
	media =AppComponents::getInstance()->getNetworkProfile()->GetCurrentMediaDynamic(Mode);

	if(media == MEDIA_DIAL)
		Host->SetSSLStatus(false);
	else
	{
		/*std::string sslEnabled;
		sslEnabled = m_configParams.sslEnabled;
		Host->SetSSLStatus(std::atoi(sslEnabled.c_str()));*/

		if(media.find("SSL") != std::string::npos || media.find("TLS") != std::string::npos){
			Host->SetSSLStatus(true);
		}else{
			Host->SetSSLStatus(false);
		}
	}
}
int Acquirer::ProcessLogon(GenericDataContainer& /*[in,out]*/TxnDataContainer)
{
    return SUCCESS;

}
void Acquirer::SetLogonFlowCallBack(void (*CallBack)(GenericDataContainer* TxnDataContainer))
{

	return;
}

void Acquirer::SetRKIRequired()
{
	m_configParams.rkiState = STATE_RKI_191;
	return;
}

int Acquirer::GetRKIState()
{
	int RKIState;
	RKIState = m_configParams.rkiState;
	return RKIState;
}

int Acquirer::ExecuteGetWorkingKey(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer)
{
	DL_UINT16 ReqMsgSize = 0;
	int RespMsgSize = 0;
	DL_UINT8 RequestMessage[MSG_SIZE] ={0};
	DL_UINT8 ResponseMessage[MSG_SIZE] ={0};
	int result = 0;
	int TransactionState = 0;
    int KeyExchangeState = STATE_KEY_EXCHANGE_REQUIRED;
    long Stan = 0;


	m_configParams.keyExchangeState = KeyExchangeState;
	TxnDataContainer.SetDataInt(TAG_TXN_TRN_TYPE, common::RKI);
	TxnDataContainer.SetDataString(TAG_TXN_TRN_NAME, tr(UI_STR_TRANSACTION_RKI));

    TxnDataContainer.SetDataLong(TAG_ACQ_M_STAN,Stan);
	TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATE,common::HOST_COMM_IN_PROGRESS);
	ptrAcqMsgData->setTransactionDataContainer(&TxnDataContainer);


	ptrAcqMsgData->Initialize();
	memset(RequestMessage,0,sizeof(RequestMessage));
	memset(ResponseMessage,0,sizeof(ResponseMessage));

	if((result = GetStan(Stan)) != SUCCESS)
    	ERROR_RETURN(result);

    //Increment STAN for next transaction
    if((result = IncrementStan()) != SUCCESS)
        ERROR_RETURN(result);

    TxnDataContainer.SetDataLong(TAG_ACQ_M_STAN,Stan);
    //--HSHM-- set batch TID and MID in TRX data container
	Select(TxnDataContainer);

	if ((result = BuildMessage(CIBMSGID_0800, RequestMessage, ReqMsgSize, TxnDataContainer)) != SUCCESS)
		ERROR_RETURN(result);

	if(ReqMsgSize <= 0)
		ERROR_RETURN(MSG_PACK_ERROR);

	if((result = Host->PostMessage((char *)RequestMessage,ReqMsgSize, (char*) ResponseMessage,RespMsgSize, HostRspTimeout)) != SUCCESS)
	{
	    ProcessProtocolException(TxnDataContainer, result);
	    ERROR_RETURN(result);
	}

	 if ((result = ParseResponse(CIBMSGID_0800, ResponseMessage, RespMsgSize)) != SUCCESS)
 	{
 		SetRKIRequired();
		ERROR_RETURN(result);
 	}

	if((result = AnalyseGetWorkeyResponse(TxnDataContainer)) != SUCCESS)
	{
		SetRKIRequired();
		ERROR_RETURN(result);
	}

	m_configParams.keyExchangeState = STATE_KEY_EXCHANGE_COMPLETE;

	return SUCCESS;
}

int Acquirer::AnalyseGetWorkeyResponse(transaction::GenericDataContainer& /*[out]*/TxnDataContainer)
{
	int result = 0;
	std::map<int, std::string>::iterator respIter;

	if((result = AnalyseBaseResponse(TxnDataContainer)) != SUCCESS)
		ERROR_RETURN(result);

	if((respIter = RespData.find(FIELD_39_TAG)) == RespData.end())
		ERROR_RETURN(INVALID_RESPONSE_ERROR);

	if((respIter = RespData.find(FIELD_62_TAG)) == RespData.end())
		{
		    DBGF_TRACE("Cannot find FIELD_62_TAG in response");
		    ERROR_RETURN(BASE_RESPONSE_VALIDATION_ERROR);
		}

	respIter = RespData.find(FIELD_39_TAG);

	if(strncmp(respIter->second.c_str(),"00", 3) == 0) //Success
	{
		respIter = RespData.find(FIELD_62_TAG);

		char tempWK[17];
		char WKAsc[33];

		memcpy(tempWK,respIter->second.c_str(),16);
		tempWK[16]=0;

		memset(WKAsc,0,sizeof(WKAsc));
		utility::hex2asc((unsigned char *)WKAsc,(unsigned char *)tempWK,16);

		std::string WorkingKey(WKAsc);

		//Setting the Working Key
		 ConfigManager* configManager = ConfigManager::getInstance();
		 configManager->set(config::CONFIG_ACQUIRER_WORKING_KEY, WorkingKey);

		TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATE,common::HOST_COMM_COMPLETE);
        TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_APPROVED);
        TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::APPROVED);
	}
	else
	{
		TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_DECLINED);
		TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::DECLINED);
	    TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATE,common::HOST_COMM_COMPLETE);

	    return HOST_DECLINED;

	}


	return SUCCESS;
}

int  Acquirer::GetWorkingKeyState()
{
	return m_configParams.keyExchangeState;
}
int Acquirer::ProcessRKI(GenericDataContainer& /*[in,out]*/TxnDataContainer)
{
	int result = 0;

	//if(m_configParams.keyExchangeState == STATE_KEY_EXCHANGE_REQUIRED) //commented for message testing  purpose
	{
		if ((result = ExecuteGetWorkingKey(TxnDataContainer)) != SUCCESS)
				ERROR_RETURN(result);
	}

	return SUCCESS;

}
int Acquirer::Select(GenericDataContainer& /*[out]*/TxnDataContainer)
{
	std::string T_ID = "";
	std::string M_ID = "";

	if( false == GetTerminalID(T_ID))
	{
	    DBGF_TRACE("Get T_ID failed");
		ERROR_RETURN(TERMINAL_CONFIG_ERROR);
	}

	TxnDataContainer.SetDataString(TAG_ACQ_M_TID, T_ID);

	if(false == GetMerchantID(M_ID))
	{
	    DBGF_TRACE("Get M_ID failed");
		ERROR_RETURN(MERCHANT_CONFIG_ERROR);
	}

	TxnDataContainer.SetDataString(TAG_ACQ_M_MID, M_ID);

	return SUCCESS;
}
//--HSHM--190418-- fetch configuration from config.db
void Acquirer::FetchAcquirerConfig()
{
	AcquirerConfigParams params;
	params.FetchAcquirerConfigParams();//--HSHM--190418--
	m_configParams=params;
	this->ptrAcqMsgData->FetchAcquirerMessageDataConfigParams();

}
//--HSHM--190418-- Commit configuration to config.db
void Acquirer::CommitAcquirerConfig()
{
	m_configParams.CommitAcquirerConfigParams();
}
int Acquirer::ProcessSettlement(GenericDataContainer& /*[in,out]*/TxnDataContainer)
{

	int result = 0;
	int SettlementType;
	//--HSHM--190418--
	this->FetchAcquirerConfig();

	TxnDataContainer.GetDataInt(TAG_TXN_TRN_TYPE,SettlementType);

	if((result = ProcessAdvices(TxnDataContainer)) != SUCCESS)
		ERROR_RETURN(result);

	std::string TerminalBusinessDay;
	std::string HostBusinessDay;

	TerminalBusinessDay = m_configParams.terminalBusinessDate;

	HostBusinessDay = m_configParams.hostBusinessDate;

	if(TerminalBusinessDay != HostBusinessDay)
		TxnDataContainer.SetDataInt(TAG_TXN_TRN_TYPE,common::FORCED_SETTLEMENT);


	TxnDataContainer.GetDataInt(TAG_TXN_TRN_TYPE,SettlementType);


	if((result = ExecuteSettlement(TxnDataContainer)) != SUCCESS)
		ERROR_RETURN(result);
//Eman 12032019
//	this->ProcessRKI(TxnDataContainer);

	//--HSHM--190418-- only on settlement success commit config  to preserve the stan and batch for next settlement in case of failure
	//this->CommitAcquirerConfig();
	return SUCCESS;
}
int Acquirer::ExecuteSettlement(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer)
{
   DBGF_TRACE("In ExecuteSettlement");
   DL_UINT16 ReqMsgSize = 0, HeaderSize = 0;
   int RespMsgSize = 0;
   DL_UINT8 RequestMessage[1024] ={0};
   DL_UINT8 ResponseMessage[1024] ={0};
   std::string Header;
   int result = -1;
   CIBBitmapDef* BmpDef = NULL;
   long Stan = 0;

	TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATE,common::HOST_COMM_IN_PROGRESS);
	ptrAcqMsgData->setTransactionDataContainer(&TxnDataContainer);

	ptrAcqMsgData->Initialize();

	ptrAcqMsgData->setJournalReference(journal);

	if((result = ptrAcqMsgData->GetHostTotals()) != SUCCESS)
		ERROR_RETURN(result);

	memset(RequestMessage,0,sizeof(RequestMessage));
	memset(ResponseMessage,0,sizeof(ResponseMessage));

	if((result = GetStan(Stan)) != SUCCESS)
       	ERROR_RETURN(result);

    //Increment STAN for next transaction
    if((result = IncrementStan()) != SUCCESS)
        ERROR_RETURN(result);

	TxnDataContainer.SetDataLong(TAG_ACQ_M_STAN,Stan);

    long txnInfo = 0L;
    TxnDataContainer.GetDataLong(TAG_TXN_SETTLEMENT_INFO, txnInfo);


    //--HSHM-- set batch number in TRX data container
	TxnDataContainer.SetDataLong(TAG_ACQ_M_BATCH_NUMBER, m_configParams.batchNumber);

    //--HSHM-- set batch TID and MID in TRX data container
	Select(TxnDataContainer);


	if ((result = BuildMessage(CIBMSGID_0500, RequestMessage, ReqMsgSize, TxnDataContainer)) != SUCCESS)
		ERROR_RETURN(result);

    if(ReqMsgSize <= 0)
		ERROR_RETURN(MSG_PACK_ERROR);

    if((result = Host->PostMessage((char *)RequestMessage,ReqMsgSize, (char*) ResponseMessage,RespMsgSize, HostRspTimeout)) != SUCCESS)
    {
        ProcessProtocolException(TxnDataContainer, result);
        ERROR_RETURN(result);
    }

	if ((result = ParseResponse(CIBMSGID_0500, ResponseMessage, RespMsgSize)) != SUCCESS)
	   ERROR_RETURN(result);

	if((result = AnalyseSettlementResponse(TxnDataContainer)) != SUCCESS)
	{
		//ERROR_RETURN(result);
        //HSHM in case of mismatch we should send 0320
		//HSHM send the second 0500 message

		if((result = ProcessBatchUpload(TxnDataContainer)) != SUCCESS)
			ERROR_RETURN(result);

		if((result = SendSeconed500Message(TxnDataContainer)) != SUCCESS)
			ERROR_RETURN(result);

		if((result = AnalyseSettlementResponse(TxnDataContainer)) != SUCCESS)
			ERROR_RETURN(result);

		return SUCCESS;

	}

	SaveSettelmentDateTime();
	//UpdateConfigState();

	//UpdateRKILogonState();


	return SUCCESS;
}

int Acquirer::SaveSettelmentDateTime()
{
	IConfigProvider* configProvider = AppComponents::getInstance()->getConfig();
	if(!configProvider)
	{
		DBGF_TRACE("Instance of configManager is not available");
		ERROR_RETURN(ACQUIRER_CONFIG_ERROR);
	}

	std::string currentDateTime;
	std::string currTime;
	utility::getCurrentDateTime(utility::YYYYMMDD,currentDateTime);
	utility::getCurrentDateTime(utility::HHMMSS, currTime);
	currentDateTime=currentDateTime+currTime;

	if (false==configProvider->set(config::CONFIG_MERCHANT_LAST_AUTO_SETTLE_DATE, currentDateTime))
	{
		LOGF_TRACE("Failed to set  CONFIG_MERCHANT_LAST_AUTO_SETTLE_DATE e: %s",currentDateTime.c_str());
		ERROR_RETURN(ACQUIRER_CONFIG_ERROR);
	}


	return SUCCESS;
}
int Acquirer::SendSeconed500Message(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer)
{
	 DBGF_TRACE("In ExecuteSettlement");
	   DL_UINT16 ReqMsgSize = 0, HeaderSize = 0;
	   int RespMsgSize = 0;
	   DL_UINT8 RequestMessage[1024] ={0};
	   DL_UINT8 ResponseMessage[1024] ={0};
	   std::string Header;
	   int result = -1;
	   CIBBitmapDef* BmpDef = NULL;
	   long Stan = 0;

	   TxnDataContainer.SetDataInt(TAG_TXN_TRN_TYPE, common::SETTELMENT_TRAILER);

		TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATE,common::HOST_COMM_IN_PROGRESS);
		ptrAcqMsgData->setTransactionDataContainer(&TxnDataContainer);

		ptrAcqMsgData->Initialize();

		ptrAcqMsgData->setJournalReference(journal);

		if((result = ptrAcqMsgData->GetHostTotals()) != SUCCESS)
			ERROR_RETURN(result);

		memset(RequestMessage,0,sizeof(RequestMessage));
		memset(ResponseMessage,0,sizeof(ResponseMessage));

		if((result = GetStan(Stan)) != SUCCESS)
	       	ERROR_RETURN(result);

	    //Increment STAN for next transaction
	    if((result = IncrementStan()) != SUCCESS)
	        ERROR_RETURN(result);

		TxnDataContainer.SetDataLong(TAG_ACQ_M_STAN,Stan);

	    long txnInfo = 0L;
	    TxnDataContainer.GetDataLong(TAG_TXN_SETTLEMENT_INFO, txnInfo);


	    //--HSHM-- set batch number in TRX data container
		TxnDataContainer.SetDataLong(TAG_ACQ_M_BATCH_NUMBER, m_configParams.batchNumber);

	    //--HSHM-- set batch TID and MID in TRX data container
		Select(TxnDataContainer);


		if ((result = BuildMessage(CIBMSGID_0500, RequestMessage, ReqMsgSize, TxnDataContainer)) != SUCCESS)
			ERROR_RETURN(result);

	    if(ReqMsgSize <= 0)
			ERROR_RETURN(MSG_PACK_ERROR);

	    if((result = Host->PostMessage((char *)RequestMessage,ReqMsgSize, (char*) ResponseMessage,RespMsgSize, HostRspTimeout)) != SUCCESS)
	    {
	        ProcessProtocolException(TxnDataContainer, result);
	        ERROR_RETURN(result);
	    }

		if ((result = ParseResponse(CIBMSGID_0500, ResponseMessage, RespMsgSize)) != SUCCESS)
		   ERROR_RETURN(result);

	return SUCCESS;

}
void Acquirer::IncrementBatchNumber()
{
    int batchNumber = 0;
	batchNumber = m_configParams.batchNumber;
	if(batchNumber>=999) batchNumber=0;//--HSHM--130518--
	m_configParams.batchNumber = ++batchNumber;
}
int Acquirer::AnalyseSettlementResponse(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer)
{
	long txnInfo = 0L;

	int result = 0;
	std::map<int, std::string>::iterator respIter;

	if((result = AnalyseBaseResponse(TxnDataContainer)) != SUCCESS)
		ERROR_RETURN(result);

//	if((respIter = RespData.find(FIELD_39_TAG)) == RespData.end())
  //      ERROR_RETURN(INVALID_RESPONSE_ERROR);
	//SetHostSettleResponseText(TxnDataContainer, respIter->second);

//	if((respIter = RespData.find(FIELD_50_TAG)) != RespData.end())
//	{
//		DBGF_TRACE("CurrencyCode:%s",respIter->second.c_str());
//		m_configParams.currencyCode = respIter->second;
//	}

	if((respIter = RespData.find(FIELD_39_TAG)) == RespData.end())
		ERROR_RETURN(INVALID_RESPONSE_ERROR);

	//int iRespCode = atoi(respIter->second.c_str());
	std::string sRespCode = "";
	sRespCode = respIter->second;
	txnInfo |= TXN_SETTLEMENT_PRINT_TOTALS;

	if(sRespCode == "00"){
		m_configParams.configImplIndicator = 0;
		txnInfo |= TXN_SETTLEMENT_SWITCH_TOTALS_BALANCED;

		// Increment batch number by 1
//		IncrementBatchNumber();

		TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_APPROVED);
		TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::APPROVED);

		m_configParams.lastSettlementInfo = txnInfo;
		TxnDataContainer.SetDataLong(TAG_TXN_SETTLEMENT_INFO, txnInfo);
		TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATE,common::HOST_COMM_COMPLETE);
		result =  SUCCESS;
	}else{
		txnInfo |=  TXN_SETTLEMENT_INFO_REPEAT_SETTLEMENT;
		TxnDataContainer.SetDataLong(TAG_TXN_SETTLEMENT_INFO, txnInfo);

		TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_DECLINED);
		TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::DECLINED);


		TxnDataContainer.SetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT, sRespCode + " " + trResponse(sRespCode.c_str()));

		result = SETTELMENT_ERROR;

		IConfigProvider* configProvider = AppComponents::getInstance()->getConfig();
			if( configProvider){
				if ( configProvider->set(config::CONFIG_MERCHANT_LAST_SETTLEMENT_INFO, txnInfo)==false)
				{
					//CONFIG_MERCHANT_LAST_SETTLEMENT_INFO = 0
					DBGF_TRACE("Failed to set CONFIG_MERCHANT_LAST_SETTLEMENT_INFO  lastSettlementInfo: %d", txnInfo);
				}
			}
	}



	return result;
}
int Acquirer::UpdateSettlementData(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer)
{
	int SettlementType = common::UNDEFINED;

	if(RespData.find(FIELD_18_TAG) == RespData.end())
		ERROR_RETURN(INVALID_RESPONSE_ERROR);

	TxnDataContainer.GetDataInt(TAG_TXN_TRN_TYPE,SettlementType);
	if(SettlementType == common::AUTO_SETTLEMENT)
	{
		std::string CurrentDate;
		utility::getCurrentDateTime(utility::YYYYMMDD, CurrentDate);
		m_configParams.lastAutoSettleDate = CurrentDate;
	}

	m_configParams.failedSettlementRetryCount = 0;
	return SUCCESS;


}
int Acquirer::ProcessReversal(GenericDataContainer& /*[in,out]*/TxnDataContainer,bool aUpdateCurrentTXN)
{
	int result = -1;
	transaction::GenericDataContainer reversalTxnData(common::REVERSAL);

	DBGF_TRACE("In ProcessReversal");

	bool reversalAvailable = false;
	if((result = FetchReversal(reversalTxnData, reversalAvailable)) != SUCCESS){
		//ClearReversal();
		ERROR_RETURN(result);
		//return SUCCESS;
	}
	if(!reversalAvailable)
		return SUCCESS;



	// Update parent transaction with reversal content
	//parentTxnData = reversalTxnData;

	long txnInfo = 0L;
	if((result = ExecuteReversal(reversalTxnData)) != SUCCESS)
	{
		if(aUpdateCurrentTXN)
		{
		// Update current transaction with failure results
		UpdateCurrentTransaction(TxnDataContainer, reversalTxnData);
		}
		//reversalTxnData.GetDataLong(TAG_TXN_INFO, txnInfo);
		//parentTxnData.SetDataLong(TAG_TXN_INFO, txnInfo);

		// Update journal for parent transaction.
		//journal->Update(parentTxnData, journal::JOURNAL_DEFAULT); //--HSHM--241218--

		ERROR_RETURN(result);
	}
//--HSHM--190418--


/*	reversalTxnData.GetDataLong(TAG_TXN_INFO, txnInfo);

	map<std::string,std::string> searchContext;
	searchContext[TAG_TXN_INFO]=lltostr(txnInfo);
	long Templ=0L;
	reversalTxnData.GetDataLong(TAG_ACQ_M_STAN, Templ);

	searchContext[TAG_ACQ_M_STAN]=lltostr(Templ);
	Templ=0L;
	reversalTxnData.GetDataLong(TAG_ACQ_M_BATCH_NUMBER, Templ);

	searchContext[TAG_ACQ_M_BATCH_NUMBER]=lltostr(Templ);

	//if((result = journal->Update(parentTxnData, journal::JOURNAL_DEFAULT)) != SUCCESS)//--HSHM--190418-- it should be deleted

	if(SUCCESS!=(result= journal->DeleteTxn(searchContext,reversalTxnData)))
		ERROR_RETURN(result);*/

	return SUCCESS;
}
int Acquirer::ProcessReversalMPGS(GenericDataContainer& /*[in,out]*/TxnDataContainer,bool aUpdateCurrentTXN)
{
	int result = -1;
	transaction::GenericDataContainer reversalTxnData(common::MPGS_REVERSAL);

	DBGF_TRACE("In ProcessReversalMPGS");

	bool reversalAvailable = false;
	if((result = FetchReversal(reversalTxnData, reversalAvailable)) != SUCCESS){
		//ClearReversal();
		ERROR_RETURN(result);
		//return SUCCESS;
	}
	if(!reversalAvailable)
		return SUCCESS;



	// Update parent transaction with reversal content
	//parentTxnData = reversalTxnData;

	long txnInfo = 0L;
	if((result = ExecuteReversalMPGS(reversalTxnData)) != SUCCESS)
	{
		if(aUpdateCurrentTXN)
		{
		// Update current transaction with failure results
		UpdateCurrentTransaction(TxnDataContainer, TxnDataContainer);
		}
		//reversalTxnData.GetDataLong(TAG_TXN_INFO, txnInfo);
		//parentTxnData.SetDataLong(TAG_TXN_INFO, txnInfo);

		// Update journal for parent transaction.
		//journal->Update(parentTxnData, journal::JOURNAL_DEFAULT); //--HSHM--241218--

		ERROR_RETURN(result);
	}
//--HSHM--190418--



	return SUCCESS;
}

int Acquirer::ProcessReversal_RetrieveMPGS(GenericDataContainer& /*[in,out]*/TxnDataContainer,bool aUpdateCurrentTXN)
{
	int result = -1;
	transaction::GenericDataContainer reversalTxnData(common::MPGS_RETRIEVE);

	DBGF_TRACE("In ProcessReversal_RetrieveMPGS");

	bool reversalAvailable = false;
	if((result = FetchReversal(reversalTxnData, reversalAvailable)) != SUCCESS){
		//ClearReversal();
		ERROR_RETURN(result);
		//return SUCCESS;
	}
	if(!reversalAvailable)
		return SUCCESS;



	// Update parent transaction with reversal content
	//parentTxnData = reversalTxnData;

	long txnInfo = 0L;
	if((result = ExecuteRetrieveMPGS(TxnDataContainer)) == SUCCESS)
	{
		if(aUpdateCurrentTXN)
		{
		// Update current transaction with failure results
		UpdateCurrentTransaction(TxnDataContainer, reversalTxnData);
		}
		return SUCCESS;

	}
	else
	{
		ERROR_RETURN(result);

	}

}
void Acquirer::UpdateCurrentTransaction(transaction::GenericDataContainer& /*[in,out]*/TxnData, transaction::GenericDataContainer& /*[in,out]*/childTxnData)
{
    int value = 0;
    if(childTxnData.GetDataInt(TAG_TXN_TRN_STATUS, value) == transaction::TAG_FOUND)
        TxnData.SetDataInt(TAG_TXN_TRN_STATUS, value);

    value = 0;
    if(childTxnData.GetDataInt(TAG_TXN_HOST_DECISION, value) == transaction::TAG_FOUND)
        TxnData.SetDataInt(TAG_TXN_HOST_DECISION, value);

    value = 0;
    if(childTxnData.GetDataInt(TAG_TXN_TRN_STATE, value) == transaction::TAG_FOUND)
        TxnData.SetDataInt(TAG_TXN_TRN_STATE, value);

    std::string data;

    data.clear();
    if(childTxnData.GetDataString(TAG_TXN_HOST_RESPONSE_CODE, data) == transaction::TAG_FOUND)
        TxnData.SetDataString(TAG_TXN_HOST_RESPONSE_CODE, data);

    data.clear();
    if(childTxnData.GetDataString(TAG_TXN_HOST_RESPONSE_DISPLAY_TEXT, data) == transaction::TAG_FOUND)
        TxnData.SetDataString(TAG_TXN_HOST_RESPONSE_DISPLAY_TEXT, data);

    data.clear();
    if(childTxnData.GetDataString(TAG_TXN_HOST_RESPONSE_RECEIPT_TEXT, data) == transaction::TAG_FOUND)
        TxnData.SetDataString(TAG_TXN_HOST_RESPONSE_RECEIPT_TEXT, data);
}

int Acquirer::FetchReversal(transaction::GenericDataContainer& /*[in,out]*/ReversalTxnData, bool &reversalAvailable)
{
	//generic::AlertMessageViewController::displayNotification("Clear Reversal", "FETCH");
    int result = -1, totalCount = 0;

    reversalAvailable = false;

    result = journal->Query(TXN_INFO_REVERSAL | TXN_INFO_REPEAT_REVERSAL, ReversalTxnData, totalCount);
    if(result != SUCCESS)
    {
    	//generic::AlertMessageViewController::displayNotification("Clear Reversal", "FETCH FAILED");
        // Check for close tab also before returning from here...!
        ReversalTxnData.SetDataInt(TAG_TXN_JOURNAL_TYPE, journal::Open_Tab);
        result = journal->Query(TXN_INFO_REVERSAL | TXN_INFO_REPEAT_REVERSAL, ReversalTxnData, totalCount);
        if(result != SUCCESS)
        {
        	//generic::AlertMessageViewController::displayNotification("Clear Reversal", "QUERY FAILED");
            if((result == JOURNAL_NO_MATCHING_RECORD_FOUND) || (result == VFI_JOURNAL_BATCH_EMPTY_ERROR))
            {
            	//generic::AlertMessageViewController::displayNotification("Clear Reversal", "CLEAR");
                ClearException();
                return SUCCESS;
            }

            ERROR_RETURN(result);
        }
    }
    //generic::AlertMessageViewController::displayNotification("Clear Reversal", "FETCH SUCCESS");
    reversalAvailable = true;
    return SUCCESS;
}

int Acquirer::ExecuteReversal(transaction::GenericDataContainer& /*[in,out]*/ReversalTxnData)
{
    DL_UINT16 ReqMsgSize = 0, HeaderSize = 0;
    int RespMsgSize = 0;
    DL_UINT8 RequestMessage[1024] ={0};
    DL_UINT8 ResponseMessage[1024] ={0};
    std::string Header;
    int result = -1;
    CIBBitmapDef* BmpDef = NULL;
    long Stan = 0;

    DBGF_TRACE("Reversal available");

    ptrAcqMsgData->setTransactionDataContainer(&ReversalTxnData);

    ptrAcqMsgData->setJournalReference(journal);

    ReversalTxnData.SetDataInt(TAG_TXN_TRN_STATE,common::HOST_COMM_IN_PROGRESS);

    ptrAcqMsgData->Initialize();
    memset(RequestMessage,0,sizeof(RequestMessage));
    memset(ResponseMessage,0,sizeof(ResponseMessage));

    long txnInfo = 0L;
    ReversalTxnData.GetDataLong(TAG_TXN_INFO, txnInfo);

    // Update parent transaction details
    struct tm dateAndTime = {0};
    ReversalTxnData.GetDateTime(TAG_ACQ_TX_DATE_TIME, dateAndTime);
    ReversalTxnData.SetDateTime(TAG_ACQ_PARENT_TX_DATE_TIME, dateAndTime);

    int msgId = 0;
    ReversalTxnData.GetDataInt(TAG_ACQ_M_MSG_ID, msgId);
    ReversalTxnData.SetDataInt(TAG_ACQ_M_PARENT_MSG_ID, msgId);

    long stan = 0L;
    ReversalTxnData.GetDataLong(TAG_ACQ_M_STAN, stan);
    ReversalTxnData.SetDataLong(TAG_ACQ_M_PARENT_STAN, stan);

    std::string aiic = "";
    ReversalTxnData.GetDataString(TAG_ACQ_M_AIIC, aiic);
    ReversalTxnData.SetDataString(TAG_ACQ_M_PARENT_AIIC, aiic);

    int txnType = common::UNDEFINED;
    ReversalTxnData.GetDataInt(TAG_TXN_TRN_TYPE, txnType);
    ReversalTxnData.SetDataInt(TAG_TXN_PARENT_TXN_TYPE, txnType);

    CIBMessageID mid;
    if(txnType == common::INSTALLMENT)
    	mid = CIBMSGID_0400_INSTALLMENT;
    else
    	mid = CIBMSGID_0400;
    if ((result = BuildMessage(mid/*CIBMSGID_0400*/, RequestMessage, ReqMsgSize, ReversalTxnData)) != SUCCESS){
    	ClearReversal();
        //ERROR_RETURN(result);
    	return SUCCESS;
    }
    if(ReqMsgSize <= 0){
    	ClearReversal();
        //ERROR_RETURN(MSG_PACK_ERROR);
    	return SUCCESS;
    }

    // Make sure for repeat reversal
    txnInfo &= ~TXN_INFO_REVERSAL;
    txnInfo |= TXN_INFO_REPEAT_REVERSAL;
    ReversalTxnData.SetDataLong(TAG_TXN_INFO, txnInfo);
    journal->Update(ReversalTxnData,journal::JOURNAL_DEFAULT);

    //generic::AlertMessageViewController::displayStatus("Reversal", "Reversing Last Transaction");

    generic::StatusVC::displayWaitingStatus("Reversal",tr(UI_STR_PLEASE_WAIT),"Reversing Last Transaction");

    if((result = Host->PostMessage((char *)RequestMessage,ReqMsgSize, (char*) ResponseMessage,RespMsgSize, HostRspTimeout)) != SUCCESS)
    {
        ProcessProtocolException(ReversalTxnData, result);
        ERROR_RETURN(result);
    }

    // delete Reversal
    map<std::string,std::string> searchContext;
	std::string txnID = "";
	ReversalTxnData.GetDataString(TAG_TXN_ID, txnID);
	searchContext[TAG_TXN_ID]=txnID;
	if(SUCCESS!=(result= journal->DeleteTxn(searchContext,ReversalTxnData)))
		ERROR_RETURN(result);

    return SUCCESS;
    if ((result = ParseResponse(CIBMSGID_0400, ResponseMessage, RespMsgSize)) != SUCCESS)
        ERROR_RETURN(result);

    if((result = AnalyseReversalResponse(ReversalTxnData)) != SUCCESS)
        ERROR_RETURN(result);

	//UpdateRKILogonState();

    DBGF_TRACE("In ExecuteReversal: Success!!!");
    return SUCCESS;
}
int Acquirer::ExecuteReversalMPGS(transaction::GenericDataContainer& /*[in,out]*/ReversalTxnData)
{
	DL_UINT16 ReqMsgSize = 0, HeaderSize = 0;
    int RespMsgSize = 0;
	std::string RequestMessage;
	std::string ResponseMessage;

    std::string Header;
    int result = -1;
	CIBJSONBitmapDef* BmpDef = NULL;

	long Stan = 0;

    DBGF_TRACE("Reversal available");

    ptrAcqMsgData->setTransactionDataContainer(&ReversalTxnData);

    ptrAcqMsgData->setJournalReference(journal);

    ReversalTxnData.SetDataInt(TAG_TXN_TRN_STATE,common::HOST_COMM_IN_PROGRESS);

    ptrAcqMsgData->Initialize();
    RequestMessage.clear();
    ResponseMessage.clear();
	long txnInfo = 0L;
    ReversalTxnData.GetDataLong(TAG_TXN_INFO, txnInfo);

    // Update parent transaction details
    struct tm dateAndTime = {0};
    ReversalTxnData.GetDateTime(TAG_ACQ_TX_DATE_TIME, dateAndTime);
    ReversalTxnData.SetDateTime(TAG_ACQ_PARENT_TX_DATE_TIME, dateAndTime);

    int msgId = 0;
    ReversalTxnData.GetDataInt(TAG_ACQ_M_MSG_ID, msgId);
    ReversalTxnData.SetDataInt(TAG_ACQ_M_PARENT_MSG_ID, msgId);

    long stan = 0L;
    ReversalTxnData.GetDataLong(TAG_ACQ_M_STAN, stan);
    ReversalTxnData.SetDataLong(TAG_ACQ_M_PARENT_STAN, stan);

    std::string aiic = "";
    ReversalTxnData.GetDataString(TAG_ACQ_M_AIIC, aiic);
    ReversalTxnData.SetDataString(TAG_ACQ_M_PARENT_AIIC, aiic);

    int txnType = common::UNDEFINED;
    ReversalTxnData.GetDataInt(TAG_TXN_TRN_TYPE, txnType);
    ReversalTxnData.SetDataInt(TAG_TXN_PARENT_TXN_TYPE, txnType);

	CIBJSONMessageID MsgID = CIBJSONMSGID_MPGS_VOID;
	InitCurl();
	if (NULL >= mptrCurlHnd) {
		DBGF_TRACE("before  curl_easy_perform NULL>=mptrCurlHnd");
		ERROR_RETURN(CURLE_FAILED_INIT);
	}
    if ((result = BuildMPGSMessage(MsgID, RequestMessage, ReqMsgSize, ReversalTxnData)) != SUCCESS){
    	ClearReversal();
        //ERROR_RETURN(result);
    	return SUCCESS;
    }
    if(ReqMsgSize <= 0){
    	ClearReversal();
        //ERROR_RETURN(MSG_PACK_ERROR);
    	return SUCCESS;
    }

	DBGF_TRACE("MPGS Reversal MSG - MessageSize %d  Message : %s", ReqMsgSize,
			RequestMessage.c_str());

	DBGF_TRACE("MSG size %d", ReqMsgSize);

    // Make sure for repeat reversal
    txnInfo &= ~TXN_INFO_REVERSAL;
    txnInfo |= TXN_INFO_REPEAT_REVERSAL;
    ReversalTxnData.SetDataLong(TAG_TXN_INFO, txnInfo);
    journal->Update(ReversalTxnData,journal::JOURNAL_DEFAULT);

    //generic::AlertMessageViewController::displayStatus("Reversal", "Reversing Last Transaction");

    generic::StatusVC::displayWaitingStatus("Reversal",tr(UI_STR_PLEASE_WAIT),"Reversing Last Transaction");
	if (NULL >= mptrCurlHnd) {
		CleanCurl();
		DBGF_TRACE("before  curl_easy_perform NULL>=mptrCurlHnd");
		ERROR_RETURN(CURLE_FAILED_INIT);
	}
	string M_ID = "";
	if (false == GetMerchantID(M_ID)) {
		DBGF_TRACE("Get M_ID failed");
		ERROR_RETURN(MERCHANT_CONFIG_ERROR);
	}
	std::string MerID="merchant."+M_ID;
	std::string Host_PWD="";

	AppComponents::getInstance()->getConfig()->get(CONFIG_HOST_MERCHANT_CONFIG_HOST_PASSWORD,Host_PWD);
	DBGF_TRACE("Host_PWDval: %s", Host_PWD.c_str());

	struct curl_slist *list = NULL;
	list = curl_slist_append(list, "Content-Type: application/json");
	list = curl_slist_append(list, "connection: keep-alive");
	curl_easy_setopt(mptrCurlHnd, CURLOPT_HTTPHEADER, list);
	mCurl_Resp_data_buff.clear();
	curl_easy_setopt(mptrCurlHnd, CURLOPT_HTTPAUTH, (long)CURLAUTH_BASIC);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_USERNAME, MerID.c_str());
	curl_easy_setopt(mptrCurlHnd,  CURLOPT_PASSWORD, Host_PWD.c_str());
	curl_easy_setopt(mptrCurlHnd, CURLOPT_CUSTOMREQUEST, "PUT");
	curl_easy_setopt(mptrCurlHnd, CURLOPT_POSTFIELDS, RequestMessage.c_str());
	curl_easy_setopt(mptrCurlHnd, CURLOPT_POSTFIELDSIZE_LARGE,
			(curl_off_t) RequestMessage.length());
	CURLcode ret = curl_easy_perform(mptrCurlHnd);
	DBGF_TRACE("curl_easy_perform retval:%d", ret);
	curl_slist_free_all(list); /* free the list again */

	//statusMsg.executeAsMessage();
//    	generic::StatusVC::displayWaitingStatus(tr(UI_STR_PLEASE_WAIT),
//    			tr(UI_STR_PLEASE_WAIT), tr(UI_STR_PROCESSING_MESSAGE));

	if (CURLE_OK != ret) {
		ProcessProtocolException(ReversalTxnData, ret);
		CleanCurl();
		ERROR_RETURN(ret);
	}

	// delete Reversal
	ClearReversal();


/*	DBGF_TRACE("MPGS ParseResponse");
	std::map < string, std::string > lResData;

	if ((result = ParseMPGSResponse(MsgID, mCurl_Resp_data_buff,
			ReversalTxnData, lResData)) != SUCCESS) {
		CleanCurl();
		ERROR_RETURN(result);
	}

	//--EMAD--250822-- Add analyse so we can extract the data from the map
	if ((result = AnalyseMPGSResponse(ReversalTxnData,lResData)) != SUCCESS) {
		DBGF_TRACE("MPGS AnalysePaymentResponse failed ");

		ERROR_RETURN(result);
	}*/

    DBGF_TRACE("In ExecuteReversalMPGS: Success!!!");
    return SUCCESS;
}
int Acquirer::ExecuteRetrieveMPGS(transaction::GenericDataContainer& /*[in,out]*/ReversalTxnData)
{
	DL_UINT16 ReqMsgSize = 0, HeaderSize = 0;
    int RespMsgSize = 0;
	std::string RequestMessage;
	std::string ResponseMessage;

    std::string Header;
    int result = -1;
	CIBJSONBitmapDef* BmpDef = NULL;

	long Stan = 0;

    ptrAcqMsgData->setTransactionDataContainer(&ReversalTxnData);

    ptrAcqMsgData->setJournalReference(journal);

    ReversalTxnData.SetDataInt(TAG_TXN_TRN_STATE,common::HOST_COMM_IN_PROGRESS);

    ptrAcqMsgData->Initialize();
    RequestMessage.clear();
    ResponseMessage.clear();
	long txnInfo = 0L;
    ReversalTxnData.GetDataLong(TAG_TXN_INFO, txnInfo);


	CIBJSONMessageID MsgID = CIBJSONMSGID_MPGS_RETRIEVE;
	InitCurl();
	if (NULL >= mptrCurlHnd) {
		DBGF_TRACE("before  curl_easy_perform NULL>=mptrCurlHnd");
		ERROR_RETURN(CURLE_FAILED_INIT);
	}
    if ((result = BuildMPGSMessage(MsgID, RequestMessage, ReqMsgSize, ReversalTxnData)) != SUCCESS){

		ERROR_RETURN(result);
    }
	DBGF_TRACE("MPGS Retrieve MSG - MessageSize %d  Message : %s", ReqMsgSize,
			RequestMessage.c_str());

	DBGF_TRACE("MSG size %d", ReqMsgSize);

    //generic::AlertMessageViewController::displayStatus("Reversal", "Reversing Last Transaction");

	if (NULL >= mptrCurlHnd) {
		CleanCurl();
		DBGF_TRACE("before  curl_easy_perform NULL>=mptrCurlHnd");
		ERROR_RETURN(CURLE_FAILED_INIT);
	}
	string M_ID = "";
	if (false == GetMerchantID(M_ID)) {
		DBGF_TRACE("Get M_ID failed");
		ERROR_RETURN(MERCHANT_CONFIG_ERROR);
	}
		std::string MerID="merchant."+M_ID;
		std::string Host_PWD="";

		AppComponents::getInstance()->getConfig()->get(CONFIG_HOST_MERCHANT_CONFIG_HOST_PASSWORD,Host_PWD);
		DBGF_TRACE("Host_PWDval: %s", Host_PWD.c_str());

    	struct curl_slist *list = NULL;
    	list = curl_slist_append(list, "Content-Type: application/json");
    	list = curl_slist_append(list, "connection: keep-alive");
    	curl_easy_setopt(mptrCurlHnd, CURLOPT_HTTPHEADER, list);
    	mCurl_Resp_data_buff.clear();
        curl_easy_setopt(mptrCurlHnd, CURLOPT_HTTPAUTH, (long)CURLAUTH_BASIC);
    	curl_easy_setopt(mptrCurlHnd, CURLOPT_USERNAME, MerID.c_str());
    	curl_easy_setopt(mptrCurlHnd,  CURLOPT_PASSWORD, Host_PWD.c_str());
       	curl_easy_setopt(mptrCurlHnd, CURLOPT_CUSTOMREQUEST, "GET");
    	curl_easy_setopt(mptrCurlHnd, CURLOPT_POSTFIELDS, RequestMessage.c_str());
    	curl_easy_setopt(mptrCurlHnd, CURLOPT_POSTFIELDSIZE_LARGE,
    			(curl_off_t) RequestMessage.length());
    	CURLcode ret = curl_easy_perform(mptrCurlHnd);
    	DBGF_TRACE("curl_easy_perform retval:%d", ret);
    	curl_slist_free_all(list); /* free the list again */

    	//statusMsg.executeAsMessage();
//    	generic::StatusVC::displayWaitingStatus(tr(UI_STR_PLEASE_WAIT),
//    			tr(UI_STR_PLEASE_WAIT), tr(UI_STR_PROCESSING_MESSAGE));

    	if (CURLE_OK != ret) {
    		ProcessProtocolException(ReversalTxnData, ret);
    		CleanCurl();
    		ERROR_RETURN(ret);
    	}

    	DBGF_TRACE("MPGS ParseResponse");
    	std::map < string, std::string > lResData;

    	if ((result = ParseMPGSResponse(MsgID, mCurl_Resp_data_buff,
    			ReversalTxnData, lResData)) != SUCCESS) {
    		CleanCurl();
    		ERROR_RETURN(result);
    	}
    	//CleanCurl();
    	//   DBGF_TRACE("AnalysePaymentResponse");

    	//--EMAD--250822-- Add analyse so we can extract the data from the map
      	if ((result = AnalyseMPGSResponse(ReversalTxnData,lResData)) != SUCCESS) {
      		DBGF_TRACE("MPGS AnalysePaymentResponse failed ");

      		ERROR_RETURN(result);
      	}

	//UpdateRKILogonState();

    DBGF_TRACE("In ExecuteRetrieveMPGS: Success!!!");
    return SUCCESS;
}

int Acquirer::AnalyseReversalResponse(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer)
{
    int result = SUCCESS;
  /*  long txnInfo = 0;
    std::map<int, std::string>::iterator respIter;

    if((result = AnalyseBaseResponse(TxnDataContainer)) != SUCCESS)
        ERROR_RETURN(result);

    if((respIter = RespData.find(FIELD_39_TAG)) == RespData.end())
        ERROR_RETURN(INVALID_RESPONSE_ERROR);

    //int iRespCode = atoi(respIter->second.c_str());
    std::string sRespCode = "";
    sRespCode = respIter->second;

    TxnDataContainer.GetDataLong(TAG_TXN_INFO, txnInfo);

    if(sRespCode == "00"){
//       // case 302: //--HSHM--190418-- i think 302 was not meant for reversal approval
//                    txnInfo &= ~(TXN_INFO_REVERSAL | TXN_INFO_REPEAT_REVERSAL); //--HSHM--130418-- how would we destinguish between the reversed and non-reversed
//                    TxnDataContainer.SetDataLong(TAG_TXN_INFO, txnInfo);

    	TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::APPROVED);
		journal->Update(TxnDataContainer,journal::JOURNAL_DEFAULT);//--HSHM--190418-- it should be deleted
    }else{
    	  txnInfo &= ~TXN_INFO_REVERSAL;
    	                    txnInfo |= TXN_INFO_REPEAT_REVERSAL;
    	                    TxnDataContainer.SetDataLong(TAG_TXN_INFO, txnInfo);
    	                    TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_DECLINED);
    	                    TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::DECLINED);
    	                    result = REVERSAL_DECLINED;
    }


    TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATE,common::HOST_COMM_COMPLETE);
*/
    /*map<std::string,std::string> searchContext;
	std::string txnID = "";
	TxnDataContainer.GetDataString(TAG_TXN_ID, txnID);
	searchContext[TAG_TXN_ID]=txnID;
	if(SUCCESS!=(result= journal->DeleteTxn(searchContext,TxnDataContainer)))
		ERROR_RETURN(result);*/

    return SUCCESS;
}


void Acquirer::InitalizeCIBResponseCodeTable()
{
    ResponseCode CIBResponseCodeTable;


    CIBResponseCodeTable.SetResponseCode("00", "00", tr(UI_STR_APPROVED_RESP), tr(UI_STR_APPROVED_RESP));
    CIBRespCodeTable["00"] = CIBResponseCodeTable;


    CIBResponseCodeTable.SetResponseCode("01", "01", tr(UI_STR_REFER_TO_CARD_ISSUER), tr(UI_STR_REFER_TO_CARD_ISSUER));
    CIBRespCodeTable["01"] = CIBResponseCodeTable;

    CIBResponseCodeTable.SetResponseCode("02", "02", tr(UI_STR_REFER_TO_CARD_ISSUER_SPL), tr(UI_STR_REFER_TO_CARD_ISSUER_SPL));
    CIBRespCodeTable["02"] = CIBResponseCodeTable;

    CIBResponseCodeTable.SetResponseCode("03", "03", tr(UI_STR_INVALID_MERCHANT), tr(UI_STR_INVALID_MERCHANT));
    CIBRespCodeTable["03"] = CIBResponseCodeTable;


    CIBResponseCodeTable.SetResponseCode("04", "04", tr(UI_STR_DO_NOT_HONOR), tr(UI_STR_DO_NOT_HONOR));
    CIBRespCodeTable["04"] = CIBResponseCodeTable;

    CIBResponseCodeTable.SetResponseCode("05", "05", tr(UI_STR_UNABLE_TO_PROCESS), tr(UI_STR_UNABLE_TO_PROCESS));
    CIBRespCodeTable["05"] = CIBResponseCodeTable;


    CIBResponseCodeTable.SetResponseCode("06", "06", tr(UI_STR_INVALID_TRANSACTION_TERM), tr(UI_STR_INVALID_TRANSACTION_TERM));
    CIBRespCodeTable["06"] = CIBResponseCodeTable;



    CIBResponseCodeTable.SetResponseCode("12", "12", tr(UI_STR_INVALID_TRANSACTION), tr(UI_STR_INVALID_TRANSACTION));
    CIBRespCodeTable["12"] = CIBResponseCodeTable;

    CIBResponseCodeTable.SetResponseCode("13", "13", tr(UI_STR_INVALID_AMOUNT), tr(UI_STR_INVALID_AMOUNT));
    CIBRespCodeTable["13"] = CIBResponseCodeTable;

    CIBResponseCodeTable.SetResponseCode("14", "14", tr(UI_STR_INVALID_CARD_NUMBER), tr(UI_STR_INVALID_CARD_NUMBER));
    CIBRespCodeTable["14"] = CIBResponseCodeTable;

    CIBResponseCodeTable.SetResponseCode("81", "81", tr(UI_STR_INVALID_PIN_BLOCK), tr(UI_STR_INVALID_PIN_BLOCK));
    CIBRespCodeTable["81"] = CIBResponseCodeTable;

}

int Acquirer::ProcessAdvices(
		transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer) {
	int result = -1;
	std::string TerminalBusinessDay;
	std::string HostBusinessDay;
	bool isTrickleFeed = false;
	int totalAdvice = 0;

	DBGF_TRACE("In ProcessAdvices");

	if ((result = ProcessReversal(TxnDataContainer)) != SUCCESS)
		ERROR_RETURN(result);

	//After the reversal Upload Need to check if Host has sent a change in business day. If yes, Need to stop the advice upload
	TerminalBusinessDay = m_configParams.terminalBusinessDate;

	HostBusinessDay = m_configParams.hostBusinessDate;

	if (TerminalBusinessDay != HostBusinessDay)
		return SUCCESS;

	TxnDataContainer.GetDataBool(TAG_ACQ_TRICKLE_FEED, isTrickleFeed);

	if (!GetAdviceCount(totalAdvice))
		ERROR_RETURN(SETTELMENT_ERROR);

	DBGF_TRACE("In ProcessAdvices isTrickleFeed:%d totalAdvice:%d",
			isTrickleFeed, totalAdvice);
	int total = totalAdvice;
	journal::Position pos = First_Record;
	//bool maintainTotal =false;
	while (totalAdvice--) {
		transaction::GenericDataContainer adviceTxnData;

		bool adviceAvailable = false;
		//if(!maintainTotal){
			if ((result = FetchAdvice(adviceTxnData, adviceAvailable)) != SUCCESS)
				ERROR_RETURN(result);
		//}else{
		//	if ((result = FetchAdvice(adviceTxnData, adviceAvailable,total, pos)) != SUCCESS)
			//				ERROR_RETURN(result);
		//}
			if(pos == First_Record)
				pos = Next_Record;


		if (!adviceAvailable)
			return SUCCESS;

	//	total++;


		int txnType = common::UNDEFINED, parentTxnType = common::UNDEFINED;
		adviceTxnData.GetDataInt(TAG_TXN_TRN_TYPE,txnType);
	//	if(txnType == common::REFUND || txnType == common::REFUND){
			long txnInfo= 0;
			adviceTxnData.GetDataLong(TAG_TXN_INFO, txnInfo);
			if( ( (txnInfo & TXN_INFO_VOIDED) && (txnInfo & TXN_INFO_COMPLETED_OFFLINE) ) || txnType == common::VOID){
				 txnInfo &= ~TXN_INFO_ADVICE ;
				 txnInfo &= ~TXN_INFO_REPEAT_ADVICE ;

				adviceTxnData.SetDataLong(TAG_TXN_INFO, txnInfo);
			//	maintainTotal = true;
				continue;
			}
		//}
		if ((result = ExecuteAdvice(adviceTxnData)) != SUCCESS) {
			// Update current transaction with failure results
			UpdateCurrentTransaction(TxnDataContainer, adviceTxnData);
			ERROR_RETURN(result);
		}

		HostBusinessDay = m_configParams.hostBusinessDate;

		//If there is a business day change after an advice upload, stop further advice uploads.
		if (TerminalBusinessDay != HostBusinessDay)
			return SUCCESS;
	}
	return SUCCESS;
}


int Acquirer::FetchAdvice(
		transaction::GenericDataContainer& /*[in,out]*/AdviceTxnData,
		bool &adviceAvailable) {
	int result = -1, totalCount = 0;
	long txnInfo= 0;

	txnInfo = TXN_INFO_ADVICE | TXN_INFO_REPEAT_ADVICE;
	//txnInfo &= ~TXN_INFO_VOIDED;


	adviceAvailable = false;

	result = journal->Query(txnInfo/*TXN_INFO_ADVICE | TXN_INFO_REPEAT_ADVICE*/,
			AdviceTxnData, totalCount);
	if (result != SUCCESS) {
		if ((result == JOURNAL_NO_MATCHING_RECORD_FOUND)/* || (result == BENDIGO_JOURNAL_BATCH_EMPTY_ERROR)*/) {
			ClearException();
			return SUCCESS;
		}

		ERROR_RETURN(result);
	}

	adviceAvailable = true;
	return SUCCESS;
}
int Acquirer::GetAdviceCount(int &nTotalCount) {
	journal::IJournal* journal = AppComponents::getInstance()->getJournal();

	transaction::GenericDataContainer txnDummy;
	nTotalCount = 0;

	if (journal->GetTxnCount(TXN_INFO_ADVICE | TXN_INFO_REPEAT_ADVICE,
			nTotalCount, txnDummy) != SUCCESS)
		return false;

	return true;
}


int Acquirer::FetchAdvice(
		transaction::GenericDataContainer& /*[in,out]*/AdviceTxnData,
		bool &adviceAvailable, int totalCount, journal::Position pos) {
	int result = -1;


	adviceAvailable = false;

	result = journal->Query(TXN_INFO_ADVICE | TXN_INFO_REPEAT_ADVICE,
			AdviceTxnData, totalCount,pos);
	if (result != SUCCESS) {
		if ((result == JOURNAL_NO_MATCHING_RECORD_FOUND)/* || (result == BENDIGO_JOURNAL_BATCH_EMPTY_ERROR)*/) {
			ClearException();
			return SUCCESS;
		}

		ERROR_RETURN(result);
	}

	adviceAvailable = true;
	return SUCCESS;
}

int Acquirer::ExecuteAdvice(transaction::GenericDataContainer& /*[in,out]*/AdviceTxnData)
{
	int result = -1;
	DL_UINT16 ReqMsgSize = 0, HeaderSize = 0;
	int RespMsgSize = 0;
	DL_UINT8 RequestMessage[1024] ={0};
	DL_UINT8 ResponseMessage[1024] ={0};
	std::string Header;
	CIBBitmapDef* BmpDef = NULL;
	long Stan = 0;

	DBGF_TRACE("Advice available");
	AdviceTxnData.GetDataLong(TAG_ACQ_M_STAN, Stan);
	AdviceTxnData.SetDataLong(TAG_ACQ_M_INVOICE_NUM, Stan);
	Stan =0;

	//--HSHM--130518 should get the stan and increment it
	if((result = GetStan(Stan)) != SUCCESS)
		ERROR_RETURN(result);




	//Increment STAN for next transaction
	if((result = IncrementStan()) != SUCCESS)
		ERROR_RETURN(result);

	AdviceTxnData.SetDataLong(TAG_ACQ_M_STAN, Stan);
	//---------------------------------------------------
	ptrAcqMsgData->setTransactionDataContainer(&AdviceTxnData);

	ptrAcqMsgData->setJournalReference(journal);

	AdviceTxnData.SetDataInt(TAG_TXN_TRN_STATE,common::HOST_COMM_IN_PROGRESS);


	ptrAcqMsgData->Initialize();
	memset(RequestMessage,0,sizeof(RequestMessage));
	memset(ResponseMessage,0,sizeof(ResponseMessage));

	long txnInfo = 0L;
	AdviceTxnData.GetDataLong(TAG_TXN_INFO, txnInfo);

	CIBMessageID msgID = CIBMSGID_0220;
	if ((result = BuildMessage(msgID, RequestMessage, ReqMsgSize, AdviceTxnData)) != SUCCESS)
		ERROR_RETURN(result);

	if(ReqMsgSize <= 0)
		ERROR_RETURN(MSG_PACK_ERROR);

    // Make sure for repeat advice
//    txnInfo &= ~TXN_INFO_ADVICE;
//    txnInfo |= TXN_INFO_REPEAT_ADVICE;
//    AdviceTxnData.SetDataLong(TAG_TXN_INFO, txnInfo);
//    journal->Update(AdviceTxnData, journal::JOURNAL_DEFAULT);

	if((result = Host->PostMessage((char *)RequestMessage,ReqMsgSize, (char*) ResponseMessage, RespMsgSize, HostRspTimeout)) != SUCCESS)
	{
		ProcessProtocolException(AdviceTxnData, result);
		ERROR_RETURN(result);
	}

	if ((result = ParseResponse(msgID, ResponseMessage, RespMsgSize)) != SUCCESS)
		ERROR_RETURN(result);

	if((result = AnalyseAdviceResponse(AdviceTxnData)) != SUCCESS)
		ERROR_RETURN(result);


	DBGF_TRACE("In ExecuteAdvice: Success!!!");

   return SUCCESS;
}
int Acquirer::AnalyseAdviceResponse(
		transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer) {
	int result = SUCCESS;
	long txnInfo = 0;
	std::map<int, std::string>::iterator respIter;

	if ((result = AnalyseBaseResponse(TxnDataContainer)) != SUCCESS)
		ERROR_RETURN(result);

	if ((respIter = RespData.find(FIELD_39_TAG)) == RespData.end())
		ERROR_RETURN(INVALID_RESPONSE_ERROR);

	//int iRespCode = atoi(respIter->second.c_str());
	std::string sRespCode ="";
	sRespCode = respIter->second;
	TxnDataContainer.GetDataLong(TAG_TXN_INFO, txnInfo);

	if(sRespCode == "00"){
		txnInfo &= ~(TXN_INFO_ADVICE | TXN_INFO_REPEAT_ADVICE);
		txnInfo |= (TXN_INFO_HOST_APPROVED);//consider online but we still need to know it was originally made offline for reprint and reports totals
		TxnDataContainer.SetDataLong(TAG_TXN_INFO, txnInfo);
		TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS, common::APPROVED);
		TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATE, common::HOST_COMM_COMPLETE);
		journal->Update(TxnDataContainer, journal::JOURNAL_DEFAULT);
	}else{
		txnInfo &= ~TXN_INFO_ADVICE;
		txnInfo |= TXN_INFO_REPEAT_ADVICE;
		TxnDataContainer.SetDataLong(TAG_TXN_INFO, txnInfo);
		TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_DECLINED);
		TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS, common::DECLINED);

		std::string responseMessage ="";
		responseMessage = trResponse(sRespCode.c_str());


		TxnDataContainer.SetDataString(TAG_TXN_HOST_RESPONSE_DISPLAY_TEXT, responseMessage);
		TxnDataContainer.SetDataString(TAG_TXN_HOST_RESPONSE_RECEIPT_TEXT, responseMessage);
		TxnDataContainer.SetDataString(TAG_TXN_ISO_RESPONSE_CODE, sRespCode);
		TxnDataContainer.SetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT, sRespCode + " " + responseMessage);
		result = ADVICE_DECLINED;
	}


//	UpdateConfigState();
//
//	UpdateRKILogonState();

	int txnStatus = common::UNKNOWN;
	TxnDataContainer.GetDataInt(TAG_TXN_TRN_STATUS, txnStatus);

	//For Successful transaction, Update host business date
//	if(txnStatus != common::DECLINED)
//	{
//		std::string HostBusinessDate, TerminalBusinessDate;
//		HostBusinessDate = m_configParams.hostBusinessDate;
//
//		// Check if Field 60 is present in the Transaction Response. If present update system date, time and Host Business Day
//		if ((respIter = RespData.find(FIELD_60_TAG)) != RespData.end())
//		{
//			if ((result = UpdateTerminalTime(respIter->second)) != SUCCESS)
//					ERROR_RETURN(result);
//
//			GetField60BusinessDate(respIter->second,HostBusinessDate);
//
//			m_configParams.hostBusinessDate = HostBusinessDate;
//	    }
//		// Else if Field 18 is present in the Transaction Response, Host Business Day
//		else if((respIter = RespData.find(FIELD_18_TAG)) != RespData.end())
//		{
//			HostBusinessDate = respIter->second;
//			m_configParams.hostBusinessDate = HostBusinessDate;
//		}
//
//		TerminalBusinessDate = m_configParams.terminalBusinessDate;
//
//		DBGF_TRACE("Terminal Business Day:%s HostBusiness Day:%s",TerminalBusinessDate.c_str(), HostBusinessDate.c_str());
//		if(HostBusinessDate != TerminalBusinessDate)
//		{
//			int batchNumber = 0;
//			batchNumber = m_configParams.batchNumber;
//			batchNumber++;
//            TxnDataContainer.SetDataLong(TAG_ACQ_M_BATCH_NUMBER, batchNumber);
//            TxnDataContainer.SetDataString(TAG_ACQ_HOST_BUSINESS_DAY, HostBusinessDate);
//			DBGF_TRACE("Setting CONFIG_MERCHANT_SETTLEMENT_STATE to common::FORCED_SETTLEMENT");
//			m_configParams.settlementState = common::FORCED_SETTLEMENT;
//		}
//	}



	return result;
}
int Acquirer::ProcessBatchUpload(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer)
{
    int result = -1;
	std::string TerminalBusinessDay;
	std::string HostBusinessDay;
	bool isTrickleFeed = false;
	int TotalApprvoedTxns = 0;

    DBGF_TRACE("In ProcessBatchUpload");


	TotalApprvoedTxns = GetApprovedTransactionCount();

	DBGF_TRACE("In ProcessBatchUpload totalAdvice:%d",TotalApprvoedTxns);
    long txnInfo = 0;
    transaction::GenericDataContainer approvedTxnData;//moved outside the loop
    bool formFirst= true;
 	while(TotalApprvoedTxns--)
    {
         approvedTxnData.Reset();
         txnInfo = 0;
         bool adviceAvailable = false;
         if((result = FetchApprovedTxn(approvedTxnData, adviceAvailable,formFirst)) != SUCCESS)
             ERROR_RETURN(result);

         if(!adviceAvailable)
             return SUCCESS;

         //--HSHM--190418-- need to check if the trx is reversed if yes skip
         approvedTxnData.GetDataLong(TAG_TXN_INFO, txnInfo);
   	     if((txnInfo & TXN_INFO_REVERSAL)||(txnInfo & TXN_INFO_REPEAT_REVERSAL) || (txnInfo & TXN_INFO_VOIDED) /*|| (txnInfo & TXN_INFO_COMPLETED_OFFLINE)*/)
			   continue;

   	     int trxType = common::UNDEFINED;
   	     approvedTxnData.GetDataInt(TAG_TXN_TRN_TYPE, trxType);
   	     if(trxType == common::VOID || trxType == common::PRE_AUTH)
   	    	 continue;

         if((result = ExecuteTxnUpload(approvedTxnData)) != SUCCESS)
         {
             // Update current transaction with failure results
             UpdateCurrentTransaction(TxnDataContainer, approvedTxnData);
             ERROR_RETURN(result);
         }

    }

    return SUCCESS;
}


int Acquirer::GetApprovedTransactionCount()
{
    int totalTxnCount = 0;
    transaction::GenericDataContainer TxnDataContainer;

    if (journal == NULL)
    {
        DBGF_TRACE("jounral is not defined");
        return 0;
    }

    if(journal->GetTxnCount(TXN_INFO_HOST_APPROVED | TXN_INFO_COMPLETED_OFFLINE, totalTxnCount, TxnDataContainer) != SUCCESS) //--HSHM--190418-- should take reversal of approved transactions as well
        return 0;

    return totalTxnCount;
}


int Acquirer::FetchApprovedTxn(transaction::GenericDataContainer& /*[in,out]*/AdviceTxnData, bool &adviceAvailable)
{
    int result = -1, totalCount = 0;

    adviceAvailable = false;

    static journal::Position pos = First_Record;//--HSHM--220418 why???

    if(pos == First_Record)
    {
    	result = journal->Query(TXN_INFO_HOST_APPROVED  | TXN_INFO_COMPLETED_OFFLINE, AdviceTxnData, totalCount,pos);
    	pos = Next_Record;
    }
    else
    {
    	result = journal->Query(TXN_INFO_HOST_APPROVED  | TXN_INFO_COMPLETED_OFFLINE, AdviceTxnData, totalCount,pos);
    }
    if(result != SUCCESS)
    {
        if((result == JOURNAL_NO_MATCHING_RECORD_FOUND)/* || (result == BENDIGO_JOURNAL_BATCH_EMPTY_ERROR)*/)
        {
            ClearException();
            return SUCCESS;
        }

        ERROR_RETURN(result);
    }


    adviceAvailable = true;
    return SUCCESS;
}

int Acquirer::ExecuteTxnUpload(transaction::GenericDataContainer& /*[in,out]*/AdviceTxnData)
{
    int result = -1;
    DL_UINT16 ReqMsgSize = 0, HeaderSize = 0;
    int RespMsgSize = 0;
    DL_UINT8 RequestMessage[1024] ={0};
    DL_UINT8 ResponseMessage[1024] ={0};
    std::string Header;
    CIBBitmapDef* BmpDef = NULL;
    long Stan = 0;

    DBGF_TRACE("Advice available");

    //--HSHM--130518 should get the stan and increment it
	if((result = GetStan(Stan)) != SUCCESS)
		ERROR_RETURN(result);

	//Increment STAN for next transaction
	if((result = IncrementStan()) != SUCCESS)
		ERROR_RETURN(result);

	AdviceTxnData.SetDataLong(TAG_ACQ_M_STAN, Stan);
    //---------------------------------------------------
    ptrAcqMsgData->setTransactionDataContainer(&AdviceTxnData);

    ptrAcqMsgData->setJournalReference(journal);

    AdviceTxnData.SetDataInt(TAG_TXN_TRN_STATE,common::HOST_COMM_IN_PROGRESS);


    ptrAcqMsgData->Initialize();
    memset(RequestMessage,0,sizeof(RequestMessage));
    memset(ResponseMessage,0,sizeof(ResponseMessage));

    long txnInfo = 0L;
    AdviceTxnData.GetDataLong(TAG_TXN_INFO, txnInfo);

    CIBMessageID msgID = CIBMSGID_0320;
    if ((result = BuildMessage(msgID, RequestMessage, ReqMsgSize, AdviceTxnData)) != SUCCESS)
        ERROR_RETURN(result);

    if(ReqMsgSize <= 0)
        ERROR_RETURN(MSG_PACK_ERROR);

    if((result = Host->PostMessage((char *)RequestMessage,ReqMsgSize, (char*) ResponseMessage, RespMsgSize, HostRspTimeout)) != SUCCESS)
    {
        ProcessProtocolException(AdviceTxnData, result);
        ERROR_RETURN(result);
    }

    if ((result = ParseResponse(msgID, ResponseMessage, RespMsgSize)) != SUCCESS)
        ERROR_RETURN(result);

    if((result = AnalyseTxnUploadResponse(AdviceTxnData)) != SUCCESS)
        ERROR_RETURN(result);


    DBGF_TRACE("In ExecuteAdvice: Success!!!");
    return SUCCESS;
}

int Acquirer::AnalyseTxnUploadResponse(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer)
{
    int result = SUCCESS;
    long txnInfo = 0;
    std::map<int, std::string>::iterator respIter;

    if((result = AnalyseBaseResponse(TxnDataContainer)) != SUCCESS)
        ERROR_RETURN(result);

    if((respIter = RespData.find(FIELD_39_TAG)) == RespData.end())
        ERROR_RETURN(INVALID_RESPONSE_ERROR);

    //int iRespCode = atoi(respIter->second.c_str());
    std::string sRespCode = "";
    sRespCode = respIter->second;
    TxnDataContainer.GetDataLong(TAG_TXN_INFO, txnInfo);

    if(sRespCode != "00"){

		std::string responseMessage ="";
		responseMessage = trResponse(sRespCode.c_str());


		TxnDataContainer.SetDataString(TAG_TXN_HOST_RESPONSE_DISPLAY_TEXT, responseMessage);
		TxnDataContainer.SetDataString(TAG_TXN_HOST_RESPONSE_RECEIPT_TEXT, responseMessage);
		TxnDataContainer.SetDataString(TAG_TXN_ISO_RESPONSE_CODE, sRespCode);

		TxnDataContainer.SetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT, sRespCode + " " + responseMessage);

    	return INVALID_RESPONSE_ERROR;
    }

    return SUCCESS;
}

int Acquirer::ReverseLastTxn()
{
	transaction::GenericDataContainer LastTxnData;

	if (journal == NULL)
	{
		DBGF_TRACE("jounral is not defined");
		return 1;
	}

	if(journal->GetLastTxn(LastTxnData) != SUCCESS)
		return 1;

    long txnInfo = 0L;
    LastTxnData.GetDataLong(TAG_TXN_INFO, txnInfo);
    txnInfo |= TXN_INFO_REVERSAL;
    LastTxnData.SetDataLong(TAG_TXN_INFO, txnInfo);

    int result;
	if((result = ExecuteReversal(LastTxnData)) != SUCCESS)
	{
		int update_result;
		if((update_result = journal->Update(LastTxnData, journal::JOURNAL_DEFAULT)) != SUCCESS)
			ERROR_RETURN(update_result);

		ERROR_RETURN(result);
	}

	if((result = journal->Update(LastTxnData, journal::JOURNAL_DEFAULT)) != SUCCESS)//--HSHM--190418-- it should be deleted
		ERROR_RETURN(result);
	//--HSHM--190418-- HSHM--130518--
	LastTxnData.GetDataLong(TAG_TXN_INFO, txnInfo);
	LastTxnData.SetDataLong(TAG_TXN_INFO, txnInfo);

	map<std::string,std::string> searchContext;
	searchContext[TAG_TXN_INFO]=lltostr(txnInfo);
	long Templ=0L;
	LastTxnData.GetDataLong(TAG_ACQ_M_STAN, Templ);

	searchContext[TAG_ACQ_M_STAN]=lltostr(Templ);
	Templ=0L;
	LastTxnData.GetDataLong(TAG_ACQ_M_BATCH_NUMBER, Templ);

	searchContext[TAG_ACQ_M_BATCH_NUMBER]=lltostr(Templ);

	if(SUCCESS!=(result= journal->DeleteTxn(searchContext,LastTxnData)))
		ERROR_RETURN(result);


    return SUCCESS;

}



int Acquirer::GetReversalCount(int &nTotalCount) {
	journal::IJournal* journal = AppComponents::getInstance()->getJournal();

	transaction::GenericDataContainer txnDummy;
	nTotalCount = 0;

	if (journal->GetTxnCount(TXN_INFO_REVERSAL | TXN_INFO_REPEAT_REVERSAL,
			nTotalCount, txnDummy) != SUCCESS)
		return false;

	return true;
}

int Acquirer::ClearReversal()
{
	DBGF_TRACE("In ClearReversal");
	int result = -1;
	int totalReversal = 0;
	if (!GetReversalCount(totalReversal))
		return CLEAR_REVERSAL_ERROR;

	if(totalReversal == 0)
		return CLEAR_REVERSAL_ERROR;

	while (totalReversal--) {
		transaction::GenericDataContainer reversalTxnData;
		bool reversalAvailable = false;
		if ((result = FetchReversal(reversalTxnData, reversalAvailable)) != SUCCESS)
			ERROR_RETURN(result);

		if(!reversalAvailable)
			return CLEAR_REVERSAL_ERROR;

		map<std::string,std::string> searchContext;
		std::string txnID = "";
		reversalTxnData.GetDataString(TAG_TXN_ID, txnID);
		searchContext[TAG_TXN_ID]=txnID;
		if(SUCCESS!=(result= journal->DeleteTxn(searchContext,reversalTxnData)))
			ERROR_RETURN(result);
	}

	return SUCCESS;
}
int Acquirer::FetchTxnToVoid(transaction::GenericDataContainer& /*[in,out]*/AdviceTxnData, long aTxnNumber)
{
    int result = -1, totalCount = 0;
    int txnStatus=0;

    DBGF_TRACE("FetchTxnToVoid: aTxnNumber:%d",aTxnNumber);
    if(aTxnNumber>=this->m_configParams.stan)
    {

        DBGF_TRACE(" aTxnNumber:%d >m_configParams.stan:%d",aTxnNumber,m_configParams.stan);
    	ERROR_RETURN(INVALID_RECEIPT_NUMBER);
    }


    std::map<std::string, std::string> txnReference;
    txnReference[TAG_ACQ_M_BATCH_NUMBER] = utility::lltostr(this->m_configParams.batchNumber);
    txnReference[TAG_ACQ_M_STAN] = utility::lltostr(aTxnNumber);
    txnReference[TAG_TXN_TRN_STATUS]= utility::inttostr(common::APPROVED);


	if((result = journal->GetTxn(txnReference, AdviceTxnData, totalCount))!=SUCCESS)
	{

        DBGF_TRACE(" getTxn failed result:%d ",result);
	 ERROR_RETURN(INVALID_RECEIPT_NUMBER);
	}

	DBGF_TRACE(" getTxn success result:%d totalCount:%d",result,totalCount);

	if(totalCount>1)
	{
		DBGF_TRACE("more than record found!!!");
		ERROR_RETURN(TXN_CANNOT_BE_VOIDED);

	}
	//-- must be approved


	AdviceTxnData.GetDataInt(TAG_TXN_TRN_STATUS,txnStatus);
	if(common::APPROVED!=txnStatus)
	{

		DBGF_TRACE("NBE_TXN_CANNOT_BE_VOIDED");
		ERROR_RETURN(TXN_CANNOT_BE_VOIDED);
	}
	//
	//--check if already voided
	long txnInfo=0;
	AdviceTxnData.GetDataLong(TAG_TXN_INFO, txnInfo);
	if(TXN_INFO_VOIDED&txnInfo)
	{

		DBGF_TRACE("NBE_TXN_ALREADY_VOIDED");
		ERROR_RETURN(TXN_ALREADY_VOIDED);
	}
	//--Can be voided
	if(txnInfo & TXN_INFO_REVERSAL)
	{
		DBGF_TRACE("NBE_TXN_CANNOT_BE_VOIDED");
		ERROR_RETURN(TXN_CANNOT_BE_VOIDED);
	}

    int txnType = common::UNDEFINED;
    AdviceTxnData.GetDataInt(TAG_TXN_TRN_TYPE, txnType);

	if(txnType ==   common::VOID || txnType ==   common::PRE_AUTH /*|| txnType ==   common::COMPLETION*/ /*|| txnType ==   common::REFUND*/)
	{
		DBGF_TRACE("NBE_TXN_CANNOT_BE_VOIDED");
		ERROR_RETURN(TXN_CANNOT_BE_VOIDED);
	}

	DBGF_TRACE("FetchTxnToVoid end: success");
    return SUCCESS;
}
int Acquirer::FetchTxn(transaction::GenericDataContainer& /*[in,out]*/AdviceTxnData, long aTxnNumber)
{
    int result = -1, totalCount = 0;
    int txnStatus=0;

    DBGF_TRACE("FetchTxn: aTxnNumber:%d",aTxnNumber);
    if(aTxnNumber>=this->m_configParams.stan)
    {

        DBGF_TRACE(" aTxnNumber:%d >m_configParams.stan:%d",aTxnNumber,m_configParams.stan);
    	ERROR_RETURN(INVALID_RECEIPT_NUMBER);
    }


    std::map<std::string, std::string> txnReference;
    txnReference[TAG_ACQ_M_BATCH_NUMBER] = utility::lltostr(this->m_configParams.batchNumber);
    txnReference[TAG_ACQ_M_STAN] = utility::lltostr(aTxnNumber);
    txnReference[TAG_TXN_TRN_STATUS]= utility::inttostr(common::APPROVED);

	if((result = journal->GetTxn(txnReference, AdviceTxnData, totalCount,Last_Record))!=SUCCESS)
	{

        DBGF_TRACE(" getTxn failed result:%d ",result);
	 ERROR_RETURN(INVALID_RECEIPT_NUMBER);
	}

	DBGF_TRACE(" getTxn success result:%d totalCount:%d",result,totalCount);


	DBGF_TRACE("FetchTxn end: success");
    return SUCCESS;
}
int Acquirer::FetchIPNTxn(transaction::GenericDataContainer& /*[in,out]*/AdviceTxnData, long aTxnNumber)
{
    int result = -1, totalCount = 0;
    int txnStatus=0;
    std::string MerRrn;
	journal::IJournal* journal = AppComponents::getInstance()->getIPNJournal();


    DBGF_TRACE("FetchIPNTxn: aTxnNumber:%d",aTxnNumber);
	AppComponents::getInstance()->getConfig()->get(config::CONFIG_IPN_MER_RRN, MerRrn);

    if(aTxnNumber>std::stol(MerRrn))
    {

        DBGF_TRACE(" aTxnNumber:%d >MerRrn:%d",aTxnNumber,std::stol(MerRrn));
    	ERROR_RETURN(INVALID_RECEIPT_NUMBER);
    }


    std::map<std::string, std::string> txnReference;
//    txnReference[TAG_ACQ_M_BATCH_NUMBER] = utility::lltostr(this->m_configParams.batchNumber);
    txnReference[TAG_IPN_data_merchant_ref_number] = utility::lltostr(aTxnNumber);
    txnReference[TAG_TXN_TRN_STATUS]= utility::inttostr(common::APPROVED);

	if((result = journal->GetTxn(txnReference, AdviceTxnData, totalCount,Last_Record))!=SUCCESS)
	{

        DBGF_TRACE(" getTxn failed result:%d ",result);
	 ERROR_RETURN(INVALID_RECEIPT_NUMBER);
	}

	DBGF_TRACE(" getTxn success result:%d totalCount:%d",result,totalCount);


	DBGF_TRACE("FetchTxn end: success");
    return SUCCESS;
}

int Acquirer::FetchTxnAmricana(transaction::GenericDataContainer& /*[in,out]*/AdviceTxnData, std::string refNum)
{
    int result = -1, totalCount = 0;
    int txnStatus=0;

    DBGF_TRACE("FetchTxnAmricana: RefNum:%s",refNum.c_str());
    /*if(aTxnNumber>=this->m_configParams.stan)
    {

        DBGF_TRACE(" aTxnNumber:%d >m_configParams.stan:%d",aTxnNumber,m_configParams.stan);
    	ERROR_RETURN(INVALID_RECEIPT_NUMBER);
    }*/


    std::map<std::string, std::string> txnReference;
    txnReference[TAG_ACQ_M_BATCH_NUMBER] = utility::lltostr(this->m_configParams.batchNumber);
    txnReference[TAG_TXN_TRN_STATUS]= utility::inttostr(common::APPROVED);
	txnReference[TAG_TXN_ECR_REF_NUM] = refNum;


	if((result = journal->GetTxn(txnReference, AdviceTxnData, totalCount,Last_Record))!=SUCCESS)
	{

        DBGF_TRACE(" getTxn failed result:%d ",result);
	 ERROR_RETURN(INVALID_RECEIPT_NUMBER);
	}

	DBGF_TRACE(" getTxn success result:%d totalCount:%d",result,totalCount);

	DBGF_TRACE("FetchTxn end: success");
    return SUCCESS;
}
int Acquirer::FetchReport(common::TransactionType type)
{
	DBGF_TRACE("FetchReport ");
    char message[20000];
	vfiipc::JSObject jsonObject;

	transaction::GenericDataContainer tempDataContainer;

	journal::VFIJournal* ljournal = (journal::VFIJournal*)AppComponents::getInstance()->getJournal();

	int isSuccess = -1;
	isSuccess = ljournal->GetFirstTxn(tempDataContainer);
	int nApprovedCount=GetApprovedTransactionCount(); //--EMAD--230122--
	if(isSuccess != SUCCESS||nApprovedCount==0){
		generic::AlertMessageViewController::displayError("Batch", "No Batch Exist");

		DBGF_TRACE("No Batch Exist ");

		NoBatch receipt("NoBatch.html",&tempDataContainer);
		receipt.SetTransactionDataContainer(&tempDataContainer);
		receipt.execute();
		//--EMAD--070722-- we used the indicator above so we can send the message to ECR
		if(isAmricana){
			SerialComm* lSerCom = SerialComm::GetInstance();
				lSerCom->SendMessage("No Batch Exist");
					}
		return  -1;
	}

	generic::StatusVC::displayWaitingStatus("Report",tr(UI_STR_PLEASE_WAIT),tr(UI_STR_PROCESSING_MESSAGE));

	this->FetchAcquirerConfig();

	transaction::GenericDataContainer dataContainer;
	dataContainer.SetDataInt(TAG_TXN_TRN_TYPE, type);
	// Merchant stuff
	dataContainer.SetDataString(TAG_ACQ_M_MID, m_configParams.cardAcceptorId);
	dataContainer.SetDataString(TAG_MER_NAME, m_configParams.merchantName);
	dataContainer.SetDataString(TAG_MER_ADDRESS, m_configParams.merchantAddress);
	dataContainer.SetDataString(TAG_MER_CITY, m_configParams.merchantCity);


	dataContainer.SetDataLong(TAG_ACQ_M_BATCH_NUMBER, m_configParams.batchNumber);
	dataContainer.SetDataString(TAG_ACQ_MPGS_BATCHNO, m_configParams.MPGSBatchNo);
	DBGF_TRACE("FetchReport BatchNum %d: ",m_configParams.batchNumber);

	std::string strTID = AppComponents::getInstance()->getNetworkProfile()->GetTerminalID();
	dataContainer.SetDataString(TAG_ACQ_M_TID, strTID);


	//dataContainer.SetDataString(TAG_MER_NAME, m_configParams.merchantName);
	IConfigProvider* configProvider = AppComponents::getInstance()->getConfig();
	if(!configProvider)
	{
		DBGF_TRACE("Instance of configManager is not available");
		ERROR_RETURN(NULL);
	}
	std::string strConfigParam ="";
	if ((configProvider->get(config::CONFIG_MERCHANT_MERCHANT_ADDRESS, strConfigParam)==true) && (strConfigParam != "NA"))
		{
			dataContainer.SetDataString(TAG_MER_ADDRESS, strConfigParam);
		}
	 std::string City ="",Country="";

	if ((configProvider->get(config::CONFIG_MERCHANT_CITY, City)==true) && (City != "NA"))
		{

			strConfigParam="";
			if ((configProvider->get(config::CONFIG_MERCHANT_COUNTRY_AMEX, strConfigParam)==true) && (strConfigParam != "NA"))
			{
				Country = strConfigParam;
			}

			City = City +" " + Country;
			dataContainer.SetDataString(TAG_MER_CITY, City);
		}
	dataContainer.SetDataString(TAG_TXN_RECEIPT_FOOTER, "THANK YOU FOR USING CIB NETWORK");

	//set transaction start time
	time_t t = time(0);
	struct tm *dateTime = ::localtime(&t);
	dataContainer.SetDateTime(TAG_TXN_DATE_TIME, *dateTime);


	//--EMAD--281221--//--EMAD--070722-- time data for detailed report cashier
	std::string mdate="",mtime="";
	char szTimeBuff[64];
		strftime(szTimeBuff, 64, "%H:%M:%S", dateTime);
		mtime = szTimeBuff;

		strftime(szTimeBuff, 64, "%d/%m/%Y", dateTime);
		mdate = szTimeBuff;

		utility::toUpper(mdate);
	if (isAmricana) {
 		jsonObject("DATE") = mdate;
		jsonObject("TIME") = mtime;
		jsonObject("MID") = m_configParams.cardAcceptorId;
		jsonObject("TID") = strTID;
		jsonObject("BID") = m_configParams.batchNumber;
	}
	int index=0;
///////////////////////////////////////////////////////////////////////
	int result;
	common::Amount amount;
	journal::VFIIssuerTotals lGrandTotals;
	journal::VFIIssuerTotals lGrandDCCTotals;
	journal::VFIIssuerTotals lGeneralGrandTotals;
	std::vector<journal::VFIIssuerTotals> issuerTotals;



	if((result = ljournal->GetTotals(issuerTotals)) !=SUCCESS)
	{
		DBGF_TRACE("result: %d", result);
		return false;
	}

	//Note: long long is collected in long, as there is an issue with DBGF_TRACE

	lGrandTotals.SetIssuerLabel("Grand Totals");
	lGrandDCCTotals.SetIssuerLabel("DCC Grand Totals");
	lGeneralGrandTotals.SetIssuerLabel("General Grand Totals");
	for(std::vector<journal::VFIIssuerTotals>::iterator it = issuerTotals.begin(); it != issuerTotals.end(); it++)
	{
		DBGF_TRACE("Issuer label: %s", it->GetIssuerLabel().c_str());

		DBGF_TRACE("Sale count: %d", it->GetSaleCount());
		lGrandTotals.SetSaleCount(lGrandTotals.GetSaleCount()+it->GetSaleCount());
		lGrandDCCTotals.SetSaleCount(lGrandTotals.GetSaleCount()+it->GetSaleCount());
		lGeneralGrandTotals.SetSaleCount(lGeneralGrandTotals.GetSaleCount()+it->GetSaleCount());

		DBGF_TRACE("Sale DCC count: %d", it->GetSaleDCCCount());
		lGrandTotals.SetSaleDCCCount(lGrandTotals.GetSaleDCCCount()+it->GetSaleDCCCount());
		lGrandDCCTotals.SetSaleDCCCount(lGrandDCCTotals.GetSaleDCCCount()+it->GetSaleDCCCount());
		lGeneralGrandTotals.SetSaleDCCCount(lGeneralGrandTotals.GetSaleDCCCount()+it->GetSaleDCCCount());

		DBGF_TRACE("Offline Sale count: %d", it->GetOfflineCount());
		lGrandTotals.SetOfflineCount(lGrandTotals.GetOfflineCount()+it->GetOfflineCount());
		lGrandDCCTotals.SetOfflineCount(lGrandDCCTotals.GetOfflineCount()+it->GetOfflineCount());
		lGeneralGrandTotals.SetOfflineCount(lGeneralGrandTotals.GetOfflineCount()+it->GetOfflineCount());

		DBGF_TRACE("Offline SaleDCC count: %d", it->GetOfflineDCCCount());
		lGrandTotals.SetOfflineDCCCount(lGrandTotals.GetOfflineDCCCount()+it->GetOfflineDCCCount());
		lGrandDCCTotals.SetOfflineDCCCount(lGrandDCCTotals.GetOfflineDCCCount()+it->GetOfflineDCCCount());
		lGeneralGrandTotals.SetOfflineDCCCount(lGeneralGrandTotals.GetOfflineDCCCount()+it->GetOfflineDCCCount());

		DBGF_TRACE("Installment count: %d", it->GetInstallmentCount());
		lGrandTotals.SetInstallmentCount(lGrandTotals.GetInstallmentCount()+it->GetInstallmentCount());
		lGrandDCCTotals.SetInstallmentCount(lGrandDCCTotals.GetInstallmentCount()+it->GetInstallmentCount());
		lGeneralGrandTotals.SetInstallmentCount(lGeneralGrandTotals.GetInstallmentCount()+it->GetInstallmentCount());

		DBGF_TRACE("Tip count: %d", it->GetTipCount());
		lGrandTotals.SetTipCount(lGrandTotals.GetTipCount()+it->GetTipCount());
		lGrandDCCTotals.SetTipCount(lGrandDCCTotals.GetTipCount()+it->GetTipCount());
		lGeneralGrandTotals.SetTipCount(lGeneralGrandTotals.GetTipCount()+it->GetTipCount());

		DBGF_TRACE("Refund count: %d", it->GetRefundCount());
		lGrandTotals.SetRefundCount(lGrandTotals.GetRefundCount()+it->GetRefundCount());
		lGrandDCCTotals.SetRefundCount(lGrandDCCTotals.GetRefundCount()+it->GetRefundCount());
		lGeneralGrandTotals.SetRefundCount(lGeneralGrandTotals.GetRefundCount()+it->GetRefundCount());

		DBGF_TRACE("RefundDCC count: %d", it->GetRefundDCCCount());
		lGrandTotals.SetRefundDCCCount(lGrandTotals.GetRefundDCCCount()+it->GetRefundDCCCount());
		lGrandDCCTotals.SetRefundDCCCount(lGrandDCCTotals.GetRefundDCCCount()+it->GetRefundDCCCount());
		lGeneralGrandTotals.SetRefundDCCCount(lGeneralGrandTotals.GetRefundDCCCount()+it->GetRefundDCCCount());

		DBGF_TRACE("Cash count: %d", it->GetCashBackCount());
		lGrandTotals.SetCashBackCount(lGrandTotals.GetCashBackCount()+it->GetCashBackCount());
		lGrandDCCTotals.SetCashBackCount(lGrandDCCTotals.GetCashBackCount()+it->GetCashBackCount());
		lGeneralGrandTotals.SetCashBackCount(lGeneralGrandTotals.GetCashBackCount()+it->GetCashBackCount());

		DBGF_TRACE("Surcharge count: %d", it->GetSurchargeCount());
		lGrandTotals.SetSurchargeCount(lGrandTotals.GetSurchargeCount()+it->GetSurchargeCount());
		lGrandDCCTotals.SetSurchargeCount(lGrandDCCTotals.GetSurchargeCount()+it->GetSurchargeCount());
		lGeneralGrandTotals.SetSurchargeCount(lGeneralGrandTotals.GetSurchargeCount()+it->GetSurchargeCount());

		DBGF_TRACE("Void Sale count: %d", it->GetVoidSaleCount());
		lGrandTotals.SetVoidSaleCount(lGrandTotals.GetVoidSaleCount()+it->GetVoidSaleCount());
		lGrandDCCTotals.SetVoidSaleCount(lGrandDCCTotals.GetVoidSaleCount()+it->GetVoidSaleCount());
		lGeneralGrandTotals.SetVoidSaleCount(lGeneralGrandTotals.GetVoidSaleCount()+it->GetVoidSaleCount());

		DBGF_TRACE("Void Sale DCC count: %d", it->GetVoidSaleDCCCount());
		lGrandTotals.SetVoidSaleDCCCount(lGrandTotals.GetVoidSaleDCCCount()+it->GetVoidSaleDCCCount());
		lGrandDCCTotals.SetVoidSaleDCCCount(lGrandDCCTotals.GetVoidSaleDCCCount()+it->GetVoidSaleDCCCount());
		lGeneralGrandTotals.SetVoidSaleDCCCount(lGeneralGrandTotals.GetVoidSaleDCCCount()+it->GetVoidSaleDCCCount());

		DBGF_TRACE("Void Refund count: %d", it->GetVoidRefundCount());
		lGrandTotals.SetVoidRefundCount(lGrandTotals.GetVoidRefundCount()+it->GetVoidRefundCount());
		lGrandDCCTotals.SetVoidRefundCount(lGrandDCCTotals.GetVoidRefundCount()+it->GetVoidRefundCount());
		lGeneralGrandTotals.SetVoidRefundCount(lGeneralGrandTotals.GetVoidRefundCount()+it->GetVoidRefundCount());

		DBGF_TRACE("Void RefundDCC count: %d", it->GetVoidRefundDCCCount());
		lGrandTotals.SetVoidRefundDCCCount(lGrandTotals.GetVoidRefundDCCCount()+it->GetVoidRefundDCCCount());
		lGrandDCCTotals.SetVoidRefundDCCCount(lGrandDCCTotals.GetVoidRefundDCCCount()+it->GetVoidRefundDCCCount());
		lGeneralGrandTotals.SetVoidRefundDCCCount(lGeneralGrandTotals.GetVoidRefundDCCCount()+it->GetVoidRefundDCCCount());

		DBGF_TRACE("Void Offline count: %d", it->GetVoidOfflineCount());
		lGrandTotals.SetVoidOfflineCount(lGrandTotals.GetVoidOfflineCount()+it->GetVoidOfflineCount());
		lGrandDCCTotals.SetVoidOfflineCount(lGrandDCCTotals.GetVoidOfflineCount()+it->GetVoidOfflineCount());
		lGeneralGrandTotals.SetVoidOfflineCount(lGeneralGrandTotals.GetVoidOfflineCount()+it->GetVoidOfflineCount());

		DBGF_TRACE("Void OfflineDCC count: %d", it->GetVoidOfflineDCCCount());
		lGrandTotals.SetVoidOfflineDCCCount(lGrandTotals.GetVoidOfflineDCCCount()+it->GetVoidOfflineDCCCount());
		lGrandDCCTotals.SetVoidOfflineDCCCount(lGrandDCCTotals.GetVoidOfflineDCCCount()+it->GetVoidOfflineDCCCount());
		lGeneralGrandTotals.SetVoidOfflineDCCCount(lGeneralGrandTotals.GetVoidOfflineDCCCount()+it->GetVoidOfflineDCCCount());

		DBGF_TRACE("Void Installment count: %d", it->GetVoidInstallmentCount());
		lGrandTotals.SetVoidInstallmentCount(lGrandTotals.GetVoidInstallmentCount()+it->GetVoidInstallmentCount());
		lGrandDCCTotals.SetVoidInstallmentCount(lGrandDCCTotals.GetVoidInstallmentCount()+it->GetVoidInstallmentCount());
		lGeneralGrandTotals.SetVoidInstallmentCount(lGeneralGrandTotals.GetVoidInstallmentCount()+it->GetVoidInstallmentCount());


		amount = lGrandTotals.GetSaleAmount()+it->GetSaleAmount();
		lGrandTotals.SetSaleAmount(amount);
		amount = lGrandDCCTotals.GetSaleAmount()+it->GetSaleAmount();
		lGrandDCCTotals.SetSaleAmount(amount);
		amount = lGeneralGrandTotals.GetSaleAmount()+it->GetSaleAmount();
		lGeneralGrandTotals.SetSaleAmount(amount);
		DBGF_TRACE("Sale amount: %s", amount.GetValue().c_str());
//////////////////
		amount = lGrandTotals.GetSaleDCCAmount()+it->GetSaleDCCAmount();
		lGrandTotals.SetSaleDCCAmount(amount);
		amount = lGrandDCCTotals.GetSaleDCCAmount()+it->GetSaleDCCAmount();
		lGrandDCCTotals.SetSaleDCCAmount(amount);
		amount = lGeneralGrandTotals.GetSaleDCCAmount()+it->GetSaleDCCAmount();
		lGeneralGrandTotals.SetSaleDCCAmount(amount);
		DBGF_TRACE("Sale DCC amount: %s", amount.GetValue().c_str());
//////////////////
		amount = lGrandTotals.GetOfflineAmount()+it->GetOfflineAmount();
		lGrandTotals.SetOfflineAmount(amount);
		amount = lGrandDCCTotals.GetOfflineAmount()+it->GetOfflineAmount();
		lGrandDCCTotals.SetOfflineAmount(amount);
		amount = lGeneralGrandTotals.GetOfflineAmount()+it->GetOfflineAmount();
		lGeneralGrandTotals.SetOfflineAmount(amount);
		DBGF_TRACE("Offline amount: %s", amount.GetValue().c_str());
/////////////////
		amount = lGrandTotals.GetOfflineDCCAmount()+it->GetOfflineDCCAmount();
		lGrandTotals.SetOfflineDCCAmount(amount);
		amount = lGrandDCCTotals.GetOfflineDCCAmount()+it->GetOfflineDCCAmount();
		lGrandDCCTotals.SetOfflineDCCAmount(amount);
		amount = lGeneralGrandTotals.GetOfflineDCCAmount()+it->GetOfflineDCCAmount();
		lGeneralGrandTotals.SetOfflineDCCAmount(amount);
		DBGF_TRACE("OfflineDCC amount: %s", amount.GetValue().c_str());
/////////////////
		amount = lGrandTotals.GetInstallmentAmount()+it->GetInstallmentAmount();
		lGrandTotals.SetInstallmentAmount(amount);
		amount = lGrandDCCTotals.GetInstallmentAmount()+it->GetInstallmentAmount();
		lGrandDCCTotals.SetInstallmentAmount(amount);
		amount = lGeneralGrandTotals.GetInstallmentAmount()+it->GetInstallmentAmount();
		lGeneralGrandTotals.SetInstallmentAmount(amount);
		DBGF_TRACE("Instalmment amount: %s", amount.GetValue().c_str());
////////////////////

		amount = lGrandTotals.GetTipAmount()+it->GetTipAmount();
		lGrandTotals.SetTipAmount(amount);
		amount = lGrandDCCTotals.GetTipAmount()+it->GetTipAmount();
		lGrandDCCTotals.SetTipAmount(amount);
		amount = lGeneralGrandTotals.GetTipAmount()+it->GetTipAmount();
		lGeneralGrandTotals.SetTipAmount(amount);
		DBGF_TRACE("Tip amount: %s", amount.GetValue().c_str());
////////////////
		amount = lGrandTotals.GetRefundAmount()+it->GetRefundAmount();
		lGrandTotals.SetRefundAmount(amount);
		amount = lGrandDCCTotals.GetRefundAmount()+it->GetRefundAmount();
		lGrandDCCTotals.SetRefundAmount(amount);
		amount = lGeneralGrandTotals.GetRefundAmount()+it->GetRefundAmount();
		lGeneralGrandTotals.SetRefundAmount(amount);
		DBGF_TRACE("Refund amount: %s", amount.GetValue().c_str());
////////////////

		amount = lGrandTotals.GetRefundDCCAmount()+it->GetRefundDCCAmount();
		lGrandTotals.SetRefundDCCAmount(amount);
		amount = lGrandDCCTotals.GetRefundDCCAmount()+it->GetRefundDCCAmount();
		lGrandDCCTotals.SetRefundDCCAmount(amount);
		amount = lGeneralGrandTotals.GetRefundDCCAmount()+it->GetRefundDCCAmount();
		lGeneralGrandTotals.SetRefundDCCAmount(amount);
		DBGF_TRACE("RefundDCC amount: %s", amount.GetValue().c_str());
////////////////
		amount = lGrandTotals.GetCashBackAmount()+it->GetCashBackAmount();
		lGrandTotals.SetCashBackAmount(amount);
		amount = lGrandDCCTotals.GetCashBackAmount()+it->GetCashBackAmount();
		lGrandDCCTotals.SetCashBackAmount(amount);
		amount = lGeneralGrandTotals.GetCashBackAmount()+it->GetCashBackAmount();
		lGeneralGrandTotals.SetCashBackAmount(amount);
		DBGF_TRACE("CashBack amount: %s", amount.GetValue().c_str());
////////////////
		amount = lGrandTotals.GetSurchargeAmount()+it->GetSurchargeAmount();
		lGrandTotals.SetSurchargeAmount(amount);
		amount = lGrandDCCTotals.GetSurchargeAmount()+it->GetSurchargeAmount();
		lGrandDCCTotals.SetSurchargeAmount(amount);
		amount = lGeneralGrandTotals.GetSurchargeAmount()+it->GetSurchargeAmount();
		lGeneralGrandTotals.SetSurchargeAmount(amount);
		DBGF_TRACE("Surcharge amount: %s", amount.GetValue().c_str());
///////////////
		amount = lGrandTotals.GetVoidSaleAmount()+it->GetVoidSaleAmount();
		lGrandTotals.SetVoidSaleAmount(amount);
		amount = lGrandDCCTotals.GetVoidSaleAmount()+it->GetVoidSaleAmount();
		lGrandDCCTotals.SetVoidSaleAmount(amount);
		amount = lGeneralGrandTotals.GetVoidSaleAmount()+it->GetVoidSaleAmount();
		lGeneralGrandTotals.SetVoidSaleAmount(amount);
		DBGF_TRACE("VoidSale amount: %s", amount.GetValue().c_str());
/////////////////
		amount = lGrandTotals.GetVoidSaleDCCAmount()+it->GetVoidSaleDCCAmount();
		lGrandTotals.SetVoidSaleDCCAmount(amount);
		amount = lGrandDCCTotals.GetVoidSaleDCCAmount()+it->GetVoidSaleDCCAmount();
		lGrandDCCTotals.SetVoidSaleDCCAmount(amount);
		amount = lGeneralGrandTotals.GetVoidSaleDCCAmount()+it->GetVoidSaleDCCAmount();
		lGeneralGrandTotals.SetVoidSaleDCCAmount(amount);
		DBGF_TRACE("VoidSale DCC amount: %s", amount.GetValue().c_str());
/////////////////
		amount = lGrandTotals.GetVoidRefundAmount()+it->GetVoidRefundAmount();
		lGrandTotals.SetVoidRefundAmount(amount);
		amount = lGrandDCCTotals.GetVoidRefundAmount()+it->GetVoidRefundAmount();
		lGrandDCCTotals.SetVoidRefundAmount(amount);
		amount = lGeneralGrandTotals.GetVoidRefundAmount()+it->GetVoidRefundAmount();
		lGeneralGrandTotals.SetVoidRefundAmount(amount);
		DBGF_TRACE("VoidRefund amount: %s", amount.GetValue().c_str());
/////////////////
		amount = lGrandTotals.GetVoidRefundDCCAmount()+it->GetVoidRefundDCCAmount();
		lGrandTotals.SetVoidRefundDCCAmount(amount);
		amount = lGrandDCCTotals.GetVoidRefundDCCAmount()+it->GetVoidRefundDCCAmount();
		lGrandDCCTotals.SetVoidRefundDCCAmount(amount);
		amount = lGeneralGrandTotals.GetVoidRefundDCCAmount()+it->GetVoidRefundDCCAmount();
		lGeneralGrandTotals.SetVoidRefundDCCAmount(amount);
		DBGF_TRACE("VoidRefundDCC amount: %s", amount.GetValue().c_str());
/////////////////
		amount = lGrandTotals.GetVoidOfflineAmount()+it->GetVoidOfflineAmount();
		lGrandTotals.SetVoidOfflineAmount(amount);
		amount = lGrandDCCTotals.GetVoidOfflineAmount()+it->GetVoidOfflineAmount();
		lGrandDCCTotals.SetVoidOfflineAmount(amount);
		amount = lGeneralGrandTotals.GetVoidOfflineAmount()+it->GetVoidOfflineAmount();
		lGeneralGrandTotals.SetVoidOfflineAmount(amount);
		DBGF_TRACE("VoidOffline amount: %s", amount.GetValue().c_str());
////////////////
		amount = lGrandTotals.GetVoidOfflineDCCAmount()+it->GetVoidOfflineDCCAmount();
		lGrandTotals.SetVoidOfflineDCCAmount(amount);
		amount = lGrandDCCTotals.GetVoidOfflineDCCAmount()+it->GetVoidOfflineDCCAmount();
		lGrandDCCTotals.SetVoidOfflineDCCAmount(amount);
		amount = lGeneralGrandTotals.GetVoidOfflineDCCAmount()+it->GetVoidOfflineDCCAmount();
		lGeneralGrandTotals.SetVoidOfflineDCCAmount(amount);
		DBGF_TRACE("VoidOfflineDCC amount: %s", amount.GetValue().c_str());
////////////////
		amount = lGrandTotals.GetVoidInstallmentAmount()+it->GetVoidInstallmentAmount();
		lGrandTotals.SetVoidInstallmentAmount(amount);
		amount = lGrandDCCTotals.GetVoidInstallmentAmount()+it->GetVoidInstallmentAmount();
		lGrandDCCTotals.SetVoidInstallmentAmount(amount);
		amount = lGeneralGrandTotals.GetVoidInstallmentAmount()+it->GetVoidInstallmentAmount();
		lGeneralGrandTotals.SetVoidInstallmentAmount(amount);
		DBGF_TRACE("Void Installment amount: %s", amount.GetValue().c_str());
		//--EMAD--070722-- Transacion Details for Cahsier
		if (isAmricana) {
			jsonObject("TOTALS")[index]("ISSNAME") = it->GetIssuerLabel();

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

			jsonObject("TOTALS")[index]("INSTALLMENTCOUNT") = it->GetInstallmentCountCID()+it->GetInstallmentCount();
			jsonObject("TOTALS")[index]("INSTALLMENTAMOUNT") = it->GetInstallmentAmountCID()+it->GetInstallmentAmount();

			jsonObject("TOTALS")[index]("VOINSTALLMENTCOUNT") = it->GetVoidInstallmentCountCID()+it->GetVoidInstallmentCount();
			jsonObject("TOTALS")[index]("VOINSTALLMENTAMOUNT") = it->GetVoidInstallmentAmountCID()+it->GetVoidInstallmentAmount();


			index++;
		}

	}

	if(lGrandTotals.GetSaleCount() >0    || lGrandTotals.GetVoidSaleCount() >0    ||
	   lGrandTotals.GetOfflineCount() >0 || lGrandTotals.GetVoidOfflineCount() >0 ||
	   lGrandTotals.GetRefundCount() >0  || lGrandTotals.GetVoidRefundCount() >0   ||
	   lGrandTotals.GetInstallmentCount() >0 || lGrandTotals.GetVoidInstallmentCount()){

		issuerTotals.push_back(lGrandTotals);
		//--EMAD--070722-- Transacion Details for Cahsier
		if (isAmricana) {
			jsonObject("TOTALS")[index]("ISSNAME") = lGrandTotals.GetIssuerLabel();

			jsonObject("TOTALS")[index]("SALECOUNT") = lGrandTotals.GetSaleCount();
			jsonObject("TOTALS")[index]("SALEAMOUNT") = lGrandTotals.GetSaleAmount();

			jsonObject("TOTALS")[index]("VOSALECOUNT") = lGrandTotals.GetVoidSaleCount();
			jsonObject("TOTALS")[index]("VOSALEAMOUNT") = lGrandTotals.GetVoidSaleAmount();


			jsonObject("TOTALS")[index]("OFFSALECOUNT") = lGrandTotals.GetOfflineCount();
			jsonObject("TOTALS")[index]("OFFSALEAMOUNT") = lGrandTotals.GetOfflineAmount();

			jsonObject("TOTALS")[index]("VOOFFCOUNT") = lGrandTotals.GetVoidOfflineCount();
			jsonObject("TOTALS")[index]("VOOFFAMOUNT") = lGrandTotals.GetVoidOfflineAmount();


			jsonObject("TOTALS")[index]("REFUNDCOUNT") = lGrandTotals.GetRefundCount();
			jsonObject("TOTALS")[index]("REFUNDAMOUNT") = lGrandTotals.GetRefundAmount();


			jsonObject("TOTALS")[index]("VOREFUNDCOUNT") = lGrandTotals.GetVoidRefundCount();
			jsonObject("TOTALS")[index]("VOREFUNDAMOUNT") = lGrandTotals.GetVoidRefundAmount();

			jsonObject("TOTALS")[index]("INSTALLMENTCOUNT") = lGrandTotals.GetInstallmentCount();
			jsonObject("TOTALS")[index]("INSTALLMENTAMOUNT") = lGrandTotals.GetInstallmentAmount();

			jsonObject("TOTALS")[index]("VOINSTALLMENTCOUNT") = lGrandTotals.GetVoidInstallmentCount();
			jsonObject("TOTALS")[index]("VOINSTALLMENTAMOUNT") = lGrandTotals.GetVoidInstallmentAmount();

					index++;
				}
	}

	if(lGrandDCCTotals.GetSaleDCCCount() >0    || lGrandDCCTotals.GetVoidSaleDCCCount() >0    ||
	   lGrandDCCTotals.GetOfflineDCCCount() >0 || lGrandDCCTotals.GetVoidOfflineDCCCount() >0 ||
	   lGrandDCCTotals.GetRefundDCCCount() >0 || lGrandDCCTotals.GetVoidRefundDCCCount() >0){
		issuerTotals.push_back(lGrandDCCTotals);
		issuerTotals.push_back(lGeneralGrandTotals);
		//--EMAD--070722-- Transacion Details for Cahsier
		if (isAmricana) {

			//DCC grand totals
			jsonObject("TOTALS")[index]("ISSNAME") = lGrandDCCTotals.GetIssuerLabel();


			jsonObject("TOTALS")[index]("SALEDCCCOUNT") = lGrandDCCTotals.GetSaleDCCCount();
			jsonObject("TOTALS")[index]("SALEDCCAMOUNT") = lGrandDCCTotals.GetSaleDCCAmount();

			jsonObject("TOTALS")[index]("VOSALEDCCCOUNT") = lGrandDCCTotals.GetVoidSaleDCCCount();
			jsonObject("TOTALS")[index]("VOSALEDCCAMOUNT") = lGrandDCCTotals.GetVoidSaleDCCAmount();

			jsonObject("TOTALS")[index]("OFFSALEDCCCOUNT") = lGrandDCCTotals.GetOfflineDCCCount();
			jsonObject("TOTALS")[index]("OFFSALEDCCAMOUNT") = lGrandDCCTotals.GetOfflineDCCAmount();

			jsonObject("TOTALS")[index]("VOOFFSALEDCCCOUNT") = lGrandDCCTotals.GetVoidOfflineDCCCount();
			jsonObject("TOTALS")[index]("VOOFFSALEDCCAMOUNT") = lGrandDCCTotals.GetVoidOfflineDCCAmount();

			jsonObject("TOTALS")[index]("VOREFUNDDCCCOUNT") = lGrandDCCTotals.GetVoidRefundDCCCount();
			jsonObject("TOTALS")[index]("VOREFUNDDCCAMOUNT") = lGrandDCCTotals.GetVoidRefundDCCAmount();

			index++;
			////////////////////////////////////////////////////////////////////////////////////////////////////////////
			//General Grand totals

			jsonObject("TOTALS")[index]("ISSNAME") = lGeneralGrandTotals.GetIssuerLabel();

			jsonObject("TOTALS")[index]("SALECOUNT") = lGeneralGrandTotals.GetSaleCount();
			jsonObject("TOTALS")[index]("SALEAMOUNT") = lGeneralGrandTotals.GetSaleAmount();

			jsonObject("TOTALS")[index]("VOSALECOUNT") = lGeneralGrandTotals.GetVoidSaleCount();
			jsonObject("TOTALS")[index]("VOSALEAMOUNT") = lGeneralGrandTotals.GetVoidSaleAmount();


			jsonObject("TOTALS")[index]("OFFSALECOUNT") = lGeneralGrandTotals.GetOfflineCount();
			jsonObject("TOTALS")[index]("OFFSALEAMOUNT") = lGeneralGrandTotals.GetOfflineAmount();

			jsonObject("TOTALS")[index]("VOOFFCOUNT") = lGeneralGrandTotals.GetVoidOfflineCount();
			jsonObject("TOTALS")[index]("VOOFFAMOUNT") = lGeneralGrandTotals.GetVoidOfflineAmount();

			jsonObject("TOTALS")[index]("REFUNDCOUNT") = lGeneralGrandTotals.GetRefundCount();
			jsonObject("TOTALS")[index]("REFUNDAMOUNT") = lGeneralGrandTotals.GetRefundAmount();

			jsonObject("TOTALS")[index]("VOREFUNDCOUNT") = lGeneralGrandTotals.GetVoidRefundCount();
			jsonObject("TOTALS")[index]("VOREFUNDAMOUNT") = lGeneralGrandTotals.GetVoidRefundAmount();

			jsonObject("TOTALS")[index]("SALEDCCCOUNT") = lGeneralGrandTotals.GetSaleDCCCount();
			jsonObject("TOTALS")[index]("SALEDCCAMOUNT") = lGeneralGrandTotals.GetSaleDCCAmount();

			jsonObject("TOTALS")[index]("VOSALEDCCCOUNT") = lGeneralGrandTotals.GetVoidSaleDCCCount();
			jsonObject("TOTALS")[index]("VOSALEDCCAMOUNT") = lGeneralGrandTotals.GetVoidSaleDCCAmount();

			jsonObject("TOTALS")[index]("OFFSALEDCCCOUNT") = lGeneralGrandTotals.GetOfflineDCCCount();
			jsonObject("TOTALS")[index]("OFFSALEDCCAMOUNT") = lGeneralGrandTotals.GetOfflineDCCAmount();

			jsonObject("TOTALS")[index]("VOOFFSALEDCCCOUNT") = lGeneralGrandTotals.GetVoidOfflineDCCCount();
			jsonObject("TOTALS")[index]("VOOFFSALEDCCAMOUNT") = lGeneralGrandTotals.GetVoidOfflineDCCAmount();

			jsonObject("TOTALS")[index]("VOREFUNDDCCCOUNT") = lGeneralGrandTotals.GetVoidRefundDCCCount();
			jsonObject("TOTALS")[index]("VOREFUNDDCCAMOUNT") = lGeneralGrandTotals.GetVoidRefundDCCAmount();

			jsonObject("TOTALS")[index]("INSTALLMENTCOUNT") = lGeneralGrandTotals.GetInstallmentCount();
			jsonObject("TOTALS")[index]("INSTALLMENTAMOUNT") = lGeneralGrandTotals.GetInstallmentAmount();

			jsonObject("TOTALS")[index]("VOINSTALLMENTCOUNT") = lGeneralGrandTotals.GetVoidInstallmentCount();
			jsonObject("TOTALS")[index]("VOINSTALLMENTAMOUNT") = lGeneralGrandTotals.GetVoidInstallmentAmount();
					index++;
				}
	}

//--EMAD--070722-- Send Details&SUmmary to the Cashier
	SerialComm* lSerCom = SerialComm::GetInstance();

	if (isAmricana) {

		strcpy(message, jsonObject.dump().c_str());
		lSerCom->SendMessage(message,true);
		}
	if(type == common::SUMMRY_REPORT){
		ReportReceipt receipt("SUMMRY_REPORT.html");
		receipt.SetTransactionDataContainer(&dataContainer);
		receipt.SetIssuersTotals(&issuerTotals);
		receipt.execute();
	}
	else if(type == common::DETAILED_REPORT){
		ReportReceipt receipt("DETAILED_REPORT.html");
		receipt.SetTransactionDataContainer(&dataContainer);
		receipt.SetIssuersTotals(&issuerTotals);
		receipt.execute();
	}
	//--EMAD--070722--Send OkResponse after sending the data
	lSerCom->SendOKResponse();

	//generic::scrollableImageController rv("/mnt/flash/logs/share/r.png","");
	//rv.execute();

	DBGF_TRACE("FetchReport end: success");
    return SUCCESS;
}

int Acquirer::FetchUPGReport(common::TransactionType type){
	DBGF_TRACE("FetcUPGhReport ");



	transaction::GenericDataContainer tempDataContainer;


	journal::IJournal* ljournal = AppComponents::getInstance()->getUPGJournal();

	int result;



	journal::UPGBatchTotals hostTotals;
	if(((result = ((journal::UPGJournal*)ljournal)->GetTotals(hostTotals)) != SUCCESS)||((hostTotals.GetSaleCount()==0)&&(hostTotals.GetRefundCount()==0)))
	{
		DBGF_TRACE("result: %d", result);
		//--EMAD--070722-- comment the alert as no need anymore 
		generic::AlertMessageViewController::displayWarning("Batch", "No UPG Batch Exist");
		return -1;
	}

	generic::StatusVC::displayWaitingStatus("Report",
			tr(UI_STR_PLEASE_WAIT),
			tr(UI_STR_PROCESSING_MESSAGE));
	this->FetchAcquirerConfig();

	transaction::GenericDataContainer dataContainer;
	dataContainer.SetDataInt(TAG_TXN_TRN_TYPE, type);
	// Merchant stuff
	dataContainer.SetDataString(TAG_ACQ_M_MID, m_configParams.cardAcceptorId);
	dataContainer.SetDataString(TAG_MER_NAME, m_configParams.merchantName);
	dataContainer.SetDataString(TAG_MER_ADDRESS, m_configParams.merchantAddress);

	dataContainer.SetDataLong(TAG_ACQ_M_BATCH_NUMBER, m_configParams.batchNumber);
	DBGF_TRACE("FetchReport BatchNum %d: ",m_configParams.batchNumber);

	std::string strTID = AppComponents::getInstance()->getNetworkProfile()->GetTerminalID();
	dataContainer.SetDataString(TAG_ACQ_M_TID, strTID);


	dataContainer.SetDataString(TAG_MER_NAME, m_configParams.merchantName);

	dataContainer.SetDataString(TAG_TXN_RECEIPT_FOOTER, "THANK YOU FOR USING CIB NETWORK");

	//set transaction start time
	time_t t = time(0);
	struct tm *dateTime = ::localtime(&t);
	dataContainer.SetDateTime(TAG_TXN_DATE_TIME, *dateTime);
//
//	int result;

//set upg tID and MID
	std::string lData;



	lData.clear();
	AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_HOST_MERCHANT_CONFIG_UPGMERID), lData);
	dataContainer.SetDataString(TAG_UPG_MerchantId,lData);
	//dataContainer->SetDataString(TAG_UPG_MerchantId,"10354064914"/*"10000001111"*/);

	lData.clear();
	AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_ACQUIRER_UPGTERMID), lData);
	dataContainer.SetDataString(TAG_UPG_TerminalId,lData);


	//needed to print qnb MID
	lData.clear();
	AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_HOST_MERCHANT_CONFIG_CARD_ACCEPTOR_ID), lData);
	dataContainer.SetDataString(TAG_ACQ_M_MID,lData);

	//needed to print qnb TID
	lData.clear();
	AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_ACQUIRER_TERMINAL_ID), lData);
	dataContainer.SetDataString(TAG_ACQ_M_TID,lData);

	if(type == common::SUMMRY_REPORT){
		UPGReportReceipt receipt("QR_SUMMRY.html");
		dataContainer.SetDataString(TAG_TXN_TRN_NAME,"Meeza Digital Summary Report");
			receipt.SetTransactionDataContainer(&dataContainer);
			receipt.SetUPGTotals(&hostTotals);
			receipt.execute();
		}
	else{
	UPGReportReceipt receipt("QR_DETAILED.html");

	dataContainer.SetDataString(TAG_TXN_TRN_NAME,"");
	receipt.SetTransactionDataContainer(&dataContainer);
	receipt.SetUPGTotals(&hostTotals);
	receipt.execute();
	}
	//generic::scrollableImageController rv("/mnt/flash/logs/share/r.png","");
	//rv.execute();

	DBGF_TRACE("FetcUPGhReport end: success");
    return SUCCESS;
}
int Acquirer::FetchApprovedTxn(transaction::GenericDataContainer& /*[in,out]*/AdviceTxnData, bool &adviceAvailable,bool &aFromStart)
{
    int result = -1, totalCount = 0;

    adviceAvailable = false;

    static journal::Position pos = First_Record;//--HSHM--220418 why???
    if(aFromStart)
    {
    	pos=First_Record;
    	aFromStart= false;
    }

    if(pos == First_Record)
    {
    	result = journal->Query(TXN_INFO_HOST_APPROVED | TXN_INFO_COMPLETED_OFFLINE, AdviceTxnData, totalCount,pos);
    	pos = Next_Record;
    }
    else
    {
    	result = journal->Query(TXN_INFO_HOST_APPROVED | TXN_INFO_COMPLETED_OFFLINE, AdviceTxnData, totalCount,pos);
    }
    if(result != SUCCESS)
    {
        if((result == JOURNAL_NO_MATCHING_RECORD_FOUND)/* || (result == BENDIGO_JOURNAL_BATCH_EMPTY_ERROR)*/)
        {
            ClearException();
            return SUCCESS;
        }

        ERROR_RETURN(result);
    }


    adviceAvailable = true;
    return SUCCESS;
}


int Acquirer::GetExchangeRate(transaction::GenericDataContainer& TxnDataContainer){

	TxnDataContainer.SetDataInt(TAG_TXN_TRN_TYPE, common::DCC);

	DBGF_TRACE("Try to connect");
	AppComponents::getInstance()->getNetworkProfile()->ApplyProfile(common::ActiveMediaModes::DCC);
	int result = ConnectAsyncWait(TxnDataContainer,common::ActiveMediaModes::DCC);
	if (result == HOST_COMM_CONNECT_ERROR) {
		return HOST_COMM_CONNECT_ERROR;
	}
	result = ProcessFixco(TxnDataContainer);

	Disconnect();

	return result;
}

int Acquirer::ProcessFixco(GenericDataContainer& /*[in,out]*/TxnDataContainer)
{
	DBGF_TRACE("CIB ProcessFixco entry");

	string M_ID="";
	if(false == GetMerchantID(M_ID))
	{
		DBGF_TRACE("Get M_ID failed");
		ERROR_RETURN(MERCHANT_CONFIG_ERROR);
	}

	TxnDataContainer.SetDataString(TAG_ACQ_M_MID, M_ID);

	DL_UINT16 ReqMsgSize = 0;
    int RespMsgSize = 0;

	DL_UINT8 RequestMessage[MSG_SIZE] = { 0 };
	DL_UINT8 ResponseMessage[MSG_SIZE] = { 0 };

	int result = 0;
	long Stan = 0;
	CIBMessageID MsgID;

    //--HSHM-- set batch number in TRX data container
	TxnDataContainer.SetDataLong(TAG_ACQ_M_BATCH_NUMBER, m_configParams.batchNumber);

	// As reversal will use only parent STAN, we have to increment here.
	if ((result = GetStan(Stan)) != SUCCESS)
		ERROR_RETURN(result);

	//Increment STAN for next transaction
	if ((result = IncrementStan()) != SUCCESS)
	    ERROR_RETURN(result);

	//Processing Rerversal //???  // for recieve error txns
    //if((result = ProcessReversal(TxnDataContainer)) != SUCCESS)
      //  ERROR_RETURN(result);
	//
	TxnDataContainer.SetDataString(TAG_ACQ_M_RRN, std::to_string(Stan));

	TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATE, common::HOST_COMM_IN_PROGRESS);
	ptrAcqMsgData->setTransactionDataContainer(&TxnDataContainer);

	DBGF_TRACE("msg data initialize");
	ptrAcqMsgData->Initialize();

	//--aelshal
	int txnType = common::UNDEFINED;

	TxnDataContainer.GetDataInt(TAG_TXN_TRN_TYPE, txnType);
	if(common::VOID==txnType)
	   ptrAcqMsgData->setJournalReference(journal);
	//

	memset(RequestMessage, 0, sizeof(RequestMessage));
	memset(ResponseMessage, 0, sizeof(ResponseMessage));

	if(common::VOID!=txnType)
		TxnDataContainer.SetDataLong(TAG_ACQ_M_STAN, Stan);

	DBGF_TRACE("GetTransactionMsgID");
	if ((result = GetTransactionMsgID(TxnDataContainer, MsgID)) != SUCCESS)
	{
		DBGF_TRACE("Cant get msgId");
	    ERROR_RETURN(result);
	}
	DBGF_TRACE("MsgID %d", MsgID);

	DBGF_TRACE("CIB BuildMessage");
	if ((result = BuildMessage(MsgID, RequestMessage, ReqMsgSize, TxnDataContainer)) != SUCCESS)
	{
	   DBGF_TRACE("Cant build a message");
	   ERROR_RETURN(result);
	}

	DBGF_TRACE("FullMessageISO8583 - MessageSize %d  Message : %s", ReqMsgSize, (char*)RequestMessage);

	DBGF_TRACE("msg size %d", ReqMsgSize);
	if (ReqMsgSize <= 0)
	   ERROR_RETURN(MSG_PACK_ERROR);




	if ((result = Host->PostMessage((char *) RequestMessage, ReqMsgSize, (char*) ResponseMessage, RespMsgSize, HostRspTimeout)) != SUCCESS)
	{
		if (result == HOST_COMM_SEND_ERROR)
		{
			long txnInfo = 0L;
			TxnDataContainer.GetDataLong(TAG_TXN_INFO, txnInfo);

			// Reset reversal flag
			txnInfo &= ~TXN_INFO_REVERSAL;

			TxnDataContainer.SetDataLong(TAG_TXN_INFO, txnInfo);
		}

		ProcessProtocolException(TxnDataContainer, result);
		ERROR_RETURN(result);
	}


	//generic::AlertMessageViewController::displayNotification("DCC", "message Sent");
	DBGF_TRACE("CIB ParseResponse");
	if ((result = ParseResponse(MsgID, ResponseMessage, RespMsgSize)) != SUCCESS)
		ERROR_RETURN(result);

	//   DBGF_TRACE("AnalysePaymentResponse");

   if ((result = AnalyseDCCResponse(TxnDataContainer)) != SUCCESS)
   {
	   DBGF_TRACE("CIB AnalyseDCCResponse failed ");
	  // TxnDataContainer.SetDataString(TAG_TXN_HOST_RESPONSE_DISPLAY_TEXT, "TRANSACTION DECLINED");
	   //TxnDataContainer.SetDataString(TAG_TXN_HOST_RESPONSE_RECEIPT_TEXT, "TRANSACTION DECLINED");
	   ERROR_RETURN(result);
   }

   DBGF_TRACE("CIB ProcessPayment done");


	return SUCCESS;
}
int Acquirer::AnalyseDCCResponse(GenericDataContainer& /*[out]*/TxnDataContainer)
{
	int result = 0;
	std::map<int, std::string>::iterator respIter;

/*	DBGF_TRACE("CIB AnalyseBaseResponse...");
	if((result = AnalyseBaseResponse(TxnDataContainer)) != SUCCESS)
	{
		DBGF_TRACE("AnalyseBaseResponse failed");
		ERROR_RETURN(result);
	}
*/

	if(ptrAcqMsgData == NULL)
	{
		DBGF_TRACE("Oops. CIBAcquirer is null");
		ERROR_RETURN(GET_RESPONSE_DATA_ERROR);
	}

	ptrAcqMsgData->GetRequestData(ReqData);
	ptrAcqMsgData->GetResponseData(RespData);


	// FIELD 39
	if((respIter = RespData.find(FIELD_39_TAG)) == RespData.end())
	{
		DBGF_TRACE("ReqData.find(FIELD_39_TAG)");
		ERROR_RETURN(INVALID_RESPONSE_ERROR);
	}
	if( respIter->second != "00")
	{
		DBGF_TRACE("invlaid value for field 39");
		ERROR_RETURN(INVALID_RESPONSE_ERROR);
	}
	// END FIELD 39

	// FIELD 44
	if ((respIter = RespData.find(FIELD_44_TAG)) == RespData.end()){
		DBGF_TRACE("RespData.find(FIELD_44_TAG)");
		ERROR_RETURN(INVALID_RESPONSE_ERROR);
	}
	if(respIter->second != "TRUE"){
		DBGF_TRACE("INVALID RESPONSE");
		ERROR_RETURN(INVALID_RESPONSE_ERROR);
	}
	// END FIELD 44


	std::string resMessage ="", margin="", exchRate ="", amt ="";
	//std::string resMessage ="REUTERS WHOLESALE INTERBANK", margin="5.25", exchRate ="17.48250", amt ="572";

	// resMessage
	if ((respIter = RespData.find(FIELD_56_TAG)) == RespData.end())
	{
		DBGF_TRACE("RespData.find(FIELD_56_TAG)");
		ERROR_RETURN(INVALID_RESPONSE_ERROR);
	}
	resMessage = respIter->second;
	// end resMessage

	//margin
	if ((respIter = RespData.find(FIELD_58_TAG)) == RespData.end())
	{
		DBGF_TRACE("RespData.find(FIELD_58_TAG)");
		ERROR_RETURN(INVALID_RESPONSE_ERROR);
	}
	margin = respIter->second;
	//end margin

	//exchRate
	if ((respIter = RespData.find(FIELD_55_TAG)) == RespData.end())
	{
		DBGF_TRACE("RespData.find(FIELD_55_TAG)");
		ERROR_RETURN(INVALID_RESPONSE_ERROR);
	}
	exchRate = respIter->second;
	//end exchRate

	// dccAmt
	if ((respIter = RespData.find(FIELD_5_TAG)) == RespData.end())
	{
		DBGF_TRACE("RespData.find(FIELD_05_TAG)");
		ERROR_RETURN(INVALID_RESPONSE_ERROR);
	}
	amt = respIter->second;
	//end dccAmt

	// CurrencyCode
	if ((respIter = RespData.find(FIELD_50_TAG)) == RespData.end())
	{
		DBGF_TRACE("RespData.find(FIELD_50_TAG)");
		ERROR_RETURN(INVALID_RESPONSE_ERROR);
	}
	// end CurrencyCode

	CurrInfo currInfo(respIter->second);
	if(!currInfo.getCurrInfo()){
		DBGF_TRACE("Field to get Currency Info");
		ERROR_RETURN(INVALID_RESPONSE_ERROR);
	}

	std::string issuerName ="";
	TxnDataContainer.GetDataString(TAG_CARD_ISSUER_NAME, issuerName);
	int exponent = 2;
	exponent = (issuerName == "MASTERCARD") ? std::stoi(currInfo.masterDec) : std::stoi(currInfo.visaDec);

	common::Amount dccAmount(std::stol(amt), currInfo.symbol,exponent);
	//dccAmount.SetCurrencyExponent(exponent);
	//dccAmount.SetCurrencySymbol(currInfo.symbol);
	common::Amount txnAmount;
	TxnDataContainer.GetDataAmount(TAG_TXN_TOTAL_AMT, txnAmount);

//	result = SelectCurrency(txnAmount,dccAmount,resMessage,margin,exchRate);
	//if(result == SUCCESS){

		TxnDataContainer.SetDataString(TAG_TXN_DCC_RES_MESSAGE, resMessage);
		TxnDataContainer.SetDataString(TAG_TXN_DCC_DECIMAL, std::to_string(dccAmount.GetExponent()));
		TxnDataContainer.SetDataString(TAG_TXN_DCC_EXCHANGE_RATE, exchRate);
		TxnDataContainer.SetDataString(TAG_TXN_DCC_CONV_FEES, margin);
		TxnDataContainer.SetDataString(TAG_TXN_DCC_CURR_SYMBOL, dccAmount.GetSymbol());
		TxnDataContainer.SetDataString(TAG_TXN_DCC_CURRENCY_CODE, currInfo.code);
		TxnDataContainer.SetDataInt(TAG_TXN_IS_DCC,  1);

		TxnDataContainer.SetDataAmount(TAG_TXN_BASE_DCC_AMT,  dccAmount);
		TxnDataContainer.SetDataAmount(TAG_TXN_TOTAL_DCC_AMT,  dccAmount);
	/*}else{
		TxnDataContainer.SetDataInt(TAG_TXN_IS_DCC,  0);
		return result;
	}*/
	return SUCCESS;
}

int Acquirer::SelectCurrency(const common::Amount& txnAmount, const common::Amount& dccAmount,const std::string& resMessage,std::string& margin, const std::string& exchRate ){
	generic::SelectCurrencyViewController vc;
	vc.setTitle(resMessage);

	std::ostringstream oss;
	oss << std::fixed <<  std::setprecision(2) << std::stod(margin);
	margin = oss.str();

	oss.clear();
	oss.str("");
	oss << std::fixed <<  std::setprecision(2) << std::stod(exchRate);
	std::string formattedExchRate = oss.str();


	std::string currencySymbol="";
	AppComponents::getInstance()->getConfig()->get(CONFIG_TERMINAL_CURRENCY_SIGN,currencySymbol);

	vc.addExchangeRate("Exch rate: 1.00 "+ currencySymbol+" = "+ formattedExchRate + " "+ dccAmount.GetSymbol());
	vc.addMargin("Exchange rate include: "+ margin + "% Margin");
	vc.addForeignFlag(trFlag(dccAmount.GetSymbol()));
	vc.addLocalFlag(trFlag(txnAmount.GetSymbol()));

	vc.addLocalAmount(txnAmount.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL));
	vc.addForeignAmount(dccAmount.GetFormattedValue(common::Amount::PREFIX_CURR_SYMBOL));

	//vc.setPositiveCaption(dccAmount.GetSymbol());
	//vc.setNegativeCaption(txnAmount.GetSymbol());
	vc.execute();
	if(vc.getReturnType() == VC_EVT_RET_FORIGN){
		return 1;
	}
	if(vc.getReturnType() == VC_EVT_RET_LOCAL){
		//ERROR_RETURN(INVALID_RESPONSE_ERROR);
		return 2;
	}
	ERROR_RETURN(CANCEL_TXN);
}

_protocol::Protocol* Acquirer::GetHost(){
	return Host;
}
int setGenerateQRresponse(std::string& aResp,transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer,CIBJSONMessageID aMsgID){
	vfiipc::JSObject lResp;
	static int SystemRefID=11000;
	std::string lSysref=lltostr(SystemRefID);
	lResp("Message")="null";
	lResp("Success")="true";
    lResp("ISOQR")="0002010102120216111111000000017526380016A00000073229999101140020115811066152041761530381854032.05502015802EG5906TmV_M46012al-Gharbiyah62900111010019205500211011581106200311110000000250404100005061110310602CL07091234568090804Test63049ABF";
    lResp("IsTahweelQR")="true";
	lResp("IsmVisaQR")="true";
	lResp("MName")="TmV_M4";
	lResp("MerchantReference")="PS_UPG_Merchant";
	lResp("ReceiverCountryId")="0";
	lResp("ResCode")="null";
	lResp("SystemReference")=lSysref;
	lResp("TxnDate")="180829174502";
	lResp("TxnId")="111031";
	lResp("Validity")="11211";

	aResp=lResp.dump();
	SystemRefID++;
		if(SystemRefID>=50000)
			SystemRefID=11000;
	return SUCCESS;
}
int setQRCheckStatusResponse(std::string& aResp,transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer,CIBJSONMessageID aMsgID){
	vfiipc::JSObject lResp;
	static int refnumgen=3000;
	std::string lSysref=lltostr(refnumgen);

	std::string ldata;
	lResp("Message")= "";
	lResp("Success")= "true";

	TxnDataContainer.GetDataString(TAG_UPG_AmountTrxn,ldata);
	lResp("AmountTrxn")= "123";

	lResp("CubeTxnId")= "0";
	ldata.clear();
	TxnDataContainer.GetDataString(TAG_UPG_DateTimeLocalTrxn,ldata);
	lResp("Date")= ldata;
	ldata.clear();
	lResp("ExternalTxnId")= "null";
	lResp("IsMVisaPaid")= "false";
	lResp("IsPaid")= "true";
	lResp("IsTahweelPaid")= "false";
	lResp("MerchantReference")= "test merchant";
	lResp("NetworkReference")= "bb5ab4d26f75";
	lResp("PaidThrough")= "Tahweel";
	lResp("Payer")= "01006677123";
	lResp("PayerName")= "Bassem";

	lResp("Reference")= lSysref;
	lResp("Scheme")= "scheme test";

	lResp("SystemReference")= lSysref;
	lResp("SystemTxnId")= "system id test";
	lResp("TxnDate")= "transaction date test";

	aResp=lResp.dump();
	refnumgen++;
	if(refnumgen>=9999)
		refnumgen=3000;
	return SUCCESS;
}
int setQRRefundResponse(std::string& aResp,transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer,CIBJSONMessageID aMsgID){
	vfiipc::JSObject lResp;
	static int SystemRefID=5000;
	std::string lSysref=lltostr(SystemRefID);
	lResp("Message")="null";
	lResp("Success")= "true";
	lResp("ActionCode")= "test action";
	lResp("AuthCode")= "test auth";
	lResp("ExternalTxnId")= "null";
	lResp("MerchantReference")= "PS_UPG_Merchant";
	lResp("NetworkReference")= "8dfb0b7a-6312-4cc4-aafe-4ba9cbbb5d0a";
	lResp("ReceiptNumber")= "null";
	lResp("ReceiverAccountNumber")= "null";
	lResp("ReceiverName")= "null";
	lResp("ReceiverScheme")= "null";
	lResp("RefNumber")= "8dfb0b7a-6312-4cc4-aafe-4ba9cbbb5d0a";
	lResp("SystemReference")= lSysref;
	lResp("SystemTxnId")= "test txn id";
	lResp("TxnDate")= "180829105047";

	aResp=lResp.dump();
	SystemRefID++;
			if(SystemRefID>=10000)
				SystemRefID=5000;
	return SUCCESS;
}
int setQRReq2PayResponse(std::string& aResp,transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer,CIBJSONMessageID aMsgID){
	vfiipc::JSObject lResp;
	std::string lSysref;
	TxnDataContainer.GetDataString(TAG_UPG_SystemReference,lSysref);
	lResp("Message")="null";
	lResp("Success")= "true";
	lResp("ISOQR")= "0002010102120216111111000000017526380016A00000073229999101140020115811066152041761530381854032.05502015802EG5906TmV_M46012al-Gharbiyah62900111010019205500211011581106200311110000000250404100005061110310602CL07091234568090804Test63049ABF";
	lResp("MName")= "null";
	lResp("MerchantReference")= "PS_UPG_Merchant";
	lResp("NetworkReference")= "8dfb0b7a-6312-4cc4-aafe-4ba9cbbb5d0a";
	lResp("ReceiptNumber")= "null";
	lResp("ReceiverAccountNumber")= "01299221694";
	lResp("ReceiverName")= "null";
	lResp("ReceiverScheme")= "EBC-PayMe-Wallet";
	lResp("RefNumber")= "8dfb0b7a-6312-4cc4-aafe-4ba9cbbb5d0a";
	lResp("SystemReference")= lSysref;
	lResp("TxnDate")= "180829105047";

	aResp=lResp.dump();
	return SUCCESS;
}
int setQRDetailsResponse(std::string& aResp,transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer,CIBJSONMessageID aMsgID){

	aResp="{\"Message\":null,\"Success\":true,\"TotalCountAllTransaction\":10,\"Transactions\":[{\"Date\":\"13\/10\/2020\",\"DateTotalAmount\":\"2700\",\"DateTransactions\":[{\"Amnt\":\"1000\",\"AmountTrxn\":\"1000\",\"CardNo\":null,\"CardType\":null,\"Currency\":\"EGP\",\"ExternalTxnId\":\"f9ce9598-cef2-4ae8-8b1c-14491977513f\",\"FeeAmnt\":\"0\",\"HasToken\":false,\"ISForceSendCVCForRefund\":false,\"IsRefund\":true,\"IsRefundEnabled\":false,\"IsSend\":true,\"MerchantReference\":null,\"MobileNumber\":\"410000057\",\"OriginalTxnId\":\"98010\",\"RRN\":null,\"ReceiptNo\":null,\"RefundButton\":0,\"RefundReason\":\"Test reason\",\"RefundSource\":\"API\",\"RefundUserCreator\":\"\",\"RemainingRefundAmount\":null,\"ResCodeDesc\":\"Approved\",\"STAN\":null,\"SenderName\":\"MOMKEN\",\"Status\":\"Approved\",\"TipAmnt\":\"0\",\"TransType\":\"Meeza Digital Refund (M)\",\"TransactionChannel\":\"Tahweel\",\"TransactionId\":\"98013\",\"TxnDateTime\":\"13\/10\/20  11:55\",\"TxnIcon\":1},{\"Amnt\":\"1000\",\"AmountTrxn\":\"1000\",\"CardNo\":null,\"CardType\":null,\"Currency\":\"EGP\",\"ExternalTxnId\":\"190032c7-c1a8-40a7-8206-84dbca527996\",\"FeeAmnt\":\"0\",\"HasToken\":false,\"ISForceSendCVCForRefund\":false,\"IsRefund\":false,\"IsRefundEnabled\":false,\"IsSend\":false,\"MerchantReference\":null,\"MobileNumber\":\"410000057\",\"OriginalTxnId\":\"\",\"RRN\":null,\"ReceiptNo\":null,\"RefundButton\":0,\"RefundReason\":\"\",\"RefundSource\":\"\",\"RefundUserCreator\":\"\",\"RemainingRefundAmount\":null,\"ResCodeDesc\":\"Approved\",\"STAN\":null,\"SenderName\":\"EBCsvaMER\",\"Status\":\"Approved\",\"TipAmnt\":\"0\",\"TransType\":\"Meeza Digital Receive (M)\",\"TransactionChannel\":\"Tahweel\",\"TransactionId\":\"98010\",\"TxnDateTime\":\"13\/10\/20  11:54\",\"TxnIcon\":3},{\"Amnt\":\"1500\",\"AmountTrxn\":\"1500\",\"CardNo\":null,\"CardType\":null,\"Currency\":\"EGP\",\"ExternalTxnId\":\"eba34cbc-c8d5-441b-b904-d77b8b621ba0\",\"FeeAmnt\":\"0\",\"HasToken\":false,\"ISForceSendCVCForRefund\":false,\"IsRefund\":true,\"IsRefundEnabled\":false,\"IsSend\":true,\"MerchantReference\":null,\"MobileNumber\":\"410000057\",\"OriginalTxnId\":\"98002\",\"RRN\":null,\"ReceiptNo\":null,\"RefundButton\":0,\"RefundReason\":\"Test reason\",\"RefundSource\":\"API\",\"RefundUserCreator\":\"\",\"RemainingRefundAmount\":null,\"ResCodeDesc\":\"Approved\",\"STAN\":null,\"SenderName\":\"MOMKEN\",\"Status\":\"Approved\",\"TipAmnt\":\"0\",\"TransType\":\"Meeza Digital Refund (M)\",\"TransactionChannel\":\"Tahweel\",\"TransactionId\":\"98009\",\"TxnDateTime\":\"13\/10\/20  11:46\",\"TxnIcon\":1},{\"Amnt\":\"500\",\"AmountTrxn\":\"500\",\"CardNo\":null,\"CardType\":null,\"Currency\":\"EGP\",\"ExternalTxnId\":\"8f10aa39-e54b-430c-b879-5ef22dbd868f\",\"FeeAmnt\":\"0\",\"HasToken\":false,\"ISForceSendCVCForRefund\":false,\"IsRefund\":true,\"IsRefundEnabled\":false,\"IsSend\":true,\"MerchantReference\":null,\"MobileNumber\":\"410000057\",\"OriginalTxnId\":\"98004\",\"RRN\":null,\"ReceiptNo\":null,\"RefundButton\":0,\"RefundReason\":\"Test reason\",\"RefundSource\":\"API\",\"RefundUserCreator\":\"\",\"RemainingRefundAmount\":null,\"ResCodeDesc\":\"Approved\",\"STAN\":null,\"SenderName\":\"MOMKEN\",\"Status\":\"Approved\",\"TipAmnt\":\"0\",\"TransType\":\"Meeza Digital Refund (M)\",\"TransactionChannel\":\"Tahweel\",\"TransactionId\":\"98007\",\"TxnDateTime\":\"13\/10\/20  11:44\",\"TxnIcon\":1},{\"Amnt\":\"1000\",\"AmountTrxn\":\"1000\",\"CardNo\":null,\"CardType\":null,\"Currency\":\"EGP\",\"ExternalTxnId\":\"bfaef808-d2cf-4c87-8fb3-786640e64715\",\"FeeAmnt\":\"0\",\"HasToken\":false,\"ISForceSendCVCForRefund\":false,\"IsRefund\":false,\"IsRefundEnabled\":true,\"IsSend\":false,\"MerchantReference\":null,\"MobileNumber\":\"410000057\",\"OriginalTxnId\":\"\",\"RRN\":null,\"ReceiptNo\":null,\"RefundButton\":0,\"RefundReason\":\"\",\"RefundSource\":\"\",\"RefundUserCreator\":\"\",\"RemainingRefundAmount\":\"500\",\"ResCodeDesc\":\"Approved\",\"STAN\":null,\"SenderName\":\"EBCsvaMER\",\"Status\":\"Approved\",\"TipAmnt\":\"0\",\"TransType\":\"Meeza Digital Receive (M)\",\"TransactionChannel\":\"Tahweel\",\"TransactionId\":\"98004\",\"TxnDateTime\":\"13\/10\/20  11:42\",\"TxnIcon\":2},{\"Amnt\":\"1500\",\"AmountTrxn\":\"1500\",\"CardNo\":null,\"CardType\":null,\"Currency\":\"EGP\",\"ExternalTxnId\":\"bc11369a-e15f-425c-9082-db4868598044\",\"FeeAmnt\":\"0\",\"HasToken\":false,\"ISForceSendCVCForRefund\":false,\"IsRefund\":false,\"IsRefundEnabled\":false,\"IsSend\":false,\"MerchantReference\":null,\"MobileNumber\":\"410000057\",\"OriginalTxnId\":\"\",\"RRN\":null,\"ReceiptNo\":null,\"RefundButton\":0,\"RefundReason\":\"\",\"RefundSource\":\"\",\"RefundUserCreator\":\"\",\"RemainingRefundAmount\":null,\"ResCodeDesc\":\"Approved\",\"STAN\":null,\"SenderName\":\"EBCsvaMER\",\"Status\":\"Approved\",\"TipAmnt\":\"0\",\"TransType\":\"Meeza Digital Receive (M)\",\"TransactionChannel\":\"Tahweel\",\"TransactionId\":\"98002\",\"TxnDateTime\":\"13\/10\/20  11:34\",\"TxnIcon\":3},{\"Amnt\":\"1600\",\"AmountTrxn\":\"1600\",\"CardNo\":null,\"CardType\":null,\"Currency\":\"EGP\",\"ExternalTxnId\":\"18526850-4c45-4fa8-9cdc-63c192568dd2\",\"FeeAmnt\":\"0\",\"HasToken\":false,\"ISForceSendCVCForRefund\":false,\"IsRefund\":false,\"IsRefundEnabled\":true,\"IsSend\":false,\"MerchantReference\":null,\"MobileNumber\":\"410000057\",\"OriginalTxnId\":\"\",\"RRN\":null,\"ReceiptNo\":null,\"RefundButton\":0,\"RefundReason\":\"\",\"RefundSource\":\"\",\"RefundUserCreator\":\"\",\"RemainingRefundAmount\":\"1600\",\"ResCodeDesc\":\"Approved\",\"STAN\":null,\"SenderName\":\"EBCsvaMER\",\"Status\":\"Approved\",\"TipAmnt\":\"0\",\"TransType\":\"Meeza Digital Receive (M)\",\"TransactionChannel\":\"Tahweel\",\"TransactionId\":\"98000\",\"TxnDateTime\":\"13\/10\/20  11:32\",\"TxnIcon\":2},{\"Amnt\":\"500\",\"AmountTrxn\":\"500\",\"CardNo\":null,\"CardType\":null,\"Currency\":\"EGP\",\"ExternalTxnId\":\"eefc318f-18b5-4dd2-ab05-94bd0232893f\",\"FeeAmnt\":\"0\",\"HasToken\":false,\"ISForceSendCVCForRefund\":false,\"IsRefund\":true,\"IsRefundEnabled\":false,\"IsSend\":true,\"MerchantReference\":null,\"MobileNumber\":\"410000057\",\"OriginalTxnId\":\"97993\",\"RRN\":null,\"ReceiptNo\":null,\"RefundButton\":0,\"RefundReason\":\"Test reason\",\"RefundSource\":\"API\",\"RefundUserCreator\":\"\",\"RemainingRefundAmount\":null,\"ResCodeDesc\":\"Approved\",\"STAN\":null,\"SenderName\":\"MOMKEN\",\"Status\":\"Approved\",\"TipAmnt\":\"0\",\"TransType\":\"Meeza Digital Refund (M)\",\"TransactionChannel\":\"Tahweel\",\"TransactionId\":\"97996\",\"TxnDateTime\":\"13\/10\/20  11:18\",\"TxnIcon\":1},{\"Amnt\":\"1000\",\"AmountTrxn\":\"1000\",\"CardNo\":null,\"CardType\":null,\"Currency\":\"EGP\",\"ExternalTxnId\":\"5a54e546-06cf-4bec-8ca2-f753d29c9c3f\",\"FeeAmnt\":\"0\",\"HasToken\":false,\"ISForceSendCVCForRefund\":false,\"IsRefund\":false,\"IsRefundEnabled\":true,\"IsSend\":false,\"MerchantReference\":null,\"MobileNumber\":\"410000057\",\"OriginalTxnId\":\"\",\"RRN\":null,\"ReceiptNo\":null,\"RefundButton\":0,\"RefundReason\":\"\",\"RefundSource\":\"\",\"RefundUserCreator\":\"\",\"RemainingRefundAmount\":\"500\",\"ResCodeDesc\":\"Approved\",\"STAN\":null,\"SenderName\":\"EBCsvaMER\",\"Status\":\"Approved\",\"TipAmnt\":\"0\",\"TransType\":\"Meeza Digital Receive (M)\",\"TransactionChannel\":\"Tahweel\",\"TransactionId\":\"97993\",\"TxnDateTime\":\"13\/10\/20  11:17\",\"TxnIcon\":2},{\"Amnt\":\"100\",\"AmountTrxn\":\"100\",\"CardNo\":null,\"CardType\":null,\"Currency\":\"EGP\",\"ExternalTxnId\":\"b1d3c619-3823-4ca2-ab95-fa35dfda56b6\",\"FeeAmnt\":\"0\",\"HasToken\":false,\"ISForceSendCVCForRefund\":false,\"IsRefund\":false,\"IsRefundEnabled\":true,\"IsSend\":false,\"MerchantReference\":null,\"MobileNumber\":\"410000057\",\"OriginalTxnId\":\"\",\"RRN\":null,\"ReceiptNo\":null,\"RefundButton\":0,\"RefundReason\":\"\",\"RefundSource\":\"\",\"RefundUserCreator\":\"\",\"RemainingRefundAmount\":\"100\",\"ResCodeDesc\":\"Approved\",\"STAN\":null,\"SenderName\":\"EBCsvaMER\",\"Status\":\"Approved\",\"TipAmnt\":\"0\",\"TransType\":\"Meeza Digital Receive (M)\",\"TransactionChannel\":\"Tahweel\",\"TransactionId\":\"97991\",\"TxnDateTime\":\"13\/10\/20  11:11\",\"TxnIcon\":2}]}]}";

	return SUCCESS;
}
int setQRresponse(std::string& aResp,transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer,CIBJSONMessageID aMsgID)
{

	switch(aMsgID)
	{
		case CIBJSONMSGID_GENERATEQR:
			setGenerateQRresponse(aResp,TxnDataContainer,aMsgID);
		break;
		case CIBJSONMSGID_CHCKPAYSTATUS:
			setQRCheckStatusResponse(aResp,TxnDataContainer,aMsgID);

		break;
		case CIBJSONMSGID_REFUND:
			setQRRefundResponse(aResp,TxnDataContainer,aMsgID);
			break;
		case CIBJSONMSGID_R2PAY:
			setQRReq2PayResponse(aResp,TxnDataContainer,aMsgID);
			break;
		case CIBJSONMSGID_FILTER:
					setQRDetailsResponse(aResp,TxnDataContainer,aMsgID);
					break;
		default:
			break;
	}
	return SUCCESS;
}
int Acquirer::ProcessQR(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer){
	DBGF_TRACE("CIBAcquirer ProcessQR entry");

	DBGF_TRACE("DisplayProcessing...");
	generic::StatusVC statusMsg;

	generic::StatusVC::displayWaitingStatus(tr(UI_STR_PLEASE_WAIT),
			tr(UI_STR_PLEASE_WAIT),
			tr(UI_STR_PROCESSING_MESSAGE));
//
//	AppComponents::getInstance()->getNetworkProfile()->SetCurrentMedia(AppComponents::getInstance()->getNetworkProfile()->getCFGParam(config::CONFIG_ACQUIRER_QR_MEDIA).c_str());
//
//	AppComponents::getInstance()->getNetworkProfile()->ApplyCurrentProfile();
	DL_UINT16 ReqMsgSize = 0;
	int RespMsgSize = 0;

	//DL_UINT8 RequestMessage[MSG_SIZE] = { 0 };
	std::string RequestMessage;
	std::string ResponseMessage;

	int result = 0;

	CIBJSONMessageID MsgID;

	DBGF_TRACE("msg data initialize");
	ptrAcqMsgData->Initialize();
	//memset(RequestMessage, 0, sizeof(RequestMessage));
	//memset(ResponseMessage, 0, sizeof(ResponseMessage));

	DBGF_TRACE("GetTransactionMsgID");
	if ((result = GetQRTransactionMsgID(TxnDataContainer, MsgID)) != SUCCESS)
	{
		DBGF_TRACE("Cant get msgId");
		ERROR_RETURN(result);
	}
	//MsgID = QNBJSONMSGID_UPLOADRECEIPT;
	DBGF_TRACE("MsgID %d", MsgID);

	InitCurl();
	if (NULL >= mptrCurlHnd) {
		DBGF_TRACE("before  curl_easy_perform NULL>=mptrCurlHnd");
		ERROR_RETURN(CURLE_FAILED_INIT);
	}
	DBGF_TRACE("QNB QR BuildMessage");
	if ((result = BuildQRMessage(MsgID, RequestMessage, ReqMsgSize,
			TxnDataContainer)) != SUCCESS) {
		CleanCurl();

		DBGF_TRACE("Cant build a message");

		ERROR_RETURN(result);
	}

	DBGF_TRACE("FullMessageMIGS - MessageSize %d  Message : %s", ReqMsgSize,
			RequestMessage.c_str());

	DBGF_TRACE("msg size %d", ReqMsgSize);
	if (ReqMsgSize <= 0) {
		CleanCurl();
		ERROR_RETURN(MSG_PACK_ERROR);
	}

	if (NULL >= mptrCurlHnd) {
		CleanCurl();
		DBGF_TRACE("before  curl_easy_perform NULL>=mptrCurlHnd");
		ERROR_RETURN(CURLE_FAILED_INIT);
	}
#ifdef SIMULATE_QR_RESPONSE
	setQRresponse(mCurl_Resp_data_buff,TxnDataContainer,MsgID);
#else
	struct curl_slist *list = NULL;
	list = curl_slist_append(list, "Content-Type: application/json");
	curl_easy_setopt(mptrCurlHnd, CURLOPT_HTTPHEADER, list);
	mCurl_Resp_data_buff.clear();
	curl_easy_setopt(mptrCurlHnd, CURLOPT_POSTFIELDS, RequestMessage.c_str());
	curl_easy_setopt(mptrCurlHnd, CURLOPT_POSTFIELDSIZE_LARGE,
			(curl_off_t) RequestMessage.length());
	CURLcode ret = curl_easy_perform(mptrCurlHnd);
	DBGF_TRACE("curl_easy_perform retval:%d", ret);
	curl_slist_free_all(list); /* free the list again */

	CleanCurl();
	//statusMsg.executeAsMessage();
	generic::StatusVC::displayWaitingStatus(tr(UI_STR_PLEASE_WAIT),
			tr(UI_STR_PLEASE_WAIT),
			tr(UI_STR_PROCESSING_MESSAGE));
	if (CURLE_OK != ret) {
		ProcessProtocolException(TxnDataContainer, ret);

		ERROR_RETURN(ret);
	}
#endif
	DBGF_TRACE("QR ParseResponse");
	std::map<string, std::string> lResData;
	if ((result = ParseQRResponse(MsgID, mCurl_Resp_data_buff,TxnDataContainer,lResData)) != SUCCESS){
		std::map<std::string, std::string>::iterator respIter;
		if((respIter=lResData.find(QR_FIELDS_STR[QR_Message])) == lResData.end())
			{
				DBGF_TRACE("can't find :%s",QR_FIELDS_STR[QR_Message].c_str());

			}
		else{
			TxnDataContainer.SetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT, respIter->second);
		}
		ERROR_RETURN(result);
	}

	//   DBGF_TRACE("AnalysePaymentResponse");
//Adding MsgID to AnalyseQRResponse to be able to save the system refrence in a diffrent tag depends on the Trx Type //--EMAD--171220--
	if ((result = AnalyseQRResponse(MsgID,TxnDataContainer,lResData)) != SUCCESS) {
		DBGF_TRACE("QR AnalysePaymentResponse failed ");
//		   TxnDataContainer.SetDataString(TAG_TXN_HOST_RESPONSE_DISPLAY_TEXT, "TRANSACTION DECLINED");
//		   TxnDataContainer.SetDataString(TAG_TXN_HOST_RESPONSE_RECEIPT_TEXT, "TRANSACTION DECLINED");
		std: string addtext;
		TxnDataContainer.GetDataString(TAG_UPG_Message,
				addtext);
		if(addtext!="null")
		TxnDataContainer.SetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT,
				addtext);
		//--moved to financialtransactionreceipt class
//		   std::string ReceiptStatusTXT=tr(UI_STR_TRAN_DECLINED);
//		   Translation::setLocale(1);
//		   ReceiptStatusTXT+="\r\n";
//		   ReceiptStatusTXT+=tr(UI_STR_TRAN_DECLINED);
//		   Translation::setLocale(0);
//		   TxnDataContainer.SetDataString(TAG_TXN_RECEIPT_STATUS_TEXT, ReceiptStatusTXT);
		ERROR_RETURN(result);
	}
	DBGF_TRACE("QR ProcessQR done");
	return SUCCESS;
}
int CURL_debug_callback(CURL *handle, curl_infotype type, char *data,
		size_t size, void *userdata) {
	DBGF_TRACE("libcurl debug_callback start");
	char* data_buff = (char*) malloc(size + 1);
	memset(data_buff, 0, size + 1);
	memcpy(data_buff, data, size);
	switch (type) {
	case CURLINFO_HEADER_IN: /* 1 */
		DBGF_TRACE("curl_infotype :%s", "*************CURLINFO_HEADER_IN");
		break;
	case CURLINFO_HEADER_OUT: /* 2 */
		DBGF_TRACE("curl_infotype :%s", "*************CURLINFO_HEADER_OUT");
		break;
	case CURLINFO_DATA_IN: /* 3 */
		DBGF_TRACE("curl_infotype :%s", "*************CURLINFO_DATA_IN");
		((Acquirer*) userdata)->AddCurlRespData(std::string(data_buff));
		break;
	case CURLINFO_DATA_OUT: /* 4 */
		DBGF_TRACE("curl_infotype :%s", "*************CURLINFO_DATA_OUT");
		break;
	case CURLINFO_SSL_DATA_IN: /* 5 */
		DBGF_TRACE("curl_infotype :%s", "*************CURLINFO_SSL_DATA_IN");
		break;
	case CURLINFO_SSL_DATA_OUT: /* 6 */
		DBGF_TRACE("curl_infotype :%s", "*************CURLINFO_SSL_DATA_OUT");
		break;
	case CURLINFO_TEXT:
		DBGF_TRACE("curl_infotype :%s", "*************CURLINFO_TEXT");
		//generic::AlertMessageViewController::displayStatus("Uploading Receipt image", data_buff);
		break;
	}

	DBGF_TRACE("data  :%s", data_buff);
	free(data_buff);

	DBGF_TRACE("libcurl debug_callback end");
	return 0;
}
curl_socket_t QR_opensocket_callback(void *clientp,//datacontainer
curlsocktype purpose,
struct curl_sockaddr *address){

	Acquirer* acquirer =(Acquirer*) AppComponents::getInstance()->getCIBAcquirer();
	if((!acquirer) || (!clientp))
		return CURL_SOCKET_BAD;
	transaction::GenericDataContainer* pGenericDataContainer=(transaction::GenericDataContainer*) clientp;
//	int result = acquirer->ConnectAsync(*pGenericDataContainer);
	int result = acquirer->ConnectAsyncWait(*pGenericDataContainer,common::ActiveMediaModes::UPG);
	if (result != SUCCESS){//(result == HOST_COMM_CONNECT_ERROR) {

		return CURL_SOCKET_BAD;
	}
	int lSocket=acquirer->Host->GetSocketID();
	if(-1== lSocket)
		return CURL_SOCKET_BAD;
	return lSocket;

}
int QR_closesocket_callback(void *clientp, curl_socket_t item){

	Acquirer* acquirer =(Acquirer*) AppComponents::getInstance()->getCIBAcquirer();
	if((!acquirer) || (!clientp))
		return 0;
	transaction::GenericDataContainer* pGenericDataContainer=(transaction::GenericDataContainer*) clientp;
	int result = acquirer->Disconnect();

	return 0;

}
int QR_sockopt_callback(void *clientp,
curl_socket_t curlfd,
curlsocktype purpose){
	return CURL_SOCKOPT_OK;
}
size_t CURL_write_callback(char *ptr, size_t size, size_t nmemb,
		void *userdata) {

	DBGF_TRACE("libcurl write_callback start");
	char* data_buff = (char*) malloc((size * nmemb) + 1);
	memset(data_buff, 0, size + 1);
	memcpy(data_buff, ptr, size * nmemb);

	DBGF_TRACE("************data  :%s", data_buff);
	free(data_buff);

	DBGF_TRACE("libcurl write_callback end");
	// tell curl how many bytes we handled
	return size * nmemb;
}
int Acquirer::InitCurl() {
	CURL *hnd = NULL;
	hnd = curl_easy_init();
	if (hnd <= 0) {
		DBGF_TRACE("curl_easy_init Failed!!!!");
		ERROR_RETURN(common::commInitError);
	}
	mptrCurlHnd = hnd;
	DBGF_TRACE("curl_easy_init done");
}
int Acquirer::CleanCurl() {
	if (NULL != mptrCurlHnd)
		curl_easy_cleanup(mptrCurlHnd);
	mptrCurlHnd = NULL;
}
int Acquirer::GetQRTransactionMsgID(
		GenericDataContainer /*[in]*/TxnDataContainer, CIBJSONMessageID &ID) {
	int txnType = common::UNDEFINED;
	TxnDataContainer.GetDataInt(TAG_TXN_TRN_TYPE, txnType);
	switch (txnType) {
	case common::UPG_GEN_QR:
		ID = CIBJSONMSGID_GENERATEQR;
		break;
	case common::UPG_CHCKPAYMENT:
		ID = CIBJSONMSGID_CHCKPAYSTATUS;
		break;
	case common::UPG_REFUND:
		ID = CIBJSONMSGID_REFUND;
		break;
	case common::UPG_R2PAY:
		ID = CIBJSONMSGID_R2PAY;
		break;
	case common::UPG_FILTER_TRX:
			ID = CIBJSONMSGID_FILTER;
			break;
	default:
		ERROR_RETURN(MSG_ID_NOT_SUPPORTED_ERROR);
		;
	}
	return SUCCESS;
}
curl_socket_t RM_opensocket_callback(void *clientp,//datacontainer
curlsocktype purpose,
struct curl_sockaddr *address){

	Acquirer* acquirer =(Acquirer*) AppComponents::getInstance()->getCIBAcquirer();
		if((!acquirer) || (!clientp))
			return CURL_SOCKET_BAD;

	int lSocket=acquirer->Host->GetSocketID();
	if(-1== lSocket)
		return CURL_SOCKET_BAD;


	return lSocket;

}
int RM_closesocket_callback(void *clientp, curl_socket_t item){

	Acquirer* acquirer =(Acquirer*) AppComponents::getInstance()->getCIBAcquirer();
	if((!acquirer) || (!clientp))
		return 0;
	transaction::GenericDataContainer* pGenericDataContainer=(transaction::GenericDataContainer*) clientp;
	int result = acquirer->Disconnect();

	return 0;

}
int RM_sockopt_callback(void *clientp,
curl_socket_t curlfd,
curlsocktype purpose){
	return CURL_SOCKOPT_OK;
}
//MPGS
curl_socket_t MPGS_opensocket_callback(void *clientp,	//datacontainer
		curlsocktype purpose, struct curl_sockaddr *address) {

	Acquirer* acquirer =
			(Acquirer*) AppComponents::getInstance()->getCIBAcquirer();
	if ((!acquirer) || (!clientp))
		return CURL_SOCKET_BAD;
	transaction::GenericDataContainer* pGenericDataContainer =
			(transaction::GenericDataContainer*) clientp;
//	int result = acquirer->ConnectAsync(*pGenericDataContainer);
	int result = acquirer->ConnectAsyncWait(*pGenericDataContainer,common::ActiveMediaModes::MPGS);
	if (result != SUCCESS) {	//(result == HOST_COMM_CONNECT_ERROR) {

		return CURL_SOCKET_BAD;
	}
	int lSocket = acquirer->Host->GetSocketID();
	if (-1 == lSocket)
		return CURL_SOCKET_BAD;
	return lSocket;

}
int MPGS_closesocket_callback(void *clientp, curl_socket_t item) {

	Acquirer* acquirer =
			(Acquirer*) AppComponents::getInstance()->getCIBAcquirer();
	if ((!acquirer) || (!clientp))
		return 0;
	transaction::GenericDataContainer* pGenericDataContainer =
			(transaction::GenericDataContainer*) clientp;
	int result = acquirer->Disconnect();

	return 0;

}
int MPGS_sockopt_callback(void *clientp, curl_socket_t curlfd,
		curlsocktype purpose) {
	return CURL_SOCKOPT_OK;
}
/////////////////////////////////////////////////////////////
int Acquirer::BuildQRMessage(CIBJSONMessageID MsgID,
		std::string& MessageBuf, DL_UINT16& MessageSize,
		GenericDataContainer& /*[in,out]*/TxnDataContainer) {
	DBGF_TRACE("inside BuildUploadReceiptMessage");
	CIBJSONBitmapDef* BmpDef = NULL;
	int result = 0;
	DL_UINT16 HeaderSize = 0;
	bool EncryptionEnabled = false;

	AcquirerMessageDataConfigParams defaultConfigParams; // Sets default config data in constructor
	defaultConfigParams.FetchAcquirerMessageDataConfigParams(); //--HSHM--190418--

	_MessagePacker::JSONMessagePacker lMsgPacker(QR_FIELDS_STR);

	QRMessageData lMsgData(defaultConfigParams);

	lMsgData.setTransactionDataContainer(&TxnDataContainer);
	lMsgPacker.SetAcquirerMessageData(
			(_MessagePacker::JSONMessagePacker::IAcquirerMessageData*) &lMsgData);

	DBGF_TRACE("GetBitmapDef...");
	if ((result = GetBitmapDef(MsgID, &BmpDef)) != SUCCESS) {
		DBGF_TRACE("GetBitmapDef failed");
		ERROR_RETURN(result);
	}

//	std::string privacyLevel = "N";
//	privacyLevel = m_configParams.privacyLevel;
//	if ("F" == privacyLevel) {
//		EncryptionEnabled = true;
//	}

	//  ptrAcqMsgData->setMessageParams(&MessageDef);



	EncryptionEnabled = false;
	//curl_easy_setopt(mptrCurlHnd, CURLOPT_URL, "https://192.168.160.231:8081/portal/API/Portal/Start");
	//curl_easy_setopt(mptrCurlHnd, CURLOPT_URL, "https://196.219.199.83:8081/portal/API/Portal/Start");
	//std::string lUPG_Url("https://196.43.201.47:4006/cube/paylink.svc/api/");
	std::string lUPG_Url("https://196.168.160.10:1234/cube/paylink.svc/api/");
	switch(MsgID)
	{
	case CIBJSONMSGID_GENERATEQR:
		lUPG_Url+="GenerateQR";
		break;
	case CIBJSONMSGID_CHCKPAYSTATUS:
		lUPG_Url+="CheckTxnStatus";
		break;
	case CIBJSONMSGID_REFUND:
		lUPG_Url+="RefundTransaction";
		break;
	case CIBJSONMSGID_R2PAY:
		lUPG_Url+="RequestToPay";
		break;
	case CIBJSONMSGID_FILTER:
		lUPG_Url+="FilterTransactions";
		break;

	}
	curl_easy_setopt(mptrCurlHnd, CURLOPT_URL,lUPG_Url.c_str());
			//"https://196.43.201.47:4006/cube/paylink.svc/api/GenerateQR");
	curl_easy_setopt(mptrCurlHnd, CURLOPT_USERAGENT, "POS");
	curl_easy_setopt(mptrCurlHnd, CURLOPT_MAXREDIRS, 50L);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_HTTP_VERSION,
			(long) CURL_HTTP_VERSION_2_0);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_USE_SSL, CURLUSESSL_TRY);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_SSL_VERIFYPEER, 0L);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_SSL_VERIFYHOST, 0L);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_SSL_VERIFYSTATUS, 0L);

//	curl_easy_setopt(mptrCurlHnd, CURLOPT_INTERFACE, "ppp1");
//	std::string lGPRS_IP;
//	Asq_getGPRSIP(lGPRS_IP);
//	if(lGPRS_IP.length()>0)
//	{
//		curl_easy_setopt(mptrCurlHnd, CURLOPT_INTERFACE, lGPRS_IP.c_str());
//	}

	curl_easy_setopt(mptrCurlHnd, CURLOPT_OPENSOCKETFUNCTION, QR_opensocket_callback);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_OPENSOCKETDATA,&TxnDataContainer);

	curl_easy_setopt(mptrCurlHnd, CURLOPT_CLOSESOCKETFUNCTION, QR_closesocket_callback);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_SOCKOPTFUNCTION, QR_sockopt_callback);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_VERBOSE, 1L);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_TCP_KEEPALIVE, 0L);

	curl_easy_setopt(mptrCurlHnd, CURLOPT_DEBUGDATA, this);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_DEBUGFUNCTION, CURL_debug_callback);
//	curl_easy_setopt(mptrCurlHnd, CURLOPT_WRITEFUNCTION, CURL_write_callback);
//	curl_easy_setopt(mptrCurlHnd, CURLOPT_WRITEDATA, this);

	result = lMsgPacker.Pack(*BmpDef->ReqParams, MessageBuf, &MessageSize);
	if (result != SUCCESS) {
		DBGF_TRACE("Pack failed");
		MessageSize = 0;
		ERROR_RETURN(result);
	}

/*
	//-is flow allowed for card
		std::string lisLogON="0";
	//	unsigned char ch_hex=0;
	AppComponents::getInstance()->getConfig()->get(CONFIG_TERMINAL_LOGGING_ENABLED,lisLogON);

		//ISO log of request
		std::map<string, std::string> lReqData;
		std::string lTrxName;
		lMsgData.GetRequestData(lReqData);
		TxnDataContainer.GetDataString(TAG_TXN_TRN_NAME,lTrxName);
		if ("1"==lisLogON)
			{
		lMsgPacker.DumpQRLog(lReqData,lTrxName);
	   }*/
	MessageSize += HeaderSize;

	return SUCCESS;

}
int Acquirer::ParseQRResponse(CIBJSONMessageID ID, std::string aMessageBuf,
		GenericDataContainer& /*[in,out]*/TxnDataContainer,std::map<string, std::string>& aResData) {
	int result = 0;
	std::string lTrxName;
	CIBJSONBitmapDef* BmpDef = NULL;
	bool EncryptionEnabled = false;

	if ((aMessageBuf.length() == 0) || (ptrMsgPacker == NULL)
			|| (ptrAcqMsgData == NULL)) {
		DBGF_TRACE("Parse Response Failure - NULL pointer");
		ERROR_RETURN(MSG_BUFFER_NULL_ERROR);
	}

	if ((result = GetBitmapDef(ID, &BmpDef)) != SUCCESS)
		ERROR_RETURN(result);

//	std::string privacyLevel = "N";
//	privacyLevel = m_configParams.privacyLevel;
//	if ("F" == privacyLevel) {
//		EncryptionEnabled = true;
//	}
	EncryptionEnabled = false;

	/*((EncryptionEnabled) &&((result = DecryptData(MessageBuf, MessageSize)) != SUCCESS))
	 ERROR_RETURN(result);
	 */
	DBGF_TRACE("Message After Decryption: %d", aMessageBuf.length());
	utility::util::printHexLog((unsigned char*) aMessageBuf.c_str(), aMessageBuf.length());
	/*
	 if (!kiReady)
	 {
	 DBGF_WARN("Missing KI. Skip verifying MAC...");
	 }
	 else
	 {
	 DBGF_TRACE("Verifying MAC...");
	 if((BmpDef->MACEnabled) &&
	 ((result = VerifyMAC(&MessageBuf[MSG_HEADER_LENGTH], MessageSize - MSG_HEADER_LENGTH)) !=SUCCESS))
	 ERROR_RETURN(result);
	 }
	 */
	AcquirerMessageDataConfigParams defaultConfigParams; // Sets default config data in constructor
	defaultConfigParams.FetchAcquirerMessageDataConfigParams(); //--HSHM--190418--

	_MessagePacker::JSONMessagePacker lMsgPacker(QR_FIELDS_STR);

	QRMessageData lMsgData(defaultConfigParams);

	lMsgData.setTransactionDataContainer(&TxnDataContainer);
	lMsgPacker.SetAcquirerMessageData(
			(_MessagePacker::JSONMessagePacker::IAcquirerMessageData*) &lMsgData);

	if ((result = lMsgPacker.UnPack(*BmpDef->RspParams,
			(uint8_t*)aMessageBuf.c_str(),
			(uint16_t)aMessageBuf.length())) != SUCCESS)
		ERROR_RETURN(result);

	lMsgData.GetResponseData(aResData);

	return SUCCESS;
}
int Acquirer::AnalyseQRResponse(CIBJSONMessageID ID,
		GenericDataContainer& /*[out]*/TxnDataContainer,std::map<std::string,std::string> &aResData) {
	int result = 0;
	std::map<std::string, std::string>::iterator respIter;

	DBGF_TRACE("CIB AnalyseQRResponse...");

	std::string aDatabuff;

///////////////////////////////////////////////////////////////////////////////////////////
	if((respIter=aResData.find(QR_FIELDS_STR[QR_Message])) == aResData.end())
		{
			DBGF_TRACE("can't find :%s",QR_FIELDS_STR[QR_Message].c_str());

		}
	else{
		TxnDataContainer.SetDataString(TAG_UPG_Message, respIter->second);
	}
///////////////////////////////////////////////////////////////////////////////////////////
	if((respIter=aResData.find(QR_FIELDS_STR[QR_Success])) == aResData.end())
		{
			DBGF_TRACE("ReqData.find(TAG_UPG_Success)");
					ERROR_RETURN(BASE_RESPONSE_VALIDATION_ERROR);
		}
//	for (std::map<std::string, std::string>::iterator Iter=aResData.begin();Iter!=aResData.end();Iter++)
//	{
//		aDatabuff.clear();
//		if((TAG_FOUND==TxnDataContainer.GetDataString(Iter->first, aDatabuff))&&(Iter->second!=aDatabuff))
//		{
//
//			DBGF_TRACE("QNB AnalyseQRResponse...  field %s req value:%s  doesn't match res value:%s",Iter->first.c_str(),aDatabuff.c_str(),Iter->second.c_str());
//
//			//IGNORE FOR NOW
//		//	ERROR_RETURN(QNB_BASE_RESPONSE_VALIDATION_ERROR);
//		}
//		//else{
//		DBGF_TRACE("QNB AnalyseQRResponse...  set field %s to container value:%s res value:%s",Iter->first.c_str(),aDatabuff.c_str(),Iter->second.c_str());
//
//			TxnDataContainer.SetDataString(Iter->first, Iter->second);
//		//}
//	}

	    TxnDataContainer.SetDataString(TAG_UPG_Success, respIter->second);
		if(respIter->second=="true")
		{
			DBGF_TRACE("case 00");
			DBGF_TRACE("In AnalyseTransactionResponse with success Code:%s", respIter->second.c_str());
			TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_APPROVED); //Success
			TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS, common::APPROVED);
		}
		else
		{
			DBGF_TRACE("declined");
			TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_DECLINED); //Failure
			TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS, common::DECLINED);
		}


		if((respIter=aResData.find(QR_FIELDS_STR[QR_AmountTrxn])) == aResData.end())
			{
				DBGF_TRACE("can't find :%s",QR_FIELDS_STR[QR_AmountTrxn].c_str());

			}
		else{
			TxnDataContainer.SetDataString(TAG_UPG_AmountTrxn, respIter->second);
		}

		if((respIter=aResData.find(QR_FIELDS_STR[QR_Currency])) == aResData.end())
			{
				DBGF_TRACE("can't find :%s",QR_FIELDS_STR[QR_Currency].c_str());

			}
		else{
			TxnDataContainer.SetDataString(TAG_UPG_Currency, respIter->second);
		}


		if((respIter=aResData.find(QR_FIELDS_STR[QR_MerchantReference])) == aResData.end())
			{
				DBGF_TRACE("can't find :%s",QR_FIELDS_STR[QR_MerchantReference].c_str());

			}
		else{
			TxnDataContainer.SetDataString(TAG_UPG_MerchantReference, respIter->second);
		}

/////////////////////////////////////////////////////////////////////////////////////////////
		if((respIter=aResData.find(QR_FIELDS_STR[QR_TahweelQR])) == aResData.end())
			{
				DBGF_TRACE("can't find :%s",QR_FIELDS_STR[QR_TahweelQR].c_str());

			}
		else{
			TxnDataContainer.SetDataString(TAG_UPG_TahweelQR, respIter->second);
		}
//////////////////////////////////////////////////////////////////////////////////////////
		if((respIter=aResData.find(QR_FIELDS_STR[QR_mVisaQR])) == aResData.end())
			{
				DBGF_TRACE("can't find :%s",QR_FIELDS_STR[QR_mVisaQR].c_str());

			}
		else{
			TxnDataContainer.SetDataString(TAG_UPG_mVisaQR, respIter->second);
		}
//////////////////////////////////////////////////////////////////////////////////////////
		if((respIter=aResData.find(QR_FIELDS_STR[QR_MerchantId])) == aResData.end())
			{
				DBGF_TRACE("can't find :%s",QR_FIELDS_STR[QR_MerchantId].c_str());

			}
		else{
			TxnDataContainer.SetDataString(TAG_UPG_MerchantId, respIter->second);
		}
/////////////////////////////////////////////////////////////////////////////////////////
		if((respIter=aResData.find(QR_FIELDS_STR[QR_TerminalId])) == aResData.end())
			{
				DBGF_TRACE("can't find :%s",QR_FIELDS_STR[QR_TerminalId].c_str());

			}
		else{
			TxnDataContainer.SetDataString(TAG_UPG_TerminalId, respIter->second);
		}
/////////////////////////////////////////////////////////////////////////////////////////
		if((respIter=aResData.find(QR_FIELDS_STR[QR_Validity])) == aResData.end())
			{
				DBGF_TRACE("can't find :%s",QR_FIELDS_STR[QR_Validity].c_str());

			}
		else{
			TxnDataContainer.SetDataString(TAG_UPG_Validity, respIter->second);
		}
////////////////////////////////////////////////////////////////////////////////////////
		if((respIter=aResData.find(QR_FIELDS_STR[QR_LoyaltyNumber])) == aResData.end())
			{
				DBGF_TRACE("can't find :%s",QR_FIELDS_STR[QR_LoyaltyNumber].c_str());

			}
		else{
			TxnDataContainer.SetDataString(TAG_UPG_LoyaltyNumber, respIter->second);
		}
/////////////////////////////////////////////////////////////////////////////////////////
		if((respIter=aResData.find(QR_FIELDS_STR[QR_CustomerLabel])) == aResData.end())
			{
				DBGF_TRACE("can't find :%s",QR_FIELDS_STR[QR_CustomerLabel].c_str());

			}
		else{
			TxnDataContainer.SetDataString(TAG_UPG_CustomerLabel, respIter->second);
		}
/////////////////////////////////////////////////////////////////////////////////////////
		if((respIter=aResData.find(QR_FIELDS_STR[QR_PurposeOfTransaction])) == aResData.end())
			{
				DBGF_TRACE("can't find :%s",QR_FIELDS_STR[QR_PurposeOfTransaction].c_str());

			}
		else{
			TxnDataContainer.SetDataString(TAG_UPG_PurposeOfTransaction, respIter->second);
		}
//////////////////////////////////////////////////////////////////////////////////////////
		if((respIter=aResData.find(QR_FIELDS_STR[QR_BillNumber])) == aResData.end())
			{
				DBGF_TRACE("can't find :%s",QR_FIELDS_STR[QR_BillNumber].c_str());

			}
		else{
			TxnDataContainer.SetDataString(TAG_UPG_BillNumber, respIter->second);
		}
//////////////////////////////////////////////////////////////////////////////////////////
		if((respIter=aResData.find(QR_FIELDS_STR[QR_TxnDate])) == aResData.end())
			{
				DBGF_TRACE("can't find :%s",QR_FIELDS_STR[QR_TxnDate].c_str());

			}
		else{
			TxnDataContainer.SetDataString(TAG_UPG_TxnDate, respIter->second);
		}

///////////////////////////////////////////////////////////////////////////////////////////

		if((respIter=aResData.find(QR_FIELDS_STR[QR_ISOQR])) == aResData.end())
			{
				DBGF_TRACE("can't find :%s",QR_FIELDS_STR[QR_ISOQR].c_str());

			}
		else{
			TxnDataContainer.SetDataString(TAG_UPG_ISOQR, respIter->second);
		}
///////////////////////////////////////////////////////////////////////////////////////////
		if((respIter=aResData.find(QR_FIELDS_STR[QR_MName])) == aResData.end())
			{
				DBGF_TRACE("can't find :%s",QR_FIELDS_STR[QR_MName].c_str());

			}
		else{
			TxnDataContainer.SetDataString(TAG_UPG_MName, respIter->second);
		}
///////////////////////////////////////////////////////////////////////////////////////////
		if((respIter=aResData.find(QR_FIELDS_STR[QR_SystemReference])) == aResData.end())
			{
				DBGF_TRACE("can't find :%s",QR_FIELDS_STR[QR_SystemReference].c_str());

			}
		else{

			if (ID ==CIBJSONMSGID_CHCKPAYSTATUS ) // in case of paid success , save SysRef as refund ID //--EMAD--171220--
			{
				TxnDataContainer.SetDataString(TAG_UPG_QR_TXN_SysRef_ToRefund, respIter->second);
			}
			else
			TxnDataContainer.SetDataString(TAG_UPG_SystemReference, respIter->second);

		}
///////////////////////////////////////////////////////////////////////////////////////////
		if((respIter=aResData.find(QR_FIELDS_STR[QR_NetworkReference])) == aResData.end())
			{
				DBGF_TRACE("can't find :%s",QR_FIELDS_STR[QR_NetworkReference].c_str());

			}
		else{
			TxnDataContainer.SetDataString(TAG_UPG_NetworkReference, respIter->second);
		}
//////////////////////////////////////////////////////////////////////////////////////////
		if((respIter=aResData.find(QR_FIELDS_STR[QR_RefundReason])) == aResData.end())
			{
				DBGF_TRACE("can't find :%s",QR_FIELDS_STR[QR_RefundReason].c_str());

			}
		else{
			TxnDataContainer.SetDataString(TAG_UPG_RefundReason, respIter->second);
		}
/////////////////////////////////////////////////////////////////////////////////////////
		if((respIter=aResData.find(QR_FIELDS_STR[QR_ReceiverAccountNumber])) == aResData.end())
			{
				DBGF_TRACE("can't find :%s",QR_FIELDS_STR[QR_ReceiverAccountNumber].c_str());

			}
		else{
			TxnDataContainer.SetDataString(TAG_UPG_ReceiverAccountNumber, respIter->second);
		}
/////////////////////////////////////////////////////////////////////////////////////////
		if((respIter=aResData.find(QR_FIELDS_STR[QR_ReceiverName])) == aResData.end())
			{
				DBGF_TRACE("can't find :%s",QR_FIELDS_STR[QR_ReceiverName].c_str());

			}
		else{
			TxnDataContainer.SetDataString(TAG_UPG_ReceiverName, respIter->second);
		}
/////////////////////////////////////////////////////////////////////////////////////////
		if((respIter=aResData.find(QR_FIELDS_STR[QR_ReceiverScheme])) == aResData.end())
			{
				DBGF_TRACE("can't find :%s",QR_FIELDS_STR[QR_ReceiverScheme].c_str());

			}
		else{
			TxnDataContainer.SetDataString(TAG_UPG_ReceiverScheme, respIter->second);
		}
/////////////////////////////////////////////////////////////////////////////////////////
		if((respIter=aResData.find(QR_FIELDS_STR[QR_MobileNumber])) == aResData.end())
			{
				DBGF_TRACE("can't find :%s",QR_FIELDS_STR[QR_MobileNumber].c_str());

			}
		else{
			TxnDataContainer.SetDataString(TAG_UPG_MobileNumber, respIter->second);
		}
/////////////////////////////////////////////////////////////////////////////////////////
		if((respIter=aResData.find(QR_FIELDS_STR[QR_IsPaid])) == aResData.end())
			{
				DBGF_TRACE("can't find :%s",QR_FIELDS_STR[QR_IsPaid].c_str());

			}
		else{
			TxnDataContainer.SetDataString(TAG_UPG_IsPaid, respIter->second);
		}
/////////////////////////////////////////////////////////////////////////////////////////
		if((respIter=aResData.find(QR_FIELDS_STR[QR_PaidThrough])) == aResData.end())
			{
				DBGF_TRACE("can't find :%s",QR_FIELDS_STR[QR_PaidThrough].c_str());

			}
		else{
			TxnDataContainer.SetDataString(TAG_UPG_PaidThrough, respIter->second);
			std::string lTxnName;
			TxnDataContainer.GetDataString(TAG_TXN_TRN_NAME,lTxnName);
			/*if(respIter->second=="Tahweel")
			{
				TxnDataContainer.SetDataString(TAG_TXN_TRN_NAME,tr(UI_STR_UPG_MEEZA)+" "+lTxnName);
			}
			else if(respIter->second=="mVisa")
			{
				TxnDataContainer.SetDataString(TAG_TXN_TRN_NAME,tr(UI_STR_UPG_MEEZA)+" "+lTxnName);
			}*/

			std::string name = lTxnName; //--Remove "QR" which was at the beginning of the trx type //--EMAD--171220--
			TxnDataContainer.SetDataString(TAG_TXN_TRN_NAME,name);
		}
////////////////////////////////////////////////////////////////////////////////////////
		if((respIter=aResData.find(QR_FIELDS_STR[QR_Payer])) == aResData.end())
			{
				DBGF_TRACE("can't find :%s",QR_FIELDS_STR[QR_Payer].c_str());

			}
		else{
			TxnDataContainer.SetDataString(TAG_UPG_Payer, respIter->second);
		}
/////////////////////////////////////////////////////////////////////////////////////////
		if((respIter=aResData.find(QR_FIELDS_STR[QR_PayerName])) == aResData.end())
			{
				DBGF_TRACE("can't find :%s",QR_FIELDS_STR[QR_PayerName].c_str());

			}
		else{
			TxnDataContainer.SetDataString(TAG_UPG_PayerName, respIter->second);
		}
/////////////////////////////////////////////////////////////////////////////////////////
		if((respIter=aResData.find(QR_FIELDS_STR[QR_Scheme])) == aResData.end())
			{
				DBGF_TRACE("can't find :%s",QR_FIELDS_STR[QR_Scheme].c_str());

			}
		else{
			TxnDataContainer.SetDataString(TAG_UPG_Scheme, respIter->second);
		}
/////////////////////////////////////////////////////////////////////////////////////////
		if((respIter=aResData.find(QR_FIELDS_STR[QR_SystemTxnId])) == aResData.end())
			{
				DBGF_TRACE("can't find :%s",QR_FIELDS_STR[QR_SystemTxnId].c_str());

			}
		else{
			TxnDataContainer.SetDataString(TAG_UPG_SystemTxnId, respIter->second);
		}
////////////////////////////////////////////////////////////////////////////////////////
		if((respIter=aResData.find(QR_FIELDS_STR[QR_IsTahweelQR])) == aResData.end())
			{
				DBGF_TRACE("can't find :%s",QR_FIELDS_STR[QR_IsTahweelQR].c_str());

			}
		else{
			TxnDataContainer.SetDataString(TAG_UPG_QR_IsTahweelQR, respIter->second);
		}
//////////////////////////////////////////////////////////////////////////////////////////
		if((respIter=aResData.find(QR_FIELDS_STR[QR_IsmVisaQR])) == aResData.end())
			{
				DBGF_TRACE("can't find :%s",QR_FIELDS_STR[QR_IsmVisaQR].c_str());

			}
		else{
			TxnDataContainer.SetDataString(TAG_UPG_QR_IsmVisaQR, respIter->second);
		}
//////////////////////////////////////////////////////////////////////////////////////////
		  	  		if((respIter=aResData.find(QR_FIELDS_STR[QR_Transactions])) == aResData.end())
		  	  			{
		  	  				DBGF_TRACE("can't find :%s",QR_FIELDS_STR[QR_Transactions].c_str());

		  	  			}
		  	  		else{
		  	  			TxnDataContainer.SetDataString(TAG_UPG_Transactions, respIter->second);
		  	  		}

	//UpdateConfigState();

	//UpdateRKILogonState();

	int txnStatus = common::UNKNOWN;
	TxnDataContainer.GetDataInt(TAG_TXN_TRN_STATUS, txnStatus);
	bool failed = false;
	if (txnStatus != common::DECLINED) {
		failed = false;
	} else {
		failed = true;
	}

	// Reset reversal flag
	long txnInfo = 0L;
	TxnDataContainer.GetDataLong(TAG_TXN_INFO, txnInfo);

	txnInfo &= ~TXN_INFO_REVERSAL;
	TxnDataContainer.SetDataLong(TAG_TXN_INFO, txnInfo);

	TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATE, common::HOST_COMM_COMPLETE);

	if (failed)
		return 3;

	return SUCCESS;
}
void Acquirer::setConnectedIP(std::string ip){
	connectedIP = ip;
}

std::string Acquirer::getConnectedIP(){
	if(connectedIP.length()>0)
		return connectedIP;
	return "";
}

void Acquirer::setConnectedPort(std::string port){
	connectedPort = port;
}

std::string Acquirer::getConnectedPort(){
	if(connectedPort.length()>0)
		return connectedPort;
	return "";
}


void Acquirer::AttachAvailableNetworkInterfaces(){
/*	{
		com_ErrorCodes  com_errno;
		int features= 0;
		if((0==com_GetDevicePropertyInt(COM_PROP_SUPPORTED_FEATURES_3  ,&features,&com_errno))&&
							( features & COM_FEATURE3_AUTO_RECONNECT )){
							DBGF_TRACE("RC ON");
							}else{
							DBGF_TRACE("RC OFF");
							}
	}*/


	int lInterfaces=0;
    std::string lNetworkPath;
	com_ErrorCodes com_errno;
	if(!AppComponents::getInstance()->getConfig()->get(CONFIG_ACQUIRER_NETWORK_PROFILE_PATH,lNetworkPath))
	{
		return;
	}
	std::stringstream ss;
	if(0==com_GetDevicePropertyInt(COM_PROP_SUPP_INTERFACES ,&lInterfaces,&com_errno)){
		if(lInterfaces&COM_FEATURE1_LAN_1){  /*!< LAN 1 / ETH0: the main Ethernet interface */
			ss.str("");
			ss << "infosvc@" <<  AppComponents::getInstance()->getConfig()->getDB_File_Name_Comm() << "@" <<lNetworkPath+"ETH";
			generic::StatusVC::displaySplashScreen("Initializing Ethernet.", 80);
			DBGF_TRACE("AttachAvailableNetworkInterfaces  :%s",ss.str().c_str());
			AttachNetworkInterface(COM_INTERFACE_ETH0, ss.str());
		}
		if( (lInterfaces&	COM_FEATURE1_GPRS)||  /*!< GSM / GPRS */
				(lInterfaces&	COM_FEATURE1_UMTS)||  /*!< 3G: UMTS */
				(lInterfaces& COM_FEATURE1_4G_LTE)/*!< 4G LTE */){

			generic::StatusVC::displaySplashScreen("Initializing GPRS...", 90);

			AppComponents::getInstance()->getNetworkProfile()->WaitForSIMState();

			//check if powered on
			com_DevicePowerMode lPowerMode=com_DevicePowerMode::COM_DEVICE_POWER_ON;
			com_ErrorCodes  com_errno;
			if((0==com_PowerModeStatus(com_Device::COM_DEVICE_MOBILE,&lPowerMode,&com_errno))&&
					(COM_ERR_NONE ==com_errno)/*&&
					(lPowerMode!=com_DevicePowerMode::COM_DEVICE_POWER_ON)*/){

				while((lPowerMode!=com_DevicePowerMode::COM_DEVICE_POWER_ON)){
					DBGF_TRACE("AttachAvailableNetworkInterfaces  mobile device is off");
					com_PowerModeSet	(	com_Device::COM_DEVICE_MOBILE,
							com_DevicePowerMode::COM_DEVICE_POWER_ON ,&com_errno);
					if(COM_ERR_NONE !=com_errno){
						generic::AlertMessageViewController::displayError("Fatal error ", std::string("Failed to power on the modem HW! please restart and try again ")+com_GetErrorString(com_errno));
						platform::PlatformDependencyOwner::getStub().sleep(2000);
						vfisysinfo::sysReboot();
					}
				}
			}

			DBGF_TRACE("AttachAvailableNetworkInterfaces  mobile device is on");
			int retVal=0;
			int features= 0;
			if((0==com_GetDevicePropertyInt(COM_PROP_SUPPORTED_FEATURES_1 ,&features,&com_errno))&&
					( features & COM_FEATURE1_DUAL_SIM)&&
					(COM_GPRS_SIM_NOT_PRESENT==AppComponents::getInstance()->getNetworkProfile()->WaitForSIMState())){

				int selectedSIM= COM_SIM_SLOT_CURRENT;
				retVal = com_GetDevicePropertyInt(COM_PROP_SELECT_SIM_SLOT ,&selectedSIM,&com_errno);
				DBGF_TRACE("Current SIM %d, %d",selectedSIM,com_errno);
				if(retVal ==0){
					int targetSIM=(selectedSIM==COM_SIM_SLOT_2)?COM_SIM_SLOT_1:COM_SIM_SLOT_2;
					generic::StatusVC::displayWaitingStatus("SWITCHING",tr(UI_STR_PLEASE_WAIT),"Switching from SIM "+utility::inttostr(selectedSIM)+" to SIM "+utility::inttostr(targetSIM));
					if(0==com_SetDevicePropertyInt(COM_PROP_SELECT_SIM_SLOT ,targetSIM,&com_errno)){
						AppComponents::getInstance()->getNetworkProfile()->WaitForSIMState();
					}
				}
			}

			int currentSIMStatus=COM_GPRS_SIM_BUSY;

			com_GetDevicePropertyInt(COM_PROP_GSM_GET_SIM_STATUS ,&currentSIMStatus,&com_errno);
			DBGF_TRACE("COM_PROP_GSM_GET_SIM_STATUS %s ",com_GetErrorString(com_errno));
			if(currentSIMStatus==COM_GPRS_SIM_READY){//
				int attempt = 0,hsAttempt=0;
				com_ErrorCodes errorCode = COM_ERR_NONE;
				com_errno =COM_ERR_NONE;
				std::string hs;
				retVal = -1;

				/*int lTech=0;
				AppComponents::getInstance()->getConfig()->get(config::CONFIG_TERMINAL_HS,hs);
				hsAttempt=0;
				DBGF_TRACE("SIM HS %s ",hs.c_str());
				bool lIsHSChanged=false;
				do{
					lTech=0;
					if(0==com_GetDevicePropertyInt(COM_PROP_RADIO_ACCESS_TECH ,&lTech,&com_errno)){
						DBGF_TRACE("SIM TECH %d Get : %s",lTech,com_GetErrorString(com_errno));
						if(hs == "2"){
							if(lTech!=COM_RADIO_ACCESS_TECHNOLOGY_2G){
								retVal = com_SetDevicePropertyInt(COM_PROP_RADIO_ACCESS_TECH ,COM_RADIO_ACCESS_TECHNOLOGY_2G,&com_errno);
								if(retVal==0){
									lIsHSChanged=true;
								}
							}
						}else if(hs == "3"){
							if(lTech!=COM_RADIO_ACCESS_TECHNOLOGY_3G){
								retVal = com_SetDevicePropertyInt(COM_PROP_RADIO_ACCESS_TECH ,COM_RADIO_ACCESS_TECHNOLOGY_3G,&com_errno);
								if(retVal==0){
									lIsHSChanged=true;
								}
							}
						}else if(hs == "4"){
							if(lTech!=COM_RADIO_ACCESS_TECHNOLOGY_4G){
								retVal = com_SetDevicePropertyInt(COM_PROP_RADIO_ACCESS_TECH ,COM_RADIO_ACCESS_TECHNOLOGY_4G,&com_errno);
								if(retVal==0){
									lIsHSChanged=true;
								}
							}
						}else{
							if(lTech!=COM_RADIO_ACCESS_TECHNOLOGY_AUTO){
								retVal = com_SetDevicePropertyInt(COM_PROP_RADIO_ACCESS_TECH ,COM_RADIO_ACCESS_TECHNOLOGY_AUTO,&com_errno);
								if(retVal==0){
									lIsHSChanged=true;
								}
							}
						}

						DBGF_TRACE("SIM TECH %d, error %d",retVal,com_errno);
						if (com_errno == COM_ERR_NONE){
							lTech=0;
							com_GetDevicePropertyInt(COM_PROP_RADIO_ACCESS_TECH ,&lTech,&com_errno);
							DBGF_TRACE("SIM TECH%d Get : %d",lTech,com_GetErrorString(com_errno));

							break;
						}
					}
					platform::PlatformDependencyOwner::getStub().sleep(1000);
					hsAttempt++;
				}while((hsAttempt<10)||(com_errno ==COM_ERR_TRY_AGAIN));

				if(lIsHSChanged){
					//terminal restart is needed
					generic::AlertMessageViewController::displayWarning("Reboot","critical configuration change ,Terminal reboot is required ... rebooting now!! ");

					platform::PlatformDependencyOwner::getStub().sleep(2000);
					vfisysinfo::sysReboot();
				}*/
				//get operator
				std::string lOperator;
				if((AppComponents::getInstance()->getNetworkProfile()->GetCurrentSIM().length()>2)&&
						((AppComponents::getInstance()->getNetworkProfile()->GetCurrentSIM())!=std::string("UNDEFINED"))){

					lOperator=AppComponents::getInstance()->getNetworkProfile()->GetCurrentSIM().substr(2);
					DBGF_TRACE("AttachAvailableNetworkInterfaces  operator before: %s",lOperator.c_str());

					if(lOperator.length()>0){
						utility::toUpper(lOperator);
						DBGF_TRACE("AttachAvailableNetworkInterfaces  operator: %s",lOperator.c_str());
						ss.str("");
						ss << "infosvc@" <<  AppComponents::getInstance()->getConfig()->getDB_File_Name_Comm() << "@" <<lNetworkPath+"GPRS/"+lOperator;

						DBGF_TRACE("AttachAvailableNetworkInterfaces  :%s",ss.str().c_str());
						AttachNetworkInterface(COM_INTERFACE_GPRS0, ss.str());
					}
				}else{
					DBGF_TRACE("AttachAvailableNetworkInterfaces  operator is empty");
				}
			}
		}
	}
}
bool Acquirer::AttachNetworkInterface(int aInterface,std::string aNetwork){
	bool res=true;
	 com_ErrorCodes com_errno;
	 com_NetworkHandle* lNetWorkHanlde=NULL;
	if((this->m_AttachedNetworks.find(aInterface)!=this->m_AttachedNetworks.end())&&(this->m_AttachedNetworks[aInterface].mNetworkHandle))
			{
		  DBGF_TRACE(" AttachNetworkInterface this->m_AttachedNetworks.find(aInterface)!=this->m_AttachedNetworks.end())&&(this->m_AttachedNetworks[aInterface].mNetworkHandle)");

					if(this->m_AttachedNetworks[aInterface].mNetworkProfile!=aNetwork){
						//	com_DetachNetwork(aNetwork.c_str(),&com_errno);
						lNetWorkHanlde=com_DetachNetworkAsync(aNetwork.c_str(),&com_errno);
						if( lNetWorkHanlde){
							com_CloseNetworkHandle(lNetWorkHanlde,&com_errno);
							lNetWorkHanlde=NULL;
						}
						this->m_AttachedNetworks.erase(this->m_AttachedNetworks.find(aInterface));
					}

			}
			if((this->m_AttachedNetworks.find(aInterface)==this->m_AttachedNetworks.end())&&
					(lNetWorkHanlde=com_AttachNetworkAsync(aNetwork.c_str(),&com_errno))
					/*(0==com_AttachNetwork(aNetwork.c_str(),&com_errno))*/
					){


//				        for(int i=0;i<3;i++)
//				        {
//				        	com_DetachNetwork(aNetwork.c_str(),&com_errno);
				        	//DBGF_TRACE("Network attached detatch before attach async. %d : %s  : error: %s",aInterface,aNetwork.c_str(), com_GetErrorString(com_errno));
				        //	com_AttachNetwork(aNetwork.c_str(),&com_errno);
								DBGF_TRACE(" AttachNetworkInterface (this->m_AttachedNetworks.find(aInterface)==this->m_AttachedNetworks.end())&&	(lNetWorkHanlde=com_AttachNetworkAsync(aNetwork.c_str(),&com_errno))");
								DBGF_TRACE("Network attached async. %d : %s  : error: %s",aInterface,aNetwork.c_str(), com_GetErrorString(com_errno));
							if(/*(com_ErrorCodes::COM_ERR_NONE==com_errno)&&*/lNetWorkHanlde){
								///////////////////////////
								///
		            	        com_CloseNetworkHandle(lNetWorkHanlde,&com_errno);
								AttachNetworkData lAttachNetworkData;
								lAttachNetworkData.mNetworkProfile=aNetwork;
								lAttachNetworkData.mNetworkHandle=lNetWorkHanlde;//(com_NetworkHandle*)1;
								  DBGF_TRACE(" AttachNetworkInterface add network handle : %d prof: %s ",lAttachNetworkData.mNetworkHandle,lAttachNetworkData.mNetworkProfile.c_str());
								  this->m_AttachedNetworks[aInterface]=lAttachNetworkData;

//								  break;
							}
							else{
								 res=false;
					        	com_DetachNetwork(aNetwork.c_str(),&com_errno);
					        	DBGF_TRACE("Network attached detatch after attach failure async. %d : %s  : error: %s",aInterface,aNetwork.c_str(), com_GetErrorString(com_errno));
							}

			}
			DBGF_TRACE(" AttachNetworkInterface com_error: %s",com_GetErrorString(com_errno));
return res;
}

///RM////////////////////////////////////////RM////////////////////////////////////////////////////////////////////////
///RM
int Acquirer::GetRMTransactionMsgID(
		GenericDataContainer /*[in]*/TxnDataContainer, CIBJSONMessageID &ID) {
	int txnType = common::UNDEFINED;
	TxnDataContainer.GetDataInt(TAG_TXN_TRN_TYPE, txnType);
	switch (txnType) {
	case common::RM_GEO:
		ID = CIBJSONMSGID_RM_GEO;
		break;


	default:
		ERROR_RETURN(MSG_ID_NOT_SUPPORTED_ERROR)
		;
	}
	return SUCCESS;
}

  int Acquirer::BuildRMMessage(CIBJSONMessageID MsgID,
  		std::string& MessageBuf, DL_UINT16& MessageSize,
  		GenericDataContainer& /*[in,out]*/TxnDataContainer) {
  	DBGF_TRACE("inside BuildRMMessage");
  	CIBJSONBitmapDef* BmpDef = NULL;
  	int result = 0;
  	DL_UINT16 HeaderSize = 0;
  	bool EncryptionEnabled = false;

  	AcquirerMessageDataConfigParams defaultConfigParams; // Sets default config data in constructor
  	defaultConfigParams.FetchAcquirerMessageDataConfigParams(); //--HSHM--190418--

  	_MessagePacker::RM_JSONMessagePacker lMsgPacker;

  	RM_MessageData lMsgData(defaultConfigParams);

  	lMsgData.setTransactionDataContainer(&TxnDataContainer);
  	lMsgPacker.SetAcquirerMessageData(
  			(_MessagePacker::JSONMessagePacker::IAcquirerMessageData*) &lMsgData);

  	DBGF_TRACE("GetBitmapDef...");
  	if((result = GetBitmapDef(MsgID, &BmpDef)) != SUCCESS) {
  		DBGF_TRACE("GetBitmapDef failed");
  		ERROR_RETURN(result);
  	}



  		 result = ConnectAsyncWait(TxnDataContainer,common::ActiveMediaModes::RM);
  		if (result != SUCCESS){//(result == HOST_COMM_CONNECT_ERROR) {

  			ERROR_RETURN(result);
  		}
  		std::string geoip=getConnectedIP();
  		std::string geoPORT=getConnectedPort();
  		DBGF_TRACE("IP = %s , Port = %s",geoip.c_str(),geoPORT.c_str());


  		std::string GeoLocation("http://"+geoip+":"+geoPORT+"/GEO/api/sync/start");
  	  	curl_easy_setopt(mptrCurlHnd, CURLOPT_URL,GeoLocation.c_str());

  	EncryptionEnabled = false;
//  	std::string GeoLocation("http://"+":"+"/Glocation/api/sync/start");
  	//std::string lUPG_Url("http://10.254.16.17:3000/pos/api/Request/MonitoringSystem");

//  	curl_easy_setopt(mptrCurlHnd, CURLOPT_URL,GeoLocation.c_str());
  	curl_easy_setopt(mptrCurlHnd, CURLOPT_USERAGENT, "POS");
  	curl_easy_setopt(mptrCurlHnd, CURLOPT_MAXREDIRS, 50L);
  	curl_easy_setopt(mptrCurlHnd, CURLOPT_HTTP_VERSION,
  			(long) CURL_HTTP_VERSION_2_0);
  	curl_easy_setopt(mptrCurlHnd, CURLOPT_USE_SSL, CURLUSESSL_TRY);
  	curl_easy_setopt(mptrCurlHnd, CURLOPT_SSL_VERIFYPEER, 0L);
  	curl_easy_setopt(mptrCurlHnd, CURLOPT_SSL_VERIFYHOST, 0L);
  	curl_easy_setopt(mptrCurlHnd, CURLOPT_SSL_VERIFYSTATUS, 0L);

  //	curl_easy_setopt(mptrCurlHnd, CURLOPT_INTERFACE, "ppp1");
  //	std::string lGPRS_IP;
  //	Asq_getGPRSIP(lGPRS_IP);
  //	if(lGPRS_IP.length()>0)
  //	{
  //		curl_easy_setopt(mptrCurlHnd, CURLOPT_INTERFACE, lGPRS_IP.c_str());
  //	}

  	curl_easy_setopt(mptrCurlHnd, CURLOPT_OPENSOCKETFUNCTION, RM_opensocket_callback);
  	curl_easy_setopt(mptrCurlHnd, CURLOPT_OPENSOCKETDATA,&TxnDataContainer);

  	curl_easy_setopt(mptrCurlHnd, CURLOPT_CLOSESOCKETFUNCTION, RM_closesocket_callback);
  	curl_easy_setopt(mptrCurlHnd, CURLOPT_SOCKOPTFUNCTION, RM_sockopt_callback);
  	curl_easy_setopt(mptrCurlHnd, CURLOPT_VERBOSE, 1L);
  	curl_easy_setopt(mptrCurlHnd, CURLOPT_TCP_KEEPALIVE, 0L);

  	curl_easy_setopt(mptrCurlHnd, CURLOPT_DEBUGDATA, this);
  	curl_easy_setopt(mptrCurlHnd, CURLOPT_DEBUGFUNCTION, CURL_debug_callback);
  //	curl_easy_setopt(mptrCurlHnd, CURLOPT_WRITEFUNCTION, CURL_write_callback);
  //	curl_easy_setopt(mptrCurlHnd, CURLOPT_WRITEDATA, this);

  	result = lMsgPacker.Pack(*BmpDef->ReqParams, MessageBuf, &MessageSize);
  	if (result != SUCCESS) {
  		DBGF_TRACE("Pack failed");
  		MessageSize = 0;
  		ERROR_RETURN(result);
  	}

  	MessageSize += HeaderSize;

  	return SUCCESS;

  }

  int Acquirer::AnalyseRMResponse(
    		GenericDataContainer& /*[out]*/TxnDataContainer,std::map<std::string,std::string> &aResData) {
    	int result = 0;
    	std::map<std::string, std::string>::iterator respIter;

    	DBGF_TRACE("CIB AnalyseRMResponse...");

       	//UpdateConfigState();

    	//UpdateRKILogonState();
    	TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS, common::APPROVED);

    	int txnStatus = common::UNKNOWN;
    	TxnDataContainer.GetDataInt(TAG_TXN_TRN_STATUS, txnStatus);
    	bool failed = false;
    	if (txnStatus != common::DECLINED) {
    		failed = false;
    	} else {
    		failed = true;
    	}


    	if (failed)
    		return 3;

    	return SUCCESS;
}
  int Acquirer::ParseRMResponse(CIBJSONMessageID ID, std::string aMessageBuf,
  		GenericDataContainer& /*[in,out]*/TxnDataContainer,std::map<string, std::string>& aResData) {
  	int result = 0;
  	std::string lTrxName;

  	DBGF_TRACE("MessageReturned : %s", aMessageBuf.c_str());

    std::string MSG = aMessageBuf.substr(1, 7);

	if (MSG != "success") {
		vfiipc::JSObject lResp;
		lResp.load(aMessageBuf);

		if (lResp.exists("Message")) {
			std::string errormsg =lResp("Message").getString();
			generic::AlertMessageViewController::displayError("Failed",errormsg,4);

		}
  		return -1;

	}
  	return SUCCESS;
  }
  int Acquirer::ProcessRM(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer){
  	DBGF_TRACE("Acquirer ProcessRM entry");

  	DBGF_TRACE("DisplayProcessing...");
  	generic::StatusVC statusMsg;

  	generic::StatusVC::displayWaitingStatus(tr(UI_STR_PLEASE_WAIT),
  			tr(UI_STR_PLEASE_WAIT),
  			tr(UI_STR_PROCESSING_MESSAGE));
	string M_ID="";

	//--HSHM--190418--
	//this->FetchAcquirerConfig();//moved to UPGtransaction

	if(false == GetMerchantID(M_ID))
		{
		    DBGF_TRACE("Get M_ID failed");
			ERROR_RETURN(MERCHANT_CONFIG_ERROR);
		}

	TxnDataContainer.SetDataString(TAG_ACQ_M_MID, M_ID);
	TxnDataContainer.SetDataString(TAG_MER_NAME, m_configParams.merchantName);
	TxnDataContainer.SetDataString(TAG_MER_ADDRESS, m_configParams.merchantAddress);
  //
  //	AppComponents::getInstance()->getNetworkProfile()->SetCurrentMedia(AppComponents::getInstance()->getNetworkProfile()->getCFGParam(config::CONFIG_ACQUIRER_QR_MEDIA).c_str());
  //
  //	AppComponents::getInstance()->getNetworkProfile()->ApplyCurrentProfile();
  	DL_UINT16 ReqMsgSize = 0;
  	int RespMsgSize = 0;

  	//DL_UINT8 RequestMessage[MSG_SIZE] = { 0 };
  	std::string RequestMessage;
  	std::string ResponseMessage;

  	int result = 0;

  	CIBJSONMessageID MsgID;

  	DBGF_TRACE("msg data initialize");
  	ptrAcqMsgData->Initialize();
  	//memset(RequestMessage, 0, sizeof(RequestMessage));
  	//memset(ResponseMessage, 0, sizeof(ResponseMessage));

  	DBGF_TRACE("GetTransactionMsgID");
  	if ((result = GetRMTransactionMsgID(TxnDataContainer, MsgID)) != SUCCESS)
  	{
  		DBGF_TRACE("Cant get msgId");
  		ERROR_RETURN(result);
  	}
  	//MsgID = CIBJSONMSGID_UPLOADRECEIPT;
  	DBGF_TRACE("MsgID %d", MsgID);

  	InitCurl();
  	if (NULL >= mptrCurlHnd) {
  		DBGF_TRACE("before  curl_easy_perform NULL>=mptrCurlHnd");
  		ERROR_RETURN(CURLE_FAILED_INIT);
  	}
  	DBGF_TRACE("CIB RM BuildMessage");
  	if ((result = BuildRMMessage(MsgID, RequestMessage, ReqMsgSize,
  			TxnDataContainer)) != SUCCESS) {
  		CleanCurl();

  		DBGF_TRACE("Cant build a message");

  		ERROR_RETURN(result);
  	}
  	//RequestMessage="{\"AppData\":[{\"BatchData\":[{\"ApprovedTrans\":5,\"BatchNo\":1,\"RejectedTrans\":\"\"},{\"ApprovedTrans\":0,\"BatchNo\":2,\"RejectedTrans\":\"\"}],\"Config_LUDT\":\"05/11/2020 14:35:32\",\"Config_UTD\":true,\"Config_Ver\":\"1\",\"MasterApp\":true,\"MerchantID\":\"001700000002\",\"TermID\":\"80000010\"}],\"AutoTicket\":0,\"CellTowersData\":[{\"CID\":19323,\"LAC\":14254,\"MCC\":602,\"MNC\":1,\"SigStrength\":\"-51\"}],\"Firmware_LUDT\":\"05/11/2020 14:35:32\",\"Firmware_UTD\":true,\"Firmware_Ver\":\"QT010400\",\"SimData\":[{\"CurrentSim\":true,\"LocalIP\":\"10.124.9.158\",\"SimChangedCount\":2,\"SimMCCMNC\":\"60201\",\"SimSerial\":\"8920018519816523807\",\"SimSuccConnCount\":10}],\"Software_LUDT\":\"05/11/2020 14:35:32\",\"Software_UTD\":true,\"Software_Ver\":\"9.06.10.20\",\"StatMsgInterval\":\"000100\",\"TChoosed\":1,\"TEnquiry\":false,\"TNeeded\":false,\"TVisit\":false,\"TVisitorId\":0,\"TermSerial\":\"281-447-833\",\"TermType\":\"VX520\",\"TicketID\":0,\"Vendor\":\"VERIFONE\"}";
  //	RequestMessage="{\"AppData\":[{\"BatchData\":[{\"ApprovedTrans\":\"5\",\"BatchNo\":\"1\",\"RejectedTrans\":\"0\"}], \"Config_LUDT\":\"26/08/2020 07:00:00\",\"Config_UTD\":\"true\",\"Config_Ver\":\"7.19.12.19\",\"MasterApp\":\"true\",\"MerchantID\":\"001700000002\",\"TermID\":\"80000001\"}],\"AutoTicket\":0,\"CellTowersData\":[{\"CID\":19323,\"LAC\":14254,\"MCC\":602,\"MNC\":1,\"SigStrength\":\"-51\"}],\"Firmware_LUDT\":\"05/11/2020 14:35:32\",\"Firmware_UTD\":true,\"Firmware_Ver\":\"QT010400\",\"SimData\":[{\"CurrentSim\":\"true\",\"LocalIP\":\"10.124.9.158\",\"SimChangedCount\":2,\"SimMCCMNC\":\"60201\",\"SimSerial\":\"8920018519816523807\",\"SimSuccConnCount\":10}],\"Software_LUDT\":\"05/11/2020 14:35:32\",\"Software_UTD\":\"true\",\"Software_Ver\":\"9.06.10.20\",\"StatMsgInterval\":\"000100\",\"TChoosed\":1,\"TEnquiry\":\"false\",\"TNeeded\":\"false\",\"TVisit\":\"false\",\"TVisitorId\":0,\"TermSerial\":\"281-447-833\",\"TermType\":\"VX520\",\"TicketID\":0,\"Vendor\":\"VERIFONE\"}";
  	DBGF_TRACE("FullMessageRM - MessageSize %d  Message : %s", ReqMsgSize,
  			RequestMessage.c_str());

  	DBGF_TRACE("msg size %d", ReqMsgSize);
  	if (ReqMsgSize <= 0) {
  		CleanCurl();
  		ERROR_RETURN(MSG_PACK_ERROR);
  	}

  	if (NULL >= mptrCurlHnd) {
  		CleanCurl();
  		DBGF_TRACE("before  curl_easy_perform NULL>=mptrCurlHnd");
  		ERROR_RETURN(CURLE_FAILED_INIT);
  	}

  	struct curl_slist *list = NULL;
  	list = curl_slist_append(list, "Content-Type: application/json");
  	curl_easy_setopt(mptrCurlHnd, CURLOPT_HTTPHEADER, list);
  	mCurl_Resp_data_buff.clear();
  	curl_easy_setopt(mptrCurlHnd, CURLOPT_POSTFIELDS, RequestMessage.c_str());
  	curl_easy_setopt(mptrCurlHnd, CURLOPT_POSTFIELDSIZE_LARGE,
  			(curl_off_t) RequestMessage.length());
  	CURLcode ret = curl_easy_perform(mptrCurlHnd);
  	DBGF_TRACE("curl_easy_perform retval:%d", ret);
  	curl_slist_free_all(list); /* free the list again */


  	//statusMsg.executeAsMessage();
  	generic::StatusVC::displayWaitingStatus(tr(UI_STR_PLEASE_WAIT),
  			tr(UI_STR_PLEASE_WAIT),
  			tr(UI_STR_PROCESSING_MESSAGE));

  	if (CURLE_OK != ret) {
  		ProcessProtocolException(TxnDataContainer, ret);
  	 	CleanCurl();
  		ERROR_RETURN(ret);
  	}
  	DBGF_TRACE("RM ParseResponse");
  	std::map<string, std::string> lResData;

	if ((result = ParseRMResponse(MsgID, mCurl_Resp_data_buff,
			TxnDataContainer, lResData)) != SUCCESS) {
		CleanCurl();
		ERROR_RETURN(result);
	}
  	//   DBGF_TRACE("AnalysePaymentResponse");

  /*	if ((result = AnalyseRMResponse(TxnDataContainer,lResData)) != SUCCESS) {
  		DBGF_TRACE("RM AnalysePaymentResponse failed ");

  		ERROR_RETURN(result);
  	}*/
  	DBGF_TRACE("RM ProcessRM done");
  	return SUCCESS;
}

/////////////////////**********MPGS*************////////////////////////
int Acquirer::GetMPGSTransactionMsgID(
		GenericDataContainer /*[in]*/TxnDataContainer, CIBJSONMessageID &ID) {
	int txnType = common::UNDEFINED;
	TxnDataContainer.GetDataInt(TAG_TXN_TRN_TYPE, txnType);
	switch (txnType) {
	case common::MPGS_PURCHASE:
		ID = CIBJSONMSGID_MPGS_PAY;
		break;
	case common::MPGS_VOID:
	case common::MPGS_REVERSAL:
		ID = CIBJSONMSGID_MPGS_VOID;
		break;
	case common::MPGS_REFUND:
		ID = CIBJSONMSGID_MPGS_REFUND;
		break;
	case common::MPGS_INSTALMENT:
		ID = CIBJSONMSGID_MPGS_INSTALMENT;
		break;
	case common::MPGS_PREAUTH:
		ID = CIBJSONMSGID_MPGS_PREAUTH;
		break;
	case common::MPGS_COMPLETION:
		ID = CIBJSONMSGID_MPGS_COMPLETION;
		break;
	case common::MPGS_RETRIEVE:
		ID = CIBJSONMSGID_MPGS_RETRIEVE;
		break;

	default:
		ERROR_RETURN(MSG_ID_NOT_SUPPORTED_ERROR)
		;
	}
	return SUCCESS;
}

int Acquirer::BuildMPGSMessage(CIBJSONMessageID MsgID, std::string& MessageBuf,
		DL_UINT16& MessageSize,
		GenericDataContainer& /*[in,out]*/TxnDataContainer) {
	DBGF_TRACE("inside BuildMPGSMessage");
	CIBJSONBitmapDef* BmpDef = NULL;
	int result = 0;
	DL_UINT16 HeaderSize = 0;
	bool EncryptionEnabled = false;

	AcquirerMessageDataConfigParams defaultConfigParams; // Sets default config data in constructor
	defaultConfigParams.FetchAcquirerMessageDataConfigParams(); //--HSHM--190418--

	_MessagePacker::MPGS_JSONMessagePacker lMsgPacker;

	MPGS_MessageData lMsgData(defaultConfigParams);

	lMsgData.setTransactionDataContainer(&TxnDataContainer);
	lMsgPacker.SetAcquirerMessageData(
			(_MessagePacker::JSONMessagePacker::IAcquirerMessageData*) &lMsgData);

	DBGF_TRACE("GetBitmapDef...");
	if ((result = GetBitmapDef(MsgID, &BmpDef)) != SUCCESS) {
		DBGF_TRACE("GetBitmapDef failed");
		ERROR_RETURN(result);
	}

	EncryptionEnabled = false;
	long  transactionrand=0L;
	std::string TRX_ORDER_ID,TRX_TRX_ID;

	TRX_ORDER_ID.clear();
	TRX_TRX_ID.clear();
	GET_TRX_ORD_ID(TRX_ORDER_ID,TRX_TRX_ID);
	 int trxType = common::UNDEFINED;
		 TxnDataContainer.GetDataInt(TAG_TXN_TRN_TYPE, trxType);
	int parentTxnType = common::UNDEFINED;
	TxnDataContainer.GetDataInt(TAG_TXN_PARENT_TXN_TYPE, parentTxnType);
	//--EMAD--180423--
	std::string PartialRefund="";
	ConfigManager::getInstance()->get(config::CONFIG_TERMINAL_PARTIAL_REFUND,PartialRefund);

	if(((trxType== common::MPGS_REFUND&&PartialRefund=="1")||trxType== common::MPGS_VOID||trxType== common::MPGS_COMPLETION||parentTxnType!=common::UNDEFINED)&&MsgID!=CIBJSONMSGID_MPGS_RETRIEVE)
	{
		TRX_ORDER_ID.clear();
		TxnDataContainer.GetDataString(TAG_ACQ_MPGS_OrderId,TRX_ORDER_ID);
	}
	else if (MsgID==CIBJSONMSGID_MPGS_RETRIEVE)
	{
		TRX_ORDER_ID.clear();
		TRX_TRX_ID.clear();
		TxnDataContainer.GetDataString(TAG_ACQ_MPGS_OrderId,TRX_ORDER_ID);
		TxnDataContainer.GetDataString(TAG_ACQ_MPGS_TRXID,TRX_TRX_ID);
	}
	std::string MID;
	TxnDataContainer.GetDataString(TAG_ACQ_M_MID,MID);
	//--EMAD--051223-- add CIB to the merchant ID as a double check in case if it
	if(MID.find("CIB") == std::string::npos)
		MID="CIB"+MID;

	//--EMAD--221122-- check if the orderid & Trxid not empty
	if(TRX_ORDER_ID.length()<=0||TRX_TRX_ID.length()<=0)
		ERROR_RETURN(-1);

	std::string MPGS("https://test-cibpaynow.mtf.gateway.mastercard.com/api/rest/version/62/merchant/"+MID+"/order/"+ TRX_ORDER_ID+"/transaction/"+TRX_TRX_ID);
	//std::string lUPG_Url("http://10.254.16.17:3000/pos/api/Request/MonitoringSystem");
	DBGF_TRACE("API IS %s",MPGS.c_str());
	curl_easy_setopt(mptrCurlHnd, CURLOPT_URL, MPGS.c_str());
	curl_easy_setopt(mptrCurlHnd, CURLOPT_USERAGENT, "POS");
	curl_easy_setopt(mptrCurlHnd, CURLOPT_MAXREDIRS, 50L);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_HTTP_VERSION,
			(long) CURL_HTTP_VERSION_2_0);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_USE_SSL, CURLUSESSL_TRY);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_SSL_VERIFYPEER, 0L);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_SSL_VERIFYHOST, 0L);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_SSL_VERIFYSTATUS, 0L);

	//	curl_easy_setopt(mptrCurlHnd, CURLOPT_INTERFACE, "ppp1");
	//	std::string lGPRS_IP;
	//	Asq_getGPRSIP(lGPRS_IP);
	//	if(lGPRS_IP.length()>0)
	//	{
	//		curl_easy_setopt(mptrCurlHnd, CURLOPT_INTERFACE, lGPRS_IP.c_str());
	//	}

	curl_easy_setopt(mptrCurlHnd, CURLOPT_OPENSOCKETFUNCTION,
			MPGS_opensocket_callback);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_OPENSOCKETDATA, &TxnDataContainer);

	curl_easy_setopt(mptrCurlHnd, CURLOPT_CLOSESOCKETFUNCTION,
			MPGS_closesocket_callback);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_SOCKOPTFUNCTION,
			MPGS_sockopt_callback);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_VERBOSE, 1L);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_TCP_KEEPALIVE, 0L);

	curl_easy_setopt(mptrCurlHnd, CURLOPT_DEBUGDATA, this);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_DEBUGFUNCTION, CURL_debug_callback);

	if(MsgID!=CIBJSONMSGID_MPGS_RETRIEVE)
	{
		result = lMsgPacker.Pack(*BmpDef->ReqParams, MessageBuf, &MessageSize);
		if (result != SUCCESS) {
			DBGF_TRACE("Pack failed");
			MessageSize = 0;
			ERROR_RETURN(result);
		}
	}

	//MessageBuf="{\"apiOperation\":\"PAY\",\"order\":{\"amount\":\"10\",\"currency\":\"AED\"},\"posTerminal\":{\"address\":{\"city\":\"AbuDhabi\",\"country\":\"UAE\"},\"attended\":\"ATTENDED\",\"cardholderActivated\":\"MPOS_ACCEPTANCE_DEVICE\",\"cardPresenceCapability\":\"CARD_PRESENT\",\"inputCapability\":\"CONTACTLESS_CHIP\",\"lane\":\"Lane_03\",\"location\":\"MERCHANT_TERMINAL_ON_PREMISES\",\"onlineReasonCode\":\"OVER_FLOOR_LIMIT\",\"panEntryMode\":\"CONTACTLESS\",\"pinEntryCapability\":\"SOFTWARE_ONLINE_PIN_ONLY\",\"serialNumber\":\"12345678\",\"mobile\":{\"cardInputDevice\":\"BUILT_IN\"}},\"transaction\":{\"source\":\"CARD_PRESENT\"},\"sourceOfFunds\":{\"type\":\"CARD\",\"provided\":{\"card\":{\"emvRequest\":{\"82\":\"1980\",\"84\":\"A0000000041010\",\"95\":\"0000008001\",\"4F\":\"A0000000041010\",\"5A\":\"2223600089700011\",\"9A\":\"201105\",\"9B\":\"0000\",\"9C\":\"00\",\"5F2A\":\"784\",\"5F24\":\"491231\",\"5F34\":\"01\",\"9F02\":\"000000001000\",\"9F03\":\"000000000000\",\"9F07\":\"FFC0\",\"9F09\":\"0002\",\"9F10\":\"0110A00000000000000000000000000000FF\",\"9F1A\":\"784\",\"9F1E\":\"2BC7A55C\",\"9F26\":\"CF411B2476C7CC8B\",\"9F27\":\"80\",\"9F33\":\"600808\",\"9F34\":\"1F0302\",\"9F35\":\"21\",\"9F36\":\"0001\",\"9F37\":\"EE010801\",\"9F39\":\"07\"},\"sequenceNumber\":\"001\",\"expiry\":{\"year\":\"49\",\"month\":\"12\"},\"number\":\"2223600089700011\",\"track2\":\"2223600089700011=49122010123456789\"}}}}";
	MessageSize=MessageBuf.length();
	MessageSize += HeaderSize;
    if(MsgID!=CIBJSONMSGID_MPGS_RETRIEVE
	&&trxType!=common::MPGS_VOID
	&&parentTxnType==common::UNDEFINED)
    {
		 ConfigManager* configManager = ConfigManager::getInstance();

		 configManager->set(config::CONFIG_ACQUIRER_MPGS_ORDER_ID,TRX_ORDER_ID);
		 configManager->set(config::CONFIG_ACQUIRER_MPGS_TRANSACTION_ID,TRX_TRX_ID);
		TxnDataContainer.SetDataString(TAG_ACQ_MPGS_OrderId,TRX_ORDER_ID);
		TxnDataContainer.SetDataString(TAG_ACQ_MPGS_TRXID, TRX_TRX_ID);
    }

	return SUCCESS;

}

int Acquirer::AnalyseMPGSResponse(
		GenericDataContainer& /*[out]*/TxnDataContainer,
		std::map<std::string, std::string> &aResData) {
	int result = 0;
	std::map<std::string, std::string>::iterator respIter;

	DBGF_TRACE("CIB AnalyseMPGSResponse...");
	std::string aDatabuff;

	int error = -1;
	int Trxtype = common::UNDEFINED;
	TxnDataContainer.GetDataInt(TAG_TXN_TRN_TYPE, Trxtype);

///////////////////////////////////////////////////////////////////////////////////////////
	//Error
	if((respIter=aResData.find(MPGS_FIELDS_STR[MPGS_error])) == aResData.end())
		{
			DBGF_TRACE("can't find :%s",MPGS_FIELDS_STR[MPGS_error].c_str());

		}
	else{

		vfiipc::JSObject lResp;
		lResp.load(respIter->second);
		if (lResp.exists("explanation")) {
			std::string explanation = lResp("explanation").getString();
			std::string cause = lResp("cause").getString();
			explanation.erase(remove(explanation.begin(), explanation.end(), '\''), explanation.end());

			cause.erase(remove(cause.begin(), cause.end(), '\''), cause.end());

			TxnDataContainer.SetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT, cause+'\n'+explanation);
			TxnDataContainer.SetDataString(TAG_TXN_HOST_RESPONSE_DISPLAY_TEXT,cause+'\n'+explanation);
			//--EMAD--020523-- doesn't show error here as elshal shows the error in the flow
			//generic::AlertMessageViewController::displayError("Response Error",cause+'\n'+explanation);
			TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_DECLINED);	//Failure
			TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::DECLINED);
			//ERROR_RETURN(error);
		}
	}

	//Response
	if((respIter=aResData.find(MPGS_FIELDS_STR[MPGS_response])) == aResData.end())
		{
			DBGF_TRACE("can't find :%s",MPGS_FIELDS_STR[MPGS_response].c_str());

		}
	else {
		vfiipc::JSObject lResp;
		lResp.load(respIter->second);
		std::string acquirerCode ="";
		if (lResp.exists("acquirerCode"))
		{
			acquirerCode =	lResp("acquirerCode").getString();

			DBGF_TRACE("acquirerCode = %s",acquirerCode.c_str());

			TxnDataContainer.SetDataString(TAG_TXN_HOST_RESPONSE_CODE,acquirerCode);
			TxnDataContainer.SetDataString(TAG_CARD_8A_RESP_CODE, acquirerCode);
			if(acquirerCode=="00")
			{
				TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_APPROVED); //Success
				TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS, common::APPROVED);
			}
		}

				std::string acquirerMessage;
				std::string gatewayCode;
				if(lResp.exists("acquirerMessage"))
				{
					acquirerMessage ="acquirerMessage : "+lResp("acquirerMessage").getString();
					DBGF_TRACE("acquirerMessage = %s",acquirerMessage.c_str());

				}

				if(lResp.exists("gatewayCode"))
				{
					gatewayCode ="gatewayCode : " +lResp("gatewayCode").getString();
					DBGF_TRACE("gatewayCode = %s",gatewayCode.c_str());
				}
				if("APPROVED"!=lResp("gatewayCode").getString()||"00"!=acquirerCode)
				{
					gatewayCode.erase(remove(gatewayCode.begin(), gatewayCode.end(), '\''), gatewayCode.end());
					acquirerMessage.erase(remove(acquirerMessage.begin(), acquirerMessage.end(), '\''), acquirerMessage.end());

				TxnDataContainer.SetDataString(TAG_TXN_RECEIPT_ADDITIONAL_STATUS_TEXT,acquirerMessage + '\n'+gatewayCode); //Failed
				TxnDataContainer.SetDataString(TAG_TXN_HOST_RESPONSE_DISPLAY_TEXT,"acquirerMessage= "+acquirerMessage + '\n'+"gatewayCode "+ gatewayCode); //Failed
/*				generic::AlertMessageViewController::displayError("Response Error","acquirerMessage="acquirerMessage + '\n'+"gatewayCode" gatewayCode);*/
				/*				ERROR_RETURN(error);*/

				}


	}
		//result
		if ((respIter = aResData.find(MPGS_FIELDS_STR[MPGS_result]))
					== aResData.end()) {
				DBGF_TRACE("can't find :%s", MPGS_FIELDS_STR[MPGS_result].c_str());

			} else {


			}

		//Order
		if ((respIter = aResData.find(MPGS_FIELDS_STR[MPGS_order]))
				== aResData.end()) {
			DBGF_TRACE("can't find :%s", MPGS_FIELDS_STR[MPGS_order].c_str());

		} else {
			vfiipc::JSObject lResp;
			lResp.load(respIter->second);
			if (lResp.exists("id")) {
				std::string id = lResp("id").getString();
				DBGF_TRACE("id = %s", id.c_str());
				TxnDataContainer.SetDataString(TAG_ACQ_MPGS_OrderId, id);
			}
		if (Trxtype == common::MPGS_RETRIEVE) {
			if (lResp.exists("id")) {
				long ddAmount = (long) lResp("amount").getInt();
				std::string SAmount = lResp("amount").getString();
				common::Amount AAmount;
				int pos = SAmount.find(".");
				if (pos == string::npos) {
					SAmount = SAmount + ".00";
					char Amount[12];
					memset(Amount, 0, sizeof(Amount));
					memcpy(Amount, SAmount.c_str(), sizeof(Amount));
					utility::RemoveDecimalPoint(NULL, Amount);
					AAmount.SetValue(Amount);
				} else {
					char Amount[12];
					memset(Amount, 0, sizeof(Amount));
					memcpy(Amount, SAmount.c_str(), sizeof(Amount));
					utility::RemoveDecimalPoint(NULL, Amount);
					string sub = SAmount.substr(pos + 1);
					if (sub.length() < 2)
						strcat(Amount, "0");
					AAmount.SetValue(Amount);
				}

				TxnDataContainer.SetDataAmount(TAG_TXN_BASE_AMT, AAmount);
				TxnDataContainer.SetDataAmount(TAG_TXN_TOTAL_AMT, AAmount);

			}
		}
	}

	//Transaction
	if((respIter=aResData.find(MPGS_FIELDS_STR[MPGS_transaction])) == aResData.end())
		{
			DBGF_TRACE("can't find :%s",MPGS_FIELDS_STR[MPGS_transaction].c_str());

		}
	else {
		vfiipc::JSObject lResp;
		lResp.load(respIter->second);

		if (lResp("acquirer").exists("batch")) {
			std::string batch = lResp("acquirer")("batch").getString();
			DBGF_TRACE("MPGS batch no = %s", batch.c_str());
			TxnDataContainer.SetDataString(TAG_ACQ_MPGS_BATCHNO, batch);
			AppComponents::getInstance()->getConfig()->set(CONFIG_HOST_MERCHANT_CONFIG_MPGS_BATCH_NO,batch);
		}

		if (lResp.exists("id")) {
			std::string id = lResp("id").getString();
			DBGF_TRACE("id = %s", id.c_str());
			TxnDataContainer.SetDataString(TAG_ACQ_MPGS_TRXID, id);
		}

		if (lResp.exists("receipt")) {
			std::string receipt = lResp("receipt").getString();
			DBGF_TRACE("receipt = %s", receipt.c_str());
			TxnDataContainer.SetDataString(TAG_ACQ_M_RRN, receipt);
		}

		if (lResp.exists("stan")) {
			std::string stan = lResp("stan").getString();
			DBGF_TRACE("stan = %s", stan.c_str());
			TxnDataContainer.SetDataString(TAG_ACQ_MPGS_RCPTNO, stan);
		}

		if (lResp.exists("authorizationCode")) {
			std::string authorizationCode = lResp("authorizationCode").getString();
			DBGF_TRACE("authorizationCode = %s", authorizationCode.c_str());
			TxnDataContainer.SetDataString(TAG_ACQ_M_AUTH_CODE, authorizationCode);
		}

		if (lResp.exists("type")) {
			std::string type = lResp("type").getString();
			DBGF_TRACE("type = %s", type.c_str());

			if (Trxtype == common::MPGS_RETRIEVE) {
				if (type == "PAYMENT") {
					std::string data = "";
					if (AppComponents::getInstance()->getConfig()->get(
							config::CONFIG_TERMINAL_INS + std::to_string(1),
							data) && data != "NA" && data.length() > 0) {
						TxnDataContainer.SetDataInt(TAG_TXN_TRN_TYPE,
								common::MPGS_INSTALMENT);
						TxnDataContainer.SetDataString(TAG_TXN_TRN_NAME,
								tr(UI_STR_TRANSACTION_INSTALMMENT));

					} else {
						TxnDataContainer.SetDataInt(TAG_TXN_TRN_TYPE,
								common::MPGS_PURCHASE);
						TxnDataContainer.SetDataString(TAG_TXN_TRN_NAME,
								"SALE");

					}
				}
				if (type == "REFUND") {
					TxnDataContainer.SetDataInt(TAG_TXN_TRN_TYPE,
							common::MPGS_REFUND);
					TxnDataContainer.SetDataString(TAG_TXN_TRN_NAME,
							tr(UI_STR_TRANSACTION_REFUND));

				}
				if (type == "AUTHORIZE") {
					TxnDataContainer.SetDataInt(TAG_TXN_TRN_TYPE,
							common::MPGS_PREAUTH);
					TxnDataContainer.SetDataString(TAG_TXN_TRN_NAME,
							tr(UI_STR_TRANSACTION_PREAUTH));

				}
				if (type == "CAPTURE") {
					TxnDataContainer.SetDataInt(TAG_TXN_TRN_TYPE,
							common::MPGS_COMPLETION);
					TxnDataContainer.SetDataString(TAG_TXN_TRN_NAME,
							tr(UI_STR_TRANSACTION_COMPLETION));

				}
			}
			if(type =="PAYMENT")
			{
				std::string data="";
				if (AppComponents::getInstance()->getConfig()->get(
							config::CONFIG_TERMINAL_INS + std::to_string(1), data)
							&& data != "NA" && data.length() > 0) {
					TxnDataContainer.SetDataInt(TAG_TXN_PARENT_TXN_TYPE,common::MPGS_INSTALMENT);
				}else
					TxnDataContainer.SetDataInt(TAG_TXN_PARENT_TXN_TYPE,common::MPGS_PURCHASE);
			}
			if(type =="REFUND"){
				TxnDataContainer.SetDataInt(TAG_TXN_PARENT_TXN_TYPE,common::MPGS_REFUND);
			}
			if(type =="AUTHORIZE"){
				TxnDataContainer.SetDataInt(TAG_TXN_PARENT_TXN_TYPE,common::MPGS_PREAUTH);
			}
			if(type =="CAPTURE"){
				TxnDataContainer.SetDataInt(TAG_TXN_PARENT_TXN_TYPE,common::MPGS_COMPLETION);
			}

		}


	}


		//posTerminal
		if((respIter=aResData.find(MPGS_FIELDS_STR[MPGS_posTerminal])) == aResData.end())
			{
				DBGF_TRACE("can't find :%s",MPGS_FIELDS_STR[MPGS_posTerminal].c_str());

			}
		else {
			vfiipc::JSObject lResp;
			lResp.load(respIter->second);

			if (lResp.exists("panEntryMode")) {
				std::string panEntryMode = lResp("panEntryMode").getString();
				DBGF_TRACE("panEntryMode = %s", panEntryMode.c_str());
				if(panEntryMode=="KEYED")
					TxnDataContainer.SetDataInt(TAG_CARD_ENTRY_MODE, card::ICard::MANUAL);
				else if (panEntryMode=="CHIP")
					TxnDataContainer.SetDataInt(TAG_CARD_ENTRY_MODE, card::ICard::CONTACT);
				else if (panEntryMode=="SWIPE")
					TxnDataContainer.SetDataInt(TAG_CARD_ENTRY_MODE, card::ICard::MSR);
				else if (panEntryMode=="CONTACTLESS")
					TxnDataContainer.SetDataInt(TAG_CARD_ENTRY_MODE, card::ICard::CTLS);
				else if (panEntryMode=="CHIP_FALLBACK")
				{
					long txnInfo = 0L;
					TxnDataContainer.SetDataInt(TAG_CARD_ENTRY_MODE, card::ICard::MSR);
					TxnDataContainer.GetDataLong(TAG_TXN_INFO, txnInfo);
					txnInfo |= TXN_INFO_CARD_FALLBACK_CT;
					TxnDataContainer.SetDataLong(TAG_TXN_INFO, txnInfo);
				}
			}


		}

	//sourceOfFunds
	if((respIter=aResData.find(MPGS_FIELDS_STR[MPGS_sourceOfFunds])) == aResData.end())
		{
			DBGF_TRACE("can't find :%s",MPGS_FIELDS_STR[MPGS_sourceOfFunds].c_str());
		}
	else {
		vfiipc::JSObject lResp;
		lResp.load(respIter->second);
		if (lResp("provided")("card").exists("expiry")) {
				stringstream ssMonth;
			if (Trxtype == common::MPGS_RETRIEVE||Trxtype == common::MPGS_REFUND) {
				std::string month =lResp("provided")("card")("expiry")("month").getString();
				ssMonth << setfill('0') << setw(2) << std::right << month;

				std::string year =lResp("provided")("card")("expiry")("year").getString();
				TxnDataContainer.SetDataString(TAG_CARD_EXPIRY_DATE,year + ssMonth.str());

				if (lResp("provided")("card").exists("number")) {

					std::string CardNumber =
							lResp("provided")("card")("number").getString();
					TxnDataContainer.SetDataString(TAG_CARD_PAN, CardNumber);

				}
			}
			if (lResp("provided")("card").exists("brand")) {

					std::string brand = lResp("provided")("card")("brand").getString();
					TxnDataContainer.SetDataString(TAG_CARD_APPL_NAME, brand);
					TxnDataContainer.SetDataString(TAG_CARD_LABEL, brand);



			}
			if (lResp("provided")("card").exists("nameOnCard")) {

					std::string nameOnCard = lResp("provided")("card")("nameOnCard").getString();
					TxnDataContainer.SetDataString(TAG_CARD_5F20_CARD_HOLDER_NAME, nameOnCard);

			}
		}
		if (lResp("provided")("card").exists("emvResponse"))
		{
			DBGF_TRACE("emvResponse = %s",lResp("provided")("card")("emvResponse").getString().c_str());

			std::string ICC_RESPONSE;
			stringstream TRXstring;
			if (lResp("provided")("card")("emvResponse").exists("71")) {

				std::string TAG_71 = lResp("provided")("card")(
						"emvResponse")("71").getString();
				int size71=TAG_71.length()/2;

				unsigned char outp[3];
				memset(outp,0,sizeof(outp));
				utility:: hex2asc(outp,(unsigned char*) &size71, 1);

				TRXstring<<"71"<< outp<<TAG_71;

			}
			if (lResp("provided")("card")("emvResponse").exists(
					"72")) {
				std::string TAG_72 = lResp("provided")("card")(
						"emvResponse")("72").getString();

				int size72=TAG_72.length()/2;
				unsigned char outp[3];
				memset(outp, 0, sizeof(outp));
				utility::hex2asc(outp, (unsigned char*) &size72, 1); //--EMAD--HEX

				TRXstring << "72" << outp << TAG_72;

			}
			if (lResp("provided")("card")("emvResponse").exists(
					"91")) {
				std::string TAG_91 = lResp("provided")("card")(
						"emvResponse")("91").getString();

				int size91=TAG_91.length()/2;

				unsigned char outp[3];
				memset(outp,0,sizeof(outp));

				utility:: hex2asc(outp,(unsigned char*) &size91, 1);

				TRXstring<<"91"<< outp<<TAG_91;
				DBGF_TRACE("T91 VAL = %s",TRXstring.str().c_str());


			}

			unsigned char ICC_RESP[150];
			memset(ICC_RESP,0,sizeof(ICC_RESP));
			utility::ascii2bin(ICC_RESP,(unsigned char*) TRXstring.str().c_str(),TRXstring.str().length());
			DBGF_TRACE("T91 BIN VAL = %s",ICC_RESP);
			TxnDataContainer.SetDataBinary(TAG_TXN_HOST_ICC_RESPONSE,sizeof(ICC_RESP), (const char *) ICC_RESP);

		}
		//Retrieve
		if (Trxtype == common::MPGS_RETRIEVE||Trxtype == common::MPGS_REFUND) {
			if (lResp("provided")("card").exists("emvRequest")) {


				//TVR
				if (lResp("provided")("card")("emvRequest").exists("95")) {
					std::string TAG_95 = lResp("provided")("card")("emvRequest")("95").getString();
					DBGF_TRACE("T95 TVR BIN VAL = %s",TAG_95.c_str());
					unsigned char ICC_RESP[50];

					memset(ICC_RESP,0,sizeof(ICC_RESP));
					utility::ascii2bin(ICC_RESP,(unsigned char*) TAG_95.c_str(),TAG_95.length());
					TxnDataContainer.SetDataBinary(TAG_CARD_95_TVR,TAG_95.length()/2,(const char *) ICC_RESP);

				}

				//AID
				if (lResp("provided")("card")("emvRequest").exists("84")) {
					std::string TAG_84 = lResp("provided")("card")("emvRequest")("84").getString();
					DBGF_TRACE("T84 AID BIN VAL = %s",TAG_84.c_str());
					unsigned char ICC_RESP[50];

					memset(ICC_RESP,0,sizeof(ICC_RESP));
					utility::ascii2bin(ICC_RESP,(unsigned char*) TAG_84.c_str(),TAG_84.length());
					TxnDataContainer.SetDataBinary(TAG_CARD_84_DEDICATED_FILE_NAME,TAG_84.length()/2,(const char *) ICC_RESP);

				}
				//CVMR
				if (lResp("provided")("card")("emvRequest").exists("9F34")) {
					std::string TAG_9F34 = lResp("provided")("card")("emvRequest")("9F34").getString();
					DBGF_TRACE("T9F34 CVMRES BIN VAL = %s",TAG_9F34.c_str());
					unsigned char ICC_RESP[50];

					memset(ICC_RESP,0,sizeof(ICC_RESP));
					utility::ascii2bin(ICC_RESP,(unsigned char*) TAG_9F34.c_str(),TAG_9F34.length());
					TxnDataContainer.SetDataBinary(TAG_CARD_9F34_CVM_RES,TAG_9F34.length()/2,(const char *) ICC_RESP);
					char cvmMethod =ICC_RESP[0] & 0x0F;

			         long txnInfo = 0L;
			         TxnDataContainer.GetDataLong(TAG_TXN_INFO, txnInfo);
			         	 switch (cvmMethod)
			            {
			                case 0x0F:// No CVM
			                    txnInfo |= TXN_INFO_CVM_NO_CVM;
			                    break;

			                case 0x0E: // Signature
			                    txnInfo |= TXN_INFO_CVM_SIGNATURE;
			                    break;

			                case 0x01: // Offline plain PIN
			                case 0x04: // Offline enciphered PIN
			                    txnInfo |= TXN_INFO_CVM_OFFLINE_PIN;
			                    TxnDataContainer.SetDataChar(TAG_TXN_PIN_STATUS, common::PIN_PROMPTED_AND_ENTERED);
			                    break;

			                case 0x02: // Online PIN
			                    txnInfo |= TXN_INFO_CVM_ONLINE_PIN;
			                    TxnDataContainer.SetDataChar(TAG_TXN_PIN_STATUS, common::PIN_PROMPTED_AND_ENTERED);
			                    break;

			                case 0x03: // Offline plain PIN + Signature
			                case 0x05: // Offline enciphered PIN + signature
			                	//--HSHM-- pin verified by ICC -> offline pin change from TXN_INFO_CVM_ONLINE_PIN | TXN_INFO_CVM_SIGNATURE to TXN_INFO_CVM_OFFLINE_PIN | TXN_INFO_CVM_SIGNATURE
			                    txnInfo |= TXN_INFO_CVM_OFFLINE_PIN | TXN_INFO_CVM_SIGNATURE;
			                    break;

			                default:
			                    break;
			            }
			         	TxnDataContainer.SetDataLong(TAG_TXN_INFO, txnInfo);
				}


			}

		}

	}

	if (Trxtype != common::MPGS_RETRIEVE) {
	 // Reset reversal flag
	long txnInfo = 0L;
	TxnDataContainer.GetDataLong(TAG_TXN_INFO, txnInfo);

	 txnInfo &= ~TXN_INFO_REVERSAL;
	 TxnDataContainer.SetDataLong(TAG_TXN_INFO, txnInfo);

	TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATE,common::HOST_COMM_COMPLETE);
	}

	return SUCCESS;
}
int Acquirer::ParseMPGSResponse(CIBJSONMessageID ID, std::string aMessageBuf,
		GenericDataContainer& /*[in,out]*/TxnDataContainer,
		std::map<string, std::string>& aResData) {
	int result = 0;
	std::string lTrxName;
	CIBJSONBitmapDef* BmpDef = NULL;
	bool EncryptionEnabled = false;

	if ((aMessageBuf.length() == 0) || (ptrMsgPacker == NULL)
			|| (ptrAcqMsgData == NULL)) {
		DBGF_TRACE("Parse Response Failure - NULL pointer");
		ERROR_RETURN(MSG_BUFFER_NULL_ERROR);
	}

	if ((result = GetBitmapDef(ID, &BmpDef)) != SUCCESS)
		ERROR_RETURN(result);


	EncryptionEnabled = false;


	DBGF_TRACE("Message After Decryption: %d", aMessageBuf.length());
	utility::util::printHexLog((unsigned char*) aMessageBuf.c_str(), aMessageBuf.length());

	AcquirerMessageDataConfigParams defaultConfigParams; // Sets default config data in constructor
	defaultConfigParams.FetchAcquirerMessageDataConfigParams(); //--HSHM--190418--

	_MessagePacker::JSONMessagePacker lMsgPacker(MPGS_FIELDS_STR);

	MPGS_MessageData lMsgData(defaultConfigParams);

	lMsgData.setTransactionDataContainer(&TxnDataContainer);
	lMsgPacker.SetAcquirerMessageData(
			(_MessagePacker::JSONMessagePacker::IAcquirerMessageData*) &lMsgData);

	if ((result = lMsgPacker.UnPack(*BmpDef->RspParams,
			(uint8_t*)aMessageBuf.c_str(),
			(uint16_t)aMessageBuf.length())) != SUCCESS)
		ERROR_RETURN(result);

	lMsgData.GetResponseData(aResData);

	return SUCCESS;
}

int Acquirer::ProcessMPGSPayment(
		transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer) {
	DBGF_TRACE("Acquirer Process MPGS entry");
	int result=-1;
	long Stan = 0;
    long txnInfo = 0L;

	DBGF_TRACE("DisplayProcessing...");
	generic::StatusVC statusMsg;

	generic::StatusVC::displayWaitingStatus(tr(UI_STR_PLEASE_WAIT),
			tr(UI_STR_PLEASE_WAIT), tr(UI_STR_PROCESSING_MESSAGE));
	string M_ID = "";

	TxnDataContainer.SetDataLong(TAG_ACQ_M_BATCH_NUMBER, m_configParams.batchNumber);

	//--HSHM--190418--
	//this->FetchAcquirerConfig();//moved to UPGtransaction

	if (false == GetMerchantID(M_ID)) {
		DBGF_TRACE("Get M_ID failed");
		ERROR_RETURN(MERCHANT_CONFIG_ERROR);
	}
	if ((result = GetStan(Stan)) != SUCCESS)
			ERROR_RETURN(result);

	//Processing Rerversal //???  // for recieve error txns
    if((result = ProcessReversalMPGS(TxnDataContainer)) != SUCCESS)//payment
        ERROR_RETURN(result);
	//
	TxnDataContainer.SetDataString(TAG_ACQ_M_MID, M_ID);
	TxnDataContainer.SetDataString(TAG_MER_NAME, m_configParams.merchantName);
	TxnDataContainer.SetDataString(TAG_MER_ADDRESS,m_configParams.merchantAddress);


	DL_UINT16 ReqMsgSize = 0;
	int RespMsgSize = 0;

	//DL_UINT8 RequestMessage[MSG_SIZE] = { 0 };
	std::string RequestMessage;
	std::string ResponseMessage;

	DBGF_TRACE("msg data initialize");
	ptrAcqMsgData->Initialize();


	CIBJSONMessageID MsgID;
	DBGF_TRACE("GetTransactionMsgID");
	if ((result = GetMPGSTransactionMsgID(TxnDataContainer, MsgID)) != SUCCESS) {
		DBGF_TRACE("Cant get msgId");
		ERROR_RETURN(result);
	}
	//MsgID = CIBJSONMSGID_UPLOADRECEIPT;
	DBGF_TRACE("MsgID %d", MsgID);
	int txnType = common::UNDEFINED;

	TxnDataContainer.GetDataInt(TAG_TXN_TRN_TYPE, txnType);
	if(common::MPGS_VOID==txnType)
	   ptrAcqMsgData->setJournalReference(journal);
	if(common::MPGS_VOID!=txnType)
		TxnDataContainer.SetDataLong(TAG_ACQ_M_STAN, Stan);
	InitCurl();
	if (NULL >= mptrCurlHnd) {
		DBGF_TRACE("before  curl_easy_perform NULL>=mptrCurlHnd");
		ERROR_RETURN(CURLE_FAILED_INIT);
	}
	DBGF_TRACE("CIB MPGS BuildMessage");
	if ((result = BuildMPGSMessage(MsgID, RequestMessage, ReqMsgSize,
			TxnDataContainer)) != SUCCESS) {
		CleanCurl();

		DBGF_TRACE("Cant build a message");

		ERROR_RETURN(result);
	}


	// Set Reversal flag
	if(txnType!=common::MPGS_RETRIEVE)
	{
	    txnInfo = 0L;
	    TxnDataContainer.GetDataLong(TAG_TXN_INFO, txnInfo);
	    txnInfo |= TXN_INFO_REVERSAL;
	    TxnDataContainer.SetDataLong(TAG_TXN_INFO, txnInfo);

	}

	//Increment STAN for next transaction
	if ((result = IncrementStan()) != SUCCESS)
	    ERROR_RETURN(result);

	//--EMAD--TEST--
	//RequestMessage="{\"apiOperation\":\"PAY\",\"order\":{\"amount\":\"10\",\"currency\":\"AED\"},\"posTerminal\":{\"address\":{\"city\":\"AbuDhabi\",\"country\":\"UAE\"},\"attended\":\"ATTENDED\",\"cardholderActivated\":\"MPOS_ACCEPTANCE_DEVICE\",\"cardPresenceCapability\":\"CARD_PRESENT\",\"inputCapability\":\"CONTACTLESS_CHIP\",\"lane\":\"Lane_03\",\"location\":\"MERCHANT_TERMINAL_ON_PREMISES\",\"onlineReasonCode\":\"OVER_FLOOR_LIMIT\",\"panEntryMode\":\"CONTACTLESS\",\"pinEntryCapability\":\"SOFTWARE_ONLINE_PIN_ONLY\",\"serialNumber\":\"12345678\",\"mobile\":{\"cardInputDevice\":\"BUILT_IN\"}},\"transaction\":{\"source\":\"CARD_PRESENT\"},\"sourceOfFunds\":{\"type\":\"CARD\",\"provided\":{\"card\":{\"emvRequest\":{\"82\":\"1980\",\"84\":\"A0000000041010\",\"95\":\"0000008001\",\"4F\":\"A0000000041010\",\"5A\":\"2223600089700011\",\"9A\":\"201105\",\"9B\":\"0000\",\"9C\":\"00\",\"5F2A\":\"784\",\"5F24\":\"491231\",\"5F34\":\"01\",\"9F02\":\"000000001000\",\"9F03\":\"000000000000\",\"9F07\":\"FFC0\",\"9F09\":\"0002\",\"9F10\":\"0110A00000000000000000000000000000FF\",\"9F1A\":\"784\",\"9F1E\":\"2BC7A55C\",\"9F26\":\"CF411B2476C7CC8B\",\"9F27\":\"80\",\"9F33\":\"600808\",\"9F34\":\"1F0302\",\"9F35\":\"21\",\"9F36\":\"0001\",\"9F37\":\"EE010801\",\"9F39\":\"07\"},\"sequenceNumber\":\"001\",\"expiry\":{\"year\":\"49\",\"month\":\"12\"},\"number\":\"2223600089700011\",\"track2\":\"2223600089700011=49122010123456789\"}}}}";
	//ReqMsgSize=RequestMessage.length();
	DBGF_TRACE("FullMessageMPGS - MessageSize %d  Message : %s", ReqMsgSize,
			RequestMessage.c_str());

	DBGF_TRACE("msg size %d", ReqMsgSize);

	if (txnType!=common::MPGS_RETRIEVE)
	{	if (ReqMsgSize <= 0) {
			CleanCurl();
			ERROR_RETURN(MSG_PACK_ERROR);
		}
	}

	if (NULL >= mptrCurlHnd) {
		CleanCurl();
		DBGF_TRACE("before  curl_easy_perform NULL>=mptrCurlHnd");
		ERROR_RETURN(CURLE_FAILED_INIT);
	}

	//--EMAD--221122-- update Journal after building
	if(txnType!=common::MPGS_RETRIEVE)	{
		if ((result = journal->Update(TxnDataContainer)) != SUCCESS)
			ERROR_RETURN(result);
	}
	//--EMAD--051223-- add CIB to the merchant ID as a double check in case if it
	if(M_ID.find("CIB") == std::string::npos)
		M_ID="CIB"+M_ID;
	std::string MerID="merchant."+M_ID;
	std::string Host_PWD="";
	DBGF_TRACE("userName: %s", MerID.c_str());

	AppComponents::getInstance()->getConfig()->get(CONFIG_HOST_MERCHANT_CONFIG_HOST_PASSWORD,Host_PWD);
	DBGF_TRACE("Host_PWDval: %s", Host_PWD.c_str());

	struct curl_slist *list = NULL;
	list = curl_slist_append(list, "Content-Type: application/json");
	list = curl_slist_append(list, "connection: keep-alive");
	curl_easy_setopt(mptrCurlHnd, CURLOPT_HTTPHEADER, list);
	mCurl_Resp_data_buff.clear();
    curl_easy_setopt(mptrCurlHnd, CURLOPT_HTTPAUTH, (long)CURLAUTH_BASIC);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_USERNAME, MerID.c_str());
	curl_easy_setopt(mptrCurlHnd,  CURLOPT_PASSWORD, Host_PWD.c_str());
	if(common::MPGS_RETRIEVE==txnType)
	curl_easy_setopt(mptrCurlHnd, CURLOPT_CUSTOMREQUEST, "GET");//--EMAD--102422--
	else
	curl_easy_setopt(mptrCurlHnd, CURLOPT_CUSTOMREQUEST, "PUT");
	curl_easy_setopt(mptrCurlHnd, CURLOPT_POSTFIELDS, RequestMessage.c_str());
	curl_easy_setopt(mptrCurlHnd, CURLOPT_POSTFIELDSIZE_LARGE,
			(curl_off_t) RequestMessage.length());
	CURLcode ret = curl_easy_perform(mptrCurlHnd);
	DBGF_TRACE("curl_easy_perform retval:%d", ret);
	curl_slist_free_all(list); /* free the list again */

	//statusMsg.executeAsMessage();
	generic::StatusVC::displayWaitingStatus(tr(UI_STR_PLEASE_WAIT),
			tr(UI_STR_PLEASE_WAIT), tr(UI_STR_PROCESSING_MESSAGE));
	if (CURLE_OK != ret) {
		if (ret == HOST_COMM_SEND_ERROR||ret==CURLE_COULDNT_CONNECT) {
			long txnInfo = 0L;
			TxnDataContainer.GetDataLong(TAG_TXN_INFO, txnInfo);

			// Reset reversal flag
			txnInfo &= ~TXN_INFO_REVERSAL;

			TxnDataContainer.SetDataLong(TAG_TXN_INFO, txnInfo);
		}
		ProcessProtocolException(TxnDataContainer, ret);
		CleanCurl();
		ERROR_RETURN(ret);
	}

	DBGF_TRACE("MPGS ParseResponse");
	std::map < string, std::string > lResData;


	//--EMAD--TEST--
	//mCurl_Resp_data_buff ="{\"authorizationResponse\":{\"commercialCardIndicator\":\"1\",\"date\":\"0907\",\"financialNetworkCode\":\"MCC\",\"financialNetworkDate\":\"2022-09-08\",\"posData\":\"0000000000300\",\"posEntryMode\":\"051\",\"processingCode\":\"000000\",\"responseCode\":\"00\",\"stan\":\"123063\",\"time\":\"155753\",\"transactionIdentifier\":\"011E1N\"},\"gatewayEntryPoint\":\"WEB_SERVICES_API\",\"merchant\":\"CIB290001\",\"order\":{\"amount\":100000.00,\"authenticationStatus\":\"AUTHENTICATION_NOT_IN_EFFECT\",\"chargeback\":{\"amount\":0,\"currency\":\"EGP\"},\"creationTime\":\"2022-09-07T15:57:53.224Z\",\"currency\":\"EGP\",\"id\":\"E031731307092022185756000001\",\"lastUpdatedTime\":\"2022-09-07T15:57:55.320Z\",\"merchantAmount\":100000.00,\"merchantCategoryCode\":\"7011\",\"merchantCurrency\":\"EGP\",\"status\":\"CAPTURED\",\"totalAuthorizedAmount\":100000.00,\"totalCapturedAmount\":100000.00,\"totalDisbursedAmount\":0.00,\"totalRefundedAmount\":0.00},\"posTerminal\":{\"address\":{\"country\":\"EGY\"},\"attended\":\"ATTENDED\",\"cardPresenceCapability\":\"CARD_PRESENT_AND_CARD_NOT_PRESENT\",\"cardholderActivated\":\"NOT_CARDHOLDER_ACTIVATED\",\"inputCapability\":\"CONTACTLESS_CHIP\",\"lane\":\"22930009\",\"location\":\"MERCHANT_TERMINAL_ON_PREMISES\",\"onlineReasonCode\":\"FORCED_BY_TERMINAL\",\"panEntryMode\":\"CHIP\",\"pinEntryCapability\":\"PIN_SUPPORTED\",\"pinLengthCapability\":12,\"serialNumber\":\"V1E0317313\"},\"response\":{\"acquirerCode\":\"00\",\"acquirerMessage\":\"Approved\",\"gatewayCode\":\"APPROVED\"},\"result\":\"SUCCESS\",\"risk\":{\"response\":{\"gatewayCode\":\"NOT_CHECKED\",\"provider\":\"BRIGHTERION\",\"review\":{\"decision\":\"NOT_REQUIRED\"},\"rule\":[{\"name\":\"UNABLE_TO_RISK_SCORE\",\"type\":\"ERROR\"},{\"data\":\"519379\",\"name\":\"MSO_BIN_RANGE\",\"recommendation\":\"NO_ACTION\",\"type\":\"MSO_RULE\"}]}},\"sourceOfFunds\":{\"provided\":{\"card\":{\"brand\":\"MASTERCARD\",\"emvRequest\":{\"5F2A\":\"818\",\"5F34\":\"01\",\"82\":\"3900\",\"84\":\"A0000000041010\",\"95\":\"0000088000\",\"9A\":\"220907\",\"9C\":\"00\",\"9F02\":\"000010000000\",\"9F03\":\"000000000000\",\"9F09\":\"0002\",\"9F10\":\"0110A04001220000000000000000000000FF\",\"9F1A\":\"818\",\"9F26\":\"606ED166266E3421\",\"9F27\":\"80\",\"9F33\":\"E0F848\",\"9F34\":\"1E0300\",\"9F35\":\"22\",\"9F36\":\"0508\",\"9F37\":\"BC0F6FDB\"},\"expiry\":{\"month\":\"3\",\"year\":\"26\"},\"fundingMethod\":\"CREDIT\",\"number\":\"519379xxxxxx6638\",\"scheme\":\"MASTERCARD\",\"sequenceNumber\":\"01\",\"storedOnFile\":\"NOT_STORED\",\"trackDataProvided\":true}},\"type\":\"CARD\"},\"timeOfLastUpdate\":\"2022-09-07T15:57:55.320Z\",\"timeOfRecord\":\"2022-09-07T15:57:53.271Z\",\"transaction\":{\"acquirer\":{\"batch\":20220907,\"date\":\"0907\",\"id\":\"CIB_S2I\",\"merchantId\":\"290001\",\"settlementDate\":\"2022-09-07\",\"timeZone\":\"+0200\",\"transactionId\":\"011E1N\"},\"amount\":100000.00,\"authenticationStatus\":\"AUTHENTICATION_NOT_IN_EFFECT\",\"authorizationCode\":\"016415\",\"currency\":\"EGP\",\"id\":\"E031731307092022185756\",\"receipt\":\"225015123063\",\"source\":\"CARD_PRESENT\",\"stan\":\"123063\",\"terminal\":\"CIBS2I01\",\"type\":\"PAYMENT\"},\"version\":\"62\"}\n";

	if ((result = ParseMPGSResponse(MsgID, mCurl_Resp_data_buff,
			TxnDataContainer, lResData)) != SUCCESS) {
        TxnDataContainer.SetDataLong(TAG_TXN_INFO, txnInfo);
		CleanCurl();
		ERROR_RETURN(result);
	}
	//CleanCurl();
	//   DBGF_TRACE("AnalysePaymentResponse");

	//--EMAD--250822-- Add analyse so we can extract the data from the map
  	if ((result = AnalyseMPGSResponse(TxnDataContainer,lResData)) != SUCCESS) {
  		DBGF_TRACE("MPGS AnalysePaymentResponse failed ");
   		ERROR_RETURN(result);
  	}
	DBGF_TRACE("MPGS Process done");
	return SUCCESS;
}
void Acquirer::GET_TRX_ORD_ID(std::string &OrderID , std::string& TrxID)
{
	long Stan = 0;
	stringstream TRXstring;
	std::string currentDateTime;
	std::string currTime;
	std::string SERIALNO="";

	vfisysinfo::sysGetPropertyString(vfisysinfo::SYS_PROP_HW_SERIALNO,SERIALNO);
	SERIALNO.erase(remove(SERIALNO.begin(), SERIALNO.end(), '-'), SERIALNO.end());
	SERIALNO= SERIALNO.substr(SERIALNO.length()-8, 8);

	GetStan(Stan);

	TRXstring << setfill('0') << setw(6) << std::right << Stan;
	utility::getCurrentDateTime(utility::DDMMYYYY,currentDateTime);
	utility::getCurrentDateTime(utility::HHMMSS, currTime);
	TrxID=SERIALNO+currentDateTime+currTime;
	OrderID= SERIALNO+currentDateTime+currTime+TRXstring.str();

}

// IPN
//#define SIMULATE_IPN_RESPONSE

#ifdef SIMULATE_IPN_RESPONSE
////////////////////////////////////// just for tests //////////////////////////////////////

  // for simulate response

      int setCreateKeyResponse(std::string& aResp,transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer,CIBIPNMessageID aMsgID)
      {
    #ifndef UX_BUILD

    	vfiipc::JSObject lResp;

    	lResp("payment_token")= "ZXlKaGJHY2lPaUpJVXpVeE1pSXNJblI1Y0NJNklrcFhWQ0o5LmV5SjFjMlZ5WDJsa0lqb3hNeXdpWVcxdmRXNTBYMk5sYm5SeklqbzFNREFzSW1OMWNuSmxibU41SWpvaVJVZFFJaXdpYVc1MFpXZHlZWFJwYjI1ZmFXUWlPak01TXpRc0ltOXlaR1Z5WDJsa0lqb3hPVE14TVRJc0ltSnBiR3hwYm1kZlpHRjBZU0k2ZXlKbWFYSnpkRjl1WVcxbElqb2lUa0VpTENKc1lYTjBYMjVoYldVaU9pSk9RU0lzSW5OMGNtVmxkQ0k2SWs1Qklpd2lZblZwYkdScGJtY2lPaUlzSWl3aVpteHZiM0lpT2lJc0lpd2lZWEJoY25SdFpXNTBJam9pTENJc0ltTnBkSGtpT2lKT1FTSXNJbk4wWVhSbElqb2lUa0VpTENKamIzVnVkSEo1SWpvaVRrRWlMQ0psYldGcGJDSTZJazVCSWl3aWNHaHZibVZmYm5WdFltVnlJam9pVGtFaUxDSndiM04wWVd4ZlkyOWtaU0k2SWs1Qklpd2laWGgwY21GZlpHVnpZM0pwY0hScGIyNGlPaUpPUVNKOUxDSnNiMk5yWDI5eVpHVnlYM2RvWlc1ZmNHRnBaQ0k2Wm1Gc2MyVXNJbVY0ZEhKaElqcDdmU3dpYzJsdVoyeGxYM0JoZVcxbGJuUmZZWFIwWlcxd2RDSTZabUZzYzJVc0ltVjRjQ0k2TVRjeE5qUTJORFU1Tm4wLmg4WVRLaGNpYWEyTDBlMjQ0ZzB0Wnpvc2k3ZGJ0QUpMNHlfd21ZU3F0dHp1YlQ5NUttZVRaSFFKTmtWZk1veXN4cjhfUld5ZHpxcE5fYXZMSXZVa1Nn";
    	lResp("integration")= 3934;

      	aResp=lResp.dump();
    #endif
      	return SUCCESS;
      }
    int setGeneratePayOrderResponse(std::string& aResp,transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer,CIBIPNMessageID aMsgID)
      {
    #ifndef UX_BUILD

    	vfiipc::JSObject lResp;
		
		vfiipc::JSObject ldata;
		ldata("validity")= 60;

    	lResp("id")= "5";
    	lResp("message")= "Successful";
    	lResp("qr_code")= "https://ipn.eg/M/Q/costasettlement4/cibmerchant?MN=COASTA%20CAFE%20%20%E2%80%93%20Americana%205th%20settlement%20%E2%80%8E4&TA=100.00&RN=283834276&EXP=2025-04-1013:50:41.740&MV=1&ISIGN=23052608MEQCIBvUIIqm+Z2XsGzst72TcDmqKqEjgbLiJTMtRmq55pB3AiBKDIOEGXd5bilp3lBxHwD85FtZvWdEXUokij54Xbu+iA==";
		lResp("data")= ldata;
      	aResp=lResp.dump();
    #endif
      	return SUCCESS;
      }

    int setPayOrderNotficationResponse(std::string& aResp,transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer,CIBIPNMessageID aMsgID)
    {
  #ifndef UX_BUILD

    	vfiipc::JSObject lResp;
		
		vfiipc::JSObject ldata;
		ldata("payer_address")= "A@A";
		ldata("tip")= true;
		ldata("paid_tip")= 6;
		ldata("customer_ref_num")= "123456789";
		ldata("merchant_ref_number")= "285540017";

    	lResp("id")= "5";
    	lResp("success")= true;
    	lResp("message")= "success";
		lResp("data")= ldata;
			
    	aResp=lResp.dump();
   #endif
    	return SUCCESS;
    }

    int setIPNRefundResponse(std::string& aResp,transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer,CIBIPNMessageID aMsgID)
      {
    #ifndef UX_BUILD
      	vfiipc::JSObject lResp;


      	aResp=lResp.dump();
    #endif
      	return SUCCESS;
      }

    int setOrderCancelResponse(std::string& aResp,transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer,CIBIPNMessageID aMsgID)
      {
  #ifndef UX_BUILD
  	  vfiipc::JSObject lResp;


      	aResp=lResp.dump();
    #endif
      	return SUCCESS;
      }

    int setForceClosureResponse(std::string& aResp,transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer,CIBIPNMessageID aMsgID)
      {
    #ifndef UX_BUILD
      	vfiipc::JSObject lResp;

		vfiipc::JSObject ldata;
		ldata("payer_address")= "A@A";
		ldata("tip")= false;
		ldata("paid_tip")= 600;
		ldata("customer_ref_num")= "123456789";
		ldata("merchant_ref_number")= "285540017";

    	lResp("id")= "5";
    	lResp("success")= true;
    	lResp("message")= "Successful";
		lResp("data")= ldata;

      	aResp=lResp.dump();
    #endif
      	return SUCCESS;
      }

  int setIPNresponse(std::string& aResp,transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer,CIBIPNMessageID aMsgID)
  {
#ifndef UX_BUILD
	  switch(aMsgID)
  	{
  		case CIBIPNMSGID_CREATEKEY:
  			setCreateKeyResponse(aResp,TxnDataContainer,aMsgID);
  		    break;
		case CIBIPNMSGID_GENERATEPAYORDER:
  			setGeneratePayOrderResponse(aResp,TxnDataContainer,aMsgID);
  		    break;
  		case CIBIPNMSGID_PAYORDERNOTFICATION:
  			setPayOrderNotficationResponse(aResp,TxnDataContainer,aMsgID);
  		   break;
  		case CIBIPNMSGID_REFUND:
  			setIPNRefundResponse(aResp,TxnDataContainer,aMsgID);
  			break;
  		case CIBIPNMSGID_ORDERCANCEL:
  		    setOrderCancelResponse(aResp,TxnDataContainer,aMsgID);
  		  	break;
  		case CIBIPNMSGID_FORCECLOSURE:
  			setForceClosureResponse(aResp,TxnDataContainer,aMsgID);
  			break;
  		default:
  			break;
  	}

#endif
  	return SUCCESS;
  }
////////////////////////////////////// just for tests //////////////////////////////////////
#endif

curl_socket_t IPN_opensocket_callback(void *clientp, curlsocktype purpose, struct curl_sockaddr *address){

	Acquirer* acquirer =(Acquirer*) AppComponents::getInstance()->getCIBAcquirer();
	if((!acquirer) || (!clientp))
		return CURL_SOCKET_BAD;
	transaction::GenericDataContainer* pGenericDataContainer=(transaction::GenericDataContainer*) clientp;
	int result = acquirer->ConnectAsyncWait(*pGenericDataContainer,common::ActiveMediaModes::IPN);
	if (result != SUCCESS){
		return CURL_SOCKET_BAD;
	}
	int lSocket=acquirer->Host->GetSocketID();
	if(-1== lSocket)
		return CURL_SOCKET_BAD;
	return lSocket;
}

int Acquirer::ProcessIPN(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer){

	DBGF_TRACE("Acquirer ProcessIPN entry");

	std::string TxnName;
	TxnDataContainer.GetDataString(TAG_TXN_TRN_NAME,TxnName);

	CIBIPNMessageID MsgID;
	int txnType = common::UNDEFINED;
	TxnDataContainer.GetDataInt(TAG_TXN_TRN_TYPE,txnType);

	if(txnType==common::IPN_ORDERCANCEL)
	{
		DBGF_TRACE("Display Cancel Processing...");
		generic::StatusVC statusMsg;
		generic::StatusVC::displayWaitingStatus(TxnName,
				tr(UI_STR_PLEASE_WAIT),
				"Transaction Cancelling");
	}

	DL_UINT16 ReqMsgSize = 0;
	int RespMsgSize = 0;

	ResponseMessage.clear();
	RequestMessage.clear();

	int result = 0;

	DBGF_TRACE("msg data initialize");
	ptrAcqMsgData->Initialize();

	MsgID = CIBIPNMSGID_GENERATEPAYORDER;
	DBGF_TRACE("GetTransactionMsgID");
	if ((result = GetIPNTransactionMsgID(TxnDataContainer, MsgID)) != SUCCESS)
	{
		DBGF_TRACE("Cant get msgId");
		ERROR_RETURN(result);
	}

	DBGF_TRACE("MsgID %d", MsgID);

	InitCurl();
	if (NULL >= mptrCurlHnd) {
		DBGF_TRACE("before  curl_easy_perform NULL>=mptrCurlHnd");
		ERROR_RETURN(CURLE_FAILED_INIT);
	}
	DBGF_TRACE("NBE IPN BuildMessage");
	if ((result = BuildIPNMessage(MsgID, RequestMessage, ReqMsgSize,	TxnDataContainer)) != SUCCESS)
	{
		CleanCurl();

		DBGF_TRACE("Cant build a message");

		ERROR_RETURN(result);
	}

	DBGF_TRACE("FullMessageMIGS - MessageSize %d  Message : %s", ReqMsgSize,
			RequestMessage.c_str());

	DBGF_TRACE("msg size %d", ReqMsgSize);
	if (ReqMsgSize <= 0) {
		CleanCurl();
		ERROR_RETURN(MSG_PACK_ERROR);
	}

	if (NULL >= mptrCurlHnd) {
		CleanCurl();
		DBGF_TRACE("before  curl_easy_perform NULL>=mptrCurlHnd");
		ERROR_RETURN(CURLE_FAILED_INIT);
	}


#ifdef SIMULATE_IPN_RESPONSE
	setIPNresponse(mCurl_Resp_data_buff,TxnDataContainer,MsgID);

#else
	struct curl_slist *list = NULL;
	mCurl_Resp_data_buff.clear();

	list = curl_slist_append(list, "Content-Type: application/json");
	curl_easy_setopt(mptrCurlHnd, CURLOPT_HTTPHEADER, list);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_POSTFIELDS, RequestMessage.c_str());
	curl_easy_setopt(mptrCurlHnd, CURLOPT_POSTFIELDSIZE_LARGE,(curl_off_t) RequestMessage.length());

	list = curl_slist_append(list, "Host: accept-alpha.paymob.com");
	curl_easy_setopt(mptrCurlHnd, CURLOPT_HTTPHEADER, list);

	if(MsgID == CIBIPNMSGID_PAYORDERNOTFICATION ){
		int validity;
		TxnDataContainer.GetDataInt(TAG_IPN_data_validity,validity);
		curl_easy_setopt(mptrCurlHnd, CURLOPT_TIMEOUT, validity);

		curlm = curl_multi_init();
		curl_multi_add_handle(curlm, mptrCurlHnd);
//		curlMCode = curl_multi_perform(curlm, &curlIsRunning);

		return SUCCESS;

	}
	else
		curl_easy_setopt(mptrCurlHnd, CURLOPT_TIMEOUT, 50L);

	CURLcode ret = curl_easy_perform(mptrCurlHnd);

	DBGF_TRACE("curl_easy_perform retval:%d", ret);

	curl_slist_free_all(list); /* free the list again */

	//statusMsg.executeAsMessage();
	generic::StatusVC::displayWaitingStatus(TxnName,tr(UI_STR_PLEASE_WAIT),tr(UI_STR_PROCESSING_MESSAGE));

	if (CURLE_OK != ret){
		ProcessProtocolException(TxnDataContainer, ret);
		DBGF_TRACE("curl_easy_perform error: %s", curl_easy_strerror(ret));
		ERROR_RETURN(ret);
	}
#endif
	DBGF_TRACE("IPN ParseResponse");
	std::map<string, std::string> lResData;

	result = ParseIPNResponse(MsgID, mCurl_Resp_data_buff,TxnDataContainer,lResData);

	CleanCurl();

	if (result != SUCCESS)
		ERROR_RETURN(result);

	   DBGF_TRACE("AnalyseIPNResponse");

	if ((result = AnalyseIPNResponse(TxnDataContainer,lResData)) != SUCCESS)
	{
		DBGF_TRACE("IPN AnalysePaymentResponse failed ");

		ERROR_RETURN(result);
	}

	DBGF_TRACE("IPN ProcessIPN done");
	return SUCCESS;
}

int Acquirer::GetBitmapDef(CIBIPNMessageID /*[in]*/ID,
		CIBIPNBitmapDef **BmpDef) {
	int index = 0;

	if (&IPNBitmapDef[index] == NULL)
		ERROR_RETURN(BITMAP_NOT_DEFINED_ERROR);

	DBGF_TRACE("GetBitmapDef searching for MsgID %d", ID);
	while (&IPNBitmapDef[index] != NULL) {
		if ((ID == IPNBitmapDef[index].MsgID)) {
			*BmpDef = &IPNBitmapDef[index];
			DBGF_TRACE("Found on index %d", index);
			return SUCCESS;
		}
		index++;
	}
	ERROR_RETURN(MSG_ID_NOT_SUPPORTED_ERROR);
}

int Acquirer::GetIPNTransactionMsgID(GenericDataContainer /*[in]*/TxnDataContainer,CIBIPNMessageID &ID) {
	int txnType = common::UNDEFINED;
	TxnDataContainer.GetDataInt(TAG_TXN_TRN_TYPE, txnType);
	switch (txnType) {
	case common::IPN_CREATEKEY:
		ID = CIBIPNMSGID_CREATEKEY;
		break;
	case common::IPN_GENERATEPAYORDER:
		ID = CIBIPNMSGID_GENERATEPAYORDER;
		break;
	case common::IPN_PAYORDERNOTFICATION:
		ID = CIBIPNMSGID_PAYORDERNOTFICATION;
		break;
	case common::IPN_REFUND:
		ID = CIBIPNMSGID_REFUND;
		break;
	case common::IPN_ORDERCANCEL:
		ID = CIBIPNMSGID_ORDERCANCEL;
		break;
	case common::IPN_FORCECLOSURE:
		ID = CIBIPNMSGID_FORCECLOSURE;
		break;
	case common::IPN_REFUND_INQ:
		ID = CIBIPNMSGID_REFUNDINQUIRY;
		break;
	default:
		ERROR_RETURN(MSG_ID_NOT_SUPPORTED_ERROR);
	}
	return SUCCESS;
}

int Acquirer::BuildIPNMessage(CIBIPNMessageID MsgID,	std::string& MessageBuf, DL_UINT16& MessageSize,GenericDataContainer& /*[in,out]*/TxnDataContainer){

	DBGF_TRACE("inside BuildIPNloadReceiptMessage");
	CIBIPNBitmapDef* BmpDef = NULL;
	int result = 0;
	DL_UINT16 HeaderSize = 0;
	bool EncryptionEnabled = false;

	AcquirerMessageDataConfigParams defaultConfigParams; // Sets default config data in constructor
	defaultConfigParams.FetchAcquirerMessageDataConfigParams(); //--HSHM--190418--

//	_MessagePacker::JSONMessagePacker lMsgPacker(IPN_FIELDS_STR);
	_MessagePacker::IPNMessagePacker lMsgPacker;

	IPNMessageData lMsgData(defaultConfigParams);

	lMsgData.setTransactionDataContainer(&TxnDataContainer);
	lMsgPacker.SetAcquirerMessageData(
//			(_MessagePacker::JSONMessagePacker::IAcquirerMessageData*) &lMsgData);
			(_MessagePacker::IPNMessagePacker::IAcquirerMessageData*) &lMsgData);

	DBGF_TRACE("GetBitmapDef...");
	if ((result = GetBitmapDef(MsgID, &BmpDef)) != SUCCESS) {
		DBGF_TRACE("GetBitmapDef failed");
		ERROR_RETURN(result);
	}

	std::string lIPN_Url;
	TxnDataContainer.GetDataString(TAG_IPN_API_URL,lIPN_Url);

	// this ip & port will be overwritten by the iPN_opensocket_callback function
	lIPN_Url = "https://10.10.10.10:443" + lIPN_Url;

	curl_easy_setopt(mptrCurlHnd, CURLOPT_URL,lIPN_Url.c_str());
	curl_easy_setopt(mptrCurlHnd, CURLOPT_USERAGENT, "POS");
	curl_easy_setopt(mptrCurlHnd, CURLOPT_MAXREDIRS, 50L);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_HTTP_VERSION,	(long) CURL_HTTP_VERSION_2_0);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_USE_SSL, CURLUSESSL_TRY);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_SSL_VERIFYPEER, 0L);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_SSL_VERIFYHOST, 0L);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_SSL_VERIFYSTATUS, 0L);


	curl_easy_setopt(mptrCurlHnd, CURLOPT_OPENSOCKETFUNCTION, IPN_opensocket_callback);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_OPENSOCKETDATA,&TxnDataContainer);

	curl_easy_setopt(mptrCurlHnd, CURLOPT_CLOSESOCKETFUNCTION, QR_closesocket_callback);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_SOCKOPTFUNCTION, QR_sockopt_callback);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_VERBOSE, 1L);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_TCP_KEEPALIVE, 0L);

	curl_easy_setopt(mptrCurlHnd, CURLOPT_DEBUGDATA, this);
	curl_easy_setopt(mptrCurlHnd, CURLOPT_DEBUGFUNCTION, CURL_debug_callback);

//	result = lMsgPacker.PackIPN(*BmpDef->ReqParams, MessageBuf, &MessageSize);
	result = lMsgPacker.Pack(*BmpDef->ReqParams, MessageBuf, &MessageSize);

	//result=SUCCESS;//remove it
	if (result != SUCCESS) {
		DBGF_TRACE("Pack failed");
		MessageSize = 0;
		ERROR_RETURN(result);
	}

	MessageSize += HeaderSize;
	return SUCCESS;
}

int Acquirer::ParseIPNResponse(CIBIPNMessageID ID, std::string aMessageBuf,
		GenericDataContainer& /*[in,out]*/TxnDataContainer,std::map<string, std::string>& aResData){

	int result = 0;
	std::string lTrxName;
	CIBIPNBitmapDef* BmpDef = NULL;

	if ((aMessageBuf.length() == 0) || (ptrMsgPacker == NULL)
			|| (ptrAcqMsgData == NULL)) {
		DBGF_TRACE("Parse Response Failure - NULL pointer");
		ERROR_RETURN(MSG_BUFFER_NULL_ERROR);
	}

	if ((result = GetBitmapDef(ID, &BmpDef)) != SUCCESS)
		ERROR_RETURN(result);

	DBGF_TRACE("Message After Decryption: %d", aMessageBuf.length());
	DBGF_TRACE("%s",aMessageBuf.c_str());

	AcquirerMessageDataConfigParams defaultConfigParams; // Sets default config data in constructor
	defaultConfigParams.FetchAcquirerMessageDataConfigParams();


//	_MessagePacker::JSONMessagePacker lMsgPacker(QR_FIELDS_STR);
	_MessagePacker::IPNMessagePacker lMsgPacker;

	IPNMessageData lMsgData(defaultConfigParams);

	lMsgData.setTransactionDataContainer(&TxnDataContainer);
//	lMsgPacker.SetAcquirerMessageData((_MessagePacker::JSONMessagePacker::IAcquirerMessageData*) &lMsgData);
	lMsgPacker.SetAcquirerMessageData((_MessagePacker::IPNMessagePacker::IAcquirerMessageData*) &lMsgData);

//	if ((result = lMsgPacker.UnPackIPN(*BmpDef->RspParams,
	if ((result = lMsgPacker.UnPack(*BmpDef->RspParams,
			(uint8_t*)aMessageBuf.c_str(),
			(uint16_t)aMessageBuf.length())) != SUCCESS)
	{
		ERROR_RETURN(result);
	}

	lMsgData.GetResponseData(aResData);

	return SUCCESS;
}


int Acquirer::AnalyseIPNResponse(GenericDataContainer& /*[out]*/TxnDataContainer,std::map<std::string,std::string> &aResData){
	int result = 0;
	std::map<std::string, std::string>::iterator respIter;

	DBGF_TRACE("Acquirer::AnalyseIPNResponse...");

	std::string tempString;
	bool tempBool;

	int txnType;
	TxnDataContainer.GetDataInt(TAG_TXN_TRN_TYPE, txnType);

	// the common optional fields
	
	if((respIter=aResData.find(IPN_FIELDS_STR[IPN_message])) == aResData.end()){
		DBGF_TRACE("ReqData.find(IPN_message)");
	}
	else{
		TxnDataContainer.SetDataString(TAG_IPN_message, respIter->second);
	}

	// if there is message inside the data use it instead of the outside
	if((respIter=aResData.find("data_message")) == aResData.end()){
		DBGF_TRACE("ReqData.find(IPN_data_message)");
	}
	else{
		TxnDataContainer.SetDataString(TAG_IPN_message, respIter->second);
	}

	if((respIter=aResData.find("data_payer_address")) == aResData.end()){
		DBGF_TRACE("ReqData.find(IPN_data_payer_address)");
	}
	else{
		TxnDataContainer.SetDataString(TAG_IPN_data_payer_address, respIter->second);
	}
	if((respIter=aResData.find("data_customer_ref_num")) == aResData.end()){
		DBGF_TRACE("ReqData.find(IPN_data_customer_ref_num)");
	}
	else{
		TxnDataContainer.SetDataString(TAG_IPN_data_customer_ref_num, respIter->second);
	}
	if((respIter=aResData.find("data_merchant_ref_number")) == aResData.end()){
		DBGF_TRACE("ReqData.find(IPN_data_merchant_ref_number)");
	}
	else{
		TxnDataContainer.SetDataString(TAG_IPN_data_merchant_ref_number, respIter->second);
		AppComponents::getInstance()->getConfig()->set(config::CONFIG_IPN_MER_RRN, respIter->second);
	}

	if((respIter=aResData.find("data_acquirer_merchant_id")) == aResData.end()){
		DBGF_TRACE("ReqData.find(IPN_data_acquirer_merchant_id)");
	}
	else{
		if(respIter->second!="null")
			TxnDataContainer.SetDataString(TAG_IPN_merchant_id, respIter->second);
	}


	TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_DECLINED);
	TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::DECLINED);

	if(txnType == common::IPN_CREATEKEY){

		if((respIter=aResData.find(IPN_FIELDS_STR[IPN_payment_token])) == aResData.end())
		{
			DBGF_TRACE("ReqData.find(IPN_payment_token)");
			ERROR_RETURN(BASE_RESPONSE_VALIDATION_ERROR);
		}
		else{
			TxnDataContainer.SetDataString(TAG_IPN_payment_token, respIter->second);
			
			TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_APPROVED);
			TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS, common::APPROVED);
		}

	}
	else if(txnType == common::IPN_GENERATEPAYORDER){
		
		if((respIter=aResData.find(IPN_FIELDS_STR[IPN_qr_code])) == aResData.end())
		{
			DBGF_TRACE("ReqData.find(IPN_qr_code)");
			ERROR_RETURN(BASE_RESPONSE_VALIDATION_ERROR);
		}
		else{
			TxnDataContainer.SetDataString(TAG_IPN_qr_code, respIter->second);
		}

		if((respIter=aResData.find(IPN_FIELDS_STR[IPN_id])) == aResData.end())
		{
			DBGF_TRACE("ReqData.find(IPN_id)");
			ERROR_RETURN(BASE_RESPONSE_VALIDATION_ERROR);
		}
		else{
			TxnDataContainer.SetDataString(TAG_IPN_transactionId, respIter->second);
		}

		if((respIter=aResData.find("data_validity")) == aResData.end())
		{
			DBGF_TRACE("ReqData.find(IPN_data_validity)");
			ERROR_RETURN(BASE_RESPONSE_VALIDATION_ERROR);
		}
		else{
			TxnDataContainer.SetDataInt(TAG_IPN_data_validity, std::stoi(respIter->second));
		}

		TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_APPROVED);
		TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS, common::APPROVED);

	}
	else if(txnType == common::IPN_ORDERCANCEL){ // cancel
		// do nothing // any reply is considered success
	}
	else if(txnType == common::IPN_REFUND || txnType == common::IPN_REFUND_INQ){ // refund and refund inquiry

		if((respIter=aResData.find("data_txn_response_code")) == aResData.end()){
			DBGF_TRACE("ReqData.find(IPN_data_txn_response_code)");
		}
		else{
			TxnDataContainer.SetDataString(TAG_IPN_data_txn_response_code, respIter->second);
		}

		if((respIter=aResData.find(IPN_FIELDS_STR[IPN_id])) == aResData.end())
		{
			DBGF_TRACE("ReqData.find(IPN_id)");
			ERROR_RETURN(BASE_RESPONSE_VALIDATION_ERROR);
		}
		else{
			TxnDataContainer.SetDataString(TAG_IPN_transactionId, respIter->second); // get the new refund id
		}

		if((respIter=aResData.find(IPN_FIELDS_STR[IPN_pending])) == aResData.end())
		{
			DBGF_TRACE("ReqData.find(IPN_pending)");
			ERROR_RETURN(BASE_RESPONSE_VALIDATION_ERROR);
		}
		else{
			if (respIter->second == "true"){
				TxnDataContainer.SetDataBool(TAG_IPN_pending, true);
				ERROR_RETURN(BASE_RESPONSE_VALIDATION_ERROR);
			}
			else{
				TxnDataContainer.SetDataBool(TAG_IPN_pending, false);
			}
		}

		if((respIter=aResData.find(IPN_FIELDS_STR[IPN_success])) == aResData.end())
		{
			DBGF_TRACE("ReqData.find(IPN_success)");
			ERROR_RETURN(BASE_RESPONSE_VALIDATION_ERROR);
		}
		else{
			if (respIter->second == "true"){
				TxnDataContainer.SetDataBool(TAG_IPN_success, true);

				TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_APPROVED);
				TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS, common::APPROVED);
			}
		}
	}
	else{ // inquiry or tfc

		if((respIter=aResData.find(IPN_FIELDS_STR[IPN_pending])) == aResData.end())
		{
			DBGF_TRACE("ReqData.find(IPN_pending)");
		}
		else{
			if (respIter->second == "true"){
				ERROR_RETURN(BASE_RESPONSE_VALIDATION_ERROR);
			}
		}

		if((respIter=aResData.find(IPN_FIELDS_STR[IPN_id])) == aResData.end())
		{
			DBGF_TRACE("ReqData.find(IPN_id)");
			ERROR_RETURN(BASE_RESPONSE_VALIDATION_ERROR);
		}
		else{
			tempString.clear();
			TxnDataContainer.GetDataString(TAG_IPN_transactionId, tempString);
			if(respIter->second != tempString)
				ERROR_RETURN(BASE_RESPONSE_VALIDATION_ERROR);
		}

		if((respIter=aResData.find("data_tip")) == aResData.end()){
			DBGF_TRACE("ReqData.find(IPN_data_tip)");
			ERROR_RETURN(BASE_RESPONSE_VALIDATION_ERROR);
		}
		else{
			tempBool = false;
			if (respIter->second == "true"){
				tempBool = true;
				if((respIter=aResData.find("data_paid_tip")) == aResData.end()){
					DBGF_TRACE("ReqData.find(IPN_data_paid_tip)");
//					ERROR_RETURN(BASE_RESPONSE_VALIDATION_ERROR);
					TxnDataContainer.SetDataString(TAG_IPN_data_paid_tip, "0.00");
				}
				else{
					TxnDataContainer.SetDataString(TAG_IPN_data_paid_tip, respIter->second);
				}
			}
			TxnDataContainer.SetDataBool(TAG_IPN_data_tip, tempBool);
		}

		if((respIter=aResData.find(IPN_FIELDS_STR[IPN_success])) == aResData.end())
		{
			DBGF_TRACE("ReqData.find(IPN_success)");
			ERROR_RETURN(BASE_RESPONSE_VALIDATION_ERROR);
		}
		else{
			if (respIter->second == "true"){
				TxnDataContainer.SetDataBool(TAG_IPN_success, true);
				
				TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_APPROVED);
				TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS, common::APPROVED);
			}
		}
	}

	return SUCCESS;
}

int Acquirer::FetchIPNReport(common::TransactionType type){
	DBGF_TRACE("FetchIPNReport");

	transaction::GenericDataContainer tempDataContainer;
	journal::IJournal* ljournal = AppComponents::getInstance()->getIPNJournal();
	int result;
	journal::IPNBatchTotals hostTotals;
	if(((result = ((journal::IPNJournal*)ljournal)->GetTotals(hostTotals)) != SUCCESS)||((hostTotals.GetSaleCount()==0)&&(hostTotals.GetRefundCount()==0)))
	{
		DBGF_TRACE("result: %d", result);
		//--EMAD--070722-- comment the alert as no need anymore 
		generic::AlertMessageViewController::displayWarning("Batch", "No IPN Batch Exist");
		return -1;
	}

	generic::StatusVC::displayWaitingStatus("Report",
			tr(UI_STR_PLEASE_WAIT),
			tr(UI_STR_PROCESSING_MESSAGE));
	this->FetchAcquirerConfig();

	transaction::GenericDataContainer dataContainer;
	dataContainer.SetDataInt(TAG_TXN_TRN_TYPE, type);
	// Merchant stuff
	dataContainer.SetDataString(TAG_ACQ_M_MID, m_configParams.cardAcceptorId);
	dataContainer.SetDataString(TAG_MER_NAME, m_configParams.merchantName);
	dataContainer.SetDataString(TAG_MER_ADDRESS, m_configParams.merchantAddress);

	dataContainer.SetDataLong(TAG_ACQ_M_BATCH_NUMBER, m_configParams.batchNumber);
	DBGF_TRACE("FetchReport BatchNum %d: ",m_configParams.batchNumber);

	std::string strTID = AppComponents::getInstance()->getNetworkProfile()->GetTerminalID();
	dataContainer.SetDataString(TAG_ACQ_M_TID, strTID);


	dataContainer.SetDataString(TAG_MER_NAME, m_configParams.merchantName);

	dataContainer.SetDataString(TAG_TXN_RECEIPT_FOOTER, "THANK YOU FOR USING CIB NETWORK");

	//set transaction start time
	time_t t = time(0);
	struct tm *dateTime = ::localtime(&t);
	dataContainer.SetDateTime(TAG_TXN_DATE_TIME, *dateTime);

//set IPN tID and MID
	std::string lData;
	lData.clear();
	AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_IPN_MID), lData);
	dataContainer.SetDataString(TAG_IPN_merchant_id,lData);
	//dataContainer->SetDataString(TAG_IPN_MerchantId,"10354064914"/*"10000001111"*/);

	lData.clear();
	AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_IPN_TID), lData);
	dataContainer.SetDataString(TAG_IPN_terminal_id,lData);


	//needed to print  MID
	lData.clear();
	AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_HOST_MERCHANT_CONFIG_CARD_ACCEPTOR_ID), lData);
	dataContainer.SetDataString(TAG_ACQ_M_MID,lData);

	//needed to print  TID
	lData.clear();
	AppComponents::getInstance()->getConfig()->get(std::string(config::CONFIG_ACQUIRER_TERMINAL_ID), lData);
	dataContainer.SetDataString(TAG_ACQ_M_TID,lData);

	if(type == common::SUMMRY_REPORT){
		IPNReportReceipt receipt("SUMMRY_REPORT_IPN.html");
		dataContainer.SetDataString(TAG_TXN_TRN_NAME,"instapay Summary Report");
		receipt.SetTransactionDataContainer(&dataContainer);
		receipt.SetIPNTotals(&hostTotals);
		receipt.execute();
	}
	else{
		IPNReportReceipt receipt("DETAILED_REPORT_IPN.html");

		dataContainer.SetDataString(TAG_TXN_TRN_NAME,"instapay Detailed Report");
		receipt.SetTransactionDataContainer(&dataContainer);
		receipt.SetIPNTotals(&hostTotals);
		receipt.execute();
	}

	DBGF_TRACE("FetchIPNReport end: success");
    return SUCCESS;
}

int Acquirer::ParseAndAnalyse(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer){

	DBGF_TRACE("Acquirer::ParseAndAnalyse");

	DBGF_TRACE("curl_multi_perform retval:%d", curlMCode);

	CIBIPNMessageID MsgID;
	GetIPNTransactionMsgID(TxnDataContainer, MsgID);

	std::map<string, std::string> lResData;

	int result = ParseIPNResponse(MsgID, mCurl_Resp_data_buff,TxnDataContainer,lResData);

	CleanCurl();

	if (result != SUCCESS)
		ERROR_RETURN(result);

	   DBGF_TRACE("AnalyseIPNResponse");

	if ((result = AnalyseIPNResponse(TxnDataContainer,lResData)) != SUCCESS)
	{
		DBGF_TRACE("IPN AnalysePaymentResponse failed ");

		ERROR_RETURN(result);
	}

	curl_global_cleanup();

	DBGF_TRACE("IPN ParseAndAnalyse done");
	return SUCCESS;
}


