//  iso8583_FieldHandler.h
//  VrX
//
//  Created by Iyappan Arunachalam on 4/24/14.
//
//

#ifndef ISO8583_FieldHandler_
#define ISO8583_FieldHandler_

#include "iso8583/dl_iso8583.h"
#include "iso8583/defs/dl_iso8583_defs_2003.h"

/******************************************************************************/

// gets the specified handler
DL_ISO8583_MSG_HANDLER *ISO8583_DEFS_2003_GetHandler ( DL_ISO8583_MSG_FIELD_DEF* _ptrFieldDef ,bool isDCC = false);
void setDCC(bool isDCC);

/******************************************************************************/

static DL_ISO8583_FIELD_DEF _iso8583_2003_fields[] = {
/*   0 */ {kDL_ISO8583_N  ,  4,kDL_ISO8583_FIXED  }, // Message Type Indicator
/*   1 */ {kDL_ISO8583_BMP, 16,kDL_ISO8583_CONTVAR}, // Bitmap
/*   2 */ {kDL_ISO8583_N  , 19,kDL_ISO8583_LLVAR  }, // Primary Account Number
/*   3 */ {kDL_ISO8583_N ,  6,kDL_ISO8583_FIXED  }, // Transacrion type code//AN
/*   4 */ {kDL_ISO8583_N  , 12,kDL_ISO8583_FIXED  }, // Amount, Txn//16
/*   5 */ {kDL_ISO8583_N  , 12,kDL_ISO8583_FIXED   }, // Amount, Reconciliation
/*   6 */ {kDL_ISO8583_N  , 16,kDL_ISO8583_FIXED  }, // Amount, Cardholder Billing
/*   7 */ {kDL_ISO8583_N  , 10,kDL_ISO8583_FIXED  }, // Date and Time, Transmission
/*   8 */ {kDL_ISO8583_N  , 12,kDL_ISO8583_FIXED  }, // Amount, Cardholder Billing Fee
/*   9 */ {kDL_ISO8583_N  ,  8,kDL_ISO8583_FIXED  }, // Conversion Rate, Reconciliation
/*  10 */ {kDL_ISO8583_N  ,  8,kDL_ISO8583_FIXED  }, // Conversion Rate, Cardholder Billing
/*  11 */ {kDL_ISO8583_N  , 6,kDL_ISO8583_FIXED  }, // Systems Trace Audit Number//3
/*  12 */ {kDL_ISO8583_N  , 6,kDL_ISO8583_FIXED  }, // Date and Time, Local Txn
/*  13 */ {kDL_ISO8583_N  ,  4,kDL_ISO8583_FIXED  }, // Date, Effective
/*  14 */ {kDL_ISO8583_N  ,  4,kDL_ISO8583_FIXED  }, // Date, Expiration
/*  15 */ {kDL_ISO8583_N  ,  8,kDL_ISO8583_FIXED  }, // Date, Settlement
/*  16 */ {kDL_ISO8583_N  ,  4,kDL_ISO8583_FIXED  }, // Date, Conversion
/*  17 */ {kDL_ISO8583_N  ,  4,kDL_ISO8583_FIXED  }, // Date, Capture
/*  18 */ {kDL_ISO8583_ANSB,140,kDL_ISO8583_LLLVAR}, // Message error indicator
/*  19 */ {kDL_ISO8583_N  ,  3,kDL_ISO8583_FIXED  }, // Country Code, Acquiring Inst
/*  20 */ {kDL_ISO8583_N  ,  3,kDL_ISO8583_FIXED  }, // Country Code, Primary Account Number
/*  21 */ {kDL_ISO8583_ANS, 22,kDL_ISO8583_FIXED  }, // Transaction life cycle identification data
/*  22 */ {kDL_ISO8583_N  , 3,kDL_ISO8583_FIXED  }, // Point of Service Data Code//B 16
/*  23 */ {kDL_ISO8583_N  ,  3,kDL_ISO8583_FIXED  }, // Card Sequence Number
/*  24 */ {kDL_ISO8583_N  ,  3,kDL_ISO8583_FIXED  }, // Function Code
/*  25 */ {kDL_ISO8583_N  ,  2,kDL_ISO8583_FIXED  }, // Message Reason Code
/*  26 */ {kDL_ISO8583_N  ,  4,kDL_ISO8583_FIXED  }, // Merchant category code
/*  27 */ {kDL_ISO8583_AN , 27,kDL_ISO8583_FIXED  }, // POS capability
/*  28 */ {kDL_ISO8583_N  ,  8,kDL_ISO8583_FIXED  }, // Date, Reconciliation
/*  29 */ {kDL_ISO8583_N  ,  3,kDL_ISO8583_FIXED  }, // Reconciliation Indicator
/*  30 */ {kDL_ISO8583_N  , 32,kDL_ISO8583_FIXED  }, // Amounts, Original
/*  31 */ {kDL_ISO8583_N  , 23,kDL_ISO8583_FIXED  }, // Acquirer Reference Number
/*  32 */ {kDL_ISO8583_N  , 11,kDL_ISO8583_LLVAR  }, // Acquirer Inst Id Code
/*  33 */ {kDL_ISO8583_N  , 11,kDL_ISO8583_LLVAR  }, // Forwarding Inst Id Code
/*  34 */ {kDL_ISO8583_B ,9999,kDL_ISO8583_LLLLVAR}, // Electronic commerce data
/*  35 */ {kDL_ISO8583_N  , 37,kDL_ISO8583_LLVAR  }, // Track 2 Data
/*  36 */ {kDL_ISO8583_Z  ,104,kDL_ISO8583_LLLVAR }, // Track 3 Data
/*  37 */ {kDL_ISO8583_ANS, 12,kDL_ISO8583_FIXED  }, // Retrieval Reference Number
/*  38 */ {kDL_ISO8583_ANP,  6,kDL_ISO8583_FIXED  }, // Approval Code
/*  39 */ {kDL_ISO8583_ANS  ,  2,kDL_ISO8583_FIXED  }, // Action Code
/*  40 */ {kDL_ISO8583_N  ,  3,kDL_ISO8583_FIXED  }, // Service Code
/*  41 */ {kDL_ISO8583_ANS, 8,kDL_ISO8583_FIXED  }, // Card Acceptor Terminal Id //16
/*  42 */ {kDL_ISO8583_ANS, 15,kDL_ISO8583_FIXED }, // Card Acceptor Id Code //35 LLVAR // 12
/*  43 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Card Acceptor Name/Location
/*  44 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Additional Response Data
/*  45 */ {kDL_ISO8583_ANS, 76,kDL_ISO8583_LLVAR  }, // Track 1 Data
/*  46 */ {kDL_ISO8583_ANS,216,kDL_ISO8583_LLLVAR }, // Amounts, Fees
/*  47 */ {kDL_ISO8583_ANS,999,kDL_ISO8583_LLLVAR }, // Additional Data - National
/*  48 */ {kDL_ISO8583_ANS,999,kDL_ISO8583_LLLVAR }, // Additional Data - Private
/*  49 */ {kDL_ISO8583_N,3,kDL_ISO8583_FIXED}, // Verification data
/*  50 */ {kDL_ISO8583_N,3,kDL_ISO8583_FIXED}, // Reserved for ISO
/*  51 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for ISO
/*  52 */ {kDL_ISO8583_B  ,  8,kDL_ISO8583_FIXED  }, // Personal Id Number (PIN) Data
/*  53 */ {kDL_ISO8583_B  , 48,kDL_ISO8583_LLVAR  }, // Security Related Control Information
/*  54 */ {kDL_ISO8583_ANS,126,kDL_ISO8583_LLLVAR }, // Amounts, Additional
/*  55 */ {kDL_ISO8583_B  ,255,kDL_ISO8583_LLLVAR }, // IC Card System Related Data
/*  56 */ {kDL_ISO8583_N  , 41,kDL_ISO8583_LLVAR  }, // Original Data Elements
/*  57 */ {kDL_ISO8583_N  ,  3,kDL_ISO8583_FIXED  }, // Authorization Life Cycle Code
/*  58 */ {kDL_ISO8583_N  , 11,kDL_ISO8583_LLVAR  }, // Authorizing Agent Inst Id Code
/*  59 */ {kDL_ISO8583_ANS,999,kDL_ISO8583_LLLVAR }, // Transport Data
/*  60 */ {kDL_ISO8583_ANS,999,kDL_ISO8583_LLLVAR }, // Reserved for National use
/*  61 */ {kDL_ISO8583_ANS,999,kDL_ISO8583_LLLVAR }, // Reserved for National use
/*  62 */ {kDL_ISO8583_ANS,999,kDL_ISO8583_LLLVAR }, // Reserved for Private use
/*  63 */ {kDL_ISO8583_ANS,999,kDL_ISO8583_LLLVAR }, // Reserved for Private use
/*  64 */ {kDL_ISO8583_B  ,  4,kDL_ISO8583_FIXED  }, // MAC field
/*  65 */ {kDL_ISO8583_B  ,  8,kDL_ISO8583_FIXED  }, // Reserved for ISO use
/*  66 */ {kDL_ISO8583_ANS,216,kDL_ISO8583_LLLVAR }, // Amounts, Original Fees
/*  67 */ {kDL_ISO8583_N  ,  2,kDL_ISO8583_FIXED  }, // Extended Payment Data
/*  68 */ {kDL_ISO8583_AN ,  9,kDL_ISO8583_FIXED  }, // Batch/file transfer message control
/*  69 */ {kDL_ISO8583_ANS, 40,kDL_ISO8583_FIXED  }, // Batch/file transfer control data
/*  70 */ {kDL_ISO8583_N  , 18,kDL_ISO8583_FIXED  }, // File transfer description data
/*  71 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for ISO use
/*  72 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Data Record
/*  73 */ {kDL_ISO8583_N  ,  8,kDL_ISO8583_FIXED  }, // Date, Action
/*  74 */ {kDL_ISO8583_N  ,156,kDL_ISO8583_FIXED  }, // Reconciliation data primary
/*  75 */ {kDL_ISO8583_N  , 90,kDL_ISO8583_FIXED  }, // Reconciliation data secondary
/*  76 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for ISO use
/*  77 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for ISO use
/*  78 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for ISO use
/*  79 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for ISO use
/*  80 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for ISO use
/*  81 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for ISO use
/*  82 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for ISO use
/*  83 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for ISO use
/*  84 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for ISO use
/*  85 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for ISO use
/*  86 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for ISO use
/*  87 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for ISO use
/*  88 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for ISO use
/*  89 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for ISO use
/*  90 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for ISO use
/*  91 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for ISO use
/*  92 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for ISO use
/*  93 */ {kDL_ISO8583_N  , 11,kDL_ISO8583_LLVAR  }, // Txn Destination Inst Id Code
/*  94 */ {kDL_ISO8583_N  , 11,kDL_ISO8583_LLVAR  }, // Txn Originator Inst Id Code
/*  95 */ {kDL_ISO8583_ANS, 99,kDL_ISO8583_LLVAR  }, // Card Issuer Reference Data
/*  96 */ {kDL_ISO8583_B  ,999,kDL_ISO8583_LLLVAR }, // Key Management Data
/*  97 */ {kDL_ISO8583_XN , 21,kDL_ISO8583_FIXED  }, // Amount, Net Reconciliation
/*  98 */ {kDL_ISO8583_ANS, 25,kDL_ISO8583_FIXED  }, // Payee
/*  99 */ {kDL_ISO8583_AN , 11,kDL_ISO8583_LLVAR  }, // Settlement Inst Id Code
/* 100 */ {kDL_ISO8583_N  , 11,kDL_ISO8583_LLVAR  }, // Receiving Inst Id Code
/* 101 */ {kDL_ISO8583_ANS, 99,kDL_ISO8583_LLVAR  }, // File Name
/* 102 */ {kDL_ISO8583_ANS, 28,kDL_ISO8583_LLVAR  }, // Account Id 1
/* 103 */ {kDL_ISO8583_ANS, 28,kDL_ISO8583_LLVAR  }, // Account Id 2
/* 104 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Txn Description
/* 105 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for ISO use
/* 106 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for ISO use
/* 107 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for ISO use
/* 108 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for ISO use
/* 109 */ {kDL_ISO8583_ANS, 144,kDL_ISO8583_LLLVAR}, // Reconciliation fee amounts credit
/* 110 */ {kDL_ISO8583_ANS, 144,kDL_ISO8583_LLLVAR}, // Reconciliation fee amounts debit
/* 111 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for private use
/* 112 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for private use
/* 113 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for private use
/* 114 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for private use
/* 115 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for private use
/* 116 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for National use
/* 117 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for National use
/* 118 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for National use
/* 119 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for National use
/* 120 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for National use
/* 121 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for National use
/* 122 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for National use
/* 123 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for Private use
/* 124 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for Private use
/* 125 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for Private use
/* 126 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for Private use
/* 127 */ {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR}, // Reserved for Private use
/* 128 */ {kDL_ISO8583_B  ,  4,kDL_ISO8583_FIXED  }  // MAC field
};

#endif /* defined(ISO8583_FieldHandler_) */
