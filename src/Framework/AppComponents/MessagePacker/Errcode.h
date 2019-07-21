//  Errcode.h
//  VrX
//
//  Created by Iyappan Arunachalam on 5/4/14.
//
//
#ifdef _WE_DO_NOT_NEED_THIS
#ifndef __ERR_CODE
#define __ERR_CODE

/******************************************************************************/
//
// TYPES
//

#include "iso8583/dl_err.h"

/******************************************************************************/
//
// GENERIC ERROR CODES
//

#define k_iso8583_ERR_NONE						(DL_ERR)0
#define k_iso8583_ERR_OTHER						(DL_ERR)1
#define k_iso8583_ERR_NOT_IMPLEMENTED			(DL_ERR)2
#define k_iso8583_ERR_INVALID					(DL_ERR)3

#define k_AS2805_ERR_NONE						(DL_ERR)0
#define k_AS2805_ERR_OTHER						(DL_ERR)1
#define k_AS2805_ERR_NOT_IMPLEMENTED			(DL_ERR)2
#define k_AS2805_ERR_INVALID					(DL_ERR)3

#define k_ERR_ZERO_LENGTH_VALUE					(DL_ERR)4
#define k_ERR_MANDATORY_FIELD					(DL_ERR)5
#define k_ERR_MSG_NOTFOUND						(DL_ERR)6


/******************************************************************************/
#endif /* defined(__ERR_CODE) */
#endif
