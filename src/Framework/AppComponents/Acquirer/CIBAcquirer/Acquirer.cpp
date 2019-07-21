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
#include "Framework\Core\Card\CardTags.h"
#include "Framework\AppComponents\Journal\JournalError.h"
#include "Framework\Core\Shared\GenericDataContainer.h"
#include "Framework\Core\Shared\TransactionInfo.h"
#include "Framework\AppComponents\Card\MerchantTags.h"

#include "Framework\AppComponents\AppComponents.h"
#include "Framework\AppComponents\Journal\VFIJournal.h"
#include "Framework\AppComponents\Config\ConfigSQLite\ConfigManager.h"
#include "Framework/Presentation/Controllers/AlertMessageViewController.h"


#include <fstream>
#ifdef _VRXEVO
#include <sys/time.h>
#endif

//#include "Journal/VFI/VFIJournal.h"
using namespace std;
using namespace config;
using namespace journal;

#define MSG_HEADER_LENGTH			5




using namespace config;
using namespace utility;
using namespace bcd;
using namespace _protocol;
using namespace generic;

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
{   2  , 0, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Primary Account Number (PAN)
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
{   4  , 1, com_verifone_TLVLite::ConstData("\xDF\x00", 2) }, // Transaction amount
{   11 , 1, com_verifone_TLVLite::ConstData("\xDF\x11", 2)  }, // System Trace Audit Number (STAN)
{   12 , 0, com_verifone_TLVLite::ConstData("\xDF\x12", 2)  }, // Local transaction date and time
{   13 , 0, com_verifone_TLVLite::ConstData("\xDF\x13", 2)  }, // Local transaction date and time
{   14 , 0, com_verifone_TLVLite::ConstData("\xDF\x14", 2)  }, // Expiry date
{   22 , 1, com_verifone_TLVLite::ConstData("\xDF\x22", 2)  }, // POS data
{   24 , 1, com_verifone_TLVLite::ConstData("\xDF\x24", 2)  }, // NII
{   25 , 0, com_verifone_TLVLite::ConstData("\xDF\x25", 2)  }, // Message Reason Code
{   35 , 0, com_verifone_TLVLite::ConstData("\xDF\x35", 2)  }, // Track 2 data
{   37 , 0, com_verifone_TLVLite::ConstData("\xDF\x37", 2)  }, // Retrieval reference number
{   41 , 1, com_verifone_TLVLite::ConstData("\xDF\x41", 2)  }, // Card Acceptor Terminal Identification (CATID)
{   42 , 1, com_verifone_TLVLite::ConstData("\xDF\x42", 2)  }, // Card acceptor ID (CAID)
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
	{200,  "7020058020C01204", _fields0200, (sizeof(_fields0200)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
	{500,  "2020010000C00012", _fields0500, (sizeof(_fields0500)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
	{800,  "2020010000C00000", _fields0800, (sizeof(_fields0800)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
	{400,  "3020058020C01204", _fields0400, (sizeof(_fields0400)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
	{320,  "703C058028C00214", _fields0320, (sizeof(_fields0320)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {0000, "0000000000000000", _fields1800, (sizeof(_fields1800)/sizeof(DL_ISO8583_MSG_FIELD_DEF))}
};

DL_MSG_PARAM CIBRspParams[] = {
    {0000, "0000000000000000", _fields1810, (sizeof(_fields1810)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {210,  "0000000000000000", _fields0210, (sizeof(_fields0210)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
	{510, "0000000000000000", _fields0510, (sizeof(_fields0510)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
	{810, "0000000000000000", _fields0810, (sizeof(_fields0810)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
	{410, "0000000000000000", _fields0410, (sizeof(_fields0410)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
	{330,  "0000000000000000", _fields0330, (sizeof(_fields0330)/sizeof(DL_ISO8583_MSG_FIELD_DEF))},
    {0000, "0000000000000000", _fields1810, (sizeof(_fields1810)/sizeof(DL_ISO8583_MSG_FIELD_DEF))}
};


static CIBBitmapDef CIB[] = {
	{CIBMSGID_0200,        	  CIBReqParams + CIBMSGID_0200,        	  CIBRspParams + CIBMSGID_0200,        	   "0000000000000000", "000", false,  false},
	{CIBMSGID_0500,        	  CIBReqParams + CIBMSGID_0500,        	  CIBRspParams + CIBMSGID_0500,        	   "0000000000000000", "000", false,  false},
	{CIBMSGID_0800,        	  CIBReqParams + CIBMSGID_0800,        	  CIBRspParams + CIBMSGID_0800,        	   "0000000000000000", "000", false,  false},
	{CIBMSGID_0400,        	  CIBReqParams + CIBMSGID_0400,        	  CIBRspParams + CIBMSGID_0400,        	   "0000000000000000", "000", false,  false},
	{CIBMSGID_0320,        	  CIBReqParams + CIBMSGID_0320,        	  CIBRspParams + CIBMSGID_0320,        	   "0000000000000000", "000", false,  false}
};

bool Acquirer::SecInitialized=false;

//vector<int> cIsoController::Bitmap;

Acquirer* Acquirer::ptrAcquirerInstance = NULL;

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
	if ((configProvider->get(config::CONFIG_ACQUIRER_SSL_ENABLED, strConfigParam)==true) && (strConfigParam != "NA"))
	{
		this->sslEnabled=strConfigParam; //CONFIG_ACQUIRER_SSL_ENABLED = "1";
	}
	strConfigParam.clear();
	if ((configProvider->get(config::CONFIG_ACQUIRER_ACTIVE_MEDIA, strConfigParam)==true) && (strConfigParam != "NA"))
	{
		this->media=strConfigParam; //CONFIG_ACQUIRER_ACTIVE_MEDIA = "";
	}
	strConfigParam.clear();
	if ((configProvider->get(config::CONFIG_ACQUIRER_RKI_STATE, iConfigParam)==true))
	{
		this->rkiState=iConfigParam; //CONFIG_ACQUIRER_RKI_STATE = 1
	}

	if ((configProvider->get(config::CONFIG_HOST_MERCHANT_CONFIG_BATCH_NUMBER, lConfigParam)==true))
	{
		this->batchNumber=lConfigParam; //CONFIG_HOST_MERCHANT_CONFIG_BATCH_NUMBER = 1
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

	if ((configProvider->get(config::CONFIG_TERMINAL_PRIVACY_LEVEL, strConfigParam)==true) && (strConfigParam != "NA"))
	{
		this->privacyLevel=strConfigParam; //CONFIG_TERMINAL_PRIVACY_LEVEL = "F"
	}
	strConfigParam.clear();


	if ((configProvider->get(config::CONFIG_ACQUIRER_TRICKLE_FEED_LIMIT, iConfigParam)==true))
	{
		this->trickelFeedLimit=iConfigParam; //CONFIG_ACQUIRER_TRICKLE_FEED_LIMIT = 1
	}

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
	strConfigParam.clear();


	if ((configProvider->get(config::CONFIG_TERMINAL_FAILED_SETTLEMENT_RETRY_COUNT, iConfigParam)==true))
	{
		this->failedSettlementRetryCount=iConfigParam; //FAILED_SETTLEMENT_RETRY_COUNT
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



	if ((configProvider->get(config::CONFIG_TERMINAL_CONFIG_UPDATE_TYPE, strConfigParam)==true) && (strConfigParam != "NA"))
	{
		this->configUpdateType=strConfigParam; // CONFIG_TERMINAL_CONFIG_UPDATE_TYPE = "0"
	}
	strConfigParam.clear();



	if ((configProvider->get(config::CONFIG_MERCHANT_CONFIG_IMPL_INDICATOR, iConfigParam)==true))
	{
		this->configImplIndicator=iConfigParam; //CONFIG_IMPL_INDICATOR = 0
	}


	if ((configProvider->get(config::CONFIG_TERMINAL_CONFIG_UPDATE_STATE, iConfigParam)==true))
	{
		this->configUpdateState=iConfigParam; // CONFIG_UPDATE_STATE = 0
	}

	if ((configProvider->get(config::CONFIG_TERMINAL_CONFIG_REQUIRED, iConfigParam)==true))
	{
		this->terminalConfigRequired=iConfigParam; //TERMINAL_CONFIG_REQUIRED = 1
	}


	if ((configProvider->get(config::CONFIG_MERCHANT_MERCHANT_NAME, strConfigParam)==true) && (strConfigParam != "NA"))
	{
		this->merchantName=strConfigParam; // CONFIG_MERCHANT_MERCHANT_NAME = "Dr Max Payne"

	}
	strConfigParam.clear();


	if ((configProvider->get(config::CONFIG_ACQUIRER_TERMINAL_ID, strConfigParam)==true) && (strConfigParam != "NA"))
	{
		this->terminalID=strConfigParam;//CONFIG_ACQUIRER_TERMINAL_ID
	}
	strConfigParam.clear();

	if ((configProvider->get(config::CONFIG_SPS_PARAMETERS_STATUS, strConfigParam)==true) && (strConfigParam != "NA"))
	{
		this->spsParametersStatus=strConfigParam; //CONFIG_SPS_PARAMETERS_STATUS = "I"
	}
	strConfigParam.clear();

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

//	if (configProvider->set(config::CONFIG_ACQUIRER_CONNECT_PROFILE_PATH, this->connectionProfilePath)==false)
//	{
//		//CONFIG_ACQUIRER_CONNECT_PROFILE_PATH = "com/con/SPS/"
//		 DBGF_TRACE("Failed to set CONFIG_ACQUIRER_CONNECT_PROFILE_PATH  connectionProfilePath: %s", m_configParams.connectionProfilePath.c_str());
//	}
//
//	if (configProvider->set(config::CONFIG_ACQUIRER_NETWORK_PROFILE_PATH, this->networkProfilePath)==false)
//	{
//		//CONFIG_ACQUIRER_NETWORK_PROFILE_PATH = "com/networks/SPS/"
//		DBGF_TRACE("Failed to set CONFIG_ACQUIRER_NETWORK_PROFILE_PATH  networkProfilePath: %s",this->networkProfilePath.c_str());
//	}
//
//	if (configProvider->set(config::CONFIG_TERMINAL_TRANSACTION_TIMEOUT, this->hostRspTimeout)==false)
//	{
//		//CONFIG_TERMINAL_TRANSACTION_TIMEOUT = 30
//		DBGF_TRACE("Failed to set CONFIG_TERMINAL_TRANSACTION_TIMEOUT  hostRspTimeout: %d",this->hostRspTimeout.c_str());
//	}
//
//	if (configProvider->set(config::CONFIG_HOST_MERCHANT_CONFIG_FIRST_LOGON_TIME, firstLogonTime)==false)
//	{
//		//CONFIG_HOST_MERCHANT_CONFIG_FIRST_LOGON_TIME = ""
//		DBGF_TRACE("Failed to set CONFIG_HOST_MERCHANT_CONFIG_FIRST_LOGON_TIME  firstLogonTime: %s",this->firstLogonTime.c_str());
//	}
//
//
//	if (configProvider->set(config::CONFIG_ACQUIRER_SSL_ENABLED, sslEnabled)==false)
//	{
//		//CONFIG_ACQUIRER_SSL_ENABLED = "1";
//		DBGF_TRACE("Failed to set CONFIG_ACQUIRER_SSL_ENABLED  sslEnabled: %s",this->sslEnabled.c_str());
//	}
//
//	if (configProvider->set(config::CONFIG_ACQUIRER_ACTIVE_MEDIA, media)==false)
//	{
//		//CONFIG_ACQUIRER_ACTIVE_MEDIA = "";
//		DBGF_TRACE("Failed to set CONFIG_ACQUIRER_ACTIVE_MEDIA  media: %s",this->media.c_str());
//	}
//
//	if (configProvider->set(config::CONFIG_ACQUIRER_RKI_STATE, rkiState)==false)
//	{
//		//CONFIG_ACQUIRER_RKI_STATE = 1
//		DBGF_TRACE("Failed to set CONFIG_ACQUIRER_RKI_STATE  rkiState: %d",this->rkiState);
//	}

	if (configProvider->set(config::CONFIG_HOST_MERCHANT_CONFIG_BATCH_NUMBER, batchNumber)==false)
	{
		//CONFIG_HOST_MERCHANT_CONFIG_BATCH_NUMBER = 1
		DBGF_TRACE("Failed to set CONFIG_HOST_MERCHANT_CONFIG_BATCH_NUMBER  batchNumber: %d",this->batchNumber);
	}

//	if (configProvider->set(config::CONFIG_HOST_MERCHANT_CONFIG_BUSINESS_DAY_TERMINAL, terminalBusinessDate)==false)
//	{
//		//CONFIG_HOST_MERCHANT_CONFIG_BUSINESS_DAY_TERMINAL = "0000"
//		DBGF_TRACE("Failed to set CONFIG_HOST_MERCHANT_CONFIG_BUSINESS_DAY_TERMINAL  terminalBusinessDate: %s",this->terminalBusinessDate.c_str());
//	}
//
//	if (configProvider->set(config::CONFIG_HOST_MERCHANT_CONFIG_BUSINESS_DAY_HOST, hostBusinessDate)==false)
//	{
//		////CONFIG_BUSINESS_DAY_HOST = "0000"
//		DBGF_TRACE("Failed to set CONFIG_HOST_MERCHANT_CONFIG_BUSINESS_DAY_HOST  hostBusinessDate: %s",this->hostBusinessDate.c_str());
//	}
//
//	if (configProvider->set(config::CONFIG_HOST_MERCHANT_CONFIG_CARD_ACCEPTOR_ID, cardAcceptorId)==false)
//	{
//		//CONFIG_HOST_MERCHANT_CONFIG_CARD_ACCEPTOR_ID = "123456789123456"
//		DBGF_TRACE("Failed to set CONFIG_HOST_MERCHANT_CONFIG_CARD_ACCEPTOR_ID  cardAcceptorId: %s",this->cardAcceptorId.c_str());
//	}
//
//	if (configProvider->set(config::CONFIG_ACQUIRER_TERMINAL_ID, acquirerId)==false)
//	{
//		//CONFIG_ACQUIRER_TERMINAL_ID = "123"
//		DBGF_TRACE("Failed to set CONFIG_ACQUIRER_TERMINAL_ID  acquirerId: %s",this->acquirerId.c_str());
//	}
//
//	if (configProvider->set(config::CONFIG_ACQUIRER_NII, nii)==false)
//	{
//		// CONFIG_ACQUIRER_NII = "524" - "Network International Identifier"
//		DBGF_TRACE("Failed to set CONFIG_ACQUIRER_NII  nii: %s",this->nii.c_str());
//	}
//
//	if (configProvider->set(config::CONFIG_TERMINAL_PRIVACY_LEVEL, privacyLevel)==false)
//	{
//		//CONFIG_TERMINAL_PRIVACY_LEVEL = "F"
//		DBGF_TRACE("Failed to set CONFIG_TERMINAL_PRIVACY_LEVEL  privacyLevel: %s",this->privacyLevel.c_str());
//	}
//
//	if (configProvider->set(config::CONFIG_ACQUIRER_TRICKLE_FEED_LIMIT, trickelFeedLimit)==false)
//	{
//		//CONFIG_ACQUIRER_TRICKLE_FEED_LIMIT = 1
//		DBGF_TRACE("Failed to set CONFIG_ACQUIRER_TRICKLE_FEED_LIMIT  trickelFeedLimit: %d",this->trickelFeedLimit);
//	}

	if (configProvider->set(config::CONFIG_ACQUIRER_KEY_EXCHANGE_STATE, keyExchangeState)==false)
	{
		//CONFIG_ACQUIRER_KEY_EXCHANGE_STATE = 7
		DBGF_TRACE("Failed to set CONFIG_ACQUIRER_KEY_EXCHANGE_STATE  keyExchangeState: %d",this->keyExchangeState);
	}

//	if (configProvider->set(config::CONFIG_MERCHANT_LOGON_STATE, logonState)==false)
//	{
//		//CONFIG_MERCHANT_LOGON_STATE = 5
//		DBGF_TRACE("Failed to set CONFIG_MERCHANT_LOGON_STATE  logonState: %d",this->logonState);
//	}


	if (configProvider->set(config::CONFIG_ACQUIRER_STAN, stan)==false)
	{
		//CONFIG_ACQUIRER_STAN
		DBGF_TRACE("Failed to set CONFIG_ACQUIRER_STAN  stan: %d",this->stan);
	}

//	if (configProvider->set(config::CONFIG_TERMINAL_CURRENCY_CODE, currencyCode)==false)
//	{
//		// CONFIG_TERMINAL_CURRENCY_CODE = "36" // Looks like Australia currency.
//		DBGF_TRACE("Failed to set CONFIG_TERMINAL_CURRENCY_CODE  currencyCode: %s",this->currencyCode.c_str());
//	}
//
//	if (configProvider->set(config::CONFIG_MERCHANT_LAST_SETTLEMENT_INFO, lastSettlementInfo)==false)
//	{
//		//CONFIG_MERCHANT_LAST_SETTLEMENT_INFO = 0
//		DBGF_TRACE("Failed to set CONFIG_MERCHANT_LAST_SETTLEMENT_INFO  lastSettlementInfo: %d",this->lastSettlementInfo);
//	}
//
//
//	if (configProvider->set(config::CONFIG_MERCHANT_LAST_AUTO_SETTLE_DATE, lastAutoSettleDate)==false)
//	{
//		//CONFIG_MERCHANT_LAST_AUTO_SETTLE_DATE = ""
//		DBGF_TRACE("Failed to set CONFIG_MERCHANT_LAST_AUTO_SETTLE_DATE  lastAutoSettleDate: %s",this->lastAutoSettleDate.c_str());
//	}
//
//	if (configProvider->set(config::CONFIG_TERMINAL_FAILED_SETTLEMENT_RETRY_COUNT, failedSettlementRetryCount)==false)
//	{
//		//FAILED_SETTLEMENT_RETRY_COUNT
//		DBGF_TRACE("Failed to set FAILED_SETTLEMENT_RETRY_COUNT  failedSettlementRetryCount: %d",this->failedSettlementRetryCount);
//	}
//
//	if (configProvider->set(config::CONFIG_MERCHANT_SETTLEMENT_STATE, settlementState)==false)
//	{
//		// CONFIG_MERCHANT_SETTLEMENT_STATE = 0
//		DBGF_TRACE("Failed to set CONFIG_MERCHANT_SETTLEMENT_STATE  settlementState: %d",this->settlementState);
//	}
//
//
//	if (configProvider->set(config::CONFIG_TERMINAL_UMT_OFFSET_ACTION, umtOffsetAction)==false)
//	{
//		// CONFIG_TERMINAL_UMT_OFFSET_ACTION = "0"
//		DBGF_TRACE("Failed to set CONFIG_TERMINAL_UMT_OFFSET_ACTION  umtOffsetAction: %d",this->umtOffsetAction);
//	}
//
//	if (configProvider->set(config::CONFIG_TERMINAL_UMT_OFFSET_IN_MINUTES, umtOffsetInMinutes)==false)
//	{
//		// CONFIG_TERMINAL_UMT_OFFSET_IN_MINUTES = "0"
//		DBGF_TRACE("Failed to set CONFIG_TERMINAL_UMT_OFFSET_IN_MINUTES  umtOffsetInMinutes: %d",this->umtOffsetInMinutes);
//	}
//
//
//
//	if (configProvider->set(config::CONFIG_TERMINAL_CONFIG_UPDATE_TYPE, configUpdateType)==false)
//	{
//		// CONFIG_TERMINAL_CONFIG_UPDATE_TYPE = "0"
//		DBGF_TRACE("Failed to set CONFIG_TERMINAL_CONFIG_UPDATE_TYPE  configUpdateType: %s",this->configUpdateType.c_str());
//	}
//
//
//
//	if (configProvider->set(config::CONFIG_MERCHANT_CONFIG_IMPL_INDICATOR, configImplIndicator)==false)
//	{
//		//CONFIG_IMPL_INDICATOR = 0
//		DBGF_TRACE("Failed to set CONFIG_MERCHANT_CONFIG_IMPL_INDICATOR  configImplIndicator: %d",this->configImplIndicator);
//	}
//
//
//	if (configProvider->set(config::CONFIG_TERMINAL_CONFIG_UPDATE_STATE, configUpdateState)==false)
//	{
//		// CONFIG_UPDATE_STATE = 0
//		DBGF_TRACE("Failed to set CONFIG_UPDATE_STATE  configUpdateState: %d",this->configUpdateState);
//	}
//
//	if (configProvider->set(config::CONFIG_TERMINAL_CONFIG_REQUIRED, terminalConfigRequired)==false)
//	{
//		//TERMINAL_CONFIG_REQUIRED = 1
//		DBGF_TRACE("Failed to set CONFIG_TERMINAL_CONFIG_REQUIRED  terminalConfigRequired: %d",this->terminalConfigRequired);
//	}
//
//
//	if (configProvider->set(config::CONFIG_MERCHANT_MERCHANT_NAME, merchantName)==false)
//	{
//		// CONFIG_MERCHANT_MERCHANT_NAME = "Dr Max Payne"
//		DBGF_TRACE("Failed to set CONFIG_MERCHANT_MERCHANT_NAME  merchantName: %s",this->merchantName.c_str());
//
//	}
//
//	if (configProvider->set(config::CONFIG_ACQUIRER_TERMINAL_ID, terminalID)==false)
//	{
//		//CONFIG_ACQUIRER_TERMINAL_ID
//		DBGF_TRACE("Failed to set CONFIG_ACQUIRER_TERMINAL_ID  terminalID: %s",this->terminalID.c_str());
//	}
//
//	if (configProvider->set(config::CONFIG_SPS_PARAMETERS_STATUS, spsParametersStatus)==false)
//	{
//		//CONFIG_SPS_PARAMETERS_STATUS = "I"
//		DBGF_TRACE("Failed to set CONFIG_SPS_PARAMETERS_STATUS  spsParametersStatus: %s",this->spsParametersStatus.c_str());
//	}

	return SUCCESS;

}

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

	//LogonFlowCallBack = NULL;
//TODO --HSHM-- this parameter should be read from config and acquirer should update the config after every transaction
	ConnectionProfile = "infosvc@"+DB_FILE_NAME_COMMS+"@"+ConnectionProfilePath;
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
	if(ptrAcqMsgData != NULL)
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

    //--HSHM-- set batch number in TRX data container
	TxnDataContainer.SetDataLong(TAG_ACQ_M_BATCH_NUMBER, m_configParams.batchNumber);

	// As reversal will use only parent STAN, we have to increment here.
	if ((result = GetStan(Stan)) != SUCCESS)
		ERROR_RETURN(result);

	//Increment STAN for next transaction
	if ((result = IncrementStan()) != SUCCESS)
	    ERROR_RETURN(result);

	//Processing Rerversal //???  // for recieve error txns
    if((result = ProcessReversal(TxnDataContainer)) != SUCCESS)
        ERROR_RETURN(result);
	//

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

	if(MsgID == (CIBReqParams[CIBMSGID_0200].msgId))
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
			case 81 :
						DBGF_TRACE("case 81 Invalid PinBlock");
						TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_DECLINED);	//Failure
						TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::DECLINED);
						m_configParams.keyExchangeState = STATE_KEY_EXCHANGE_REQUIRED;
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
		 configManager->set(config::CONFIG_ACQUIRER_WORKING_KEYE, WorkingKey);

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

//    if (!kiReady)
//    {
//        DBGF_WARN("Missing KI. Skip AutoLogon...");
//    }
//    else
//    {
//        DBGF_TRACE("ExecuteAutoLogon...");
//        if ((result = ExecuteAutoLogon(TxnDataContainer)) != SUCCESS)
//        {
//            DBGF_TRACE("ExecuteAutoLogon failed with %d", result);
//            ERROR_RETURN(result);
//        }
//        DBGF_TRACE("ExecuteAutoLogon done");
//    }

	TxnDataContainer.GetDataInt(TAG_TXN_TRN_TYPE,SettlementType);

//	//If The settlement Type is forced, Reversals and Advices should not be sent to the Host
//	//because Host has already closed the current batch and started a new batch.
//	if(SettlementType != common::FORCED_SETTLEMENT)
//	{
	//	if((result = ProcessAdvices(TxnDataContainer)) != SUCCESS)
	//		ERROR_RETURN(result);

		std::string TerminalBusinessDay;
		std::string HostBusinessDay;

		TerminalBusinessDay = m_configParams.terminalBusinessDate;

		HostBusinessDay = m_configParams.hostBusinessDate;

		if(TerminalBusinessDay != HostBusinessDay)
			TxnDataContainer.SetDataInt(TAG_TXN_TRN_TYPE,common::FORCED_SETTLEMENT);
//	}

	TxnDataContainer.GetDataInt(TAG_TXN_TRN_TYPE,SettlementType);

//	if(SettlementType == common::FORCED_SETTLEMENT)
	{
//		journal::VFIJournal *m_journal;
//		m_journal = (journal::VFIJournal *)getCustomer()->getJournal();
//		result = m_journal->UpdateSecondaryBatch();
		if((result != SUCCESS)/* && (result != BENDIGO_JOURNAL_BATCH_EMPTY_ERROR)*/)
			ERROR_RETURN(result);
	}

	if((result = ExecuteSettlement(TxnDataContainer)) != SUCCESS)
		ERROR_RETURN(result);


	//--HSHM--190418-- only on settlement success commit config  to preserve the stan and batch for next settlement in case of failure
	this->CommitAcquirerConfig();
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

	//UpdateConfigState();

	//UpdateRKILogonState();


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

	if((respIter = RespData.find(FIELD_39_TAG)) == RespData.end())
        ERROR_RETURN(INVALID_RESPONSE_ERROR);
	//SetHostSettleResponseText(TxnDataContainer, respIter->second);

//	if((respIter = RespData.find(FIELD_50_TAG)) != RespData.end())
//	{
//		DBGF_TRACE("CurrencyCode:%s",respIter->second.c_str());
//		m_configParams.currencyCode = respIter->second;
//	}

	if((respIter = RespData.find(FIELD_39_TAG)) == RespData.end())
		ERROR_RETURN(INVALID_RESPONSE_ERROR);

	int iRespCode = atoi(respIter->second.c_str());

	txnInfo |= TXN_SETTLEMENT_PRINT_TOTALS;

	switch(iRespCode)
	{

	case 00:
					m_configParams.configImplIndicator = 0;
					txnInfo |= TXN_SETTLEMENT_SWITCH_TOTALS_BALANCED;

					// Increment batch number by 1
					IncrementBatchNumber();

					TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_APPROVED);
					TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::APPROVED);

				//	if((result = UpdateSettlementData(TxnDataContainer)) != SUCCESS)
				//			ERROR_RETURN(result);

						m_configParams.lastSettlementInfo = txnInfo;
						TxnDataContainer.SetDataLong(TAG_TXN_SETTLEMENT_INFO, txnInfo);
						TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATE,common::HOST_COMM_COMPLETE);

					return SUCCESS;

		default :
					txnInfo |=  TXN_SETTLEMENT_INFO_REPEAT_SETTLEMENT;
					TxnDataContainer.SetDataLong(TAG_TXN_SETTLEMENT_INFO, txnInfo);

					TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_DECLINED);
					TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::DECLINED);

					ERROR_RETURN(SETTELMENT_ERROR);
				    break;
	}

	return SUCCESS;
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
int Acquirer::ProcessReversal(GenericDataContainer& /*[in,out]*/TxnDataContainer)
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
//--HSHM--190418--
	reversalTxnData.GetDataLong(TAG_TXN_INFO, txnInfo);
	parentTxnData.SetDataLong(TAG_TXN_INFO, txnInfo);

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
		ERROR_RETURN(result);

	return SUCCESS;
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


    if ((result = BuildMessage(CIBMSGID_0400, RequestMessage, ReqMsgSize, ReversalTxnData)) != SUCCESS)
        ERROR_RETURN(result);

    if(ReqMsgSize <= 0)
        ERROR_RETURN(MSG_PACK_ERROR);

    // Make sure for repeat reversal
    txnInfo &= ~TXN_INFO_REVERSAL;
    txnInfo |= TXN_INFO_REPEAT_REVERSAL;
    ReversalTxnData.SetDataLong(TAG_TXN_INFO, txnInfo);
    journal->Update(ReversalTxnData,journal::JOURNAL_DEFAULT);

    generic::AlertMessageViewController::displayNotification("Reversal", "Reversing Last Transaction");

    if((result = Host->PostMessage((char *)RequestMessage,ReqMsgSize, (char*) ResponseMessage,RespMsgSize, HostRspTimeout)) != SUCCESS)
    {
        ProcessProtocolException(ReversalTxnData, result);
        ERROR_RETURN(result);
    }

    if ((result = ParseResponse(CIBMSGID_0400, ResponseMessage, RespMsgSize)) != SUCCESS)
        ERROR_RETURN(result);

    if((result = AnalyseReversalResponse(ReversalTxnData)) != SUCCESS)
        ERROR_RETURN(result);

	//UpdateRKILogonState();

    DBGF_TRACE("In ExecuteReversal: Success!!!");
    return SUCCESS;
}
int Acquirer::AnalyseReversalResponse(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer)
{
    int result = SUCCESS;
    long txnInfo = 0;
    std::map<int, std::string>::iterator respIter;

    if((result = AnalyseBaseResponse(TxnDataContainer)) != SUCCESS)
        ERROR_RETURN(result);

    if((respIter = RespData.find(FIELD_39_TAG)) == RespData.end())
        ERROR_RETURN(INVALID_RESPONSE_ERROR);

    int iRespCode = atoi(respIter->second.c_str());

    TxnDataContainer.GetDataLong(TAG_TXN_INFO, txnInfo);

    switch(iRespCode)
    {
        case 0:
//       // case 302: //--HSHM--190418-- i think 302 was not meant for reversal approval
//                    txnInfo &= ~(TXN_INFO_REVERSAL | TXN_INFO_REPEAT_REVERSAL); //--HSHM--130418-- how would we destinguish between the reversed and non-reversed
//                    TxnDataContainer.SetDataLong(TAG_TXN_INFO, txnInfo);
                    TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::APPROVED);
                    journal->Update(TxnDataContainer,journal::JOURNAL_DEFAULT);//--HSHM--190418-- it should be deleted
                    break;


        default :
                    txnInfo &= ~TXN_INFO_REVERSAL;
                    txnInfo |= TXN_INFO_REPEAT_REVERSAL;
                    TxnDataContainer.SetDataLong(TAG_TXN_INFO, txnInfo);
                    TxnDataContainer.SetDataInt(TAG_TXN_HOST_DECISION, HOST_DECLINED);
                    TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATUS,common::DECLINED);
                    result = REVERSAL_DECLINED;
                    break;

    }

    TxnDataContainer.SetDataInt(TAG_TXN_TRN_STATE,common::HOST_COMM_COMPLETE);

    return result;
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

int Acquirer::ProcessAdvices(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer)
{
	return SUCCESS;
}
int Acquirer::ProcessBatchUpload(transaction::GenericDataContainer& /*[in,out]*/TxnDataContainer)
{
    int result = -1;
	std::string TerminalBusinessDay;
	std::string HostBusinessDay;
	bool isTrickleFeed = false;
	int TotalApprvoedTxns = 0;

    DBGF_TRACE("In ProcessAdvices");


	TotalApprvoedTxns = GetApprovedTransactionCount();

	DBGF_TRACE("In ProcessAdvices totalAdvice:%d",TotalApprvoedTxns);
    long txnInfo = 0;
    transaction::GenericDataContainer approvedTxnData;//moved outside the loop
 	while(TotalApprvoedTxns--)
    {
         approvedTxnData.Reset();
         txnInfo = 0;
         bool adviceAvailable = false;
         if((result = FetchApprovedTxn(approvedTxnData, adviceAvailable)) != SUCCESS)
             ERROR_RETURN(result);

         if(!adviceAvailable)
             return SUCCESS;

         //--HSHM--190418-- need to check if the trx is reversed if yes skip
         approvedTxnData.GetDataLong(TAG_TXN_INFO, txnInfo);
   	     if((txnInfo & TXN_INFO_REVERSAL)||(txnInfo & TXN_INFO_REPEAT_REVERSAL))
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

    if(journal->GetTxnCount(TXN_INFO_HOST_APPROVED, totalTxnCount, TxnDataContainer) != SUCCESS) //--HSHM--190418-- should take reversal of approved transactions as well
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
    	result = journal->Query(TXN_INFO_HOST_APPROVED, AdviceTxnData, totalCount,pos);
    	pos = Next_Record;
    }
    else
    {
    	result = journal->Query(TXN_INFO_HOST_APPROVED, AdviceTxnData, totalCount,pos);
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

    int iRespCode = atoi(respIter->second.c_str());

    TxnDataContainer.GetDataLong(TAG_TXN_INFO, txnInfo);


    switch(iRespCode)
    {
        case 00:
        	break;

        default :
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
