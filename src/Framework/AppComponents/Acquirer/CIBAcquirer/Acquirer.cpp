#include <log/liblog.h>
#include <stdio.h>
#include <iomanip>
#include <sstream>
#include <cstdlib>
#include <stdlib.h>

#include "Acquirer.h"
#include "Framework\Core\Utilities\bcd_utils.h"
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Core\Utilities\util.h"
#include "Framework\Presentation\UI\Translation.h"
#include "Framework\AppComponents\Config\IConfigProvider.h"
#include "Framework\AppComponents\MessagePacker\IMessagePackerFactory.h"
#include "Framework\AppComponents\Acquirer\CIBAcquirerMessageData.h"
#include "Framework\AppComponents\MessagePacker\ISO8583MessagePacker.h"
#include "Framework\Core\Shared\AppException.h"
#include "Framework\Core\Shared\TransactionTags.h"
#include "Framework\AppComponents\Journal\JournalError.h"
#include "Framework\Core\Shared\GenericDataContainer.h"
#include "Framework\Core\Shared\TransactionInfo.h"
#include "Framework\AppComponents\Card\MerchantTags.h"

#include "Framework\AppComponents\AppComponents.h"
#include "Framework\AppComponents\Journal\VFIJournal.h"
#include <fstream>
#ifdef _VRXEVO
#include <sys/time.h>
#endif

//#include "Journal/VFI/VFIJournal.h"
using namespace std;

#define MSG_HEADER_LENGTH			5




using namespace config;
using namespace utility;
using namespace bcd;
using namespace _protocol;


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

// SPS - 1420/1421 - Transaction reversal advice

static DL_ISO8583_MSG_FIELD_DEF _fields1420[] = {
{   0  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Message Type Indicator
{   1  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // secondary bitmap
{   2  , 0, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Primary Account Number (PAN)
{   3  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Processing code
{   4  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Transaction amount
{   7  , 1, com_verifone_TLVLite::ConstData("\xDF\x07", 2)  }, // Transmission date and time
{   11  , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, // System Trace Audit Number (STAN)
{   12 , 1, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time
{   14 , 0, com_verifone_TLVLite::ConstData("\xDF\x14", 2)  }, // Expiry date
{   19 , 0, com_verifone_TLVLite::ConstData("\xDF\x19", 2)  }, // NII
{   22 , 1, com_verifone_TLVLite::ConstData("\xDF\x22", 2)  }, // POS data
{   23 , 0, com_verifone_TLVLite::ConstData("\xDF\x23", 2)  }, // PAN Sequence Number
{   32  , 0, com_verifone_TLVLite::ConstData("\xDF\x32", 2)  }, // Acquiring Institution Identification Code (AIIC)
{   35 , 0, com_verifone_TLVLite::ConstData("\xDF\x35", 2)  }, // Track 2 data
{   37 , 0, com_verifone_TLVLite::ConstData("\xDF\x37", 2)  }, // Retrieval reference number
{   38 , 0, com_verifone_TLVLite::ConstData("\xDF\x38", 2)  }, // Approval Code
{   41  , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID)
{   42  , 1, com_verifone_TLVLite::ConstData("\xDF\x42", 2)  }, // Card acceptor ID (CAID)
{   49 , 0, com_verifone_TLVLite::ConstData("\xDF\x49", 2)  }, // Transaction currency code
{   54 , 0, com_verifone_TLVLite::ConstData("\xDF\x54", 2)  }, // Additional amounts (sale + cash out)
{   55 , 0, com_verifone_TLVLite::ConstData("\xDF\x55", 2)  }, // ICC data
{   56 , 1, com_verifone_TLVLite::ConstData("\xDF\x56", 2)  }, // Original data elements
{   64  , 0, com_verifone_TLVLite::ConstData("\xDF\x64\x25", 3)  }, // Message Authentication Code
{   66  , 0, com_verifone_TLVLite::ConstData("\xDF\x66\x25", 3)  }, // Amounts, original fees
{   128  , 0, com_verifone_TLVLite::ConstData("\xDF\x1\x2\x8\x25", 4)  } // Message Authentication Code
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

DL_MSG_PARAM CIBReqParams[] = {
    {0000, "0000000000000000", _fields1800, (sizeof(_fields1800)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {9820, "8230000100800010", _fields9820, (sizeof(_fields9820)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {9820, "8230000100800010", _fields9820, (sizeof(_fields9820)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {9820, "8230000100C00010", _fields9820, (sizeof(_fields9820)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {1800, "8230000100C00010", _fields1800, (sizeof(_fields1800)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {1820, "8230000100C00010", _fields1820, (sizeof(_fields1820)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {200,  "3020058020C01204", _fields1200, (sizeof(_fields1200)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {1100, "7234068120C59201", _fields1100, (sizeof(_fields1100)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {1220, "723407052CC18701", _fields1220, (sizeof(_fields1220)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {1221, "723407052CC18701", _fields1220, (sizeof(_fields1220)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {1420, "323407012CC00701", _fields1420, (sizeof(_fields1420)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {1421, "323407012CC00701", _fields1420, (sizeof(_fields1420)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {1304, "8230000002800000", _fields1304, (sizeof(_fields1304)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {1520, "8230400100C04000", _fields1520, (sizeof(_fields1520)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {1521, "8230400100C04000", _fields1520, (sizeof(_fields1520)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {0000, "0000000000000000", _fields1800, (sizeof(_fields1800)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
};

DL_MSG_PARAM CIBRspParams[] = {
    {0000, "0000000000000000", _fields1810, (sizeof(_fields1810)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {9830, "0000000000000000", _fields9830, (sizeof(_fields9830)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {9830, "0000000000000000", _fields9830, (sizeof(_fields9830)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {9830, "0000000000000000", _fields9830, (sizeof(_fields9830)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {1810, "0000000000000000", _fields1810, (sizeof(_fields1810)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {1830, "0000000000000000", _fields1830, (sizeof(_fields1830)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {210,  "0000000000000000", _fields1210, (sizeof(_fields1210)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {1110, "0000000000000000", _fields1810, (sizeof(_fields1810)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
	{1230, "0000000000000000", _fields1230, (sizeof(_fields1230)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
	{1430, "0000000000000000", _fields1430, (sizeof(_fields1430)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {1314, "0000000000000000", _fields1314, (sizeof(_fields1314)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
	{1530, "0000000000000000", _fields1530, (sizeof(_fields1530)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {0000, "0000000000000000", _fields1810, (sizeof(_fields1810)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
};


static CIBBitmapDef CIB[] = {
    /* RKI 191, 192, 193 states*/
    {CIBMSGID_9820_191,          CIBReqParams + CIBMSGID_9820_191,          CIBRspParams + CIBMSGID_9820_191,           "0400000000000000", "191", false, false},
    {CIBMSGID_9820_192,          CIBReqParams + CIBMSGID_9820_192,          CIBRspParams + CIBMSGID_9820_192,           "0400000000000000", "192", false, false},
    {CIBMSGID_9820_193,          CIBReqParams + CIBMSGID_9820_193,          CIBRspParams + CIBMSGID_9820_193,           "0400000000000000", "193", false, false},
    /* Logon */
    {CIBMSGID_1800_001,          CIBReqParams + CIBMSGID_1800_001,          CIBRspParams + CIBMSGID_1800_001,           "0500000000000000", "001", false, false},
    /* Key exchange. after logon */
    {CIBMSGID_1820_101,          CIBReqParams + CIBMSGID_1820_101,          CIBRspParams + CIBMSGID_1820_101,           "0400000000000000", "101", false, false},
    /* PURCHASE, REFUND, CASH_OUT, MERCHANT_DEPOSIT */
    {CIBMSGID_1200,              CIBReqParams + CIBMSGID_1200,          	  CIBRspParams + CIBMSGID_1200,          	   "0000000000000000", "000", false,  false },
    /* PRE_AUTH */
    {CIBMSGID_1100,              CIBReqParams + CIBMSGID_1100,              CIBRspParams + CIBMSGID_1100,          	   "0000000000000000", "000", true,  true },
    /* COMPLETION */
    {CIBMSGID_1220,              CIBReqParams + CIBMSGID_1220,              CIBRspParams + CIBMSGID_1220,          	   "0000000000000000", "000", true,  true },
    {CIBMSGID_1221,              CIBReqParams + CIBMSGID_1221,              CIBRspParams + CIBMSGID_1220,               "0000000000000000", "000", true,  true },
    /* ADVICE */
    {CIBMSGID_1420,              CIBReqParams + CIBMSGID_1420,          	  CIBRspParams + CIBMSGID_1420,          	   "0000000000000000", "000", true,  true },
	{CIBMSGID_1421,              CIBReqParams + CIBMSGID_1421,          	  CIBRspParams + CIBMSGID_1420,          	   "0000000000000000", "000", true,  true },
	/* NOT USED */
    {CIBMSGID_1304,              CIBReqParams + CIBMSGID_1304,     		  CIBRspParams + CIBMSGID_1304,      		   "0300000008000000", "000", false, false},
    /* SETTLEMENT */
    {CIBMSGID_1520,        	  CIBReqParams + CIBMSGID_1520,        	  CIBRspParams + CIBMSGID_1520,        	   "00780780800C0001", "000", true,  false},
    {CIBMSGID_1521,        	  CIBReqParams + CIBMSGID_1521,        	  CIBRspParams + CIBMSGID_1520,        	   "00780780800C0001", "000", true,  false},
};

bool Acquirer::SecInitialized=false;

//vector<int> cIsoController::Bitmap;

Acquirer* Acquirer::ptrAcquirerInstance = NULL;

Acquirer* Acquirer::getInstance(IMessagePackerFactory *factory, const AcquirerConfigParams& configParams)
{
	if (!ptrAcquirerInstance)		// Only allow one instance of class to be generated.
		ptrAcquirerInstance = new Acquirer(factory, configParams);
	return ptrAcquirerInstance;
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

Acquirer::Acquirer(IMessagePackerFactory *factory, const AcquirerConfigParams& configParams):IAcquirer(factory)
{
	m_configParams = configParams;

	TransactionType = common::UNDEFINED;

	ptrMsgPacker = ( _MessagePacker::ISO8583MessagePacker *)getMessagePackerFactory()->createMessagePacker("ISO8583");


	AcquirerMessageDataConfigParams defaultConfigParams; // Sets default config data in constructor
	ptrAcqMsgData = new CIBAcquirerMessageData(defaultConfigParams);

	if(ptrMsgPacker != NULL)
	        ptrMsgPacker->SetAcquirerMessageData(ptrAcqMsgData);
	    else
	        DBGF_TRACE("CIB Acquirer failure - NULL message packer");


	Host = Protocol::GetInstance();
	Host->HostInit();


	journal = AppComponents::getInstance()->getJournal();
	kiReady=false;

	InitializeSEC();

	InitalizeCIBResponseCodeTable();

	ConnectionProfilePath = m_configParams.connectionProfilePath;
	NetworkProfilePath = m_configParams.networkProfilePath;

	HostRspTimeout = m_configParams.hostRspTimeout;
	if(HostRspTimeout <= 0)
		HostRspTimeout = DefaultTimeout;

	//LogonFlowCallBack = NULL;

	ConnectionProfile = "infosvc@"+DB_FILE_NAME_COMMS+"@"+ConnectionProfilePath;
	m_configParams.connectionProfilePath = "com/con/SPS/";
	    m_configParams.networkProfilePath = "com/networks/SPS/";
	    m_configParams.hostRspTimeout = 30;
	    m_configParams.firstLogonTime = "";
	    m_configParams.sslEnabled = "0";
	    m_configParams.media = "";
	    m_configParams.rkiState = 1;
	    m_configParams.batchNumber = 1;
	    m_configParams.terminalBusinessDate = "1231";//"0000";
	    m_configParams.hostBusinessDate = "1231";//"0000";
	    m_configParams.cardAcceptorId = "123456789123456";
	    m_configParams.acquirerId = "123";
	    m_configParams.nii = "003";
	    m_configParams.privacyLevel = "N"; // F is default
	    m_configParams.trickelFeedLimit = 1;
	    m_configParams.keyExchangeState = 7;
	    m_configParams.logonState = 5;
	    m_configParams.stan = 1;
	    m_configParams.currencyCode = "36";
	    m_configParams.lastSettlementInfo = 0;
	    m_configParams.lastAutoSettleDate = "";
	    m_configParams.failedSettlementRetryCount = 3;
	    m_configParams.settlementState = 0;
	    m_configParams.umtOffsetAction = 0;
	    m_configParams.umtOffsetInMinutes = 0;
	    m_configParams.configUpdateType = "0";
	    m_configParams.configImplIndicator = 0;
	    m_configParams.configUpdateState = 0;
	    m_configParams.terminalConfigRequired = 1;
	    m_configParams.merchantName = "Dr Max Payne";
	    m_configParams.terminalID = "12345678";
	    m_configParams.spsParametersStatus = "I";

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
	    DBGF_TRACE("  spsParametersStatus: %s", m_configParams.spsParametersStatus.c_str());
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
    delete ptrAcqMsgData;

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

	// As reversal will use only parent STAN, we have to increment here.
	if ((result = GetStan(Stan)) != SUCCESS)
		ERROR_RETURN(result);

	//Increment STAN for next transaction
	if ((result = IncrementStan()) != SUCCESS)
	    ERROR_RETURN(result);

	TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATE, common::HOST_COMM_IN_PROGRESS);
	ptrAcqMsgData->setTransactionDataContainer(&TxnDataContainer);

	DBGF_TRACE("msg data initialize");
	ptrAcqMsgData->Initialize();
	memset(RequestMessage, 0, sizeof(RequestMessage));
	memset(ResponseMessage, 0, sizeof(ResponseMessage));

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


	if((result = journal->Update(TxnDataContainer)) != SUCCESS)
	    ERROR_RETURN(result);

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

	if((respIter = RespData.find(FIELD_39_TAG)) == RespData.end())
	{
		DBGF_TRACE("ReqData.find(MSG_ID_TAG)");
		ERROR_RETURN(INVALID_RESPONSE_ERROR);
	}

	int iRespCode = atoi(respIter->second.c_str());

	if ((respIter = RespData.find(FIELD_55_TAG)) != RespData.end())
	{
		DBGF_TRACE("RespData.find(FIELD_55_TAG)");
		TxnDataContainer.SetDataBinary(TAG_TXN_HOST_ICC_RESPONSE, respIter->second.length(), (const char *)respIter->second.c_str());
		utility::util::printHexLog((unsigned char *)respIter->second.c_str(), respIter->second.length());
	}

	DBGF_TRACE("In AnalyseTransactionResponse with Msg Id:%d Resp Code:%d",MsgID,iRespCode);

	if(MsgID == (CIBReqParams[CIBMSGID_1200].msgId))
	{
		DBGF_TRACE("check MsgID == MSGID_200");
		switch(iRespCode)
		{
			case 00 : 	DBGF_TRACE("case 00");
						DBGF_TRACE("In AnalyseTransactionResponse with Msg Id:%d Resp Code:%d",MsgID,iRespCode);
						TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_APPROVED); 	//Success
						TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::APPROVED);
						break;

			case 01 :
						DBGF_TRACE("case 01,");
						TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, PROCESS_SIGNATURE); //Proceed for Signature Capture
						TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::APPROVED);
						break;

			default :
						DBGF_TRACE("default");
						TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_DECLINED);	//Failure
						TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::DECLINED);
						break;

		}
	}

	//UpdateConfigState();

	//UpdateRKILogonState();

	int txnStatus = common::UNKNOWN;
	TxnDataContainer.GetDataInt(TAG_TXN_TRN_STATUS,txnStatus);
bool failed= false;
	//For Successful transaction, Update host business date
	if(txnStatus != common::DECLINED)
	{/*
		std::string HostBusinessDate, TerminalBusinessDate;

		HostBusinessDate = m_configParams.hostBusinessDate;

		// Check if Field 60 is present in the Transaction Response. If present update system date, time and Host Business Day
		if ((respIter = RespData.find(FIELD_60_TAG)) != RespData.end())
		{
			if ((result = UpdateTerminalTime(respIter->second)) != SUCCESS)
					ERROR_RETURN(result);
			HostBusinessDate.clear();
			GetField60BusinessDate(respIter->second,HostBusinessDate);
			m_configParams.hostBusinessDate = HostBusinessDate;
		}
		// Else if Field 18 is present in the Transaction Response, Host Business Day
		else if((respIter = RespData.find(FIELD_18_TAG)) != RespData.end())
		{
			HostBusinessDate.clear();
			HostBusinessDate = respIter->second;
			m_configParams.hostBusinessDate = HostBusinessDate;
		}

		TerminalBusinessDate = m_configParams.terminalBusinessDate;
		DBGF_TRACE("Terminal Business Day:%s HostBusiness Day:%s",TerminalBusinessDate.c_str(), HostBusinessDate.c_str());
		if(TerminalBusinessDate != HostBusinessDate)
		{
			int batchNumber = 0;

			batchNumber = m_configParams.batchNumber;
			batchNumber++;
			TxnDataContainer.SetDataLong(TAG_ACQ_M_BATCH_NUMBER, batchNumber);
			TxnDataContainer.SetDataString(TAG_ACQ_HOST_BUSINESS_DAY, HostBusinessDate);
			DBGF_TRACE("Setting CONFIG_MERCHANT_SETTLEMENT_STATE to common::FORCED_SETTLEMENT");
			m_configParams.settlementState = common::FORCED_SETTLEMENT;
		}*/
	}
	else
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
/*
	if((result = ValidateField(FIELD_3_TAG)) != SUCCESS)
	{
	    DBGF_TRACE("Cannot find FIELD_3_TAG");
		ERROR_RETURN(result);
	}

	if((result = ValidateField(FIELD_11_TAG)) != SUCCESS)
	{
	    DBGF_TRACE("Cannot find FIELD_11_TAG");
		ERROR_RETURN(result);
	}

    if ((respIter = RespData.find(FIELD_37_TAG)) != RespData.end())
    {
        TxnDataContainer.SetDataString(TAG_ACQ_M_RRN, respIter->second);
    }
    else
    {
        DBGF_TRACE("Cannot find FIELD_37_TAG");
    }
  */
    /*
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

	if((result = ValidateField(FIELD_42_TAG)) != SUCCESS)
	{
	    DBGF_TRACE("Cannot find FIELD_42_TAG");
		ERROR_RETURN(result);
	}
*/
	 if ((respIter = RespData.find(FIELD_38_TAG)) != RespData.end())
	    {
	        TxnDataContainer.SetDataString(TAG_ACQ_M_AUTH_CODE,respIter->second);
	    }
	    else
	    {
	        DBGF_TRACE("Cannot find FIELD_38_TAG");
	    }

    //Checking Field 39 Presence and Setting Transaction Data Container
    if((respIter = RespData.find(FIELD_39_TAG)) == RespData.end())
    {
        DBGF_TRACE("Cannot find FIELD_39_TAG");
        ERROR_RETURN(INVALID_RESPONSE_ERROR);
    }

    DBGF_TRACE("Response code %s", respIter->second.c_str());
	TxnDataContainer.SetDataString(TAG_TXN_HOST_RESPONSE_CODE, respIter->second.c_str());

	SetHostResponseText(TxnDataContainer, respIter->second);

	return SUCCESS;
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

	if(reqIter->second != respIter->second)
	{
		DBGF_TRACE("Field %x req:<%s> != resp:<%s>", FieldId, respIter->second.c_str(), respIter->second.c_str());
		ERROR_RETURN(INVALID_RESPONSE_ERROR);
	}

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

    ResponseCode responseCode;

    if(GetSPSResponseCode(RespCode, responseCode) != CIB_RESPONSE_CODE_FOUND)
    {
        std::string data = tr(UI_STR_SWITCH_RESPONSE_MSG) + " " + RespCode;
        TxnDataContainer.SetDataString(TAG_TXN_HOST_RESPONSE_DISPLAY_TEXT, data);
        TxnDataContainer.SetDataString(TAG_TXN_HOST_RESPONSE_RECEIPT_TEXT, data);
        TxnDataContainer.SetDataString(TAG_TXN_ISO_RESPONSE_CODE, RespCode);
    }
    else
	{
        TxnDataContainer.SetDataString(TAG_TXN_HOST_RESPONSE_DISPLAY_TEXT, responseCode.GetResponseDisplayText());
        TxnDataContainer.SetDataString(TAG_TXN_HOST_RESPONSE_RECEIPT_TEXT, responseCode.GetResponseReceiptText());
        TxnDataContainer.SetDataString(TAG_TXN_ISO_RESPONSE_CODE, responseCode.GetISOResponseCode());
	}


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

    // Source address
	fieldValue = m_configParams.nii;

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
int Acquirer::GetTransactionMsgID(GenericDataContainer /*[in]*/TxnDataContainer, CIBMessageID &ID)
{
	int txnType = common::UNDEFINED;
	TxnDataContainer.GetDataInt(TAG_TXN_TRN_TYPE, txnType);
	switch(txnType)
	{
		case common::PURCHASE:
		case common::REFUND:
		case common::CASH_OUT:
		case common::MERCHANT_DEPOSIT:	ID = CIBMSGID_1200;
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
    std::string media;

    media = m_configParams.media;
    InitConnectParams();

    //Append with Media to get full path infosvc@comms.Config.db@com/con/SPS/media
//	if((retVal = SPSHost->HostConnectAsync(ConnectionProfile+media)) != common::commSuccess)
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


int Acquirer::Disconnect(void)
{
	int retVal;
	if((retVal= Host->HostDisconnect("CIB")) != common::commSuccess)
	{
		ERROR_RETURN(retVal);
   	}
	else
		return SUCCESS;
}

void Acquirer::InitConnectParams()
{
	std::string media;

	media = m_configParams.media;

	if(media == MEDIA_DIAL)
		Host->SetSSLStatus(false);
	else
	{
		std::string sslEnabled;
		sslEnabled = m_configParams.sslEnabled;
		Host->SetSSLStatus(std::atoi(sslEnabled.c_str()));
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

int Acquirer::ProcessRKI(GenericDataContainer& /*[in,out]*/TxnDataContainer)
{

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
int Acquirer::ProcessSettlement(GenericDataContainer& /*[in,out]*/TxnDataContainer)
{

	return SUCCESS;
}
int Acquirer::ProcessReversal(GenericDataContainer& /*[in,out]*/TxnDataContainer)
{

	return SUCCESS;
}
int Acquirer::ProcessAdvices(GenericDataContainer& /*[in,out]*/TxnDataContainer)
{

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


}
