/*
 * VSS_3DES.cpp
 *
 *  Created on: Sep 27, 2017
 *      Author: Hisham Zaher
 */



#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>

#include <string.h>
#include <sstream>
#include <iomanip>
#include <svc.h>
#include <svc_sec.h>
#include <svctxo.h>
#include <log/liblog.h> // ADK Logging
#include <html/gui.h>
#include <log/liblog.h> // ADK Logging

#include "../utilities/util.h"

#include <emv/EMV_CT_Interface.h>

using namespace std;
using namespace vfigui;


typedef std::map<std::string, std::string> UIParams;
typedef unsigned char (*guiCallbackT)(void);
typedef struct {
  unsigned char  ucPinAlgo;
  unsigned char  ucAutoEnter;
  unsigned char  ucClearAll;
  unsigned long  ulEchoChar;
  unsigned long  ulBypassKey;
  long           lTimeoutMs;
  guiCallbackT	 callback;
  char           *amount;
  char           *currency;
} guiPinParam;
guiCallbackT guiCb = NULL;
bool guiCallback(void *data) {
  if (guiCb != NULL) {
    return guiCb() == 0 ? true : false;
  }
  return true;
}






#define ENTER_PIN_MESSAGE "Enter onlinePIN"



#ifndef EMV_PIN
#define EMV_PIN 0x0A
#endif

#ifndef POST_PROC_PIN
#define POST_PROC_PIN 0x0B
#endif

#define VSS_NAME    "DEMOv1.0"
#define VSS_SUBDEV  5


#define VSS_LDMK    0x10
#define VSS_LDWK    0x11
#define VSS_ENCPIN  0x12

//01234567890123456789ABCDEFABCDEF
unsigned char MKEY[16] =
 {0x01,0x23,0x45,0x67,0x89,0x01,0x23,0x45,0x67,0x89,0xAB,0xCD,0xEF,0xAB,0xCD,0xEF};

//670f 9de0 4244 4bda afb5 f456 02a3 2a25
unsigned char WKEY[16] =
 {0x67,0x0F,0x9D,0xE0,0x42,0x44,0x4B,0xDA,0xAF,0xB5,0xF4,0x56,0x02,0xA3,0x2A,0x25};


#define CLEAR_KLK    "\xD9\x2B\xE1\x01\x56\xDE\x72\x33\xF6\xB5\x0C\x44\x37\x20\x93\xF5"
// D92BE10156DE7233  F6B50C44372093F5
#define KLK_ENC      "\xA1\xD8\xF0\xD8\x82\x94\x16\x33\x71\x9C\x21\x9A\x3F\x38\xAA\xA4"
// A1D8F0D882941633  719C219A3F38AAA4

unsigned char PAN[9];

unsigned char szPAN[20];

// ====================================================================================================================
unsigned char PINinputCallback(void)
{
  return(false);
}

//===========================================================================================================
int inGUIInputAction(int inOption, const char *szTitle, char *szAux, char *szResult, int inLength)
{
	int hasTouch;
	int displayHeight;
	int inResult = 0;
	vector<string> value(1);
	int prev_timeout = 0;

	uiGetPropertyInt(UI_DEVICE_SUPPORTS_TOUCH, &hasTouch);
	uiGetPropertyInt(UI_DEVICE_HEIGHT, &displayHeight);

//	switch(inOption) {
//	case DISPLAYMESSAGE:
//		if (szAux !=NULL)
//			uiDisplay(string("<p align='center' style='background-color:white;color:black'>" + string(szTitle) + "<br/><br/></p><p align='center' style='background-color:blue;color:white'>" + string(szAux) + "<br><span style='color:#ff0000'></center></p>"));
//		else
//			uiDisplay(string("<p align='center' style='background-color:blue;color:white'>" + string(szTitle) + "</p>"));
//		break;
//
//	case AMOUNTINUTOPTION:
//		uiSetPropertyString(UI_PROP_DECIMAL_SEPARATOR,".");		// set some properties for formatted display.  Note that this can be done just once.
//		uiSetPropertyString(UI_PROP_THOUSANDS_SEPARATOR,",");
//		value[0]="0";
//		do{
//			inResult = uiInput("input",value, "<p align='center' style='background-color:blue;color:white'>" + string(szTitle) + "</p><p align='center' style='background-color:white;color:black'><br/><br/><center><input type='number' precision='2' prefix='$'></center></p>");
//		}while(atol(value[0].c_str())==0);
//		if (inResult==0){
//			memset(szResult,0,inLength);
//			memcpy(szResult, value[0].c_str(), strlen(value[0].c_str()));
//		}
//		else
//			return -1;
//		break;

//	case PININPUTOPTION:{
		UIParams values;
		map<string,string>::iterator i;
		int digits;

		values.clear();
		values["msgPIN"] = szTitle;
		values["amount"] = "";
		while ((inResult = uiInvokeURL(values, "EnterPin.html", &guiCallback, NULL)) == UI_ERR_PERMISSION){
		    usleep(10000);
		}
		switch (inResult) {
					case vfigui::UI_ERR_OK:
						for (i = values.begin(); i != values.end(); ++i) {
							if (!strcmp(i->first.c_str(), "pin")) {
								break;
							}
				        }
				        if (i == values.end()) {
				        	return EMV_CT_PIN_INPUT_OTHER_ERR;
				        }
				        if (std::sscanf(i->second.c_str(), "%d", &digits) == 1) {
				        	return EMV_CT_PIN_INPUT_OKAY;
				        }
				        if (!strcmp(i->second.c_str(), "bypass")) {
				        	return EMV_CT_PIN_INPUT_BYPASS;
				        }
				        if (!strcmp(i->second.c_str(), "cancel")) {
				        	return EMV_CT_PIN_INPUT_ABORT;
				        }
				        return EMV_CT_PIN_INPUT_OTHER_ERR;
					case vfigui::UI_ERR_TIMEOUT:
						return EMV_CT_PIN_INPUT_TIMEOUT;
				    case vfigui::UI_ERR_ABORT:
				    case vfigui::UI_ERR_CANCELLED:
				        return EMV_CT_PIN_INPUT_ABORT;
				    default:
				        return EMV_CT_PIN_INPUT_OTHER_ERR;
				}

//	}
//	case CONFIRMAMOUNTOPTION:{
//		UIParams values;
//
//		values.clear();
//		values["title"] = szTitle;
//		values["text"] = szAux;
//		uiGetPropertyInt(UI_PROP_TIMEOUT, &prev_timeout);
//		uiSetPropertyInt(UI_PROP_TIMEOUT, GENERALTIMEOUT * 1000);
//		while ((inResult = uiInvokeURL(values, "helper_message_ok_cancel.html")) == UI_ERR_PERMISSION){
//			usleep(10000);
//		}
		uiSetPropertyInt(UI_PROP_TIMEOUT, prev_timeout);
		return inResult;
//		}
//	}
	return 0;
}

// ====================================================================================================================
unsigned char UIEnterPin(guiPinParam *pinParam)
{
  int inResult;
  UIParams values;
  map<string,string>::iterator i;
  char pchPINResult[9];

  guiCb = pinParam->callback;
  // set properties
  uiSetPropertyInt(UI_PROP_PIN_ALGORITHM, (int) pinParam->ucPinAlgo);
  uiSetPropertyInt(UI_PROP_PASSWORD_CHAR, (int) pinParam->ulEchoChar);
  uiSetPropertyInt(UI_PROP_PIN_AUTO_ENTER, (int) pinParam->ucAutoEnter);
  uiSetPropertyInt(UI_PROP_PIN_BYPASS_KEY, (int) pinParam->ulBypassKey);
  uiSetPropertyInt(UI_PROP_PIN_CLEAR_ALL, (int) pinParam->ucClearAll);
  uiSetPropertyInt(UI_PROP_TIMEOUT, (int) pinParam->lTimeoutMs);


  memset(pchPINResult, 0, sizeof(pchPINResult));
  inResult=inGUIInputAction(0, ENTER_PIN_MESSAGE, pinParam->amount, NULL, 0);
  LOGF_TRACE("----------inGUIInputAction: %d",inResult);
  return inResult;
}


// ====================================================================================================================

unsigned char ucInputPIN( unsigned char bypass)
{
  unsigned char ucResult;
  unsigned long BypassKey = 0;
  guiPinParam pinParam;


  if(bypass){
	  LOGF_TRACE("----------start PIN entry: Bypass active: YES");
	  BypassKey = 13; // Bypass activated with Enter Key 0 digits
  }
  else{
	  LOGF_TRACE("----------start PIN entry: Bypass active: NO");
	  BypassKey = 0;
  }

  pinParam.ucPinAlgo = POST_PROC_PIN;
  pinParam.ucAutoEnter = 0;
  pinParam.ucClearAll = 0;
  pinParam.ulEchoChar = '*';
  pinParam.ulBypassKey = BypassKey;
  pinParam.lTimeoutMs = 15 * 1000;
  pinParam.callback = PINinputCallback;
  pinParam.currency = "$";

	ucResult = UIEnterPin(&pinParam);
	LOGF_TRACE("----------UIEnterPin returned: %d ===", ucResult);

    if(ucResult == EMV_CT_PIN_INPUT_BYPASS)
    	LOGF_TRACE("----------PIN Bypass from customer");

    if(ucResult != EMV_CT_PIN_INPUT_OKAY){
		LOGF_TRACE("----------PIN NOK");
    	return(ucResult);
	}

	return ucResult;
} // ucInputPIN


/*
;|=========================================================================+
;| FUNCTION   | int load_master_key(int key_index, unsigned char *key)
;|------------+-------------------------------------------------------------
;| DESCRIPTION| Loads a a master key in the specified VSS key slot.
;|------------+-------------------------------------------------------------
;| PARAMETERS | key_index: key slot index
;|            | key:       pointer to 16-byte key buffer
;|------------+-------------------------------------------------------------
;| EXIT       | 0: success
;|            | >0: index out of range
;|            | <0: system error
;|------------+-------------------------------------------------------------
;| COMMENTS   |
;|=========================================================================+
*/
int load_master_key(int key_index, unsigned char *key)
{
 unsigned char buffer[17];
 unsigned short us;
 int ret;

    buffer[0] = (unsigned char)key_index;
    std::memcpy(buffer+1, key, 16);
    ret = iPS_ExecuteScript(VSS_SUBDEV, VSS_LDMK, 17, buffer, 0, &us, buffer);
    return ret;
}

/*
;|=========================================================================+
;| FUNCTION   | int load_working_key(int key_index, unsigned char *key)
;|------------+-------------------------------------------------------------
;| DESCRIPTION| Decrypts the working key using the specified master key and
;|            | stores the decrypted working key in the current key location
;|------------+-------------------------------------------------------------
;| PARAMETERS | key_index: master key slot index
;|            | key:       pointer to 16-byte encrypted working key
;|------------+-------------------------------------------------------------
;| EXIT       | 0: success
;|            | >0: index out of range or key not loaded.
;|            | <0: system error
;|------------+-------------------------------------------------------------
;| COMMENTS   |
;|=========================================================================+
*/
int load_working_key(int key_index, unsigned char *key)
{
 unsigned char buffer[17];
 unsigned short us;
 int ret;

    buffer[0] = (unsigned char)key_index;
    std::memcpy(buffer+1, key, 16);
    ret = iPS_ExecuteScript(VSS_SUBDEV, VSS_LDWK, 17, buffer, 0, &us, buffer);
    return ret;
}



/*
;|=========================================================================+
;| FUNCTION   | int get_enc_PIN (unsigned char *pan, unsigned char *encpin)
;|------------+-------------------------------------------------------------
;| DESCRIPTION| Collects key presses through a PIN session and calls the
;|            | specified VSS macro command.
;|------------+-------------------------------------------------------------
;| PARAMETERS | pan: pointer to 8-byte formatted primary account number
;|------------+-------------------------------------------------------------
;| EXIT       | 0: success
;|            | -1: PIN collection aborted by user
;|            | >0: VSS macro execution error
;|            | <-1: system error
;|------------+-------------------------------------------------------------
;| COMMENTS   |
;|=========================================================================+
*/
int get_enc_PIN (unsigned char *pan, unsigned char *encpin)
{
 unsigned char buffer[21];
 unsigned short us;
 int ret;
 memset(buffer,0,sizeof(buffer));
 std::memcpy(buffer, pan, 8);
 ret=ucInputPIN(1);

 LOGF_TRACE("get_enc_PIN ucInputPIN ->ret:%d",ret);
 if(ret==EMV_CT_PIN_INPUT_OKAY)
   {

	 LOGF_TRACE("get_enc_PIN iPS_ExecuteScript ->PIN encryption result:%d",iPS_ExecuteScript(VSS_SUBDEV, VSS_ENCPIN, 8, buffer, 8, &us, encpin));

   }
  return ret;

}

/**************************************************************************
 vdUTL_AscToHex
 --------------------------------------------------------------------------
 Converts a string of ascii digits into outp buffer in HEX form.
 iLength = length of source

 "0123ABCD"  -> 0x01,0x23,0xAB,0xCD
 "90123ABCD" -> 0x09,0x01,0x23,0xAB,0xCD

 Return:
 **************************************************************************/
void vdUTL_AscToHex (unsigned char *outp, unsigned char *inp, int iLength)
{
   int i;
   int iAux1, iAux2;

   i = 0;

	// iLength is odd, so do some adjustment to put a zero at the start
	if (iLength & 0x01)
	{
      iAux1 = inp[0] - '0';
      if (iAux1 >  9) iAux1 -= 7;
      if (iAux1 > 15) iAux1 -= 39;

      outp[0] = (unsigned char)iAux1;

      i++;
	}

   for (; i < iLength; i++)
   {
      iAux1 = inp[i] - '0';
      if (iAux1 >  9) iAux1 -= 7;
      if (iAux1 > 15) iAux1 -= 39;

      iAux2 = inp[++i] - '0';
      if (iAux2 >  9) iAux2 -= 7;
      if (iAux2 > 15) iAux2 -= 39;

      iAux1   = iAux1 << 4;
      iAux1  += iAux2;
      outp[i / 2] = (unsigned char)iAux1;
   }

   return;
}

/**************************************************************************
int FormatAccno(unsigned char *input, unsigned char *output)
 --------------------------------------------------------------------------
 Extract the account number information from the
 request packet and formatted.
 Returns -

           Example:   Account Original:    4005 5500 0000 0019
                           Account Formatted: 0000 5550 0000 0001


 ***************************************************************************/
int FormatAccno(unsigned char *input, unsigned char *output)
{
   int accno_len=0, count, loop, adj_accno_len;
   char temp[30], scratch[30];

   /* Extract the account number from the request packet */
   accno_len = strlen((char *)input);

   if ((accno_len > 19) || (accno_len < 8))
   {
      return -1;
   }

   adj_accno_len = (accno_len - 1);   /* to remove the check digit!!!*/

   /* Format the account number into the ANSI pan block */
   memset(temp,'0',16);
   memset(scratch, 0, sizeof(scratch));

   if (adj_accno_len > 12)
   {
      count = (adj_accno_len - 1);

      /* Copy the right most 12 digits of the account number */
      for (loop = 12; loop > 0; loop--)
         scratch[loop - 1] = input[count--];

      std::memcpy((temp + 4), scratch, 12);
   }
   else
	   std::memcpy((temp + 4 + 12 - adj_accno_len), (char *)input, adj_accno_len);

      temp[16]=0;

      memset(scratch, 0, sizeof(scratch));

      vdUTL_AscToHex ((unsigned char *)scratch, (unsigned char *)temp, 16);

      std::memcpy((char *)output, scratch, 8);

   return 0;
}


int vss_install_3DES_script()
{
	int iRetVal=0;
    char buffer[50];
	memset(buffer,0x0,sizeof(buffer));
	do{
    iRetVal = iPS_GetScriptStatus(VSS_SUBDEV, (unsigned char*)buffer);
    if (iRetVal || memcmp(buffer, VSS_NAME, 8))
    {
		LOGF_TRACE("Missing or Invalid Security Script, Installing script...");
#ifdef _VRXEVO
		iRetVal = iPS_InstallScript("DEMO.VSO");
#else
            iRetVal = iPS_InstallScript();
#endif
	    LOGF_TRACE("iPS_InstallScript exited with code %d", iRetVal);
    }else{
		LOGF_TRACE("Script already installed");
	}
     SVC_WAIT(1000);
	}while(iRetVal || memcmp(buffer, VSS_NAME, 8));
	return iRetVal;
}

int vss_reinstall_3DES_script()
{
	iPS_UninstallScript(VSS_SUBDEV);
	return vss_install_3DES_script();
}

int vss_load_3DES_keys(unsigned char *mKey, unsigned char *wKey)
{


	int  ret = iPS_DeleteKeys(DEL_ALL);
	LOGF_TRACE("iPS_DeleteKeys = %d\n", ret);
	ret = iPS_LoadSysClearKey (0x00, (unsigned char *)CLEAR_KLK);
	LOGF_TRACE("iPS_LoadSysClearKey = %d\n", ret);
	ret = iPS_LoadSysEncKey (0x00, (unsigned char *)KLK_ENC);
	LOGF_TRACE("iPS_LoadSysEncKey = %d\n", ret);

	if (ret=load_master_key(0, MKEY))
	 {
	   //  vSystemError(__FILE_ID__, __LINE__);
	   LOGF_TRACE("load_master_key (failed) =%d", ret);

	 }

	LOGF_TRACE("load_master_key (success) =%d", ret);
	 FormatAccno((unsigned char *)szPAN, PAN);

	 LOGF_TRACE("szPAN=%s", szPAN);
	 LOGF_TRACE("FormatAccno%X%X%X%X%X%X%X%X", PAN[0],PAN[1],PAN[2],PAN[3],PAN[4],PAN[5],PAN[6],PAN[7]);
	 if (ret=load_working_key(0, WKEY)) {
		 //vSystemError(__FILE_ID__, __LINE__);
		 LOGF_TRACE("load_working_key (failed) =%d", ret);
	 }

	 LOGF_TRACE("load_working_key (success) =%d", ret);

	return ret;
}
int vss_encrypt_pin_3DES(unsigned char *pan, unsigned char *pinblock)
{

	int ret;

	 memset(PAN, 0x00, sizeof(PAN));
	 memset(szPAN, 0x00, sizeof(szPAN));
	 strcpy((char*)szPAN,(char*) pan);

     vss_reinstall_3DES_script();
     vss_load_3DES_keys(MKEY,WKEY);
     ret= get_enc_PIN(PAN,pinblock);
      LOGF_TRACE("PinBlock=%X%X%X%X%X%X%X%X", pinblock[0],pinblock[1],pinblock[2],pinblock[3],pinblock[4],pinblock[5],pinblock[6],pinblock[7]);
      LOGF_TRACE("PAN=%s", pan);

	return ret;
}


