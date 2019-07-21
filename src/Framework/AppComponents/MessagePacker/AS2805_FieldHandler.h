//  AS2805_FieldHandler.h
//  VrX
//
//  Created by Iyappan Arunachalam on 5/4/14.
//
//

#ifndef AS2805_FieldHandler_
#define AS2805_FieldHandler_

#include "iso8583/dl_iso8583.h"
#include "iso8583/defs/dl_AS2805_defs_2003.h"


// gets the specified handler
DL_ISO8583_MSG_HANDLER *AS2805_DEFS_2003_GetHandler ( DL_ISO8583_MSG_FIELD_DEF* _ptrFieldDef );

/******************************************************************************/

static DL_ISO8583_FIELD_DEF _AS2805_2003_fields[] = {
/*   0 */ {kDL_ISO8583_N  ,  4,kDL_ISO8583_FIXED  }, // Message Type Indicator
/*   1 */ {kDL_ISO8583_BMP, 16,kDL_ISO8583_CONTVAR}, // Bitmap
/*   2 */ {kDL_ISO8583_N  , 19,kDL_ISO8583_LLVAR  }, // Primary Account Number
/*   3 */ {kDL_ISO8583_N ,  6,kDL_ISO8583_FIXED  }, // Transacrion type code
/*   4 */ {kDL_ISO8583_N  , 12,kDL_ISO8583_FIXED  }, // Amount, Txn - not same as iso8583
/*   5 */ {kDL_ISO8583_N  , 12,kDL_ISO8583_FIXED  }, // Amount, Settlement
/*   6 */ {kDL_ISO8583_N  , 12,kDL_ISO8583_FIXED  }, // Amount, Cardholder Billing
/*   7 */ {kDL_ISO8583_N  , 10,kDL_ISO8583_FIXED  }, // Date and Time, Transmission - MMDDhhmmss
/*   8 */ {kDL_ISO8583_N  ,  8,kDL_ISO8583_FIXED  }, // Amount, Cardholder Billing Fee
/*   9 */ {kDL_ISO8583_N  ,  8,kDL_ISO8583_FIXED  }, // Conversion Rate, Reconciliation / Conversion rate, Settlement
/*  10 */ {kDL_ISO8583_N  ,  8,kDL_ISO8583_FIXED  }, // Conversion Rate, Cardholder Billing
/*  11 */ {kDL_ISO8583_N  ,  6,kDL_ISO8583_FIXED  }, // Systems Trace Audit Number
/*  12 */ {kDL_ISO8583_N  ,  12,kDL_ISO8583_FIXED  }, // Date and Time, Local Txn
/*  13 */ {kDL_ISO8583_N  ,  4,kDL_ISO8583_FIXED  }, // Date, Effective / Date, Local transaction - MMDD
/*  14 */ {kDL_ISO8583_N  ,  4,kDL_ISO8583_FIXED  }, // Date, Expiration / YYMM
/*  15 */ {kDL_ISO8583_N  ,  4,kDL_ISO8583_FIXED  }, // Date, Settlement - MMDD
/*  16 */ {kDL_ISO8583_N  ,  4,kDL_ISO8583_FIXED  }, // Date, Conversion
/*  17 */ {kDL_ISO8583_N  ,  4,kDL_ISO8583_FIXED  }, // Date, Capture --MMDD
/*  18 */ {kDL_ISO8583_N,    4,kDL_ISO8583_FIXED  }, // Merchant's type - D
/*  19 */ {kDL_ISO8583_N  ,  3,kDL_ISO8583_FIXED  }, // Country Code, Acquiring Inst
/*  20 */ {kDL_ISO8583_N  ,  3,kDL_ISO8583_FIXED  }, // Country Code, Primary Account Number
/*  21 */ {kDL_ISO8583_N,    3,kDL_ISO8583_FIXED  }, // Forwarding institution country code -
/*  22 */ {kDL_ISO8583_B  ,  8,kDL_ISO8583_FIXED  }, // Point of service entry mode -
/*  23 */ {kDL_ISO8583_N  ,  3,kDL_ISO8583_FIXED  }, // Card Sequence Number
/*  24 */ {kDL_ISO8583_N  ,  3,kDL_ISO8583_FIXED  }, // Network international identifier - 
/*  25 */ {kDL_ISO8583_N  ,  4,kDL_ISO8583_FIXED  }, // Point of service condition code - 
/*  26 */ {kDL_ISO8583_N  ,  4,kDL_ISO8583_FIXED  }, // Point of service PIN capture code - 
/*  27 */ {kDL_ISO8583_N ,   1,kDL_ISO8583_FIXED  }, // Authorisation identification response length - 
/*  28 */ {kDL_ISO8583_N  ,  6,kDL_ISO8583_FIXED  }, // Amount, Transaction fee - 
/*  29 */ {kDL_ISO8583_N  ,  3,kDL_ISO8583_FIXED  }, // Amount, Settlement fee -
/*  30 */ {kDL_ISO8583_N  , 24,kDL_ISO8583_FIXED  }, // Amount, Transaction processing fee -
/*  31 */ {kDL_ISO8583_ANS,999,kDL_ISO8583_LLVAR  }, // Amount, Settlement processing fee - 
/*  32 */ {kDL_ISO8583_N  , 11,kDL_ISO8583_LLVAR  }, // Acquirer Inst Id Code
/*  33 */ {kDL_ISO8583_N  , 11,kDL_ISO8583_LLVAR  }, // Forwarding Inst Id Code
/*  34 */ {kDL_ISO8583_NS , 28,kDL_ISO8583_LLVAR  }, // Primary Account Number (PAN) , Extended - D
/*  35 */ {kDL_ISO8583_AZ  , 37,kDL_ISO8583_LLVAR  }, // Track 2 Data - D
/*  36 */ {kDL_ISO8583_NS  ,104,kDL_ISO8583_LLVAR }, // Track 3 Data
/*  37 */ {kDL_ISO8583_ANP, 12,kDL_ISO8583_FIXED  }, // Retrieval Reference Number
/*  38 */ {kDL_ISO8583_ANP,  6,kDL_ISO8583_FIXED  }, // Authorisation identification response - D
/*  39 */ {kDL_ISO8583_N  ,  3,kDL_ISO8583_FIXED  }, // Response code - 
/*  40 */ {kDL_ISO8583_N  ,  3,kDL_ISO8583_FIXED  }, //  Service restriction code - 
/*  41 */ {kDL_ISO8583_ANS,   8,kDL_ISO8583_FIXED  }, // Card Acceptor Terminal Id
/*  42 */ {kDL_ISO8583_ANS,  15,kDL_ISO8583_FIXED  }, // Card Acceptor Id Code
/*  43 */ {kDL_ISO8583_ANS,  99,kDL_ISO8583_LLVAR}, // Card Acceptor Name/Location
/*  44 */ {kDL_ISO8583_ANS,  99,kDL_ISO8583_LLVAR}, // Additional Response Data
/*  45 */ {kDL_ISO8583_ANS, 76,kDL_ISO8583_LLVAR  }, // Track 1 Data
/*  46 */ {kDL_ISO8583_ANS,204,kDL_ISO8583_LLLVAR }, // Additional Data - ISO
/*  47 */ {kDL_ISO8583_ANS,999,kDL_ISO8583_LLLVAR }, // Additional Data - National
/*  48 */ {kDL_ISO8583_ANSB,999,kDL_ISO8583_LLLVAR }, // Additional Data - Private
/*  49 */ {kDL_ISO8583_N,    3,kDL_ISO8583_FIXED  }, // Currency code, Transaction -
/*  50 */ {kDL_ISO8583_N,    3,kDL_ISO8583_FIXED  }, // Currency code, Settlement - 
/*  51 */ {kDL_ISO8583_AN,    3,kDL_ISO8583_FIXED  }, // Currency code, Cardholder billing -
/*  52 */ {kDL_ISO8583_B  , 8,kDL_ISO8583_FIXED  }, // Personal Id Number (PIN) Data
/*  53 */ {kDL_ISO8583_B  , 48,kDL_ISO8583_LLVAR  }, // Security Related Control Information
/*  54 */ {kDL_ISO8583_AZ, 120,kDL_ISO8583_LLLVAR }, // Amounts, Additional
/*  55 */ {kDL_ISO8583_B,999,kDL_ISO8583_LLLVAR }, // Reserved for ISO use
/*  56 */ {kDL_ISO8583_AZ,   35,kDL_ISO8583_LLVAR }, // Reserved for ISO use
/*  57 */ {kDL_ISO8583_N  , 3,kDL_ISO8583_FIXED  }, // Amount cash - D
/*  58 */ {kDL_ISO8583_N  , 11,kDL_ISO8583_LLVAR  }, // Ledger balance - D
/*  59 */ {kDL_ISO8583_ANS,   255,kDL_ISO8583_LLLVAR}, // Account balance, Cleared funds
/*  60 */ {kDL_ISO8583_ANS, 999,kDL_ISO8583_LLLVAR }, // Reserved for private use
/*  61 */ {kDL_ISO8583_ANS,999,kDL_ISO8583_LLLVAR }, // Reserved for private use
/*  62 */ {kDL_ISO8583_N,   5,kDL_ISO8583_LLLVAR }, // Reserved for Private use
/*  63 */ {kDL_ISO8583_B,   8,kDL_ISO8583_FIXED }, // Reserved for Private use
/*  64 */ {kDL_ISO8583_B  , 8,kDL_ISO8583_FIXED  }, // Message authentication code field -
/*  65 */ {kDL_ISO8583_B  , 8,kDL_ISO8583_FIXED  }, // Reserved for ISO use
/*  66 */ {kDL_ISO8583_ANS,204,kDL_ISO8583_LLLVAR }, // Settlement code - D
/*  67 */ {kDL_ISO8583_N  ,  2,kDL_ISO8583_FIXED  }, // Extended Payment Data
/*  68 */ {kDL_ISO8583_N ,   3,kDL_ISO8583_FIXED  }, // Receiving institution country code -
/*  69 */ {kDL_ISO8583_N,    3,kDL_ISO8583_FIXED  }, // Settlement institution country code -
/*  70 */ {kDL_ISO8583_N  ,  3,kDL_ISO8583_FIXED  }, // Network management information code -
/*  71 */ {kDL_ISO8583_N,    8,kDL_ISO8583_FIXED  }, // Message number - D
/*  72 */ {kDL_ISO8583_ANSB,    999,kDL_ISO8583_LLLVAR  }, // Message number, Last - 
/*  73 */ {kDL_ISO8583_N  ,  6,kDL_ISO8583_FIXED  }, // Date, Action - YYMMDD
/*  74 */ {kDL_ISO8583_N  , 10,kDL_ISO8583_FIXED  }, // Credits, Number - 
/*  75 */ {kDL_ISO8583_N  , 10,kDL_ISO8583_FIXED  }, // Credits, Reversal amount -
/*  76 */ {kDL_ISO8583_N,   10,kDL_ISO8583_FIXED  }, // Debits, Number - D
/*  77 */ {kDL_ISO8583_N,   10,kDL_ISO8583_FIXED  }, // Debits, Reversal number -
/*  78 */ {kDL_ISO8583_N,   10,kDL_ISO8583_FIXED  }, // Transfers, Number -
/*  79 */ {kDL_ISO8583_N,   10,kDL_ISO8583_FIXED  }, // Transfers, Reversal number -
/*  80 */ {kDL_ISO8583_N,   10,kDL_ISO8583_FIXED  }, // Inquiries, Number -
/*  81 */ {kDL_ISO8583_N,   10,kDL_ISO8583_FIXED  }, // Authorizations, Number -
/*  82 */ {kDL_ISO8583_N,   10,kDL_ISO8583_FIXED  }, // Credits, Procesing fee amount
/*  83 */ {kDL_ISO8583_N,   10,kDL_ISO8583_FIXED  }, // Credits, Transaction fee amount - 
/*  84 */ {kDL_ISO8583_N,   10,kDL_ISO8583_FIXED  }, // Debits, Processing fee amount - 
/*  85 */ {kDL_ISO8583_N,   10,kDL_ISO8583_FIXED  }, // Debits, Transaction fee amount - 
/*  86 */ {kDL_ISO8583_N,   16,kDL_ISO8583_FIXED  }, // Credits, Amount - 
/*  87 */ {kDL_ISO8583_N,   16,kDL_ISO8583_FIXED  }, // Credits, Reversal amount - 
/*  88 */ {kDL_ISO8583_N,   16,kDL_ISO8583_FIXED  }, // Debits, Amount - 
/*  89 */ {kDL_ISO8583_N,   16,kDL_ISO8583_FIXED  }, // Debits, Reversal amount - 
/*  90 */ {kDL_ISO8583_N,   10,kDL_ISO8583_FIXED  }, // Original data elements -
/*  91 */ {kDL_ISO8583_N,   3,kDL_ISO8583_FIXED  }, // File update code -
/*  92 */ {kDL_ISO8583_N,   3,kDL_ISO8583_FIXED  }, // File security code - 
/*  93 */ {kDL_ISO8583_N  , 11,kDL_ISO8583_FIXED  }, // Response indicator - 
/*  94 */ {kDL_ISO8583_N  , 11,kDL_ISO8583_FIXED  }, // Service indicator - 
/*  95 */ {kDL_ISO8583_ANS,  99,kDL_ISO8583_LLVAR  }, // Replacement amount - 
/*  96 */ {kDL_ISO8583_B  , 999,kDL_ISO8583_LLLVAR  }, // Message security code - 
/*  97 */ {kDL_ISO8583_XN , 18,kDL_ISO8583_FIXED  }, // Amount, Net settlement - 
/*  98 */ {kDL_ISO8583_ANS, 25,kDL_ISO8583_LLVAR  }, // Payee
/*  99 */ {kDL_ISO8583_N ,  11,kDL_ISO8583_LLVAR  }, // Settlement Inst Id Code
/* 100 */ {kDL_ISO8583_N  , 11,kDL_ISO8583_LLVAR  }, // Receiving Inst Id Code
/* 101 */ {kDL_ISO8583_ANS, 17,kDL_ISO8583_LLVAR  }, // File Name
/* 102 */ {kDL_ISO8583_ANS, 28,kDL_ISO8583_LLVAR  }, // Account Id 1
/* 103 */ {kDL_ISO8583_ANS, 28,kDL_ISO8583_LLVAR  }, // Account Id 2
/* 104 */ {kDL_ISO8583_ANS,100,kDL_ISO8583_LLLVAR}, // Txn Description
/* 105 */ {kDL_ISO8583_N, 16,kDL_ISO8583_FIXED}, // Reserved for ISO use
/* 106 */ {kDL_ISO8583_N, 16,kDL_ISO8583_FIXED}, // Reserved for ISO use
/* 107 */ {kDL_ISO8583_N, 10,kDL_ISO8583_FIXED}, // Reserved for ISO use
/* 108 */ {kDL_ISO8583_N, 10,kDL_ISO8583_FIXED}, // Reserved for ISO use
/* 109 */ {kDL_ISO8583_ANS, 84,kDL_ISO8583_LLVAR}, // Reserved for ISO use
/* 110 */ {kDL_ISO8583_ANS, 84,kDL_ISO8583_LLVAR}, // Reserved for ISO use
/* 111 */ {kDL_ISO8583_ANS,999,kDL_ISO8583_LLLVAR}, // Reserved for ISO use
/* 112 */ {kDL_ISO8583_ANS,999,kDL_ISO8583_LLLVAR}, // Reserved for National use
/* 113 */ {kDL_ISO8583_ANS,999,kDL_ISO8583_LLLVAR}, // Reserved for National use
/* 114 */ {kDL_ISO8583_ANS,999,kDL_ISO8583_LLLVAR}, // Reserved for National use
/* 115 */ {kDL_ISO8583_ANS,999,kDL_ISO8583_LLLVAR}, // Reserved for National use
/* 116 */ {kDL_ISO8583_ANS,999,kDL_ISO8583_LLLVAR}, // Reserved for National use
/* 117 */ {kDL_ISO8583_ANS,999,kDL_ISO8583_LLLVAR}, // Card status update code - 
/* 118 */ {kDL_ISO8583_ANS,999,kDL_ISO8583_LLLVAR}, // Cash, Total number - 
/* 119 */ {kDL_ISO8583_ANS,999,kDL_ISO8583_LLLVAR}, // Cash, Total amount - 
/* 120 */ {kDL_ISO8583_ANS,999,kDL_ISO8583_LLLVAR}, // Reserved for Private use
/* 121 */ {kDL_ISO8583_ANS,999,kDL_ISO8583_LLLVAR}, // Reserved for Private use
/* 122 */ {kDL_ISO8583_ANS,999,kDL_ISO8583_LLLVAR}, // Reserved for Private use
/* 123 */ {kDL_ISO8583_ANS,999,kDL_ISO8583_LLLVAR}, // Reserved for Private use
/* 124 */ {kDL_ISO8583_ANS,999,kDL_ISO8583_LLLVAR}, // Reserved for Private use
/* 125 */ {kDL_ISO8583_ANS,999,kDL_ISO8583_LLLVAR}, // Reserved for Private use
/* 126 */ {kDL_ISO8583_ANS,999,kDL_ISO8583_LLLVAR}, // Reserved for Private use
/* 127 */ {kDL_ISO8583_ANS,999,kDL_ISO8583_LLLVAR}, // Reserved for Private use
/* 128 */ {kDL_ISO8583_B  ,  8,kDL_ISO8583_FIXED  }  // Message authentication code -
};

#endif /* defined(AS2805_FieldHandler_) */
