#if 0
#include <log/liblog.h>
#include <stdio.h>
#include <iomanip>
#include <sstream>
#include <cstdlib>
#include <stdlib.h>

#include "SPSAcquirer.h"
#include "Framework\Core\Utilities\bcd_utils.h"
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Core\Utilities\util.h"
#include "Framework\Presentation\UI\Translation.h"
#include "Framework\AppComponents\Config\IConfigProvider.h"
#include "Framework\AppComponents\MessagePacker\IMessagePackerFactory.h"
#include "Framework\AppComponents\Acquirer\AcquirerMessageData.h"
#include "Framework\AppComponents\MessagePacker\AS2805MessagePacker.h"
#include "Framework\Core\Shared\AppException.h"
#include "Framework\Core\Shared\TransactionTags.h"
#include "Framework\AppComponents\Journal\JournalError.h"
#include "Framework\Core\Shared\GenericDataContainer.h"
#include "Framework\Core\Shared\TransactionInfo.h"
#include "Framework\AppComponents\Card\MerchantTags.h"

#include "Framework\AppComponents\AppComponents.h"
#include "Framework\AppComponents\Journal\VFIJournal.h"


#ifdef _VRXEVO
#include <sys/time.h>
#endif

#define LOG_CLS_SPSAQUIRER

#if defined( LOG_CLS_SPSAQUIRER )
    #define LG_SPSAQUIRER LOGF_TRACE
#else
    #define LG_SPSAQUIRER LOGAPI_EMPTYSTMT
#endif

//#include "Journal/VFI/VFIJournal.h"


using namespace std;

//using namespace _MessagePacker;
using namespace config;
using namespace utility;
using namespace bcd;
using namespace _protocol;


/******************************************************************************
 SPS message field definitions for  -
-1800, 1810,  9820/9830, 1820/1830
-1304, 1314, 1200, 1210

******************************************************************************/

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
{   54 , 0, com_verifone_TLVLite::ConstData("\xDF\x54", 2)  }, // Additional amounts (sale + cash out)
{   55 , 0, com_verifone_TLVLite::ConstData("\xDF\x55", 2)  }, // ICC data
{   64 , 0, com_verifone_TLVLite::ConstData("\xDF\x60\x25", 3)  } // Message Authentication Code
};

// SPS - 1210 - Financial transaction response

static DL_ISO8583_MSG_FIELD_DEF _fields1210[] = {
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

/**
 * @brief This table defines the all the message types supported by different acquirers.
 */
DL_MSG_PARAM SPSReqParams[] = {
    {0000, "0000000000000000", _fields1800, (sizeof(_fields1800)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {9820, "8230000100800010", _fields9820, (sizeof(_fields9820)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {9820, "8230000100800010", _fields9820, (sizeof(_fields9820)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {9820, "8230000100C00010", _fields9820, (sizeof(_fields9820)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {1800, "8230000100C00010", _fields1800, (sizeof(_fields1800)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {1820, "8230000100C00010", _fields1820, (sizeof(_fields1820)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {1200, "7234068120C59601", _fields1200, (sizeof(_fields1200)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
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

DL_MSG_PARAM SPSRspParams[] = {
    {0000, "0000000000000000", _fields1810, (sizeof(_fields1810)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {9830, "0000000000000000", _fields9830, (sizeof(_fields9830)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {9830, "0000000000000000", _fields9830, (sizeof(_fields9830)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {9830, "0000000000000000", _fields9830, (sizeof(_fields9830)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {1810, "0000000000000000", _fields1810, (sizeof(_fields1810)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {1830, "0000000000000000", _fields1830, (sizeof(_fields1830)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {1210, "0000000000000000", _fields1210, (sizeof(_fields1210)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {1110, "0000000000000000", _fields1810, (sizeof(_fields1810)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
	{1230, "0000000000000000", _fields1230, (sizeof(_fields1230)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
	{1430, "0000000000000000", _fields1430, (sizeof(_fields1430)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {1314, "0000000000000000", _fields1314, (sizeof(_fields1314)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
	{1530, "0000000000000000", _fields1530, (sizeof(_fields1530)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {0000, "0000000000000000", _fields1810, (sizeof(_fields1810)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
};


static BitmapDef SPS[] = {
    /* RKI 191, 192, 193 states*/
    {MSGID_9820_191,          SPSReqParams + MSGID_9820_191,          SPSRspParams + MSGID_9820_191,           "0400000000000000", "191", false, false},
    {MSGID_9820_192,          SPSReqParams + MSGID_9820_192,          SPSRspParams + MSGID_9820_192,           "0400000000000000", "192", false, false},
    {MSGID_9820_193,          SPSReqParams + MSGID_9820_193,          SPSRspParams + MSGID_9820_193,           "0400000000000000", "193", false, false},
    /* Logon */
    {MSGID_1800_001,          SPSReqParams + MSGID_1800_001,          SPSRspParams + MSGID_1800_001,           "0500000000000000", "001", false, false},
    /* Key exchange. after logon */
    {MSGID_1820_101,          SPSReqParams + MSGID_1820_101,          SPSRspParams + MSGID_1820_101,           "0400000000000000", "101", false, false},
    /* PURCHASE, REFUND, CASH_OUT, MERCHANT_DEPOSIT */
    {MSGID_1200,              SPSReqParams + MSGID_1200,          	  SPSRspParams + MSGID_1200,          	   "0000000000000000", "000", true,  true },
    /* PRE_AUTH */
    {MSGID_1100,              SPSReqParams + MSGID_1100,              SPSRspParams + MSGID_1100,          	   "0000000000000000", "000", true,  true },
    /* COMPLETION */
    {MSGID_1220,              SPSReqParams + MSGID_1220,              SPSRspParams + MSGID_1220,          	   "0000000000000000", "000", true,  true },
    {MSGID_1221,              SPSReqParams + MSGID_1221,              SPSRspParams + MSGID_1220,               "0000000000000000", "000", true,  true },
    /* ADVICE */
    {MSGID_1420,              SPSReqParams + MSGID_1420,          	  SPSRspParams + MSGID_1420,          	   "0000000000000000", "000", true,  true },
	{MSGID_1421,              SPSReqParams + MSGID_1421,          	  SPSRspParams + MSGID_1420,          	   "0000000000000000", "000", true,  true },
	/* NOT USED */
    {MSGID_1304,              SPSReqParams + MSGID_1304,     		  SPSRspParams + MSGID_1304,      		   "0300000008000000", "000", false, false},
    /* SETTLEMENT */
    {MSGID_1520,        	  SPSReqParams + MSGID_1520,        	  SPSRspParams + MSGID_1520,        	   "00780780800C0001", "000", true,  false},
    {MSGID_1521,        	  SPSReqParams + MSGID_1521,        	  SPSRspParams + MSGID_1520,        	   "00780780800C0001", "000", true,  false},
};

SPSAcquirer* SPSAcquirer::ptrSPSAcquirerInstance = NULL;  
 bool SPSAcquirer::SecInitialized=false;


/*SPSAcquirer* SPSAcquirer::GetSPSAcquirerInstance(IMessagePackerFactory *factory)
{
	if (!ptrSPSAcquirerInstance)		// Only allow one instance of class to be generated.
		ptrSPSAcquirerInstance = new SPSAcquirer(factory);
	
	return ptrSPSAcquirerInstance;
} */

SPSAcquirer* SPSAcquirer::getInstance(IMessagePackerFactory *factory, const SPSAcquirerConfigParams& configParams)
{
	if (!ptrSPSAcquirerInstance)		// Only allow one instance of class to be generated.
		ptrSPSAcquirerInstance = new SPSAcquirer(factory, configParams);
	return ptrSPSAcquirerInstance;
}

SPSAcquirer::SPSAcquirer(IMessagePackerFactory *factory, const SPSAcquirerConfigParams& configParams):IAcquirer(factory)
{
	m_configParams = configParams;
	TransactionType = common::UNDEFINED;
	
	ptrMsgPacker = ( _MessagePacker::AS2805MessagePacker *)getMessagePackerFactory()->createMessagePacker("AS2805");

	AcquirerMessageDataConfigParams defaultConfigParams; // Sets default config data in constructor
    ptrSPSAcqMsgData = new AcquirerMessageData(defaultConfigParams);

    if(ptrMsgPacker != NULL)
        ptrMsgPacker->SetAcquirerMessageData(ptrSPSAcqMsgData);
    else
        DBGF_TRACE("SPS Acquirer failure - NULL message packer");

	SPSHost = Protocol::GetInstance();

	SPSHost->HostInit();
	
	journal = AppComponents::getInstance()->getJournal();

	kiReady = false;
	//InitializeSEC();

	InitalizeSPSResponseCodeTable();

	ConnectionProfilePath = m_configParams.connectionProfilePath;
	
	NetworkProfilePath = m_configParams.networkProfilePath;

	HostRspTimeout = m_configParams.hostRspTimeout;
	if(HostRspTimeout <= 0)
		HostRspTimeout = DefaultTimeout;

	LogonFlowCallBack = NULL;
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
    m_configParams.nii = "524";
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


int SPSAcquirer::InitializeSEC(void)
{

    DBGF_TRACE("InitializeSEC entry");
	int result;
	unsigned char errCode = 0;
	DBGF_TRACE("Sec Init. DEBUG RESULT. RetVal");
	result = InitializeSecModule();
	DBGF_TRACE("Sec Init. DEBUG RESULT. RetVal:%d ",result);

	if(result != 0)
	{
	    DBGF_TRACE("Failed to initialize SEC module %d", result);
		ERROR_RETURN(SPS_SEC_INIT_ERROR);
	}
	DBGF_TRACE("Sec Init. Success. RetVal:%d ",result);

	result = com_verifone_seccmd::Sec_SelectHostConf( ptrSPSAcqMsgData->SPSHostID, &errCode, ptrSPSAcqMsgData->SC_APITimeOut);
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
SPSAcquirer::~SPSAcquirer()
{
	if(ptrSPSAcqMsgData != NULL)
    delete ptrSPSAcqMsgData;

    if(ptrMsgPacker != NULL)
    delete ptrMsgPacker;
}

void SPSAcquirer::getConfigParams(SPSAcquirerConfigParams& configParams)
{
	
	configParams = m_configParams;
}

void SPSAcquirer::SetLogonFlowCallBack(void (*CallBack)(transaction::GenericDataContainer* TxnDataContainer))
{
	LogonFlowCallBack = CallBack;
	return;
}

int SPSAcquirer::ProcessRKI(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer)
{
	int result = 0;

	if ((result = ExecuteRKI(TxnDataContainer)) != SUCCESS)
		ERROR_RETURN(result);

	if ((result = ExecuteLogon(TxnDataContainer)) != SUCCESS)
		ERROR_RETURN(result);
	
	if ((result = ExecuteKeyExchange(TxnDataContainer)) != SUCCESS)
		ERROR_RETURN(result);
		
	return SUCCESS;

}

int SPSAcquirer::ProcessLogon(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer)
{
    DBGF_TRACE("ProcessLogon entry");

    if (!kiReady)
    {
        DBGF_ERROR("Seems like KI did not happen or failed. skip autologon");
        ERROR_RETURN(SPS_KI_MISSING_ERROR);
    }

	int RKIState = 0;
	int result = 0;
	int KeyExchangeState = 0;
	
	RKIState = m_configParams.rkiState;

	if(RKIState != STATE_RKI_COMPLETE)
	{
		if ((result = ExecuteRKI(TxnDataContainer)) != SUCCESS)
			ERROR_RETURN(result);
	}

	if ((result = ExecuteLogon(TxnDataContainer)) != SUCCESS)
		ERROR_RETURN(result);


	KeyExchangeState = m_configParams.keyExchangeState;

	if(KeyExchangeState == STATE_KEY_EXCHANGE_REQUIRED)
	{
		if ((result = ExecuteKeyExchange(TxnDataContainer)) != SUCCESS)
			ERROR_RETURN(result);
	}
	
	RegisterFirstLogonTime();

	DBGF_TRACE("ProcessLogon done");
	return SUCCESS;

}

int SPSAcquirer::ExecuteAutoLogon(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer)
{
    DBGF_TRACE("ExecuteAutoLogon entry");

    if (!kiReady)
    {
        DBGF_ERROR("Seems like KI did not happen or failed. skip autologon");
        ERROR_RETURN(SPS_KI_MISSING_ERROR);
    }


	int RKIState = 0;
	int LogonState = 0;
	int KeyExchangeState = 0;
	int result = 0;
	
	RKIState = m_configParams.rkiState;
	
	KeyExchangeState = m_configParams.keyExchangeState;
	
	LogonState = m_configParams.logonState;

	DBGF_TRACE("RKIState %d", RKIState);
	DBGF_TRACE("LogonState %d", LogonState);
	DBGF_TRACE("KeyExchangeState %d", KeyExchangeState);
	if(RKIState == STATE_RKI_COMPLETE && LogonState == STATE_LOGON_COMPLETE && KeyExchangeState == STATE_KEY_EXCHANGE_COMPLETE)
	{
	    DBGF_TRACE("RKI, Logon and KeyExchange are done");
		return SUCCESS;
	}

	transaction::GenericDataContainer LogonTxnDataContainer(common::LOGON);
	LogonTxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS, common::INITIAL);
	struct tm dateTime; 

	TxnDataContainer.GetDateTime(TAG_TXN_DATE_TIME, dateTime);
	
	LogonTxnDataContainer.SetDateTime(TAG_TXN_DATE_TIME, dateTime);

	DBGF_TRACE("Select...");
	Select(LogonTxnDataContainer);
	
	long batchNumber;
	long Stan = 0;
	
	batchNumber = m_configParams.batchNumber;
	
	LogonTxnDataContainer.SetDataLong(TAG_ACQ_M_BATCH_NUMBER, batchNumber);

	if((result = GetStan(Stan)) != SUCCESS)
		ERROR_RETURN(result);
	
	LogonTxnDataContainer.SetDataLong(TAG_ACQ_M_STAN,Stan);

	DBGF_TRACE("RKIState %d", RKIState);
	if(RKIState != STATE_RKI_COMPLETE)
	{
	    DBGF_TRACE("ExecuteRKI...");
	    DBGF_TRACE("ExecuteRKI...");
		if((result = ExecuteRKI(LogonTxnDataContainer)) != SUCCESS)
		{
		    DBGF_TRACE("ExecuteRKI failed with %d", result);
	        // Update current transaction with failure results
    	    UpdateCurrentTransaction(TxnDataContainer, LogonTxnDataContainer);
			ERROR_RETURN(result);
		}
		DBGF_TRACE("ExecuteRKI done");

	}
	LogonState = m_configParams.logonState;

	DBGF_TRACE("LogonState %d", LogonState);
	if(LogonState == STATE_LOGON_REQUIRED)
	{
	    DBGF_TRACE("ExecuteLogon...");
		if ((result = ExecuteLogon(LogonTxnDataContainer)) != SUCCESS)
		{
		    DBGF_TRACE("ExecuteLogon failed with %d", result);
			// Update current transaction with failure results
			UpdateCurrentTransaction(TxnDataContainer, LogonTxnDataContainer);
			ERROR_RETURN(result);

		}
		DBGF_TRACE("ExecuteLogon done");
	}

	KeyExchangeState = m_configParams.keyExchangeState;

	DBGF_TRACE("KeyExchangeState %d", KeyExchangeState);
	if(KeyExchangeState == STATE_KEY_EXCHANGE_REQUIRED)
	{
	    DBGF_TRACE("ExecuteKeyExchange...");
		if ((result = ExecuteKeyExchange(LogonTxnDataContainer)) != SUCCESS)
		{
		    DBGF_TRACE("ExecuteKeyExchange failed with %d", result);
			// Update current transaction with failure results
			UpdateCurrentTransaction(TxnDataContainer, LogonTxnDataContainer);
			ERROR_RETURN(result);
		}
		DBGF_TRACE("ExecuteKeyExchange done");
	}

	// Update valid business day into original data container
	std::string BusinessDay("");
	LogonTxnDataContainer.GetDataString(TAG_ACQ_HOST_BUSINESS_DAY, BusinessDay);
	if(BusinessDay.length() > 0)
	    TxnDataContainer.SetDataString(TAG_ACQ_HOST_BUSINESS_DAY, BusinessDay);

	RegisterFirstLogonTime();

	return SUCCESS;
}

int SPSAcquirer::ExecuteRKI(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer)
{
	DL_UINT16 ReqMsgSize = 0;
	int RespMsgSize = 0;
	DL_UINT8 RequestMessage[SPS_MSG_SIZE] ={0};
	DL_UINT8 ResponseMessage[SPS_MSG_SIZE] ={0};
	int result = -1;
	int RKIState = 0, TransactionStatus = 0;
	long Stan = 0;
	MessageID MsgID;

	//Setting RKI State to 191 as this is supposed to be the first message going to host
	//though previous RKI is failed.
	RKIState = STATE_RKI_191; 
	m_configParams.rkiState = RKIState;
	//Setting All Merchant Logon State as Required
	SetAllMerchantLogonState(TxnDataContainer);
	

	TxnDataContainer.SetDataInt(TAG_TXN_TRN_TYPE, common::RKI);
	TxnDataContainer.SetDataString(TAG_TXN_TRN_NAME, tr(UI_STR_TRANSACTION_RKI));

    if((result = GetStan(Stan)) != SUCCESS)
        ERROR_RETURN(result);

    TxnDataContainer.SetDataLong(TAG_ACQ_M_STAN,Stan);

	if (LogonFlowCallBack != NULL)
		LogonFlowCallBack(&TxnDataContainer);

	TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATE,common::HOST_COMM_IN_PROGRESS);
    ptrSPSAcqMsgData->setTransactionDataContainer(&TxnDataContainer);

	do
	{
	    DBGF_TRACE("inside do...");

	    DBGF_TRACE("ptrSPSAcqMsgData->Initialize...");
	   	ptrSPSAcqMsgData->Initialize();
		memset(RequestMessage,0,sizeof(RequestMessage));
		memset(ResponseMessage,0,sizeof(ResponseMessage));

		TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::UNKNOWN);

		if((result = GetStan(Stan)) != SUCCESS)
        	ERROR_RETURN(result);
	
        //Increment STAN for next transaction
        if((result = IncrementStan()) != SUCCESS)
            ERROR_RETURN(result);

	    TxnDataContainer.SetDataLong(TAG_ACQ_M_STAN,Stan);
		
	    DBGF_TRACE("GetRKIMsgID...");
		if(( result = GetRKIMsgID(RKIState, MsgID)) != SUCCESS)
		{
		    DBGF_TRACE("GetRKIMsgID failed");
			ERROR_RETURN(result);
		}
		
		DBGF_TRACE("BuildMessage...");
	    if ((result = BuildMessage(MsgID, RequestMessage, ReqMsgSize, TxnDataContainer)) != SUCCESS)
	    {
	        DBGF_TRACE("BuildMessage failed");
			ERROR_RETURN(result);
	    }
		
	    if(ReqMsgSize <= 0)
	    {
	        DBGF_TRACE("ReqMsgSize <= 0");
			ERROR_RETURN(SPS_MSG_PACK_ERROR);
	    }

	    DBGF_TRACE("Post Message...");
	    if((result = SPSHost->PostMessage((char *)RequestMessage,ReqMsgSize, (char*) ResponseMessage,RespMsgSize, HostRspTimeout + AdditionalRKITime)) != SUCCESS)
	    {
	        DBGF_TRACE("Post Message failed");
	        ProcessProtocolException(TxnDataContainer, result);
	        ERROR_RETURN(result);
	    }

	    DBGF_TRACE("ParseResponse...");
		if ((result = ParseResponse(MsgID, ResponseMessage, RespMsgSize)) != SUCCESS)
	 	{
		    DBGF_TRACE("ParseResponse failed");
			ERROR_RETURN(result);
	 	}

		DBGF_TRACE("AnalyseRKIResponse...");
		if((result = AnalyseRKIResponse(TxnDataContainer)) != SUCCESS)
		{
		    DBGF_TRACE("AnalyseRKIResponse failed");
			ERROR_RETURN(result);
		}

		TxnDataContainer.GetDataInt(TAG_TXN_TRN_STATUS, TransactionStatus);
		
		if(TransactionStatus != common::APPROVED)
		{
		    DBGF_TRACE("transaction status is not approved %d", TransactionStatus);
			break;
		}
		
	    switch(RKIState)
	    {
	        case STATE_RKI_191: RKIState = STATE_RKI_192;
	                            break;
								
	        case STATE_RKI_192: RKIState = STATE_RKI_193;
	                            break;
								
	        case STATE_RKI_193: RKIState = STATE_RKI_COMPLETE;
								m_configParams.rkiState = RKIState;
								break;
								
	        default:            DBGF_TRACE("Logon Default State :%d",RKIState);
								RKIState = STATE_RKI_191;
								break; 
	    }

	    DBGF_TRACE("RKI state %d", RKIState);

	}while(RKIState < STATE_RKI_COMPLETE);

	if (LogonFlowCallBack != NULL)
	{
	    DBGF_TRACE("LogonFlowCallBack...");
		LogonFlowCallBack(&TxnDataContainer);
	}

	return SUCCESS;
}


int SPSAcquirer::ExecuteLogon(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer)
{
	DL_UINT16 ReqMsgSize = 0;
	int RespMsgSize = 0;
	DL_UINT8 RequestMessage[SPS_MSG_SIZE] ={0};
	DL_UINT8 ResponseMessage[SPS_MSG_SIZE] ={0};
	int result = 0;
	int TransactionState = 0;
    int LogonState = STATE_LOGON_REQUIRED;
    long Stan = 0;
	int KeyExchangeState = 0;
	
    DBGF_TRACE("ProcessLogon");

	m_configParams.logonState = LogonState;
	TxnDataContainer.SetDataInt(TAG_TXN_TRN_TYPE, common::LOGON);
	TxnDataContainer.SetDataString(TAG_TXN_TRN_NAME, tr(UI_STR_TRANSACTION_LOGON));

    TxnDataContainer.SetDataLong(TAG_ACQ_M_STAN,Stan);
	TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATE,common::HOST_COMM_IN_PROGRESS);
    ptrSPSAcqMsgData->setTransactionDataContainer(&TxnDataContainer);
	
	ptrSPSAcqMsgData->Initialize();
	memset(RequestMessage,0,sizeof(RequestMessage));
	memset(ResponseMessage,0,sizeof(ResponseMessage));

	if((result = GetStan(Stan)) != SUCCESS)
    	ERROR_RETURN(result);

    //Increment STAN for next transaction
    if((result = IncrementStan()) != SUCCESS)
        ERROR_RETURN(result);

    TxnDataContainer.SetDataLong(TAG_ACQ_M_STAN,Stan);

	if ((result = BuildMessage(MSGID_1800_001, RequestMessage, ReqMsgSize, TxnDataContainer)) != SUCCESS)
		ERROR_RETURN(result);
	
	if(ReqMsgSize <= 0)
		ERROR_RETURN(SPS_MSG_PACK_ERROR);
	
	if((result = SPSHost->PostMessage((char *)RequestMessage,ReqMsgSize, (char*) ResponseMessage,RespMsgSize, HostRspTimeout)) != SUCCESS)
	{
	    ProcessProtocolException(TxnDataContainer, result);
	    ERROR_RETURN(result);
	}

	if ((result = ParseResponse(MSGID_1800_001, ResponseMessage, RespMsgSize)) != SUCCESS)
		ERROR_RETURN(result);
		
	if((result = AnalyseLogonResponse(TxnDataContainer)) != SUCCESS)
		ERROR_RETURN(result);

	LogonState = STATE_LOGON_COMPLETE;

	KeyExchangeState = m_configParams.keyExchangeState;
	
	if(KeyExchangeState != STATE_KEY_EXCHANGE_REQUIRED)
	{
		TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATE,common::HOST_COMM_COMPLETE);
			
		if (LogonFlowCallBack != NULL)
			LogonFlowCallBack(&TxnDataContainer);
	}

	m_configParams.logonState = LogonState;

	std::string MerchantName;
	MerchantName = m_configParams.merchantName;
	DBGF_TRACE("Logon Done for %s", MerchantName.c_str());
	
	return SUCCESS;
}

int SPSAcquirer::ExecuteKeyExchange(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer)
{
	DL_UINT16 ReqMsgSize = 0;
	int RespMsgSize = 0;
	DL_UINT8 RequestMessage[SPS_MSG_SIZE] ={0};
	DL_UINT8 ResponseMessage[SPS_MSG_SIZE] ={0};
	int result = 0;
	int TransactionState = 0;
    int KeyExchangeState = STATE_KEY_EXCHANGE_REQUIRED;
    long Stan = 0;


	m_configParams.keyExchangeState = KeyExchangeState;
	TxnDataContainer.SetDataInt(TAG_TXN_TRN_TYPE, common::LOGON);
	TxnDataContainer.SetDataString(TAG_TXN_TRN_NAME, tr(UI_STR_TRANSACTION_LOGON));

    TxnDataContainer.SetDataLong(TAG_ACQ_M_STAN,Stan);
	TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATE,common::HOST_COMM_IN_PROGRESS);
    ptrSPSAcqMsgData->setTransactionDataContainer(&TxnDataContainer);
	
    
	ptrSPSAcqMsgData->Initialize();
	memset(RequestMessage,0,sizeof(RequestMessage));
	memset(ResponseMessage,0,sizeof(ResponseMessage));

	if((result = GetStan(Stan)) != SUCCESS)
    	ERROR_RETURN(result);

    //Increment STAN for next transaction
    if((result = IncrementStan()) != SUCCESS)
        ERROR_RETURN(result);

    TxnDataContainer.SetDataLong(TAG_ACQ_M_STAN,Stan);

	if ((result = BuildMessage(MSGID_1820_101, RequestMessage, ReqMsgSize, TxnDataContainer)) != SUCCESS)
		ERROR_RETURN(result);
	
	if(ReqMsgSize <= 0)
		ERROR_RETURN(SPS_MSG_PACK_ERROR);
	
	if((result = SPSHost->PostMessage((char *)RequestMessage,ReqMsgSize, (char*) ResponseMessage,RespMsgSize, HostRspTimeout)) != SUCCESS)
	{
	    ProcessProtocolException(TxnDataContainer, result);
	    ERROR_RETURN(result);
	}

	 if ((result = ParseResponse(MSGID_1820_101, ResponseMessage, RespMsgSize)) != SUCCESS)
 	{
 		SetRKIRequired();
		ERROR_RETURN(result);
 	}

	if((result = AnalyseLogonResponse(TxnDataContainer)) != SUCCESS)
	{
		SetRKIRequired();
		ERROR_RETURN(result);
	}

	m_configParams.keyExchangeState = STATE_KEY_EXCHANGE_COMPLETE;
	
	if (LogonFlowCallBack != NULL)
		LogonFlowCallBack(&TxnDataContainer);

	std::string MerchantName;
	MerchantName = m_configParams.merchantName;
	DBGF_TRACE("KeyExchange Done for %s", MerchantName.c_str());
	
	return SUCCESS;
}

int SPSAcquirer::ProcessPayment(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer)
{
    DBGF_TRACE("ProcessPayment entry");
    DL_UINT16 ReqMsgSize = 0;
    int RespMsgSize = 0;
    DL_UINT8 RequestMessage[SPS_MSG_SIZE] = { 0 };
    DL_UINT8 ResponseMessage[SPS_MSG_SIZE] = { 0 };
    int result = 0;
    long Stan = 0;
    MessageID MsgID;

    if (!kiReady)
    {
        DBGF_WARN("Missing KI. Skip AutoLogon...");
    }
    else
    {
        DBGF_TRACE("ExecuteAutoLogon...");
        if ((result = ExecuteAutoLogon(TxnDataContainer)) != SUCCESS)
        {
            DBGF_TRACE("ExecuteAutoLogon failed with %d", result);
            ERROR_RETURN(result);
        }
        DBGF_TRACE("ExecuteAutoLogon done");
    }

    // As reversal will use only parent STAN, we have to increment here.
    if ((result = GetStan(Stan)) != SUCCESS)
        ERROR_RETURN(result);

    //Increment STAN for next transaction
    if ((result = IncrementStan()) != SUCCESS)
        ERROR_RETURN(result);

    if((result = ProcessReversal(TxnDataContainer)) != SUCCESS)
        ERROR_RETURN(result);

    TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATE, common::HOST_COMM_IN_PROGRESS);
    ptrSPSAcqMsgData->setTransactionDataContainer(&TxnDataContainer);

    DBGF_TRACE("msg data initialize");
    ptrSPSAcqMsgData->Initialize();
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

    DBGF_TRACE("BuildMessage");
    if ((result = BuildMessage(MsgID, RequestMessage, ReqMsgSize, TxnDataContainer)) != SUCCESS)
    {
        DBGF_TRACE("Cant build a message");
        ERROR_RETURN(result);
    }

    DBGF_TRACE("msg size %d", ReqMsgSize);
    if (ReqMsgSize <= 0)
        ERROR_RETURN(SPS_MSG_PACK_ERROR);

    // Set Reversal flag
    long txnInfo = 0L;
    TxnDataContainer.GetDataLong(TAG_TXN_INFO, txnInfo);
    txnInfo |= TXN_INFO_REVERSAL;
    TxnDataContainer.SetDataLong(TAG_TXN_INFO, txnInfo);


	if((result = journal->Update(TxnDataContainer)) != SUCCESS)
	    ERROR_RETURN(result);
 //   DBGF_TRACE("Post Message");
    if ((result = SPSHost->PostMessage((char *) RequestMessage, ReqMsgSize, (char*) ResponseMessage, RespMsgSize, HostRspTimeout)) != SUCCESS)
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

  //  DBGF_TRACE("ParseResponse");
    if ((result = ParseResponse(MsgID, ResponseMessage, RespMsgSize)) != SUCCESS)
        ERROR_RETURN(result);

 //   DBGF_TRACE("AnalysePaymentResponse");

    if ((result = AnalysePaymentResponse(TxnDataContainer)) != SUCCESS)
    {
        DBGF_TRACE("AnalysePaymentResponse failed ");
        TxnDataContainer.SetDataString(TAG_TXN_HOST_RESPONSE_DISPLAY_TEXT, "TRANSACTION DECLINED");
        TxnDataContainer.SetDataString(TAG_TXN_HOST_RESPONSE_RECEIPT_TEXT, "TRANSACTION DECLINED");
        ERROR_RETURN(result);
    }

    DBGF_TRACE("ProcessPayment done");

    return SUCCESS;
}

int SPSAcquirer::ProcessSettlement(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer)
{
	int result = 0;
	int SettlementType;
	
    if (!kiReady)
    {
        DBGF_WARN("Missing KI. Skip AutoLogon...");
    }
    else
    {
        DBGF_TRACE("ExecuteAutoLogon...");
        if ((result = ExecuteAutoLogon(TxnDataContainer)) != SUCCESS)
        {
            DBGF_TRACE("ExecuteAutoLogon failed with %d", result);
            ERROR_RETURN(result);
        }
        DBGF_TRACE("ExecuteAutoLogon done");
    }

	TxnDataContainer.GetDataInt(TAG_TXN_TRN_TYPE,SettlementType);

	//If The settlement Type is forced, Reversals and Advices should not be sent to the Host
	//because Host has already closed the current batch and started a new batch.
	if(SettlementType != common::FORCED_SETTLEMENT)
	{
		if((result = ProcessAdvices(TxnDataContainer)) != SUCCESS)
			ERROR_RETURN(result);

		std::string TerminalBusinessDay;
		std::string HostBusinessDay;

		TerminalBusinessDay = m_configParams.terminalBusinessDate;
		
		HostBusinessDay = m_configParams.hostBusinessDate;
		
		if(TerminalBusinessDay != HostBusinessDay)
			TxnDataContainer.SetDataInt(TAG_TXN_TRN_TYPE,common::FORCED_SETTLEMENT);
	}

	TxnDataContainer.GetDataInt(TAG_TXN_TRN_TYPE,SettlementType);

	if(SettlementType == common::FORCED_SETTLEMENT)
	{
//		journal::VFIJournal *m_journal;
//		m_journal = (journal::VFIJournal *)getCustomer()->getJournal();
//		result = m_journal->UpdateSecondaryBatch();
		if((result != SUCCESS)/* && (result != BENDIGO_JOURNAL_BATCH_EMPTY_ERROR)*/)
			ERROR_RETURN(result);
	}

	if((result = ExecuteSettlement(TxnDataContainer)) != SUCCESS)
		ERROR_RETURN(result);

	return SUCCESS;
}

int SPSAcquirer::ExecuteSettlement(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer)
{
   DBGF_TRACE("In ExecuteSettlement");
   DL_UINT16 ReqMsgSize = 0, HeaderSize = 0;
   int RespMsgSize = 0;
   DL_UINT8 RequestMessage[1024] ={0};
   DL_UINT8 ResponseMessage[1024] ={0};
   std::string Header;
   int result = -1;
   BitmapDef* BmpDef = NULL;
   long Stan = 0;
   
	TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATE,common::HOST_COMM_IN_PROGRESS);
	ptrSPSAcqMsgData->setTransactionDataContainer(&TxnDataContainer);

	ptrSPSAcqMsgData->Initialize();

	ptrSPSAcqMsgData->setJournalReference(journal);

	if((result = ptrSPSAcqMsgData->GetHostTotals()) != SUCCESS)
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

	if ((result = BuildMessage((txnInfo & TXN_SETTLEMENT_INFO_REPEAT_SETTLEMENT) ? MSGID_1521: MSGID_1520, RequestMessage, ReqMsgSize, TxnDataContainer)) != SUCCESS)
		ERROR_RETURN(result);

    if(ReqMsgSize <= 0)
		ERROR_RETURN(SPS_MSG_PACK_ERROR);

    if((result = SPSHost->PostMessage((char *)RequestMessage,ReqMsgSize, (char*) ResponseMessage,RespMsgSize, HostRspTimeout)) != SUCCESS)
    {
        ProcessProtocolException(TxnDataContainer, result);
        ERROR_RETURN(result);
    }

	if ((result = ParseResponse((txnInfo & TXN_SETTLEMENT_INFO_REPEAT_SETTLEMENT) ? MSGID_1521: MSGID_1520, ResponseMessage, RespMsgSize)) != SUCCESS)
	   ERROR_RETURN(result);

	if((result = AnalyseSettlementResponse(TxnDataContainer)) != SUCCESS)
		ERROR_RETURN(result);

	UpdateConfigState();

	UpdateRKILogonState();

	
	return SUCCESS;
}

void SPSAcquirer::UpdateCurrentTransaction(transaction::GenericDataContainer& /*[in,out]*/TxnData, transaction::GenericDataContainer& /*[in,out]*/childTxnData)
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

int SPSAcquirer::ProcessReversal(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer)
{
    int result = -1;
    transaction::GenericDataContainer parentTxnData(common::REVERSAL);
    transaction::GenericDataContainer reversalTxnData(common::REVERSAL);

    DBGF_TRACE("In ProcessReversal");

    bool reversalAvailable = false;
    if((result = FetchReversal(reversalTxnData, reversalAvailable)) != SUCCESS)
        ERROR_RETURN(result);

    if(!reversalAvailable)
        return SUCCESS;

    // Update parent transaction with reversal content
    parentTxnData = reversalTxnData;

    long txnInfo = 0L;
    if((result = ExecuteReversal(reversalTxnData)) != SUCCESS)
    {
        // Update current transaction with failure results
        UpdateCurrentTransaction(TxnDataContainer, reversalTxnData);

        reversalTxnData.GetDataLong(TAG_TXN_INFO, txnInfo);
        parentTxnData.SetDataLong(TAG_TXN_INFO, txnInfo);

        // Update journal for parent transaction.
        journal->Update(parentTxnData, journal::JOURNAL_DEFAULT);
        ERROR_RETURN(result);
    }

    reversalTxnData.GetDataLong(TAG_TXN_INFO, txnInfo);
    parentTxnData.SetDataLong(TAG_TXN_INFO, txnInfo);

    if((result = journal->Update(parentTxnData, journal::JOURNAL_DEFAULT)) != SUCCESS)
        ERROR_RETURN(result);

    return SUCCESS;
}

int SPSAcquirer::FetchReversal(transaction::GenericDataContainer& /*[in,out]*/ReversalTxnData, bool &reversalAvailable)
{
    int result = -1, totalCount = 0;

    reversalAvailable = false;

    result = journal->Query(TXN_INFO_REVERSAL | TXN_INFO_REPEAT_REVERSAL, ReversalTxnData, totalCount);
    if(result != SUCCESS)
    {
        // Check for close tab also before returning from here...!
        ReversalTxnData.SetDataInt(TAG_TXN_JOURNAL_TYPE, journal::Open_Tab);
        result = journal->Query(TXN_INFO_REVERSAL | TXN_INFO_REPEAT_REVERSAL, ReversalTxnData, totalCount);
        if(result != SUCCESS)
        {
            if((result == JOURNAL_NO_MATCHING_RECORD_FOUND) || (result == VFI_JOURNAL_BATCH_EMPTY_ERROR))
            {
                ClearException();
                return SUCCESS;
            }

            ERROR_RETURN(result);
        }
    }

    reversalAvailable = true;
    return SUCCESS;
}

int SPSAcquirer::ExecuteReversal(transaction::GenericDataContainer& /*[in,out]*/ReversalTxnData)
{
    DL_UINT16 ReqMsgSize = 0, HeaderSize = 0;
    int RespMsgSize = 0;
    DL_UINT8 RequestMessage[1024] ={0};
    DL_UINT8 ResponseMessage[1024] ={0};
    std::string Header;
    int result = -1;
    BitmapDef* BmpDef = NULL;
    long Stan = 0;

    DBGF_TRACE("Reversal available");

    ptrSPSAcqMsgData->setTransactionDataContainer(&ReversalTxnData);

    ptrSPSAcqMsgData->setJournalReference(journal);

    ReversalTxnData.SetDataInt(TAG_TXN_TRN_STATE,common::HOST_COMM_IN_PROGRESS);

    ptrSPSAcqMsgData->Initialize();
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

    MessageID msgID;
    msgID = (txnInfo & TXN_INFO_REVERSAL) ? MSGID_1420: MSGID_1421;
    if ((result = BuildMessage(msgID, RequestMessage, ReqMsgSize, ReversalTxnData)) != SUCCESS)
        ERROR_RETURN(result);

    if(ReqMsgSize <= 0)
        ERROR_RETURN(SPS_MSG_PACK_ERROR);

    // Make sure for repeat reversal
    txnInfo &= ~TXN_INFO_REVERSAL;
    txnInfo |= TXN_INFO_REPEAT_REVERSAL;
    ReversalTxnData.SetDataLong(TAG_TXN_INFO, txnInfo);
    journal->Update(ReversalTxnData,journal::JOURNAL_DEFAULT);
    if((result = SPSHost->PostMessage((char *)RequestMessage,ReqMsgSize, (char*) ResponseMessage,RespMsgSize, HostRspTimeout)) != SUCCESS)
    {
        ProcessProtocolException(ReversalTxnData, result);
        ERROR_RETURN(result);
    }

    if ((result = ParseResponse(msgID, ResponseMessage, RespMsgSize)) != SUCCESS)
        ERROR_RETURN(result);

    if((result = AnalyseReversalResponse(ReversalTxnData)) != SUCCESS)
        ERROR_RETURN(result);

	UpdateRKILogonState();

    DBGF_TRACE("In ExecuteReversal: Success!!!");
    return SUCCESS;
}

int SPSAcquirer::ProcessAdvices(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer)
{
    int result = -1;
	std::string TerminalBusinessDay;
	std::string HostBusinessDay;
	bool isTrickleFeed = false;
	int totalAdvice = 0;

    DBGF_TRACE("In ProcessAdvices");

    if (!kiReady)
    {
        DBGF_WARN("Missing KI. Skip AutoLogon...");
    }
    else
    {
        DBGF_TRACE("ExecuteAutoLogon...");
        if ((result = ExecuteAutoLogon(TxnDataContainer)) != SUCCESS)
        {
            DBGF_TRACE("ExecuteAutoLogon failed with %d", result);
            ERROR_RETURN(result);
        }
        DBGF_TRACE("ExecuteAutoLogon done");
    }



    if((result = ProcessReversal(TxnDataContainer)) != SUCCESS)
        ERROR_RETURN(result);

	//After the reversal Upload Need to check if Host has sent a change in business day. If yes, Need to stop the advice upload
	TerminalBusinessDay = m_configParams.terminalBusinessDate;
	
	HostBusinessDay = m_configParams.hostBusinessDate;

	if(TerminalBusinessDay != HostBusinessDay)
		return SUCCESS;

	TxnDataContainer.GetDataBool(TAG_ACQ_TRICKLE_FEED, isTrickleFeed);
	
	totalAdvice = GetAdviceCount();

	DBGF_TRACE("In ProcessAdvices isTrickleFeed:%d totalAdvice:%d",isTrickleFeed, totalAdvice);

	if(isTrickleFeed)
	{
		int TrickelFeedLimit = 0;
		TrickelFeedLimit = m_configParams.trickelFeedLimit;
		
		if(totalAdvice > TrickelFeedLimit)
			totalAdvice = TrickelFeedLimit; 

		DBGF_TRACE("In ProcessAdvices isTrickleFeed:%d totalAdvice:%d TrickelFeedLimit:%d",isTrickleFeed, totalAdvice, TrickelFeedLimit);
	}

 	while(totalAdvice--)
    {
         transaction::GenericDataContainer adviceTxnData;

         bool adviceAvailable = false;
         if((result = FetchAdvice(adviceTxnData, adviceAvailable)) != SUCCESS)
             ERROR_RETURN(result);

         if(!adviceAvailable)
             return SUCCESS;

         if((result = ExecuteAdvice(adviceTxnData)) != SUCCESS)
         {
             // Update current transaction with failure results
             UpdateCurrentTransaction(TxnDataContainer, adviceTxnData);
             ERROR_RETURN(result);
         }
		 HostBusinessDay = m_configParams.hostBusinessDate;
		 
		//If there is a business day change after an advice upload, stop further advice uploads.
		 if(TerminalBusinessDay != HostBusinessDay)
			 return SUCCESS;
    }

    return SUCCESS;
}

int SPSAcquirer::GetAdviceCount()
{
    int totalAdviceCount = 0;
    transaction::GenericDataContainer AdviceTxnData;

    if(journal->GetTxnCount(TXN_INFO_ADVICE | TXN_INFO_REPEAT_ADVICE, totalAdviceCount, AdviceTxnData) != SUCCESS)
        return 0;

    return totalAdviceCount;
}

int SPSAcquirer::GetTransactionCount()
{
    int totalTxnCount = 0;
    transaction::GenericDataContainer TxnDataContainer;

    if (journal == NULL)
    {
        DBGF_TRACE("jounral is not defined");
        return 0;
    }

    if(journal->GetTxnCount(0, totalTxnCount, TxnDataContainer) != SUCCESS)
        return 0;

    return totalTxnCount;
}


int SPSAcquirer::FetchAdvice(transaction::GenericDataContainer& /*[in,out]*/AdviceTxnData, bool &adviceAvailable)
{
    int result = -1, totalCount = 0;

    adviceAvailable = false;

    result = journal->Query(TXN_INFO_ADVICE | TXN_INFO_REPEAT_ADVICE, AdviceTxnData, totalCount);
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

int SPSAcquirer::ExecuteAdvice(transaction::GenericDataContainer& /*[in,out]*/AdviceTxnData)
{
    int result = -1;
    DL_UINT16 ReqMsgSize = 0, HeaderSize = 0;
    int RespMsgSize = 0;
    DL_UINT8 RequestMessage[1024] ={0};
    DL_UINT8 ResponseMessage[1024] ={0};
    std::string Header;
    BitmapDef* BmpDef = NULL;
    long Stan = 0;

    DBGF_TRACE("Advice available");

    ptrSPSAcqMsgData->setTransactionDataContainer(&AdviceTxnData);

    ptrSPSAcqMsgData->setJournalReference(journal);

    AdviceTxnData.SetDataInt(TAG_TXN_TRN_STATE,common::HOST_COMM_IN_PROGRESS);

    ptrSPSAcqMsgData->Initialize();
    memset(RequestMessage,0,sizeof(RequestMessage));
    memset(ResponseMessage,0,sizeof(ResponseMessage));

    long txnInfo = 0L;
    AdviceTxnData.GetDataLong(TAG_TXN_INFO, txnInfo);

    MessageID msgID;
    msgID = (txnInfo & TXN_INFO_VOIDED) ? ((txnInfo & TXN_INFO_ADVICE) ? MSGID_1420 : MSGID_1421) : ((txnInfo & TXN_INFO_ADVICE) ? MSGID_1220 : MSGID_1221);
    if ((result = BuildMessage(msgID, RequestMessage, ReqMsgSize, AdviceTxnData)) != SUCCESS)
        ERROR_RETURN(result);

    if(ReqMsgSize <= 0)
        ERROR_RETURN(SPS_MSG_PACK_ERROR);

    // Make sure for repeat advice
    txnInfo &= ~TXN_INFO_ADVICE;
    txnInfo |= TXN_INFO_REPEAT_ADVICE;
    AdviceTxnData.SetDataLong(TAG_TXN_INFO, txnInfo);
    journal->Update(AdviceTxnData, journal::JOURNAL_DEFAULT);

    if((result = SPSHost->PostMessage((char *)RequestMessage,ReqMsgSize, (char*) ResponseMessage, RespMsgSize, HostRspTimeout)) != SUCCESS)
    {
        ProcessProtocolException(AdviceTxnData, result);
        ERROR_RETURN(result);
    }

    if ((result = ParseResponse(msgID, ResponseMessage, RespMsgSize)) != SUCCESS)
        ERROR_RETURN(result);

    if((result = AnalyseAdviceResponse(AdviceTxnData)) != SUCCESS)
        ERROR_RETURN(result);

	UpdateRKILogonState();

    DBGF_TRACE("In ExecuteAdvice: Success!!!");
    return SUCCESS;
}

int  SPSAcquirer::BuildMessage(MessageID ID, DL_UINT8* MessageBuf, DL_UINT16& MessageSize, transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer)
{
    MessageParams MessageDef;
    BitmapDef* BmpDef = NULL;
    int result = 0;
    DL_UINT16 HeaderSize = 0;
    bool EncryptionEnabled = false;

    if((MessageBuf == NULL) || (ptrMsgPacker == NULL) ||(ptrSPSAcqMsgData == NULL))
    {
        DBGF_TRACE("Build Message Failure - NULL pointer");
        ERROR_RETURN(SPS_MSG_BUFFER_NULL_ERROR);
    }

    DBGF_TRACE("GetBitmapDef...");
	if ((result = GetBitmapDef(ID, &BmpDef)) != SUCCESS)
	{
	    DBGF_TRACE("GetBitmapDef failed");
		ERROR_RETURN(result);
	}
	// for purhcase BmpDef points to
// {MSGID_1200,              SPSReqParams + MSGID_1200,               SPSRspParams + MSGID_1200,               "0000000000000000", "000", true,  true },

    std::string privacyLevel = "N";
	privacyLevel = m_configParams.privacyLevel;
    if ("F" == privacyLevel)
    {
        EncryptionEnabled = true;
    }

    MessageDef.SecondaryBitmap = BmpDef->SecondaryBitmap;
    MessageDef.NMIC = BmpDef->NMIC;
    ptrSPSAcqMsgData->setMessageParams(&MessageDef);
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

	DBGF_TRACE("Message Before Encryption: %d",MessageSize);
	utility::util::printHexLog((unsigned char*)MessageBuf, MessageSize);

	DBGF_TRACE("EncryptData...");
	if((EncryptionEnabled) &&
 		((result = EncryptData(MessageBuf, MessageSize)) != SUCCESS))
	{
	    DBGF_TRACE("EncryptData failed");
		ERROR_RETURN(result);
	}

	return SUCCESS;
}

int SPSAcquirer::ParseResponse(MessageID ID, DL_UINT8* MessageBuf, DL_UINT16 MessageSize)
{
	int result = 0;
    BitmapDef* BmpDef = NULL;
    bool EncryptionEnabled = false;

	if((MessageBuf == NULL) || (ptrMsgPacker == NULL) ||(ptrSPSAcqMsgData == NULL))
    {
        DBGF_TRACE("Parse Response Failure - NULL pointer");
        ERROR_RETURN(SPS_MSG_BUFFER_NULL_ERROR);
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

    if((EncryptionEnabled) &&
 		((result = DecryptData(MessageBuf, MessageSize)) != SUCCESS))
 		ERROR_RETURN(result);

	DBGF_TRACE("Message After Decryption: %d",MessageSize);
	utility::util::printHexLog((unsigned char*)MessageBuf, MessageSize);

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

    if((result = ptrMsgPacker->UnPack(*BmpDef->RspParams, &MessageBuf[MSG_HEADER_LENGTH], MessageSize - MSG_HEADER_LENGTH)) !=SUCCESS)
		ERROR_RETURN(result);

    return SUCCESS;
}


int SPSAcquirer::GetBitmapDef(MessageID /*[in]*/ ID, BitmapDef **BmpDef )
{
    int index= 0;

	if(&SPS[index] == NULL)
		ERROR_RETURN(SPS_BITMAP_NOT_DEFINED_ERROR);

	DBGF_TRACE("GetBitmapDef searching for MsgID %d", ID);
    while(&SPS[index] != NULL)
    {
        if((ID == SPS[index].MsgID))
        {
            *BmpDef = &SPS[index];
            DBGF_TRACE("Found on index %d", index);
			return SUCCESS;
        }
        index++;
    }
    ERROR_RETURN(SPS_MSG_ID_NOT_SUPPORTED_ERROR);
}

void SPSAcquirer::Asc2bcd(unsigned char * dst, char * src, unsigned int ascLen)
{
    unsigned char bcd = 0;
    unsigned int count = 0;

    while (count < ascLen)
    {
        if (count++ & 1)
            *dst++ = bcd | (*src++ - '0');
        else
            bcd = (*src++ - '0') << 4;
    }

    if(ascLen & 1)
    {
        *dst++ = bcd | 0x0F;
    }

    return;
}

int SPSAcquirer::GetMessageHeader(DL_UINT8*  /*[out]*/MessageHeader, DL_UINT16& /*[out]*/ HeaderLength, bool EncryptionEnabled, transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer)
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
	
    if(EncryptionEnabled)
        messageHeader += "45";
    else
        messageHeader += "42";


    // STAN
    strm.str(std::string());
    strm.clear();
    long stan;
   if (TxnDataContainer.GetDataLong(TAG_ACQ_M_STAN,stan) == transaction::TAG_NOTFOUND)
      ERROR_RETURN(SPS_ACQUIRER_CONFIG_ERROR);

   DBGF_TRACE("STAN : %d", (int)stan) ;
   strm << std::setw(6) << std::setfill('0') << std::right << (int)stan;
   messageHeader += strm.str();

    // CATID
    fieldValue.clear();
    if(TxnDataContainer.GetDataString(TAG_ACQ_M_TID, fieldValue) == transaction::TAG_NOTFOUND)
		ERROR_RETURN(SPS_ACQUIRER_CONFIG_ERROR);
	
	DBGF_TRACE("CATID : %s", fieldValue.c_str()) ;
    strm.str(std::string());
    strm.clear();
    strm << std::setw(8) << std::setfill('0') << std::right << fieldValue;
    messageHeader += utility::bytes_to_hex((const unsigned char*)strm.str().c_str(), strm.str().length());

    DBGF_TRACE("MessageHeader : %s", messageHeader.c_str()) ;
    DBGF_TRACE("MessageHeader : %d", messageHeader.length());

	int headerLength = messageHeader.length()/2;
	if(messageHeader.length()%2 != 0)
		headerLength++;
	
	if (string_to_bcd(messageHeader, MessageHeader,headerLength, 0) == false)
	{
		DBGF_TRACE("Conversion of the message Header is failed. Returning");
		ERROR_RETURN(SPS_MSG_HDR_CONVERSION_ERROR);
	}
	
	HeaderLength = headerLength;
	
	return SUCCESS;
}


int SPSAcquirer::GetRKIMsgID(int state , MessageID &ID)
{
	DBGF_TRACE("GetRKIMsgID");
	switch(state)
	{
		case STATE_RKI_191: ID = MSGID_9820_191;
							break;
							
		case STATE_RKI_192: ID = MSGID_9820_192;
							break;
							
		case STATE_RKI_193: ID = MSGID_9820_193;
							break;
							
		default:			ERROR_RETURN(SPS_MSG_ID_NOT_SUPPORTED_ERROR);
	}
	return SUCCESS;
	
}

int SPSAcquirer::GetTransactionMsgID(transaction::GenericDataContainer /*[in]*/TxnDataContainer, MessageID &ID)
{
	int txnType = common::UNDEFINED;
	TxnDataContainer.GetDataInt(TAG_TXN_TRN_TYPE, txnType);
	switch(txnType)
	{
		case common::PURCHASE:   
		case common::REFUND:
		case common::CASH_OUT:
		case common::MERCHANT_DEPOSIT:	ID = MSGID_1200;
										break;
							
		case common::PRE_AUTH: 	 		ID = MSGID_1100;
								 		break;
							
		case common::COMPLETION: 		ID = MSGID_1220;
								 		break;
							
		default:						ERROR_RETURN(SPS_MSG_ID_NOT_SUPPORTED_ERROR);
	}

	return SUCCESS;
}

int SPSAcquirer::IncrementStan(void)
{
	int result = -1;
	long Stan = 0L;
	
	if((result = GetStan(Stan))!= SUCCESS)
		ERROR_RETURN(result);

	if((result = SetStan(++Stan))!= SUCCESS)
		ERROR_RETURN(result);

	return SUCCESS;
}

int SPSAcquirer::GetStan(long& Value)
{
	Value = m_configParams.stan;
    return SUCCESS;
}

int SPSAcquirer::SetStan(long Value)
{
	m_configParams.stan = Value;
    return SUCCESS;
}

bool SPSAcquirer::GetTerminalID(std::string& Value)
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

bool SPSAcquirer::GetMerchantID(std::string& Value)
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

int SPSAcquirer::Select(transaction::GenericDataContainer& /*[out]*/TxnDataContainer)
{
	std::string T_ID = "";
	std::string M_ID = "";
	
	if( false == GetTerminalID(T_ID))
	{
	    DBGF_TRACE("Get T_ID failed");
		ERROR_RETURN(SPS_TERMINAL_CONFIG_ERROR);
	}
	
	TxnDataContainer.SetDataString(TAG_ACQ_M_TID, T_ID);

	if(false == GetMerchantID(M_ID))
	{
	    DBGF_TRACE("Get M_ID failed");
		ERROR_RETURN(SPS_MERCHANT_CONFIG_ERROR);
	}
	
	TxnDataContainer.SetDataString(TAG_ACQ_M_MID, M_ID);

	return SUCCESS;
}

int SPSAcquirer::AnalyseBaseResponse(transaction::GenericDataContainer& /*[out]*/TxnDataContainer)
{
	int ReqMsgID, RespMsgID, result;

	std::map<int, std::string>::iterator reqIter;
	std::map<int, std::string>::iterator respIter;

	if(ptrSPSAcqMsgData == NULL)
	{
	    DBGF_TRACE("Oops. SPSAcquirer is null");
		ERROR_RETURN(SPS_GET_RESPONSE_DATA_ERROR);
	}

	ptrSPSAcqMsgData->GetRequestData(ReqData);
	ptrSPSAcqMsgData->GetResponseData(RespData);

	//Finding and Comparing the Message ID to and from HOST
	if((respIter = RespData.find(MSG_ID_TAG)) == RespData.end())
	{
	    DBGF_TRACE("Cannot find MSG_ID_TAG in response");
	    ERROR_RETURN(SPS_BASE_RESPONSE_VALIDATION_ERROR);
	}
	
	if((reqIter = ReqData.find(MSG_ID_TAG)) == ReqData.end())
	{
	    DBGF_TRACE("Cannot find MSG_ID_TAG in request");
	    ERROR_RETURN(SPS_BASE_RESPONSE_VALIDATION_ERROR);
	}

	ReqMsgID = atoi(reqIter->second.c_str());
	RespMsgID = atoi(respIter->second.c_str());

	DBGF_TRACE("Request ID %d Response ID %d", ReqMsgID, RespMsgID);

	//Muni_R1 This Needs to Enhanced
	if((ReqMsgID + 10 != RespMsgID) && (ReqMsgID + 9 != RespMsgID))
	{
	    DBGF_TRACE("Seems like request id does not match response id");
	    ERROR_RETURN(SPS_BASE_RESPONSE_VALIDATION_ERROR);
	}
	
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

    //Checking Field 39 Presence and Setting Transaction Data Container
    if((respIter = RespData.find(FIELD_39_TAG)) == RespData.end())
    {
        DBGF_TRACE("Cannot find FIELD_39_TAG");
        ERROR_RETURN(SPS_INVALID_RESPONSE_ERROR);
    }

    DBGF_TRACE("Response code %s", respIter->second.c_str());
	TxnDataContainer.SetDataString(TAG_TXN_HOST_RESPONSE_CODE, respIter->second.c_str());
	
	SetHostResponseText(TxnDataContainer, respIter->second);

	return SUCCESS;
}

int SPSAcquirer::SetHostResponseText(transaction::GenericDataContainer& /*[out]*/TxnDataContainer, std::string RespCode)
{
#if 0
    ResponseCode responseCode;

    if(GetSPSResponseCode(RespCode, responseCode) != RESPONSE_CODE_FOUND)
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

#endif
	return SUCCESS;
}

int SPSAcquirer::SetHostSettleResponseText(transaction::GenericDataContainer& /*[out]*/TxnDataContainer, std::string RespCode)
{
    ResponseCode responseCode;

    if(GetSPSSettleResponseCode(RespCode, responseCode) == RESPONSE_CODE_FOUND)
    {
        TxnDataContainer.SetDataString(TAG_TXN_HOST_RESPONSE_DISPLAY_TEXT, responseCode.GetResponseDisplayText());
        TxnDataContainer.SetDataString(TAG_TXN_HOST_RESPONSE_RECEIPT_TEXT, responseCode.GetResponseReceiptText());
        TxnDataContainer.SetDataString(TAG_TXN_ISO_RESPONSE_CODE, responseCode.GetISOResponseCode());
    }
    return SUCCESS;
}

int SPSAcquirer::AnalyseRKIResponse(transaction::GenericDataContainer& /*[out]*/TxnDataContainer)
{
   int NMIC;
	int result = SUCCESS;

	DBGF_TRACE("In AnalyseRKIResponse Begin");

	std::map<int, std::string>::iterator respIter;

	if((result = AnalyseBaseResponse(TxnDataContainer)) != SUCCESS)
		ERROR_RETURN(result);

	if((respIter = RespData.find(FIELD_39_TAG)) == RespData.end())
	{
		ERROR_RETURN(SPS_INVALID_RESPONSE_ERROR);
	}

	if(strncmp(respIter->second.c_str(),"000", 3) == 0)
	{
	    if((result = ValidateField(FIELD_70_TAG))!= SUCCESS)
            ERROR_RETURN(SPS_INVALID_RESPONSE_ERROR);

		respIter = RespData.find(FIELD_70_TAG);

		NMIC = atoi(respIter->second.c_str());

		if ((result = AnalyseRKIField60(NMIC,TxnDataContainer)) != SUCCESS)
		    ERROR_RETURN(result);

        TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_APPROVED);
        TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::APPROVED);
	}
	else
	{
		TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::DECLINED);
		TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_DECLINED);
	    TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATE,common::HOST_COMM_COMPLETE);
	}

	return SUCCESS;
}

int SPSAcquirer::AnalyseLogonResponse(transaction::GenericDataContainer& /*[out]*/TxnDataContainer)
{
   int NMIC;
	int result = 0;
	std::map<int, std::string>::iterator respIter;
	
	if((result = AnalyseBaseResponse(TxnDataContainer)) != SUCCESS)
		ERROR_RETURN(result);

	if((respIter = RespData.find(FIELD_39_TAG)) == RespData.end())
		ERROR_RETURN(SPS_INVALID_RESPONSE_ERROR);

	if(strncmp(respIter->second.c_str(),"000", 3) == 0) //Success
	{
		respIter = RespData.find(FIELD_70_TAG);
			
		NMIC = atoi(respIter->second.c_str());

		if ((result = AnalyseLogonField60(NMIC,TxnDataContainer)) != SUCCESS)
		    ERROR_RETURN(result);

        TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_APPROVED);
        TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::APPROVED);
	}
	else
	{
		TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_DECLINED);
		TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::DECLINED);
	    TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATE,common::HOST_COMM_COMPLETE);
	}

	UpdateConfigState();

	return SUCCESS;
}

int SPSAcquirer::AnalysePaymentResponse(transaction::GenericDataContainer& /*[out]*/TxnDataContainer)
{
	int result = 0;
	std::map<int, std::string>::iterator respIter;

	DBGF_TRACE("AnalyseBaseResponse...");
	if((result = AnalyseBaseResponse(TxnDataContainer)) != SUCCESS)
	{
	    DBGF_TRACE("AnalyseBaseResponse failed");
		ERROR_RETURN(result);
	}

	if((respIter= ReqData.find(MSG_ID_TAG)) == ReqData.end())
	{
	    DBGF_TRACE("ReqData.find(MSG_ID_TAG)");
		ERROR_RETURN(SPS_BASE_RESPONSE_VALIDATION_ERROR);
	}

	short MsgID = atoi(respIter->second.c_str());

	if((respIter = RespData.find(FIELD_39_TAG)) == RespData.end())
	{
	    DBGF_TRACE("ReqData.find(MSG_ID_TAG)");
		ERROR_RETURN(SPS_INVALID_RESPONSE_ERROR);
	}

	int iRespCode = atoi(respIter->second.c_str());

	if ((respIter = RespData.find(FIELD_55_TAG)) != RespData.end())
	{
	    DBGF_TRACE("RespData.find(FIELD_55_TAG)");
	    TxnDataContainer.SetDataBinary(TAG_TXN_HOST_ICC_RESPONSE, respIter->second.length(), (const char *)respIter->second.c_str());
	    utility::util::printHexLog((unsigned char *)respIter->second.c_str(), respIter->second.length());
    }

	DBGF_TRACE("In AnalyseTransactionResponse with Msg Id:%d Resp Code:%d",MsgID,iRespCode);

	if(MsgID == (SPSReqParams[MSGID_1200].msgId))
	{
	    DBGF_TRACE("check MsgID == MSGID_1200");
		switch(iRespCode)
		{
			case 000 : 	DBGF_TRACE("case 0000");
			            DBGF_TRACE("In AnalyseTransactionResponse with Msg Id:%d Resp Code:%d",MsgID,iRespCode);
						TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_APPROVED); 	//Success
						TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::APPROVED);
						break;
						
			case 001 :
			case 8 :
			            DBGF_TRACE("case 001, 8");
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
	else if(MsgID == (SPSReqParams[MSGID_1100].msgId))
	{
	    DBGF_TRACE("check MsgID == MSGID_1100");
		switch(iRespCode)
		{
			case 000:	//fall through 
			case 003:	//fall through
			case 004:	TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_APPROVED); 	//Success
						TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::APPROVED);
						break;
						
			case 001:	TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, PROCESS_SIGNATURE); //Proceed for Signature Capture
						TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::APPROVED);
						break;
						
			default :	TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_DECLINED);	//Failure
						TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::DECLINED);
						break;
				
		}
	}
	UpdateConfigState();

	UpdateRKILogonState();

	int txnStatus = common::UNKNOWN;
	TxnDataContainer.GetDataInt(TAG_TXN_TRN_STATUS,txnStatus);

	//For Successful transaction, Update host business date
	if(txnStatus != common::DECLINED)
	{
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
		}
	}
	
     // Reset reversal flag
	long txnInfo = 0L;
	TxnDataContainer.GetDataLong(TAG_TXN_INFO, txnInfo);

     txnInfo &= ~TXN_INFO_REVERSAL;
     TxnDataContainer.SetDataLong(TAG_TXN_INFO, txnInfo);

	TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATE,common::HOST_COMM_COMPLETE);
	
	return SUCCESS;
}

void SPSAcquirer::IncrementBatchNumber()
{
    int batchNumber = 0;
	batchNumber = m_configParams.batchNumber;
	m_configParams.batchNumber = ++batchNumber;
}

int SPSAcquirer::AnalyseSettlementResponse(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer)
{
	long txnInfo = 0L;

	int result = 0;
	std::map<int, std::string>::iterator respIter;
	
	if((result = AnalyseBaseResponse(TxnDataContainer)) != SUCCESS)
		ERROR_RETURN(result);

	if((respIter = RespData.find(FIELD_39_TAG)) == RespData.end())
        ERROR_RETURN(SPS_INVALID_RESPONSE_ERROR);
	SetHostSettleResponseText(TxnDataContainer, respIter->second);

	if((respIter = RespData.find(FIELD_50_TAG)) != RespData.end())
	{
		DBGF_TRACE("CurrencyCode:%s",respIter->second.c_str());
		m_configParams.currencyCode = respIter->second;
	}

	if((respIter = RespData.find(FIELD_39_TAG)) == RespData.end())
		ERROR_RETURN(SPS_INVALID_RESPONSE_ERROR);

	int iRespCode = atoi(respIter->second.c_str());

	txnInfo |= TXN_SETTLEMENT_PRINT_TOTALS;

	switch(iRespCode)
	{
		case 302:	m_configParams.configImplIndicator = 0; 
					txnInfo |= TXN_SETTLEMENT_SWITCH_TOTALS_NOT_AVAILABLE;

					// Increment batch number by 1
					IncrementBatchNumber();

					TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_APPROVED);
					TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::APPROVED);
					break;
					
		case 500:	m_configParams.configImplIndicator = 0; 
					txnInfo |= TXN_SETTLEMENT_SWITCH_TOTALS_BALANCED;

					// Increment batch number by 1
					IncrementBatchNumber();

					TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_APPROVED);
					TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::APPROVED);
					break;
					
		case 504:
		case 505:	m_configParams.configImplIndicator = 0; 
		
					// Increment batch number by 1
					IncrementBatchNumber();

					ValidateTotals(TxnDataContainer, txnInfo);

					TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_APPROVED);
					TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::APPROVED);
					break;
				
		
		case 506:	m_configParams.configImplIndicator = 0; 
					txnInfo |= TXN_SETTLEMENT_ALREADY_SETTLED;
					//Here Batch needs to be incremented only for Memory Full Settlements - Muni_R1

					TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_DECLINED);
					TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::DECLINED);
					break;
					
		default :	txnInfo |=  TXN_SETTLEMENT_INFO_REPEAT_SETTLEMENT;
					TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_DECLINED);
					TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::DECLINED);
					
					break;
			
	}
	
	if((result = UpdateSettlementData(TxnDataContainer)) != SUCCESS)
		ERROR_RETURN(result);
	
	m_configParams.lastSettlementInfo = txnInfo;
	TxnDataContainer.SetDataLong(TAG_TXN_SETTLEMENT_INFO, txnInfo);
	TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATE,common::HOST_COMM_COMPLETE);

	return SUCCESS;
}

void SPSAcquirer::ValidateTotals(transaction::GenericDataContainer& /*[out]*/TxnDataContainer, long& txnInfo)
{
	std::map<int, std::string>::iterator reqIter;
	std::map<int, std::string>::iterator respIter;

	std::string TotalsSent;
	std::string TotalsReceived;

	if((respIter = RespData.find(FIELD_97_TAG)) == RespData.end())
		return;
	
	if((reqIter = ReqData.find(FIELD_97_TAG)) == ReqData.end())
		return;

	//Ignoring the first two bytes of the data as it contains the credit or debit information
	TotalsSent = reqIter->second.substr(2);
	TotalsReceived = respIter->second.substr(2);

	
	if(TotalsReceived != TotalsSent)
		txnInfo |= TXN_SETTLEMENT_SWITCH_TOTALS_NOT_BALANCED;
	else
		txnInfo |= TXN_SETTLEMENT_SWITCH_TOTALS_BALANCED;

	common::Amount mTotalsReceived(TotalsReceived);

	TxnDataContainer.SetDataAmount(TAG_TXN_HOST_TOTALS, mTotalsReceived);

	return;
}

int SPSAcquirer::UpdateSettlementData(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer)
{
	int SettlementType = common::UNDEFINED;

	if(RespData.find(FIELD_18_TAG) == RespData.end())
		ERROR_RETURN(SPS_INVALID_RESPONSE_ERROR);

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

int SPSAcquirer::AnalyseReversalResponse(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer)
{
    int result = SUCCESS;
    long txnInfo = 0;
    std::map<int, std::string>::iterator respIter;

    if((result = AnalyseBaseResponse(TxnDataContainer)) != SUCCESS)
        ERROR_RETURN(result);

    if((respIter = RespData.find(FIELD_39_TAG)) == RespData.end())
        ERROR_RETURN(SPS_INVALID_RESPONSE_ERROR);

    int iRespCode = atoi(respIter->second.c_str());

    TxnDataContainer.GetDataLong(TAG_TXN_INFO, txnInfo);

    switch(iRespCode)
    {
        case 0:
        case 302:
                    txnInfo &= ~(TXN_INFO_REVERSAL | TXN_INFO_REPEAT_REVERSAL);
                    TxnDataContainer.SetDataLong(TAG_TXN_INFO, txnInfo);
                    TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::APPROVED);
                    journal->Update(TxnDataContainer,journal::JOURNAL_DEFAULT);
                    break;

        case 960:
                    // host logon required
        default :
                    txnInfo &= ~TXN_INFO_REVERSAL;
                    txnInfo |= TXN_INFO_REPEAT_REVERSAL;
                    TxnDataContainer.SetDataLong(TAG_TXN_INFO, txnInfo);
                    TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_DECLINED);
                    TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::DECLINED);
                    result = SPS_REVERSAL_DECLINED;
                    break;

    }

	UpdateConfigState();

	UpdateRKILogonState();

	int txnStatus; 
	TxnDataContainer.GetDataInt(TAG_TXN_TRN_STATUS,txnStatus);

	//For Successful transaction, Update host business date
	if(txnStatus != common::DECLINED)
	{
		std::string HostBusinessDate, TerminalBusinessDate;

		HostBusinessDate = m_configParams.hostBusinessDate;

		// Check if Field 60 is present in the Transaction Response. If present update system date, time and Host Business Day
		if ((respIter = RespData.find(FIELD_60_TAG)) != RespData.end())
		{

			if ((result = UpdateTerminalTime(respIter->second)) != SUCCESS)
					ERROR_RETURN(result);
			
			GetField60BusinessDate(respIter->second,HostBusinessDate);
			
			m_configParams.hostBusinessDate = HostBusinessDate;
	    } 
		// Else if Field 18 is present in the Transaction Response, Host Business Day
		else if((respIter = RespData.find(FIELD_18_TAG)) != RespData.end())
		{
			HostBusinessDate = respIter->second;
			m_configParams.hostBusinessDate = HostBusinessDate;
		}

		TerminalBusinessDate = m_configParams.terminalBusinessDate;
		DBGF_TRACE("Terminal Business Day:%s HostBusiness Day:%s",TerminalBusinessDate.c_str(), HostBusinessDate.c_str());

		if(HostBusinessDate != TerminalBusinessDate)
		{
			DBGF_TRACE("Setting CONFIG_MERCHANT_SETTLEMENT_STATE to common::FORCED_SETTLEMENT");
			m_configParams.settlementState = common::FORCED_SETTLEMENT;
		}
	}

    TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATE,common::HOST_COMM_COMPLETE);

    return result;
}

int SPSAcquirer::AnalyseAdviceResponse(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer)
{
    int result = SUCCESS;
    long txnInfo = 0;
    std::map<int, std::string>::iterator respIter;

    if((result = AnalyseBaseResponse(TxnDataContainer)) != SUCCESS)
        ERROR_RETURN(result);

    if((respIter = RespData.find(FIELD_39_TAG)) == RespData.end())
        ERROR_RETURN(SPS_INVALID_RESPONSE_ERROR);

    int iRespCode = atoi(respIter->second.c_str());

    TxnDataContainer.GetDataLong(TAG_TXN_INFO, txnInfo);

    switch(iRespCode)
    {
        case 0:
        case 302:
                    txnInfo &= ~(TXN_INFO_ADVICE | TXN_INFO_REPEAT_ADVICE);
                    TxnDataContainer.SetDataLong(TAG_TXN_INFO, txnInfo);
                    TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::APPROVED);
                    journal->Update(TxnDataContainer, journal::JOURNAL_DEFAULT);
                    break;

        case 960:
                    // host logon required
        default :
                    txnInfo &= ~TXN_INFO_ADVICE;
                    txnInfo |= TXN_INFO_REPEAT_ADVICE;
                    TxnDataContainer.SetDataLong(TAG_TXN_INFO, txnInfo);
                    TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_DECLINED);
                    TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::DECLINED);
                    result = SPS_ADVICE_DECLINED;
                    break;

    }

	UpdateConfigState();

	UpdateRKILogonState();

	int txnStatus = common::UNKNOWN;
	TxnDataContainer.GetDataInt(TAG_TXN_TRN_STATUS,txnStatus);

	//For Successful transaction, Update host business date
	if(txnStatus != common::DECLINED)
	{
		std::string HostBusinessDate, TerminalBusinessDate;
		HostBusinessDate = m_configParams.hostBusinessDate;

		// Check if Field 60 is present in the Transaction Response. If present update system date, time and Host Business Day
		if ((respIter = RespData.find(FIELD_60_TAG)) != RespData.end())
		{
			if ((result = UpdateTerminalTime(respIter->second)) != SUCCESS)
					ERROR_RETURN(result);
			
			GetField60BusinessDate(respIter->second,HostBusinessDate);
			
			m_configParams.hostBusinessDate = HostBusinessDate;
	    } 
		// Else if Field 18 is present in the Transaction Response, Host Business Day
		else if((respIter = RespData.find(FIELD_18_TAG)) != RespData.end())
		{
			HostBusinessDate = respIter->second;
			m_configParams.hostBusinessDate = HostBusinessDate;
		}

		TerminalBusinessDate = m_configParams.terminalBusinessDate;
		
		DBGF_TRACE("Terminal Business Day:%s HostBusiness Day:%s",TerminalBusinessDate.c_str(), HostBusinessDate.c_str());
		if(HostBusinessDate != TerminalBusinessDate)
		{
			int batchNumber = 0;
			batchNumber = m_configParams.batchNumber;
			batchNumber++;
            TxnDataContainer.SetDataLong(TAG_ACQ_M_BATCH_NUMBER, batchNumber);
            TxnDataContainer.SetDataString(TAG_ACQ_HOST_BUSINESS_DAY, HostBusinessDate);
			DBGF_TRACE("Setting CONFIG_MERCHANT_SETTLEMENT_STATE to common::FORCED_SETTLEMENT");
			m_configParams.settlementState = common::FORCED_SETTLEMENT;
		}
	}

    TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATE,common::HOST_COMM_COMPLETE);

    return result;
}

void SPSAcquirer::UpdateRKILogonState(void)
{
	std::map<int, std::string>::iterator respIter;
	
	if((respIter = RespData.find(FIELD_70_TAG)) != RespData.end())
	{
		int ActionCode = atoi(respIter->second.c_str());

		switch(ActionCode)
		{
			case 001: m_configParams.logonState = STATE_LOGON_REQUIRED; 
					break;
					
			case 101: m_configParams.keyExchangeState = STATE_KEY_EXCHANGE_REQUIRED; 
					break;
					
			case 191: m_configParams.rkiState = STATE_RKI_191; 
					break;
					
			default: break;
		}
	}
}

void SPSAcquirer::UpdateConfigState(void)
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

void SPSAcquirer::UpdateConfigType(void)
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

int SPSAcquirer::ValidateField(int FieldId)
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
		ERROR_RETURN(SPS_INVALID_RESPONSE_ERROR);
	}
	
	return SUCCESS;

}

int SPSAcquirer::Connect(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer)
{
    DBGF_TRACE("Connect entry");
    int retVal = -1;

    std::string media;
    media = m_configParams.media;

    InitConnectParams();

    //Append with Media to get full path infosvc@comms.Config.db@com/con/SPS/media
//    if((retVal = SPSHost->HostConnect(ConnectionProfile+media)) != common::commSuccess)
    DBGF_TRACE("HostConnect...");
    if ((retVal = SPSHost->HostConnect(m_configParams.strConnectionString)) != common::commSuccess)
    {
        DBGF_TRACE("HostConnect failed");
        ProcessProtocolException(TxnDataContainer, retVal);
        ERROR_RETURN(retVal);
    }

    DBGF_TRACE("Connect done");
    return SUCCESS;
}

int SPSAcquirer::ConnectAsync(transaction::GenericDataContainer& /*[out]*/TxnDataContainer)
{
    DBGF_TRACE("ConnectAsync entry");
    int retVal = -1;
    std::string media;

    media = m_configParams.media;
    InitConnectParams();

    //Append with Media to get full path infosvc@comms.Config.db@com/con/SPS/media
//	if((retVal = SPSHost->HostConnectAsync(ConnectionProfile+media)) != common::commSuccess)
    DBGF_TRACE("HostConnectAsync...");
    if ((retVal = SPSHost->HostConnectAsync(m_configParams.strConnectionString)) != common::commSuccess)
    {
        DBGF_TRACE("HostConnectAsync failed");
        ProcessProtocolException(TxnDataContainer, retVal);
        ERROR_RETURN(retVal);
    }

    DBGF_TRACE("ConnectAsync done");
    return SUCCESS;
}

int SPSAcquirer::ConnectWait(transaction::GenericDataContainer& /*[out]*/TxnDataContainer)
{
    DBGF_TRACE("ConnectWait entry");
    int retVal = -1;

    DBGF_TRACE("HostConnectWait...");
    if ((retVal = SPSHost->HostConnectWait()) != common::commSuccess)
    {
        DBGF_TRACE("HostConnectWait failed");
        ProcessProtocolException(TxnDataContainer, retVal);
        ERROR_RETURN(retVal);
    }

    DBGF_TRACE("ConnectWait done");
    return SUCCESS;
}


int SPSAcquirer::Disconnect(void)
{
	int retVal;
	if((retVal= SPSHost->HostDisconnect("SPS")) != common::commSuccess)
	{
		ERROR_RETURN(retVal);
   	}
	else
		return SUCCESS;
}
int SPSAcquirer::AnalyseRKIField60(int NMIC,transaction::GenericDataContainer& /*[out]*/TxnDataContainer)
{
	int result;
	std::map<int, std::string>::iterator respIter;
	
	if((respIter = RespData.find(FIELD_60_TAG)) == RespData.end())
		ERROR_RETURN(SPS_INVALID_RESPONSE_ERROR);

	
	switch(NMIC)
	{
		case 191: 	if((result = UpdateSponsorKey(respIter->second)) != SUCCESS)
						ERROR_RETURN(result);
					break;
					
		case 192: 	if((result = UpdateAcquirerKey(respIter->second)) != SUCCESS)
						ERROR_RETURN(result);
					break;
					
		case 193: 	if((result = UpdateMasterKey(respIter->second)) != SUCCESS)
						ERROR_RETURN(result);
					TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATE,common::HOST_COMM_COMPLETE);
					break;
		
		default:
		    SetRKIRequired();
		    ERROR_RETURN(SPS_INVALID_RESPONSE_ERROR);
	}

	return SUCCESS;
}

int SPSAcquirer::AnalyseLogonField60(int NMIC,transaction::GenericDataContainer& /*[out]*/TxnDataContainer)
{
	int result;
	std::string BusinessDateFromHost;
	std::string TerminalBusinessDate;
	
	std::map<int, std::string>::iterator respIter;

	if((respIter = RespData.find(MSG_ID_TAG)) == RespData.end())
	    ERROR_RETURN(SPS_BASE_RESPONSE_VALIDATION_ERROR);
	
	if((respIter = RespData.find(FIELD_60_TAG)) == RespData.end())
		ERROR_RETURN(SPS_INVALID_RESPONSE_ERROR);


	switch(NMIC)
	{
		case 001: 	if ((result = UpdateTerminalTime(respIter->second)) != SUCCESS)
						ERROR_RETURN(result);

					GetField60BusinessDate(respIter->second,BusinessDateFromHost);

					TerminalBusinessDate = m_configParams.terminalBusinessDate;

					if(!isValidBusinessDay(TerminalBusinessDate))
					{
						DBGF_TRACE("Setting Terminal Business Day:%s ",BusinessDateFromHost.c_str());
						m_configParams.terminalBusinessDate = BusinessDateFromHost;
						TxnDataContainer.SetDataString(TAG_ACQ_HOST_BUSINESS_DAY, BusinessDateFromHost);
						TerminalBusinessDate = BusinessDateFromHost;
					}

					m_configParams.terminalBusinessDate = BusinessDateFromHost;

					if(GetTransactionCount() > 0)
					{
						if(TerminalBusinessDate != BusinessDateFromHost)
						{
				            int batchNumber = 0;
							batchNumber = m_configParams.batchNumber;
				            batchNumber++;
				            TxnDataContainer.SetDataLong(TAG_ACQ_M_BATCH_NUMBER, batchNumber);
							TxnDataContainer.SetDataString(TAG_ACQ_HOST_BUSINESS_DAY, BusinessDateFromHost);
							DBGF_TRACE("Setting CONFIG_MERCHANT_SETTLEMENT_STATE to common::FORCED_SETTLEMENT");
							m_configParams.settlementState = common::FORCED_SETTLEMENT;
						}
					}
					else
					{
						DBGF_TRACE("Setting Terminal Business Day:%s ",BusinessDateFromHost.c_str());
						m_configParams.terminalBusinessDate = BusinessDateFromHost;
					}

					break;
					
        case 101:
        {
                    std::map<int, std::string>::iterator reqIter = ReqData.find(FIELD_70_TAG);
                    if(atoi(reqIter->second.c_str()) == 001)
						m_configParams.keyExchangeState = STATE_KEY_EXCHANGE_REQUIRED;
                    else
                    {
                        if((result = UpdateSessionKeys(respIter->second)) != SUCCESS)
                            ERROR_RETURN(result);

                        TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATE,common::HOST_COMM_COMPLETE);
                    }
        }
					break;

		case 191:
		                UpdateRKILogonState();
		                TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, RKI_REQUIRED);
		                TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::DECLINED);
		                ERROR_RETURN(SPS_RKI_REQUIRED_ERROR);

		default :	ERROR_RETURN(SPS_INVALID_RESPONSE_ERROR);
	}

	return SUCCESS;

}
bool SPSAcquirer::isValidBusinessDay(std::string businessDay)
{
	if(businessDay.empty())
		return false;

	// "0000" Validation is temporary, we have to validate wrt MMDD format
	if(businessDay == "0000")
		return false;

	return true;
}

int SPSAcquirer::UpdateSponsorKey(const std::string FieldData)
{
	DL_UINT16 fieldOffset = 0;
	DL_UINT16 PkSPKeyLen = 0;
	char szTemp[5] = {0};
	char dateTime[20] = {0};
	char inDataBuffer[1024] = {0};
	char UpdateKeyDataBuffer[1024];
	unsigned long UpdateKeyLen = 0;
	stringstream strm;

	memcpy(inDataBuffer, FieldData.c_str(),FieldData.length());

	memset(UpdateKeyDataBuffer,0,sizeof(UpdateKeyDataBuffer));
	
	sprintf( szTemp , "%02x%02x", inDataBuffer[0], inDataBuffer [1]);
	fieldOffset += 2;
	PkSPKeyLen = atoi(szTemp);

	UpdateKeyLen = ptrSPSAcqMsgData->AddTLV(UpdateKeyDataBuffer, sizeof(UpdateKeyDataBuffer), UpdateKeyLen,TAG_PKSP_MOD, 2 , inDataBuffer + fieldOffset , PkSPKeyLen/2);
	fieldOffset += (PkSPKeyLen/2);

	UpdateKeyLen = ptrSPSAcqMsgData->AddTLV(UpdateKeyDataBuffer, sizeof(UpdateKeyDataBuffer), UpdateKeyLen,TAG_PKSP_EXP, 2 , inDataBuffer + fieldOffset , PkSPKeyLen/2);
	fieldOffset += (PkSPKeyLen/2);

	UpdateKeyLen = ptrSPSAcqMsgData->AddTLV(UpdateKeyDataBuffer, sizeof(UpdateKeyDataBuffer), UpdateKeyLen,TAG_RANDOM_NUM, 2 , inDataBuffer + fieldOffset , strlen(inDataBuffer + fieldOffset));
	fieldOffset += strlen(inDataBuffer + fieldOffset);

	struct tm txndateTime = {0};
	
	ptrSPSAcqMsgData->getTransactionDataContainer()->GetDateTime(TAG_TXN_DATE_TIME,txndateTime);

	strm << std::setw(2) << std::setfill('0') << (txndateTime.tm_year%100);
	strm << std::setw(2) << std::setfill('0') << (txndateTime.tm_mon + 1);
	strm << std::setw(2) << std::setfill('0') << (txndateTime.tm_mday);
	strm << std::setw(2) << std::setfill('0') << (txndateTime.tm_hour);
	strm << std::setw(2) << std::setfill('0') << (txndateTime.tm_min);
	strm << std::setw(2) << std::setfill('0') << (txndateTime.tm_sec);

	utility::bcd::string_to_bcd(strm.str(), (unsigned char*)dateTime, 12, 0);

	utility::util::printHexLog((unsigned char*)dateTime,12);

	// TODO [Muni_R1]- Recheck on this Date And Time issue.
	UpdateKeyLen = ptrSPSAcqMsgData->AddTLV(UpdateKeyDataBuffer, sizeof(UpdateKeyDataBuffer), UpdateKeyLen,TAG_DATE_TIME_STAMP, 2 , dateTime, 12);

	utility::util::printHexLog((unsigned char*)UpdateKeyDataBuffer,UpdateKeyLen);
	

   int retVal;
   unsigned char errCode;
   retVal = com_verifone_seccmd::Sec_UpdateKey( ptrSPSAcqMsgData->SPSHostID, KeyTypeSponsorRSAPublic, UpdateKeyDataBuffer, UpdateKeyLen, &errCode, ptrSPSAcqMsgData->SC_APITimeOut);
   if(retVal != 0 || errCode != 0)
   {
      DBGF_TRACE("Sec_UpdateKey Failed. RetVal:%x ErrCode:%d",retVal, errCode);
      ERROR_RETURN(SPS_SEC_UPDATE_SPONSORER_KEY_ERROR);
   }
   DBGF_TRACE("Sec_UpdateKey Success. RetVal:%x ErrCode:%d",retVal, errCode);

    return SUCCESS;
}

int SPSAcquirer::UpdateAcquirerKey(const std::string FieldData)
{
		DL_UINT16 fieldOffset = 0;
		char inDataBuffer[1024] = {0};
		char UpdateKeyDataBuffer[1024];
		unsigned long UpdateKeyLen = 0;
		char AIIC[HEX_AIIC_LEN+1] = {0};

		memcpy(inDataBuffer, FieldData.c_str(),FieldData.length());
		
		memset(UpdateKeyDataBuffer,0,sizeof(UpdateKeyDataBuffer));

		UpdateKeyLen = ptrSPSAcqMsgData->AddTLV(UpdateKeyDataBuffer, sizeof(UpdateKeyDataBuffer), UpdateKeyLen,TAG_KI_VARIANT_FLAG, 2 , "1", 1);

		UpdateKeyLen = ptrSPSAcqMsgData->AddTLV(UpdateKeyDataBuffer, sizeof(UpdateKeyDataBuffer), UpdateKeyLen,TAG_KI_KCA, 2 , inDataBuffer + fieldOffset , HEX_DOUBLE_LENGTH_SIZE);
		fieldOffset += HEX_DOUBLE_LENGTH_SIZE;

		UpdateKeyLen = ptrSPSAcqMsgData->AddTLV(UpdateKeyDataBuffer, sizeof(UpdateKeyDataBuffer), UpdateKeyLen,TAG_KI_KMACH, 2 , inDataBuffer + fieldOffset , HEX_DOUBLE_LENGTH_SIZE);
		fieldOffset += HEX_DOUBLE_LENGTH_SIZE;

		unsigned char last=0;
		int i,j;
		for (i = fieldOffset, j = 0; i < fieldOffset+HEX_AIIC_LEN; ++i, j++)
		{ 
			unsigned char next=inDataBuffer[i];
			AIIC[j]= (last<<4)|(next>>4); 
			last=next;
		}

		UpdateKeyLen = ptrSPSAcqMsgData->AddTLV(UpdateKeyDataBuffer, sizeof(UpdateKeyDataBuffer), UpdateKeyLen,TAG_AIIC, 2 , AIIC, HEX_AIIC_LEN);
		fieldOffset += HEX_AIIC_LEN;

		utility::util::printHexLog((unsigned char*)UpdateKeyDataBuffer,UpdateKeyLen);


   int retVal;
   unsigned char errCode;
   retVal = com_verifone_seccmd::Sec_UpdateKey(ptrSPSAcqMsgData->SPSHostID, KeyTypeSponsorMaster, UpdateKeyDataBuffer, UpdateKeyLen, &errCode, ptrSPSAcqMsgData->SC_APITimeOut);
   if(retVal != 0 || errCode != 0)
   {
      DBGF_TRACE("Sec_UpdateKey Failed. RetVal:%x ErrCode:%d",retVal, errCode);
      ERROR_RETURN(SPS_SEC_UPDATE_ACQUIRER_KEY_ERROR);
   }
   DBGF_TRACE("Sec_UpdateKey Success. RetVal:%x ErrCode:%d",retVal, errCode);

   return SUCCESS;
}
	
int SPSAcquirer::UpdateMasterKey(const std::string FieldData)
{
		DL_UINT16 fieldOffset = 0;
		char inDataBuffer[1024] = {0};
		char UpdateKeyDataBuffer[1024];
		unsigned long UpdateKeyLen = 0;

		memcpy(inDataBuffer, FieldData.c_str(),FieldData.length());
	
		utility::util::printHexLog((unsigned char*)inDataBuffer,FieldData.length());
		memset(UpdateKeyDataBuffer,0,sizeof(UpdateKeyDataBuffer)); 

		UpdateKeyLen = ptrSPSAcqMsgData->AddTLV(UpdateKeyDataBuffer, sizeof(UpdateKeyDataBuffer), UpdateKeyLen, TAG_eKIA_KEK1, 2 , inDataBuffer + fieldOffset , CC_KEK_LEN);
		fieldOffset += CC_KEK_LEN;

		UpdateKeyLen = ptrSPSAcqMsgData->AddTLV(UpdateKeyDataBuffer, sizeof(UpdateKeyDataBuffer), UpdateKeyLen, TAG_eKIA_KEK2, 2 , inDataBuffer + fieldOffset , CC_KEK_LEN);
		fieldOffset += CC_KEK_LEN;
		
		UpdateKeyLen = ptrSPSAcqMsgData->AddTLV(UpdateKeyDataBuffer, sizeof(UpdateKeyDataBuffer), UpdateKeyLen, TAG_eKIAn_PPASN, 2 , inDataBuffer + fieldOffset , CC_PPASAN_LEN);
		fieldOffset += CC_PPASAN_LEN;

		UpdateKeyLen = ptrSPSAcqMsgData->AddTLV(UpdateKeyDataBuffer, sizeof(UpdateKeyDataBuffer), UpdateKeyLen, TAG_MAC_DATA, 2 , inDataBuffer + fieldOffset , 4);
		fieldOffset += 4;

		utility::util::printHexLog((unsigned char*)UpdateKeyDataBuffer,UpdateKeyLen);

   int retVal;
   unsigned char errCode;
   retVal = com_verifone_seccmd::Sec_UpdateKey( ptrSPSAcqMsgData->SPSHostID, KeyTypeAcquirerMaster, UpdateKeyDataBuffer, UpdateKeyLen, &errCode, ptrSPSAcqMsgData->SC_APITimeOut);
   if(retVal != 0 || errCode != 0)
   {
      DBGF_TRACE("Sec_UpdateKey Failed. RetVal:%x ErrCode:%d",retVal, errCode);
      ERROR_RETURN(SPS_SEC_UPDATE_MASTER_KEY_ERROR);
   }
   DBGF_TRACE("Sec_UpdateKey Success. RetVal:%x ErrCode:%d",retVal, errCode);

   return SUCCESS;
}

int SPSAcquirer::GetField60BusinessDate(const std::string FieldData, std::string& BusinessDate)
{
	char inDataBuffer[MAX_BUFF] = {0};
	DL_UINT16 fieldOffset = 13; //Offset to get the Business Date from Field 60
	
	BusinessDate.clear();
	memcpy(inDataBuffer, FieldData.c_str(),FieldData.length());

	Bcd_To_Hex(inDataBuffer+fieldOffset,2,BusinessDate);
	
	DBGF_TRACE("Business Day From Host in FIELD 60:%s",BusinessDate.c_str());	

	return SUCCESS;
}


int SPSAcquirer::UpdateTerminalTime(const std::string FieldData)
{
	char UMTDate[4+1] = {0};
	char UMTTime[3+1] = {0};
	char UMTOffsetAction;
	char UMTOffsetTime[2+1] = {0};
	long hostStan = 0;
	std::string BuisinessDay;
	char inDataBuffer[MAX_BUFF] = {0};
	DL_UINT16 fieldOffset = 0;
	int iUMTDate, result;
	std::string Value;
	
	memcpy(inDataBuffer, FieldData.c_str(),FieldData.length());
	utility::util::printHexLog((unsigned char*)inDataBuffer,FieldData.length());
	

	memcpy(UMTDate,inDataBuffer+fieldOffset, 4);
	fieldOffset += 4;
	utility::util::printHexLog((unsigned char*)UMTDate,4);

	memcpy(UMTTime, inDataBuffer+fieldOffset, 3);
	fieldOffset += 3;
	utility::util::printHexLog((unsigned char*)UMTTime,3);

	UMTOffsetAction = inDataBuffer[fieldOffset];
	fieldOffset ++;
	
	memcpy(UMTOffsetTime, inDataBuffer+fieldOffset, 2);
	fieldOffset += 2;
	utility::util::printHexLog((unsigned char*)UMTOffsetTime,2);

	SyncDateAndTime(UMTDate, UMTTime, UMTOffsetAction, UMTOffsetTime);

	// Updating the STAN from The Host
	Bcd_To_Hex(inDataBuffer+fieldOffset,3,Value);
	hostStan = atol(Value.c_str());
	fieldOffset += 3;
	DBGF_TRACE("STAN From Host:%d",hostStan);

	long  terminalStan = 0L;
	if((result = GetStan(terminalStan)) != SUCCESS)
	    ERROR_RETURN(result);

	// Required to update the STAN if the STAN from Switch > terminal STAN
	if(++hostStan > terminalStan)
	    if ((result = SetStan(hostStan)) != SUCCESS)
	        ERROR_RETURN(result);

	return SUCCESS;
}

int SPSAcquirer::UpdateSessionKeys(const std::string FieldData)
{
	int retVal=-1;
	unsigned char errCode = 0;
	DL_UINT16 fieldOffset = 0; 
	char UpdateKeyDataBuffer[1024] = {0};
	char inDataBuffer[1024] = {0};
	unsigned long UpdateKeyLen = 1024;
	char KVC_KEK1_FROM_HOST[3+1] = {0};
	char KVC_KEK1_FROM_SEC[3+1] = {0};
	int KVCKeK1Len = 0;
	unsigned char KekFlag = 0x01;


	memcpy(inDataBuffer, FieldData.c_str(),FieldData.length());

	utility::util::printHexLog((unsigned char*)inDataBuffer,FieldData.length());

	
   retVal = com_verifone_seccmd::Sec_GetKeyData(ptrSPSAcqMsgData->SPSHostID, KeyTypeKVCOfKEK1, (char*)UpdateKeyDataBuffer, &UpdateKeyLen, &errCode, ptrSPSAcqMsgData->SC_APITimeOut);

	if(retVal != 0 || errCode != 0)
	{
		DBGF_TRACE("Sec_GetKeyData Failed. RetVal:%x ErrCode:%d",retVal, errCode);
		return -1;
	}
	
	DBGF_TRACE("Sec_GetKeyData Success. RetVal:%x ErrCode:%d",retVal, errCode);

	KVCKeK1Len = ptrSPSAcqMsgData->FindTLV((const char*)UpdateKeyDataBuffer, UpdateKeyLen,TAG_KVC_KEK1, strlen(TAG_KVC_KEK1), KVC_KEK1_FROM_SEC, sizeof(KVC_KEK1_FROM_SEC));
	if( KVCKeK1Len <= 0 )
           DBGF_TRACE("Sec_GetKeyData Failed for TAG_KVC_KEK1");

	memcpy(KVC_KEK1_FROM_HOST,inDataBuffer,3);
	fieldOffset += KVC_KEK1_LEN;


	if(strncmp(KVC_KEK1_FROM_HOST,KVC_KEK1_FROM_SEC,KVCKeK1Len) != 0) 
	{
#if 0 										//Todo [Muni] This is to work with the Host Simulator. This code needs to be uncommented. 	
		ERROR_RETURN(SPS_SEC_KVC_KEK_ERROR); 
#endif	
	}
	retVal = com_verifone_seccmd::Sec_AS2805KeyMgmnt(ptrSPSAcqMsgData->SPSHostID, 2, UpdateKeyDataBuffer, &UpdateKeyLen, 0L, &errCode, 20000 );
	if(retVal != 0 || errCode != 0)
	{
		DBGF_TRACE("Sec_AS2805KeyMgmnt Failed. RetVal:%x ErrCode:%d",retVal, errCode);
		ERROR_RETURN(SPS_SEC_UPDATE_SESSION_KEY_ERROR);
	}


	memset(UpdateKeyDataBuffer,0,sizeof(UpdateKeyDataBuffer));
	UpdateKeyLen = 0;

	UpdateKeyLen = ptrSPSAcqMsgData->AddTLV(UpdateKeyDataBuffer, sizeof(UpdateKeyDataBuffer), UpdateKeyLen, TAG_KEK_VARIANT_FLAG, 2 , (char*)&KekFlag, 1);

	UpdateKeyLen = ptrSPSAcqMsgData->AddTLV(UpdateKeyDataBuffer, sizeof(UpdateKeyDataBuffer), UpdateKeyLen, TAG_eKEKn_KMACr, 2 , inDataBuffer + fieldOffset , HEX_DOUBLE_LENGTH_SIZE);
	fieldOffset += HEX_DOUBLE_LENGTH_SIZE;

	UpdateKeyLen = ptrSPSAcqMsgData->AddTLV(UpdateKeyDataBuffer, sizeof(UpdateKeyDataBuffer), UpdateKeyLen, TAG_eKEKnV22_KDr, 2 , inDataBuffer + fieldOffset , HEX_DOUBLE_LENGTH_SIZE);
	fieldOffset += HEX_DOUBLE_LENGTH_SIZE;

	UpdateKeyLen = ptrSPSAcqMsgData->AddTLV(UpdateKeyDataBuffer, sizeof(UpdateKeyDataBuffer), UpdateKeyLen, TAG_eKEKnV48_KMACs, 2 , inDataBuffer + fieldOffset , HEX_DOUBLE_LENGTH_SIZE);
	fieldOffset += HEX_DOUBLE_LENGTH_SIZE;

	UpdateKeyLen = ptrSPSAcqMsgData->AddTLV(UpdateKeyDataBuffer, sizeof(UpdateKeyDataBuffer), UpdateKeyLen, TAG_eKEKnV44_KDs, 2 , inDataBuffer + fieldOffset , HEX_DOUBLE_LENGTH_SIZE);
	fieldOffset += HEX_DOUBLE_LENGTH_SIZE;

	UpdateKeyLen = ptrSPSAcqMsgData->AddTLV(UpdateKeyDataBuffer, sizeof(UpdateKeyDataBuffer), UpdateKeyLen, TAG_eKEKnVxx_KPP, 2 , inDataBuffer + fieldOffset , HEX_DOUBLE_LENGTH_SIZE);
	fieldOffset += HEX_DOUBLE_LENGTH_SIZE;

	utility::util::printHexLog((unsigned char*)UpdateKeyDataBuffer,UpdateKeyLen);
	
	retVal = com_verifone_seccmd::Sec_UpdateKey( ptrSPSAcqMsgData->SPSHostID, KeyTypeAcquirerSession, UpdateKeyDataBuffer, UpdateKeyLen, &errCode, ptrSPSAcqMsgData->SC_APITimeOut);
	if(retVal != 0 || errCode != 0)
	{
		DBGF_TRACE("Sec_UpdateKey Failed. RetVal:%x ErrCode:%d",retVal, errCode);
		ERROR_RETURN(SPS_SEC_UPDATE_SESSION_KEY_ERROR);
	}
	DBGF_TRACE("Sec_UpdateKey Success. RetVal:%x ErrCode:%d",retVal, errCode);

	return SUCCESS;
}

int SPSAcquirer::Bcd_To_Hex(char *Buffer, size_t BufferLength, std::string &OutValue)
{
	std::stringstream strm;
	for(int index = 0; index < BufferLength; index++)
	{
		strm<<std::hex<<(Buffer[index]>>4);
		strm<<std::hex<<(Buffer[index]& 0x0F);

	}
	OutValue.append(strm.str().c_str(),strm.str().length());
	DBGF_TRACE("Val %d ", atoi(OutValue.c_str()));
	return SUCCESS;
}


int SPSAcquirer::SyncDateAndTime(char *UMTDate, char *UMTTime, char UMTOffsetAction, char *UMTOffsetTime)
{
	int iUMTOffsetAction, iUMTOffsetTime, iOffsetHours, iOffsetMins;
	std::string Value;

	struct tm dateAndTime, UMTDateAndTime;

	Bcd_To_Hex(UMTOffsetTime,strlen(UMTOffsetTime),Value);
	iUMTOffsetTime = atoi(Value.c_str());

	iUMTOffsetAction = (int)UMTOffsetAction;

	DBGF_TRACE("UMTOffsetAction: %d", iUMTOffsetAction);

	DBGF_TRACE("UMTOffsetTime: %d", iUMTOffsetTime);
	
	m_configParams.umtOffsetInMinutes = iUMTOffsetTime;
	
	m_configParams.umtOffsetAction = iUMTOffsetAction;

	memset((char*)&dateAndTime,0,sizeof(dateAndTime));


	//copying the year
	Value.clear();
	Bcd_To_Hex(UMTDate,2,Value);
	dateAndTime.tm_year = atoi(Value.c_str());

	//copying the Month
	Value.clear();
	Bcd_To_Hex(UMTDate + 2, 1, Value);
	dateAndTime.tm_mon = atoi(Value.c_str());

	//copying the Day
	Value.clear();
	Bcd_To_Hex(UMTDate + 3, 1, Value);
	dateAndTime.tm_mday = atoi(Value.c_str());

	//copying the hour
	Value.clear();
	Bcd_To_Hex(UMTTime, 1, Value);
	dateAndTime.tm_hour = atoi(Value.c_str());

	//copying the Minutes
	Value.clear();
	Bcd_To_Hex(UMTTime + 1, 1, Value);
	dateAndTime.tm_min = atoi(Value.c_str());

	//copying the Seconds
	Value.clear();
	Bcd_To_Hex(UMTTime + 2, 1, Value);
	dateAndTime.tm_sec = atoi(Value.c_str());

	DBGF_TRACE("Year: %d Mon: %d day: %d Hour: %d Min: %d Seconds: %d", dateAndTime.tm_year,dateAndTime.tm_mon, dateAndTime.tm_mday, dateAndTime.tm_hour, dateAndTime.tm_min, dateAndTime.tm_sec);

	iOffsetHours = iUMTOffsetTime / 60;
	
	iOffsetMins = iUMTOffsetTime % 60;

	if ( iUMTOffsetAction == ACTION_ADD_OFFSET_TIME) {
		dateAndTime.tm_min += iOffsetMins;
		dateAndTime.tm_hour += iOffsetHours;
	}
	else {
		dateAndTime.tm_min -= iOffsetMins;
		dateAndTime.tm_hour -= iOffsetHours;
	}

	if(dateAndTime.tm_min > 59){
		dateAndTime.tm_hour++;
		dateAndTime.tm_min -= 60;
	}
	if ( dateAndTime.tm_min < 0) {
		dateAndTime.tm_hour--;
		dateAndTime.tm_min += 60;

	}

	if(dateAndTime.tm_hour > 23)
	{
		dateAndTime.tm_hour -= 24;
		int inLastDay = ptrSPSAcqMsgData->DaysInAMonth(dateAndTime.tm_mon, dateAndTime.tm_year);
	
		if((dateAndTime.tm_mday+1) <= inLastDay)
			dateAndTime.tm_mday++;
		else
		{
			dateAndTime.tm_mday=1;
			if((dateAndTime.tm_mon+1) <= 12)
				dateAndTime.tm_mon++;
			else
			{
				dateAndTime.tm_mon = 1;
				dateAndTime.tm_year++;
			}
		}
	}
	
	if(dateAndTime.tm_hour < 0)
	{
		dateAndTime.tm_hour += 24;
		int inLastDay = ptrSPSAcqMsgData->DaysInAMonth(dateAndTime.tm_mon, dateAndTime.tm_year);
	
		if((dateAndTime.tm_mday - 1) >= 1)
			dateAndTime.tm_mday--;
		else
		{
			dateAndTime.tm_mday = ptrSPSAcqMsgData->DaysInAMonth(dateAndTime.tm_mon-1, dateAndTime.tm_year);
			if((dateAndTime.tm_mon-1) <= 0){
				dateAndTime.tm_mon = 12;
				dateAndTime.tm_year--;
			}
		}
	}


	DBGF_TRACE("Year: %d Mon: %d day: %d Hour: %d Min: %d Seconds: %d", dateAndTime.tm_year,dateAndTime.tm_mon, dateAndTime.tm_mday, dateAndTime.tm_hour, dateAndTime.tm_min, dateAndTime.tm_sec);

	//Figure out the API to update terminal time
	UpdateSystemDate(dateAndTime);


	return SUCCESS;
	
}
int SPSAcquirer::UpdateSystemDate(struct tm DateTime)
{
#if 0
	time_t rawtime;
	std::ostringstream DateTimeStream;
	std::string StrDateTime;

	DateTimeStream << std::setw(4) << std::setfill('0') << std::right << DateTime.tm_year;
	DateTimeStream << std::setw(2) << std::setfill('0') << std::right << DateTime.tm_mon;
	DateTimeStream << std::setw(2) << std::setfill('0') << std::right << DateTime.tm_mday;
	DateTimeStream << std::setw(2) << std::setfill('0') << std::right << DateTime.tm_hour;
	DateTimeStream << std::setw(2) << std::setfill('0') << std::right << DateTime.tm_min;
	DateTimeStream << std::setw(2) << std::setfill('0') << std::right << DateTime.tm_sec;
	
	StrDateTime.clear();
	StrDateTime = DateTimeStream.str();

	/* get current timeinfo and modify it */
	time ( &rawtime );

	memset((void*)&DateTime,0,sizeof(DateTime));

	localtime_r(&rawtime,&DateTime);

	char Y1,Y2,Y3,Y4,M1,M2,D1,D2,h1,h2,m1,m2,s1,s2;

	Y1 = StrDateTime[0];  Y2 = StrDateTime[1]; Y3 = StrDateTime[2]; Y4 = StrDateTime[3];
	M1 = StrDateTime[4];  M2 = StrDateTime[5];
	D1 = StrDateTime[6];  D2 = StrDateTime[7];
	h1 = StrDateTime[8];  h2 = StrDateTime[9];
	m1 = StrDateTime[10]; m2 = StrDateTime[11];
	s1 = StrDateTime[12]; s2 = StrDateTime[13];
	
	Y1-='0';Y2-='0';Y3-='0';Y4-='0';M1-='0';M2-='0';D1-='0';D2-='0';
	h1-='0';h2-='0';m1-='0';m2-='0';s1-='0';s2-='0';

	DateTime.tm_year = (Y1*1000+Y2*100+Y3*10+Y4)-1900;
	DateTime.tm_mon  = (M1*10+M2)-1;
	DateTime.tm_mday = (D1*10+D2);
	DateTime.tm_hour = (h1*10+h2);
	DateTime.tm_min  = (m1*10+m2);
	DateTime.tm_sec  = (s1*10+s2);
	
	time_t newtime = mktime(&DateTime);
	
	struct timeval tv;
	tv.tv_sec=newtime;
	tv.tv_usec=0;
	
	settimeofday(&tv,0);
#endif
   return SUCCESS;
}


int SPSAcquirer::GenerateMAC(DL_UINT8* PackedMsg, DL_UINT16 MsgSize)
{
    DBGF_TRACE("GenerateMAC entry");

    int result = 0;
	uint8_t buffer[20];
	unsigned char errCode = 0;

	com_verifone_seccmd::genMAC MAC;
	com_verifone_seccmd::MACData Data;
	Data.pData = PackedMsg;
	Data.uiLen = MsgSize - MESSAGE_BLOCK_SIZE;  // Subtract MAC length
	MAC.pMAC = buffer;
	MAC.ucMACLen = 4;

	result = com_verifone_seccmd::Sec_GenerateMAC(ptrSPSAcqMsgData->SPSHostID, 0, MACModeAS2804_6_4, &Data, &MAC, &errCode, ptrSPSAcqMsgData->SC_APITimeOut);
	if(result != 0 || errCode != 0)
	{
		DBGF_TRACE("Sec_GenerateMAC Failed result:%d ErrCode:%d",result, errCode);
		ERROR_RETURN (SPS_SEC_GENERATE_MAC_ERROR);
	}

	std::memcpy(&PackedMsg[MsgSize - 8], MAC.pMAC, MAC.ucMACLen);

	DBGF_TRACE("GenerateMAC done");
	return SUCCESS;
}

int SPSAcquirer::VerifyMAC(DL_UINT8* PackedMsg, DL_UINT16 MsgSize)
{
    DBGF_TRACE("VerifyMAC entry");

    int result = 0;
	unsigned char errCode = 0;

	com_verifone_seccmd::genMAC MAC;
	com_verifone_seccmd::MACData Data;
	Data.pData = PackedMsg;
	Data.uiLen = MsgSize - MESSAGE_BLOCK_SIZE; // Subtract MAC length
	MAC.pMAC = &PackedMsg[MsgSize - MESSAGE_BLOCK_SIZE];
	MAC.ucMACLen = 4;

	result = com_verifone_seccmd::Sec_VerifyMAC( ptrSPSAcqMsgData->SPSHostID, 0, MACModeAS2804_6_4, &Data, MAC, &errCode, ptrSPSAcqMsgData->SC_APITimeOut);
	if(result != 0 || errCode != 0)
	{
		DBGF_TRACE("Sec_VerifyMAC Failed result:%d ErrCode:%d",result, errCode);
		ERROR_RETURN (SPS_SEC_VERIFY_MAC_ERROR);
	}

	DBGF_TRACE("VerifyMAC done");
	return SUCCESS;
}

int SPSAcquirer::EncryptData(uint8_t* PackedMsg, uint16_t& MsgSize)
{
    int padLen, result = 0;
	unsigned char errCode = 0;
    std::string Stan, Tid;
	uint8_t OutData[SPS_MSG_SIZE] = {0};

	// Magic Numbers - Copy Stan and Tid from message header
    utility::bcd::bcd_to_string(&PackedMsg[6], 3, Stan, 0, false);
    Tid.append((char*)&PackedMsg[9], MESSAGE_BLOCK_SIZE);

    //Magic Numbers - Padding Buffer to make it multiple of 8 bytes
    padLen = 7 - (MsgSize - MSG_HEADER_LENGTH) % MESSAGE_BLOCK_SIZE;
    PackedMsg[MsgSize++] = padLen;
    std::memset(&PackedMsg[MsgSize], PADByte, padLen);
    MsgSize += padLen;

    com_verifone_seccmd::EncDecData Data;
    Data.pInData = &PackedMsg[MSG_HEADER_LENGTH];
    Data.uiInLen = MsgSize - MSG_HEADER_LENGTH;
    Data.pOutData = OutData;
	Data.uiOutLen = SPS_MSG_SIZE;
	Data.stan = (uint8_t*)Stan.c_str();
	Data.tid = (uint8_t*)Tid.c_str();

	result = com_verifone_seccmd::Sec_EncryptData(ptrSPSAcqMsgData->SPSHostID, EncryptionModeCBC, &Data, &errCode, ptrSPSAcqMsgData->SC_APITimeOut);
	if(result != 0 || errCode != 0)
	{
		DBGF_TRACE("Sec_EncryptData Failed result:%d ErrCode:%d",result, errCode);
		ERROR_RETURN (SPS_SEC_ENCRYPTION_ERROR);
	}

	std::memcpy(&PackedMsg[MSG_HEADER_LENGTH], Data.pOutData, Data.uiOutLen);

	return SUCCESS;
}

int SPSAcquirer::DecryptData(uint8_t* PackedMsg, uint16_t& MsgSize)
{
    int result = 0;
	unsigned char errCode = 0;
    std::string Stan, Tid;
	uint8_t OutData[SPS_MSG_SIZE] = {0};

	// Magic Numbers - Copy Stan and Tid from message header
    utility::bcd::bcd_to_string(&PackedMsg[6], 3, Stan, 0, false);
    Tid.append((char*)&PackedMsg[9], MESSAGE_BLOCK_SIZE);

	com_verifone_seccmd::EncDecData Data;
	Data.pInData = &PackedMsg[MSG_HEADER_LENGTH];
	Data.uiInLen = MsgSize - MSG_HEADER_LENGTH;
	Data.pOutData = OutData;
	Data.uiOutLen = SPS_MSG_SIZE;
	Data.stan = (uint8_t*)Stan.c_str();
	Data.tid = (uint8_t*)Tid.c_str();

	result = com_verifone_seccmd::Sec_DecryptData( ptrSPSAcqMsgData->SPSHostID, EncryptionModeCBC, &Data, &errCode, ptrSPSAcqMsgData->SC_APITimeOut);
	if(result != 0 || errCode != 0)
	{
		DBGF_TRACE("Sec_DecryptData Failed result:%d ErrCode:%d",result, errCode);
		ERROR_RETURN (SPS_SEC_DECRYPTION_ERROR);
	}

	std::memcpy(&PackedMsg[MSG_HEADER_LENGTH], Data.pOutData, Data.uiOutLen);

	// Remove padding: Reduce message size by number of pad bytes present + one byte of padlen
	while(PackedMsg[--MsgSize] == PADByte);

	return SUCCESS;
}

int SPSAcquirer::GetPPID(std::string& SpsPPID)
{
	unsigned char KeyDataBuffer[MAX_BUFF] = {0};
	u_long KeyDataBufferLen = MAX_BUFF;
	char PPID[CC_PPID_LEN+1] = {0};
	size_t PPIDLen = 0;
	
	int retVal = -1;

    unsigned char errCode = 0;
	retVal = com_verifone_seccmd::Sec_SelectHostConf( AcquirerMessageData::SPSHostID, &errCode, AcquirerMessageData::SC_APITimeOut);
	if(retVal != 0)
	  ERROR_RETURN(errCode);

	DBGF_TRACE("Sec_SelectHostConf. Success. RetVal:%d ErrCode:%d",retVal, errCode);

	retVal = com_verifone_seccmd::Sec_GetKeyData(AcquirerMessageData::SPSHostID, AcquirerMessageData::KeyTypeTCURSAPublic, (char*)KeyDataBuffer, &KeyDataBufferLen, &errCode, AcquirerMessageData::SC_APITimeOut);
	if(retVal != 0 || errCode != 0)
	{
		DBGF_TRACE("Sec_GetKeyData FAILURE!. RetVal:%x ErrCode:%d",retVal, errCode);
		ERROR_RETURN(errCode);
	}

	if((PPIDLen = AcquirerMessageData::FindTLV((const char*)KeyDataBuffer, KeyDataBufferLen,TAG_PPID, strlen(TAG_PPID), PPID, sizeof(PPID))) <= 0)
		ERROR_RETURN(SPS_SEC_GET_KEY_DATA_PPID_ERROR);

	utility::bcd::bcd_to_string((unsigned char*)PPID,PPIDLen,SpsPPID);

	return SUCCESS;

}

std::string  SPSAcquirer::getPath(std::string key,std::string connectionMedia,int profileNumber)
{
	std::string path,media,node = key;
	while(int pos = node.find(".") != std::string::npos) node = node.substr(pos+1); // Get the Node Name

	if(connectionMedia  == "")
		connectionMedia = m_configParams.media;
		

	if(key.find("COMMS.CON.")!=std::string::npos)
		path = ConnectionProfilePath+connectionMedia+"/"+to_string(profileNumber)+"/"+node;
	if(key.find("COMMS.NET.")!=std::string::npos)
		path = NetworkProfilePath+connectionMedia+"/"+node;

	return path;
}

void SPSAcquirer::InitalizeSPSResponseCodeTable()
{
    ResponseCode SPSResponseCodeTable;
    ResponseCode SPSSettleResponseCodeTable;

    SPSSettleResponseCodeTable.SetResponseCode("302", "25", tr(UI_STR_SWITCH_TOTALS_NOT_AVAILABLE), tr(UI_STR_SWITCH_TOTALS_NOT_AVAILABLE));
    SPSSettleRespCodeTable["302"] = SPSSettleResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("000", "00", tr(UI_STR_APPROVED_RESP), tr(UI_STR_APPROVED_RESP));
    SPSRespCodeTable["000"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("001", "08", tr(UI_STR_HONOUR_WITH_ID), tr(UI_STR_HONOUR_WITH_ID));
    SPSRespCodeTable["001"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("002", "10", tr(UI_STR_APPROVED_PARTIAL), tr(UI_STR_APPROVED_PARTIAL));
    SPSRespCodeTable["002"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("003", "11", tr(UI_STR_APPROVED_VIP), tr(UI_STR_APPROVED_VIP));
    SPSRespCodeTable["003"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("004", "16", tr(UI_STR_APPROVED_UPDATE_TRACK3), tr(UI_STR_APPROVED_UPDATE_TRACK3));
    SPSRespCodeTable["004"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("008", "  ", tr(UI_STR_DO_NOT_HONOUR), tr(UI_STR_DO_NOT_HONOUR));
    SPSRespCodeTable["008"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("017", "  ", tr(UI_STR_DO_NOT_HONOUR), tr(UI_STR_DO_NOT_HONOUR));
    SPSRespCodeTable["017"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("018", "  ", tr(UI_STR_DO_NOT_HONOUR), tr(UI_STR_DO_NOT_HONOUR));
    SPSRespCodeTable["018"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("020", "  ", tr(UI_STR_DO_NOT_HONOUR), tr(UI_STR_DO_NOT_HONOUR));
    SPSRespCodeTable["020"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("032", "  ", tr(UI_STR_DO_NOT_HONOUR), tr(UI_STR_DO_NOT_HONOUR));
    SPSRespCodeTable["032"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("042", "  ", tr(UI_STR_NO_ACCOUNT_OF_REQ_TYPE), tr(UI_STR_NO_ACCOUNT_OF_REQ_TYPE));
    SPSRespCodeTable["042"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("044", "  ", tr(UI_STR_NO_ACCOUNT_OF_REQ_TYPE), tr(UI_STR_NO_ACCOUNT_OF_REQ_TYPE));
    SPSRespCodeTable["044"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("045", "  ", tr(UI_STR_DO_NOT_HONOUR), tr(UI_STR_DO_NOT_HONOUR));
    SPSRespCodeTable["045"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("046", "  ", tr(UI_STR_DO_NOT_HONOUR), tr(UI_STR_DO_NOT_HONOUR));
    SPSRespCodeTable["046"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("047", "  ", tr(UI_STR_DO_NOT_HONOUR), tr(UI_STR_DO_NOT_HONOUR));
    SPSRespCodeTable["047"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("048", "  ", tr(UI_STR_DO_NOT_HONOUR), tr(UI_STR_DO_NOT_HONOUR));
    SPSRespCodeTable["048"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("049", "  ", tr(UI_STR_DO_NOT_HONOUR), tr(UI_STR_DO_NOT_HONOUR));
    SPSRespCodeTable["049"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("050", "  ", tr(UI_STR_DO_NOT_HONOUR), tr(UI_STR_DO_NOT_HONOUR));
    SPSRespCodeTable["050"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("052", "  ", tr(UI_STR_NO_ACCOUNT_OF_REQ_TYPE), tr(UI_STR_NO_ACCOUNT_OF_REQ_TYPE));
    SPSRespCodeTable["052"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("053", "", tr(UI_STR_NO_ACCOUNT_OF_REQ_TYPE), tr(UI_STR_NO_ACCOUNT_OF_REQ_TYPE));
    SPSRespCodeTable["053"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("064", "  ", tr(UI_STR_INVALID_AMOUNT_RESP), tr(UI_STR_INVALID_AMOUNT_RESP));
    SPSRespCodeTable["064"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("067", "  ", tr(UI_STR_DO_NOT_HONOUR_PICKUP), tr(UI_STR_DO_NOT_HONOUR_PICKUP));
    SPSRespCodeTable["067"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("069", "  ", tr(UI_STR_DO_NOT_HONOUR), tr(UI_STR_DO_NOT_HONOUR));
    SPSRespCodeTable["069"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("070", "  ", tr(UI_STR_DO_NOT_HONOUR), tr(UI_STR_DO_NOT_HONOUR));
    SPSRespCodeTable["070"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("071", "  ", tr(UI_STR_DO_NOT_HONOUR), tr(UI_STR_DO_NOT_HONOUR));
    SPSRespCodeTable["071"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("072", "  ", tr(UI_STR_DO_NOT_HONOUR), tr(UI_STR_DO_NOT_HONOUR));
    SPSRespCodeTable["072"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("073", "  ", tr(UI_STR_DO_NOT_HONOUR), tr(UI_STR_DO_NOT_HONOUR));
    SPSRespCodeTable["073"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("074", "  ", tr(UI_STR_DO_NOT_HONOUR), tr(UI_STR_DO_NOT_HONOUR));
    SPSRespCodeTable["074"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("076", "  ", tr(UI_STR_DO_NOT_HONOUR), tr(UI_STR_DO_NOT_HONOUR));
    SPSRespCodeTable["076"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("077", "  ", tr(UI_STR_CONTACT_ACQUIRER), tr(UI_STR_CONTACT_ACQUIRER));
    SPSRespCodeTable["077"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("078", "  ", tr(UI_STR_CONTACT_ACQUIRER), tr(UI_STR_CONTACT_ACQUIRER));
    SPSRespCodeTable["078"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("079", "  ", tr(UI_STR_DO_NOT_HONOUR), tr(UI_STR_DO_NOT_HONOUR));
    SPSRespCodeTable["079"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("080", "  ", tr(UI_STR_FILE_ACTION_SUCCESSFUL), tr(UI_STR_FILE_ACTION_SUCCESSFUL));
    SPSRespCodeTable["080"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("085", "  ", tr(UI_STR_DO_NOT_HONOUR), tr(UI_STR_DO_NOT_HONOUR));
    SPSRespCodeTable["085"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("086", "  ", tr(UI_STR_DO_NOT_HONOUR), tr(UI_STR_DO_NOT_HONOUR));
    SPSRespCodeTable["086"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("087", "  ", tr(UI_STR_DO_NOT_HONOUR), tr(UI_STR_DO_NOT_HONOUR));
    SPSRespCodeTable["087"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("088", "  ", tr(UI_STR_DO_NOT_HONOUR), tr(UI_STR_DO_NOT_HONOUR));
    SPSRespCodeTable["088"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("089", "  ", tr(UI_STR_DO_NOT_HONOUR), tr(UI_STR_DO_NOT_HONOUR));
    SPSRespCodeTable["089"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("092", "  ", tr(UI_STR_ROUTING_ERROR), tr(UI_STR_ROUTING_ERROR));
    SPSRespCodeTable["092"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("094", "  ", tr(UI_STR_DUPLICATE_TRANSMISSION), tr(UI_STR_DUPLICATE_TRANSMISSION));
    SPSRespCodeTable["094"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("096", "  ", tr(UI_STR_SYSTEM_MALFUNCTION), tr(UI_STR_SYSTEM_MALFUNCTION));
    SPSRespCodeTable["096"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("097", "  ", tr(UI_STR_DO_NOT_HONOUR), tr(UI_STR_DO_NOT_HONOUR));
    SPSRespCodeTable["097"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("098", "  ", tr(UI_STR_EXCEEDS_WITHDRAWAL_AMOUNT_LIMIT), tr(UI_STR_EXCEEDS_WITHDRAWAL_AMOUNT_LIMIT));
    SPSRespCodeTable["098"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("100", "05", tr(UI_STR_DO_NOT_HONOUR),  tr(UI_STR_DO_NOT_HONOUR));
    SPSRespCodeTable["100"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("101", "54", tr(UI_STR_EXPIRED_CARD), tr(UI_STR_EXPIRED_CARD));
    SPSRespCodeTable["101"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("102", "59", tr(UI_STR_SUSPECTED_FRAUD), tr(UI_STR_SUSPECTED_FRAUD));
    SPSRespCodeTable["102"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("103", "60", tr(UI_STR_CONTACT_ACQUIRER), tr(UI_STR_CONTACT_ACQUIRER));
    SPSRespCodeTable["103"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("104", "62", tr(UI_STR_RESTRICTED_CARD), tr(UI_STR_RESTRICTED_CARD));
    SPSRespCodeTable["104"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("105", "66", tr(UI_STR_CALL_ACQUIRER_SECURITY), tr(UI_STR_CALL_ACQUIRER_SECURITY));
    SPSRespCodeTable["105"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("106", "75", tr(UI_STR_PIN_TRIES_EXCEEDED), tr(UI_STR_PIN_TRIES_EXCEEDED));
    SPSRespCodeTable["106"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("107", "01", tr(UI_STR_REFER_TO_CARD_ISSUER), tr(UI_STR_REFER_TO_CARD_ISSUER));
    SPSRespCodeTable["107"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("108", "02", tr(UI_STR_REFER_TO_CARD_ISSUER_SPL), tr(UI_STR_REFER_TO_CARD_ISSUER_SPL));
    SPSRespCodeTable["108"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("109", "03", tr(UI_STR_INVALID_MERCHANT), tr(UI_STR_INVALID_MERCHANT));
    SPSRespCodeTable["109"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("110", "13", tr(UI_STR_INVALID_AMOUNT_RESP), tr(UI_STR_INVALID_AMOUNT_RESP));
    SPSRespCodeTable["110"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("111", "14", tr(UI_STR_INVALID_CARD_NUMBER), tr(UI_STR_INVALID_CARD_NUMBER));
    SPSRespCodeTable["111"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("113", "23", tr(UI_STR_UNACCEPTABLE_FEE), tr(UI_STR_UNACCEPTABLE_FEE));
    SPSRespCodeTable["113"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("114", "39", tr(UI_STR_NO_ACCOUNT_OF_REQ_TYPE), tr(UI_STR_NO_ACCOUNT_OF_REQ_TYPE));
    SPSRespCodeTable["114"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("115", "40", tr(UI_STR_FUNCTION_NOT_SUPPORTED), tr(UI_STR_FUNCTION_NOT_SUPPORTED));
    SPSRespCodeTable["115"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("116", "51", tr(UI_STR_NOT_SUFFICIENT_FUNDS),  tr(UI_STR_NOT_SUFFICIENT_FUNDS));
    SPSRespCodeTable["116"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("117", "55", tr(UI_STR_PIN_INCORRECT), tr(UI_STR_PIN_INCORRECT));
    SPSRespCodeTable["117"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("118", "56", tr(UI_STR_NO_CARD_RECORD), tr(UI_STR_NO_CARD_RECORD));
    SPSRespCodeTable["118"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("119", "57", tr(UI_STR_TRAN_NOT_PERMITTED_CARDHOLDER), tr(UI_STR_TRAN_NOT_PERMITTED_CARDHOLDER));
    SPSRespCodeTable["119"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("120", "58", tr(UI_STR_TRAN_NOT_PERMITTED_TERMINAL), tr(UI_STR_TRAN_NOT_PERMITTED_TERMINAL));
    SPSRespCodeTable["120"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("121", "61", tr(UI_STR_EXCEEDS_WITHDRAWAL_AMOUNT_LIMIT), tr(UI_STR_EXCEEDS_WITHDRAWAL_AMOUNT_LIMIT));
    SPSRespCodeTable["121"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("122", "63", tr(UI_STR_SECURITY_VIOLATION), tr(UI_STR_SECURITY_VIOLATION));
    SPSRespCodeTable["122"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("123", "65", tr(UI_STR_EXCEEDS_WITHDRAWAL_FREQUENCY_LIMIT), tr(UI_STR_EXCEEDS_WITHDRAWAL_FREQUENCY_LIMIT));
    SPSRespCodeTable["123"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("124", "93", tr(UI_STR_VIOLATION_OF_LAW), tr(UI_STR_VIOLATION_OF_LAW));
    SPSRespCodeTable["124"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("200", "04", tr(UI_STR_DO_NOT_HONOUR_PICKUP), tr(UI_STR_DO_NOT_HONOUR_PICKUP));
    SPSRespCodeTable["200"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("201", "33", tr(UI_STR_EXPIRED_CARD_PICKUP), tr(UI_STR_EXPIRED_CARD_PICKUP));
    SPSRespCodeTable["201"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("202", "34", tr(UI_STR_SUSPECTED_FRAUD_PICKUP), tr(UI_STR_SUSPECTED_FRAUD_PICKUP));
    SPSRespCodeTable["202"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("203", "35", tr(UI_STR_CONTACT_ACQUIRER_PICKUP), tr(UI_STR_CONTACT_ACQUIRER_PICKUP));
    SPSRespCodeTable["203"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("204", "36", tr(UI_STR_RESTRICTED_CARD_PICK_UP), tr(UI_STR_RESTRICTED_CARD_PICK_UP));
    SPSRespCodeTable["204"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("205", "37", tr(UI_STR_CALL_ACQUIRER_SECURITY_PICKUP), tr(UI_STR_CALL_ACQUIRER_SECURITY_PICKUP));
    SPSRespCodeTable["205"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("206", "38", tr(UI_STR_PIN_TRIES_EXCEEDED_PICKUP),  tr(UI_STR_PIN_TRIES_EXCEEDED_PICKUP));
    SPSRespCodeTable["206"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("207", "07", tr(UI_STR_SPECIAL_CONDITIONS_PICKUP), tr(UI_STR_SPECIAL_CONDITIONS_PICKUP));
    SPSRespCodeTable["207"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("208", "41", tr(UI_STR_LOST_CARD_PICKUP), tr(UI_STR_LOST_CARD_PICKUP));
    SPSRespCodeTable["208"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("209", "43", tr(UI_STR_STOLEN_CARD_PICKUP), tr(UI_STR_STOLEN_CARD_PICKUP));
    SPSRespCodeTable["209"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("300", "  ", tr(UI_STR_FILE_ACTION_SUCCESSFUL), tr(UI_STR_FILE_ACTION_SUCCESSFUL));
    SPSRespCodeTable["300"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("301", "24", tr(UI_STR_FILE_ACTION_NOT_SUPPORTED), tr(UI_STR_FILE_ACTION_NOT_SUPPORTED));
    SPSRespCodeTable["301"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("302", "25", tr(UI_STR_FILE_RECORD_NOT_FOUND), tr(UI_STR_FILE_RECORD_NOT_FOUND));
    SPSRespCodeTable["302"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("304", "27", tr(UI_STR_FILE_FIELD_EDIT_ERROR), tr(UI_STR_FILE_FIELD_EDIT_ERROR));
    SPSRespCodeTable["304"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("305", "28", tr(UI_STR_FILE_LOCKED_OUT), tr(UI_STR_FILE_LOCKED_OUT));
    SPSRespCodeTable["305"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("306", "29", tr(UI_STR_FILE_ACTION_NOT_SUCCESSFUL), tr(UI_STR_FILE_ACTION_NOT_SUCCESSFUL));
    SPSRespCodeTable["306"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("307", "81", tr(UI_STR_FORMAT_ERROR), tr(UI_STR_FORMAT_ERROR));
    SPSRespCodeTable["307"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("308", "26", tr(UI_STR_FILE_DUPLICATE_RECORD_REJECTED), tr(UI_STR_FILE_DUPLICATE_RECORD_REJECTED));
    SPSRespCodeTable["308"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("309", "82", tr(UI_STR_UNKNOWN_FILE), tr(UI_STR_UNKNOWN_FILE));
    SPSRespCodeTable["309"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("500", "  ", tr(UI_STR_RECONCILED), tr(UI_STR_SWITCH_TOTALS_BALANCED));
    SPSRespCodeTable["500"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("504", "  ", tr(UI_STR_NOT_RECONCILED), tr(UI_STR_SWITCH_TOTALS_NOT_BALANCED));
    SPSRespCodeTable["504"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("505", "  ", tr(UI_STR_ALREADY_SETTLED),  tr(UI_STR_SWITCH_TOTALS_NOT_BALANCED));
    SPSRespCodeTable["505"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("506", "  ", tr(UI_STR_SETTLEMENT_NOT_ALLOWED), tr(UI_STR_SETTLEMENT_NOT_ALLOWED));
    SPSRespCodeTable["506"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("902", "12", tr(UI_STR_INVALID_TRANSACTION), tr(UI_STR_INVALID_TRANSACTION));
    SPSRespCodeTable["902"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("903", "19", tr(UI_STR_REENTER_TRANSACTION), tr(UI_STR_REENTER_TRANSACTION));
    SPSRespCodeTable["903"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("904", "30", tr(UI_STR_FORMAT_ERROR), tr(UI_STR_FORMAT_ERROR));
    SPSRespCodeTable["904"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("905", "31", tr(UI_STR_ACQUIRER_NOT_SUPPORTED), tr(UI_STR_ACQUIRER_NOT_SUPPORTED));
    SPSRespCodeTable["905"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("906", "90", tr(UI_STR_CUTOVER_IN_PROGRESS), tr(UI_STR_CUTOVER_IN_PROGRESS));
    SPSRespCodeTable["906"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("907", "91", tr(UI_STR_ISSUER_OR_SWITCH_INOPERATIVE), tr(UI_STR_ISSUER_OR_SWITCH_INOPERATIVE));
    SPSRespCodeTable["907"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("908", "15", tr(UI_STR_ROUTING_ERROR), tr(UI_STR_ROUTING_ERROR));
    SPSRespCodeTable["908"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("909", "22", tr(UI_STR_SYSTEM_MALFUNCTION), tr(UI_STR_SYSTEM_MALFUNCTION));
    SPSRespCodeTable["909"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("911", "68", tr(UI_STR_CARD_ISSUER_TIMEDOUT), tr(UI_STR_CARD_ISSUER_TIMEDOUT));
    SPSRespCodeTable["911"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("913", "06", tr(UI_STR_DUPLICATE_TRANSMISSION), tr(UI_STR_DUPLICATE_TRANSMISSION));
    SPSRespCodeTable["913"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("915", "95", tr(UI_STR_CUTOVER_OR_CHECKPOINT_ERROR), tr(UI_STR_CUTOVER_OR_CHECKPOINT_ERROR));
    SPSRespCodeTable["915"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("921", "21", tr(UI_STR_SECURITY_ERROR_NO_ACTION),  tr(UI_STR_SECURITY_ERROR_NO_ACTION));
    SPSRespCodeTable["921"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("923", "09", tr(UI_STR_REQUEST_IN_PROGRESS), tr(UI_STR_REQUEST_IN_PROGRESS));
    SPSRespCodeTable["923"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("950", "83", tr(UI_STR_INVALID_ACTION_CODE), tr(UI_STR_INVALID_ACTION_CODE));
    SPSRespCodeTable["950"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("960", "84", tr(UI_STR_MAC_ERROR), tr(UI_STR_MAC_ERROR));
    SPSRespCodeTable["960"] = SPSResponseCodeTable;

    SPSResponseCodeTable.SetResponseCode("970", "30", tr(UI_STR_INVALID_USER_ID_PASSWORD), tr(UI_STR_INVALID_USER_ID_PASSWORD));
    SPSRespCodeTable["970"] = SPSResponseCodeTable;
}

ResponseCodeStatus SPSAcquirer::GetSPSResponseCode(const std::string rc, ResponseCode &responseCode)
{
    std::map<const std::string, ResponseCode>::const_iterator itResponseCode;

    itResponseCode = SPSRespCodeTable.find(rc);

    if(itResponseCode == SPSRespCodeTable.end())
        return RESPONSE_CODE_NOTFOUND;

    responseCode = itResponseCode->second;
    return RESPONSE_CODE_FOUND;
}

ResponseCodeStatus SPSAcquirer::GetSPSSettleResponseCode(const std::string rc, ResponseCode &responseCode)
{
    std::map<const std::string, ResponseCode>::const_iterator itResponseCode;

    itResponseCode = SPSSettleRespCodeTable.find(rc);

    if(itResponseCode == SPSSettleRespCodeTable.end())
        return RESPONSE_CODE_NOTFOUND;

    responseCode = itResponseCode->second;
    return RESPONSE_CODE_FOUND;
}

void SPSAcquirer::SetRKIRequired()
{
	m_configParams.rkiState = STATE_RKI_191;
	return;
}

int SPSAcquirer::GetRKIState()
{
	int RKIState;
	RKIState = m_configParams.rkiState;
	return RKIState;
}

void SPSAcquirer::ProcessProtocolException(transaction::GenericDataContainer& /*[in, out]*/TxnDataContainer, int result)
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

void SPSAcquirer::InitConnectParams()
{
	std::string media;

	media = m_configParams.media;
	
	if(media == MEDIA_DIAL)
		SPSHost->SetSSLStatus(false);
	else
	{
		std::string sslEnabled;
		sslEnabled = m_configParams.sslEnabled;
		SPSHost->SetSSLStatus(std::atoi(sslEnabled.c_str()));
	}
}

void SPSAcquirer::SetAllMerchantLogonState(transaction::GenericDataContainer& /*[out]*/TxnDataContainer)
{
	m_configParams.keyExchangeState = STATE_KEY_EXCHANGE_REQUIRED;
	int MerchantId = 0;

	TxnDataContainer.GetDataInt(TAG_MER_NUMBER, MerchantId);

	m_configParams.logonState = STATE_LOGON_REQUIRED;
	return;
}

int  SPSAcquirer::InitializeSecModule()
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
		LOGF_ERROR("SPSAqurier::  Security Dependency  Error code %d" ,ErrorCode);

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

void SPSAcquirer::RegisterFirstLogonTime()
{
    std::string firstLogonTime;
	firstLogonTime = m_configParams.firstLogonTime;
    if(!firstLogonTime.empty() && (firstLogonTime != "NA"))
        return;

    utility::getCurrentDateTime(utility::YYYYMMDDHHMM, firstLogonTime);
	m_configParams.firstLogonTime  = firstLogonTime;
}
#endif
