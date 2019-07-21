/****************************************************************************
 *  Product:     InFusion Reference Application
 *  Company:     VeriFone
 *  Author:      GSS
 ****************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdbool.h>

#include <log/liblog.h>
#include "EMV/btlv.h"
#include "EMV/EMV_CT_Interface.h"
#include "EMV/EMV_CTLS_Interface.h"
#include "EMV/E2E_EMV_CT_Serialize.h"
#include "EMV/E2E_EMV_CTLS_Serialize.h"

//#include "HelperDemoConversions.h"
//#include "HelperDemoHWDependencies.h"
//#include "DemoForEMV.h"
//#include "DemoUI.h"
//#include "HelperUI.h"

#include "libvoy.h"

#include "DemoFrameworkCallback.h"

#ifdef _VRXEVO
#include "svc.h"
#include "svc_sec.h"
#else
#include "vault/pinentry.h"
#include "vficrypt.h"
#include "svcsec.h"
#include "ippleg.h"
#endif

/*********************************************************************/
/* Defines                                                           */
/*********************************************************************/

unsigned char callback_textID;

#define MAXPINLEN 12
#define MINPINLEN  4
#define MAXAPPS	   EMV_ADK_MAX_AIDSUPP // max number of applications
#ifndef EMV_PIN
#define EMV_PIN 0x0A
#endif

#ifndef POST_PROC_PIN
#define POST_PROC_PIN 0x0B
#endif

/* 1DES Session Key */
const char SessionKeyMS[] = { "1A2B3C4D5E6F0123"};  /* Key */

/* GISKE Data (3DES session key) */
const char giskeMS[] = { "A"            /* Version Number */
"0120"         /* Key Block Length */
"P0"           /* Key Usage - PIN Encryption */
"T"            /* Algorithm - Triple DES */
"3F947F94075AF45F8C550F14BB781356ECC81DDBB4D44CD0" /* Bytes 8 - 55 Encrypted */
"8DB9BD8CE616B16D"     /* Key Part 1 - Cleartext: 0123456789ABCDEF */
"5F87E4C7D5EE5CB4"     /* Key Part 2 - Cleartext: FEDCBA9876543210*/
"5E90C006D5026860"     /* Key Part 3 - Cleartext: FFFFFFFFFFFFFFFF*/
"C35ECDE1892F13D6"     /* MAC */
};


/**********************************************************************************
 **********************************************************************************
 *
 * This is the module, where callbacks from the EMV flow (during the EMV contact transaction)
 * are coded.
 * In general the EMV transaction can be handled in 3 steps:
 * 1. Application Selection
 * 2. Offline Part (up to 1st GAC)
 * 3. Online Post Processing (scripts + 2nd GAC)
 *
 * Anyhow there are several points where, the app needs to interact during the transactions.
 * The most important one is to handle the PIN entry, YOu will find sample code for it here
 * Others are coded in the Callback function and may be used as needed or simply stubbed if not needed
 * The
 *
 **********************************************************************************
 **********************************************************************************/

//unsigned char ucInputPIN(unsigned char pintype, unsigned char bypass,
//                         unsigned char* pucUnpredNb, unsigned char* pucPINResultData,
//                         unsigned short KeyLength, unsigned char* pucPINPublicKey,
//                         unsigned long ulPINPublicKeyExp);

/*PH*************************************************************************
 *  Function:      CallbackInit_OutTLV
 *
 *  Description:   initialize OutTLV
 *
 ****************************************************************************/
static void CallbackInit_OutTLV(unsigned char *pucReceive, unsigned short *psReceiveSize)
{
  if(pucReceive != NULL && *psReceiveSize >= 2)
  {
    memcpy(pucReceive, "\xF0\x00", 2);
    *psReceiveSize = 2;
  }
}

/**********************************************************************************
 **********************************************************************************
 *
 * This is the main and one and only callback function
 * Comments inside
 *
 **********************************************************************************
 **********************************************************************************/

/*****************************************************************************
 *  FrameworkEMVCallbackFunction
 *****************************************************************************/
/// @ingroup TLV_CALLBCK
/// @brief Common callback function:
///        send/receive TLV stream to/from calling application.
///
/// @author GSS R&D Germany
///
/// @n Tags for transport layer:
///    @li Callback function request: <tt> 91 01 </tt> (#CLA_CBCK_REQ, #INS_CBCK_FCT)
///    @li Data for card reader: <tt> 91 02 </tt> (#CLA_CBCK_REQ, #INS_CBCK_CRD)
///    @li Trace output: <tt> 91 FF </tt> (#CLA_CBCK_REQ, #INS_CBCK_TRACE)
///    @li Response: <tt> 92 </tt> (#CLA_CBCK_RESP)
///
/// @n Tags found in @c pucSend determine which callback function is meant (@ref CBCK_FCT_TAGS):
///    @li #TAG_BF01_CBK_MERCHINFO --> Merchant information during transaction
///    @li #TAG_BF02_CBK_AMOUNTCONF --> Amount confirmation
///    @li #TAG_BF03_CBK_LOG_HOTLIST --> Check if card is in hotlist and if a log for this card is available
///    @li #TAG_BF04_CBK_REDUCE_CAND --> Application Selection if more than one common candidate on the card
///    @li #TAG_BF05_CBK_DOM_APPS --> Optional function to handle domestic apps during EMV application processing
///    @li #TAG_BF06_CBK_LOCAL_CHECKS --> Optional local checks (and change of paramteres) after the step Read Records
///    @li #TAG_BF07_CBK_DCC -->  Dynamic Currency Change
///    @li #TAG_BF08_CBK_PIN --> PIN Entry handling
///    @li #TAG_BF09_CBK_CARDHOLDERINFO --> Cardholder information during transaction
///    @li #TAG_BF7F_CBK_TRACE --> Trace Output / detailed information
///
/// @param[in]  pucSend  ... TLV stream to send to calling application
/// @param[in]  sSendSize ... length of TLV stream to send to calling application
/// @param[out]  pucReceive ... TLV stream received from calling application
/// @param[in,out]  psReceiveSize ... input: size of buffer pucReceive points to; output: size of TLV stream received from calling application
///
void FrameworkEMVCallbackFunction(unsigned char *pucSend, unsigned short sSendSize, unsigned char *pucReceive, unsigned short *psReceiveSize, void* externalData)
{
  struct BTLVNode xBtlv;
  struct BTLVNode *node = NULL;
  int tag = 0;
  unsigned char init = 0;

  vBTLVInit(&xBtlv,NULL);

  // import TLV stream
  if((iBTLVImport(&xBtlv, pucSend, sSendSize, NULL, NULL) != 0)
     || ((node = pxBTLVFindTag(&xBtlv, pcBTLVTagStr(TAG_F0_EMV_TEMPLATE))) == NULL)
     || ((node = pxBTLVGetChild(node, 0)) == NULL))
  {
    // import of message failed or message contains no F0-tag
    init = 1;
  }

  if(init == 0)
  {
//    DBGF_TRACE("EMV TAG: %s", node->tcName);
    sscanf(node->tcName, "%X", &tag);

//    DBGF_TRACE("EMV TAG: %x", tag);
    switch(tag)
    {
/*
      // list all the tags for CT
      case TAG_BF01_CBK_MERCHINFO:
          DBGF_TRACE("EMV TAG CT %x %s", TAG_BF0A_CTLS_CBK_ENTER_PIN, "TAG_BF0A_CTLS_CBK_ENTER_PIN");
          init = 1;
          break;
      case TAG_BF02_CBK_AMOUNTCONF:
          DBGF_TRACE("EMV TAG CT %x %s", TAG_BF0A_CTLS_CBK_ENTER_PIN, "TAG_BF0A_CTLS_CBK_ENTER_PIN");
          init = 1;
          break;
      case TAG_BF03_CBK_LOG_HOTLIST:
          DBGF_TRACE("EMV TAG CT %x %s", TAG_BF0A_CTLS_CBK_ENTER_PIN, "TAG_BF0A_CTLS_CBK_ENTER_PIN");
          init = 1;
          break;
      case TAG_BF04_CBK_REDUCE_CAND:
          DBGF_TRACE("EMV TAG CT %x %s", TAG_BF0A_CTLS_CBK_ENTER_PIN, "TAG_BF0A_CTLS_CBK_ENTER_PIN");
          init = 1;
          break;
      case TAG_BF05_CBK_DOM_APPS:
          DBGF_TRACE("EMV TAG CT %x %s", TAG_BF0A_CTLS_CBK_ENTER_PIN, "TAG_BF0A_CTLS_CBK_ENTER_PIN");
          init = 1;
          break;
      case TAG_BF06_CBK_LOCAL_CHECKS:
          DBGF_TRACE("EMV TAG CT %x %s", TAG_BF0A_CTLS_CBK_ENTER_PIN, "TAG_BF0A_CTLS_CBK_ENTER_PIN");
          init = 1;
          break;
      case TAG_BF07_CBK_DCC:
          DBGF_TRACE("EMV TAG CT %x %s", TAG_BF0A_CTLS_CBK_ENTER_PIN, "TAG_BF0A_CTLS_CBK_ENTER_PIN");
          init = 1;
          break;
      case TAG_BF08_CBK_PIN:
          DBGF_TRACE("EMV TAG CT %x %s", TAG_BF0A_CTLS_CBK_ENTER_PIN, "TAG_BF0A_CTLS_CBK_ENTER_PIN");
          init = 1;
          break;
      case TAG_BF09_CBK_CARDHOLDERINFO:
          DBGF_TRACE("EMV TAG CT %x %s", TAG_BF0A_CTLS_CBK_ENTER_PIN, "TAG_BF0A_CTLS_CBK_ENTER_PIN");
          init = 1;
          break;
//      case TAG_BF0A_CBK_ENTER_PIN:
//          DBGF_TRACE("EMV TAG CT %x %s", TAG_BF0A_CTLS_CBK_ENTER_PIN, "TAG_BF0A_CTLS_CBK_ENTER_PIN");
//          break;
//      case TAG_BF7F_CBK_TRACE: same as in CTLS. case below
//      case TAG_BF13_CBK_RND: same as in CTLS. case below
//      case TAG_BF0C_CBK_CSN_ISVALID:
//          DBGF_TRACE("EMV TAG CT %x %s", TAG_BF0A_CTLS_CBK_ENTER_PIN, "TAG_BF0A_CTLS_CBK_ENTER_PIN");
//          break;
      case TAG_BF0D_CBK_PARTIAL_SEL_ALLOWED:
          DBGF_TRACE("EMV TAG CT %x %s", TAG_BF0A_CTLS_CBK_ENTER_PIN, "TAG_BF0A_CTLS_CBK_ENTER_PIN");
          init = 1;
          break;
      case TAG_BF11_CBK_BYP_DSCN:
          DBGF_TRACE("EMV TAG CT %x %s", TAG_BF0A_CTLS_CBK_ENTER_PIN, "TAG_BF0A_CTLS_CBK_ENTER_PIN");
          init = 1;
          break;

      // list all the tags for CTLS
//      case TAG_BF0A_CBK_ENTER_PIN:
      case TAG_BF0A_CTLS_CBK_ENTER_PIN:
          DBGF_TRACE("EMV TAG GEN %x %s", TAG_BF0A_CTLS_CBK_ENTER_PIN, "TAG_BF0A_CTLS_CBK_ENTER_PIN or TAG_BF0A_CBK_ENTER_PIN");
          init = 1;
          break;
      case TAG_BF0B_INIT_CALLBACK_THREAD:
          DBGF_TRACE("EMV TAG CTLS %x %s", TAG_BF0B_INIT_CALLBACK_THREAD, "TAG_BF0B_INIT_CALLBACK_THREAD");
          init = 1;
          break;
//      case case TAG_BF0C_CBK_CSN_ISVALID:
      case TAG_BF0C_CTLS_CBK_APP_SELECTED:
          DBGF_TRACE("EMV TAG ??? %x %s", TAG_BF0C_CTLS_CBK_APP_SELECTED, "TAG_BF0C_CTLS_CBK_APP_SELECTED or TAG_BF0C_CBK_CSN_ISVALID");
          init = 1;
          break;
      case TAG_BF0E_CBK_DATA_EXCHANGE:
          DBGF_TRACE("EMV TAG CTLS %x %s", TAG_BF0E_CBK_DATA_EXCHANGE, "TAG_BF0E_CBK_DATA_EXCHANGE");
          init = 1;
          break;
      case TAG_BF0F_EXIT_CALLBACK_THREAD:
          DBGF_TRACE("EMV TAG CTLS %x %s", TAG_BF0F_EXIT_CALLBACK_THREAD, "TAG_BF0F_EXIT_CALLBACK_THREAD");
          init = 1;
          break;
//      case TAG_BF10_CTLS_CBK_LEDS:
      case TAG_BF12_CBK_MODIFY_CAND:
          DBGF_TRACE("EMV TAG CTLS %x %s", TAG_BF12_CBK_MODIFY_CAND, "TAG_BF12_CBK_MODIFY_CAND");
          init = 1;
          break;
      case TAG_BF13_CBK_RND:
          DBGF_TRACE("EMV TAG GEN %x %s", TAG_BF13_CBK_RND, "TAG_BF13_CBK_RND");
          init = 1;
          break;
//      case TAG_BF14_CBK_TEXT_DISPLAY:
      case TAG_BF15_CBK_CARD_TAPPED:
          DBGF_TRACE("EMV TAG CTLS %x %s", TAG_BF15_CBK_CARD_TAPPED, "TAG_BF15_CBK_CARD_TAPPED");
          init = 1;
          break;
//      case TAG_BF7F_CTLS_CBK_TRACE:
*/
      case TAG_BF10_CTLS_CBK_LEDS:
        {
          DBGF_TRACE("EMV TAG CTLS %x %s", TAG_BF10_CTLS_CBK_LEDS, "TAG_BF10_CTLS_CBK_LEDS");
          unsigned char leds;

          iBTLVExtractTag(node,pcBTLVTagStr(0xC8),&leds, sizeof(leds));

          DBGF_TRACE("!!!!!!!!!!!!!! HERE WE ARE - LED: (%#.2x)", leds);

//          guiSetLeds(leds);
        }
        init = 1;
        break;


      case TAG_BF14_CBK_TEXT_DISPLAY:
        {
          DBGF_TRACE("EMV TAG CTLS %x %s", TAG_BF14_CBK_TEXT_DISPLAY, "TAG_BF14_CBK_TEXT_DISPLAY");

          iBTLVExtractTag(node,pcBTLVTagStr(TAG_DF8F12_DISPLAY_TEXT),&callback_textID, sizeof(callback_textID));

          DBGF_TRACE("Callback Text for Retap: (%#.2x)", callback_textID);

       // DO NOT USE UI for display since techselecetion is done using UI --> tech selection checks global "callback_textID"
        }
        init = 1;
        break;

    // Callback for Trace
      case TAG_BF7F_CBK_TRACE:
        {
//          DBGF_TRACE("EMV TAG GEN %x %s", TAG_BF7F_CBK_TRACE, "TAG_BF7F_CBK_TRACE");
          struct BTLVNode *x = NULL;
          char *str = NULL;

          if((x = pxBTLVFindTag(node, pcBTLVTagStr(TAG_TRACE))) != NULL)
          {
            str = (char*) malloc(x->uSize + 1);
            if(str)
            {
              memcpy(str, x->pucData, x->uSize);
              str[x->uSize] = 0x00;
              DBGF_TRACE("EMV TRACE: %s", str);
              free(str);
            }
          }
          init = 1;
          break;
        }

      default:
        init = 1;
        break;
    }
  }

  if(init == 0)
  {
    // export TLV stream
    if((*psReceiveSize = iBTLVExport(&xBtlv, pucReceive, *psReceiveSize)) <= 0)
    {
      // export of message failed
      init = 1;
    }
  }

  vBTLVClear(&xBtlv);

  if(init != 0)
  {
    CallbackInit_OutTLV(pucReceive, psReceiveSize);
  }

  return;
}

// callabck in PIN callback
unsigned char _EMVADK_cbk_duringPINinput(void)
{
  if(EMV_CT_SmartDetect(0) != EMV_ADK_SMART_STATUS_OK)
  {
     DBGF_TRACE("--> WHERE IS THE CARD ???????");
     return(true);
  }

  return(false);
}

