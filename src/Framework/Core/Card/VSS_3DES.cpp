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

#ifndef _VOS2
	#include <svc_sec.h>
#else
	#include <svcsec.h>
#endif

#ifdef _VRXEVO
#include <svctxo.h>
#include <svc.h>
#endif
#include <log/liblog.h> // ADK Logging
#include <html/gui.h>
#include <log/liblog.h> // ADK Logging

#include "../utilities/util.h"


#include <emv/EMV_CT_Interface.h>
#include "../../Core\PlatformSpecific/PlatformDependencyOwner.h"
#include "../../AppComponents/Config/ConfigSQLite/ConfigManager.h"
#include "../../Core/Utilities/bcd_utils.h"
#include "../../Core/Utilities/string_utils.h"
#include "../../AppComponents/Config/keys.h"
#include "Framework/Core/Shared/PrepareDUKPTkey.h"

using namespace std;
using namespace vfigui;
using namespace config;
using namespace utility;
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
#define KSN_SIZE (10)
#define DOUBLE_LENGTH_KSIZE (16)

//DUKPT

#define VSS_INIT_3DES_DUKPT 		0x1F
#define VSS_GET_KEY_STATUS 			0x15
#define VSS_ENCRYPT_PIN_3DES_DUKPT 	0x14

//CDC
#define VSS_INIT_CBC_3DES 			0x16
#define VSS_LOAD_CBC_KEY			0x17
#define VSS_DECRYPT_CBC_3DES		0x18




#define VSS_MS_KEYS 10
#define VSS_DUKPT_KEYS 11

unsigned char DUKPT[26] = { 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31, 0x31,
		0x31, 0x31, 0x32, 0x32, 0x32, 0x32, 0x32, 0x32, 0x32, 0x32, 0x33, 0x33,
		0x33, 0x33, 0x33, 0x33, 0x33, 0x33 };
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
unsigned char MKEY_P1Hex[16]  = {0x15,0x97,0xF2,0x46,0xDC,0x4A,0x20,0x32,0x1C,0x25,0xBF,0x29,0x3D,0x86,0xD0,0x64};
unsigned char MKEY_P2Hex[16]  = {0xE0,0x9D,0x62,0x01,0xF2,0x07,0xC4,0x0E,0x97,0x6D,0x67,0xC2,0x25,0xAB,0x91,0x4C};
unsigned char MKEY_P3Hex[16]  = {0x51,0xE3,0x5B,0x02,0x4A,0x15,0x58,0x31,0x0D,0x4C,0x1C,0x5D,0x29,0xEC,0xF4,0x0D};


//01234567890123456789ABCDEFABCDEF
unsigned char MKEY[16] =
{0xF3,0x36,0xAC,0x78,0xCD,0xF6,0xE6,0xDA,0x9F,0xB6,0x71,0x25,0xF8,0x2E,0x6E,0x44};
// {0x01,0x23,0x45,0x67,0x89,0x01,0x23,0x45,0x67,0x89,0xAB,0xCD,0xEF,0xAB,0xCD,0xEF};

//670f 9de0 4244 4bda afb5 f456 02a3 2a25
unsigned char WKEY[16] =
{0xF3,0x36,0xAC,0x78,0xCD,0xF6,0xE6,0xDA,0x9F,0xB6,0x71,0x25,0xF8,0x2E,0x6E,0x44};
// {0x67,0x0F,0x9D,0xE0,0x42,0x44,0x4B,0xDA,0xAF,0xB5,0xF4,0x56,0x02,0xA3,0x2A,0x25};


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
int inGUIInputAction(int inOption, const char *szTitle, char *szAux, char *szResult, int inLength,int isDCC)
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
		values["extra2"] = szAux;
		if(isDCC == 1){
			values["extra3"] = "Then Select Currency";
		}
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
				        if (sscanf(i->second.c_str(), "%d", &digits) == 1) {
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
unsigned char UIEnterPin(guiPinParam *pinParam,int isDCC)
{
  int inResult;
  UIParams values;
  map<string,string>::iterator i;
  char pchPINResult[9];

  char amount[20];
   memset(amount,0,sizeof(amount));
   strcpy(amount,pinParam->amount);

  guiCb = pinParam->callback;
  // set properties
  uiSetPropertyInt(UI_PROP_PIN_ALGORITHM, (int) pinParam->ucPinAlgo);
  uiSetPropertyInt(UI_PROP_PASSWORD_CHAR, (int) pinParam->ulEchoChar);
  uiSetPropertyInt(UI_PROP_PIN_AUTO_ENTER, (int) pinParam->ucAutoEnter);
  uiSetPropertyInt(UI_PROP_PIN_BYPASS_KEY, (int) pinParam->ulBypassKey);
  uiSetPropertyInt(UI_PROP_PIN_CLEAR_ALL, (int) pinParam->ucClearAll);
  uiSetPropertyInt(UI_PROP_TIMEOUT, (int) pinParam->lTimeoutMs);



  memset(pchPINResult, 0, sizeof(pchPINResult));
  inResult=inGUIInputAction(0, ENTER_PIN_MESSAGE, amount, NULL, 0,isDCC);
  LOGF_TRACE("----------inGUIInputAction: %d",inResult);
  return inResult;
}


// ====================================================================================================================

unsigned char ucInputPIN( unsigned char bypass,char* amount,int isDCC)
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
  pinParam.currency = "LE";
  pinParam.amount = amount;

	ucResult = UIEnterPin(&pinParam,isDCC);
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
    memcpy(buffer+1, key, 16);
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
    memcpy(buffer+1, key, 16);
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
int get_enc_PIN (unsigned char *pan, unsigned char *encpin,char* amount,int isDCC)
{
 unsigned char buffer[21];
 unsigned short us;
 int ret;
 memset(buffer,0,sizeof(buffer));
 memcpy(buffer, pan, 8);
 ret=ucInputPIN(1,amount,isDCC);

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
int vdUTL_AscToHex (unsigned char *outp, unsigned char *inp, int iLength)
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

   return (i/2);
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

      memcpy((temp + 4), scratch, 12);
   }
   else
	   memcpy((temp + 4 + 12 - adj_accno_len), (char *)input, adj_accno_len);

      temp[16]=0;

      memset(scratch, 0, sizeof(scratch));

      vdUTL_AscToHex ((unsigned char *)scratch, (unsigned char *)temp, 16);

      memcpy((char *)output, scratch, 8);

   return 0;
}

void GetEncryptedMasterKey(unsigned char * a_buff1,unsigned char *a_buff2 ,unsigned char *ao_buff, long a_bufSiz)
 {

	int i;
	unsigned char a= 0;
	unsigned char b=0;
	unsigned char c=0;

	for( i=0; i< a_bufSiz ; i++)
	{
		a = (unsigned char) a_buff1[i];
		b = (unsigned char) a_buff2[i];

		c = a^b;
		ao_buff [i] =c;

		//(unsigned char)a[i] =(unsigned char)a_buff1[i]^(unsigned char)a_buff2 [i];

	}


	return ;
}

int GetEncMasterKey(unsigned char* MasterKey)
{

	//TODO: Getting Key Parts from DB
	//ConfigManager* configManager = ConfigManager::getInstance();
	//configManager->get(config::CONFIG_ACQUIRER_WORKING_KEYE, WorkingKeyAsc);

	unsigned char abinResultKey[16];
	abinResultKey[0] = '\0';

	GetEncryptedMasterKey(MKEY_P1Hex,MKEY_P2Hex,abinResultKey,16);
	GetEncryptedMasterKey(abinResultKey,MKEY_P3Hex,abinResultKey,16);

	memcpy(MasterKey,abinResultKey,16);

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
     //SVC_WAIT(1000);
    platform::PlatformDependencyOwner::getStub().sleep(1000);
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

	//unsigned char MasterKeyEnc[16];
	//ret = GetEncMasterKey(MasterKeyEnc);
	if (ret=load_master_key(0, mKey))// 05082019 aelshal add masterKey from DB
	 {
	   //  vSystemError(__FILE_ID__, __LINE__);
	   LOGF_TRACE("load_master_key (failed) =%d", ret);

	 }

	LOGF_TRACE("load_master_key (success) =%d", ret);
	 FormatAccno((unsigned char *)szPAN, PAN);

	 LOGF_TRACE("szPAN=%s", szPAN);
	 LOGF_TRACE("FormatAccno%X%X%X%X%X%X%X%X", PAN[0],PAN[1],PAN[2],PAN[3],PAN[4],PAN[5],PAN[6],PAN[7]);
	 if (ret=load_working_key(0, wKey)) {
		 //vSystemError(__FILE_ID__, __LINE__);
		 LOGF_TRACE("load_working_key (failed) =%d", ret);
	 }

	 LOGF_TRACE("load_working_key (success) =%d", ret);

	return ret;
}
int vss_encrypt_pin_3DES(unsigned char *pan, unsigned char *pinblock,char* amount,int isDCC)
{
	int ret;

	memset(PAN, 0x00, sizeof(PAN));
	memset(szPAN, 0x00, sizeof(szPAN));
	strcpy((char*)szPAN,(char*) pan);

	//Get Working key from Database
	std::string WorkingKeyAsc ;
	std::string ascMasterKey ;

	ConfigManager* configManager = ConfigManager::getInstance();
	configManager->get(config::CONFIG_ACQUIRER_WORKING_KEY, WorkingKeyAsc);
	configManager->get(config::CONFIG_ACQUIRER_MASTER_KEY, ascMasterKey);// 05082019 aelshal add masterKey from DB


	unsigned char WorkingKeyHex[17];
	memset(WorkingKeyHex,0,sizeof(WorkingKeyHex));
	ascii2bin(WorkingKeyHex,(unsigned char*)WorkingKeyAsc.c_str(),32);

	unsigned char MasterKeyHex[17];
	memset(MasterKeyHex,0,sizeof(MasterKeyHex));
	ascii2bin(MasterKeyHex,(unsigned char*)ascMasterKey.c_str(),32);

	vss_reinstall_3DES_script();
	vss_load_3DES_keys(MasterKeyHex,WorkingKeyHex);
	ret= get_enc_PIN(PAN,pinblock,amount,isDCC);
	LOGF_TRACE("PinBlock=%X%X%X%X%X%X%X%X", pinblock[0],pinblock[1],pinblock[2],pinblock[3],pinblock[4],pinblock[5],pinblock[6],pinblock[7]);
	LOGF_TRACE("PAN=%s", pan);

	return ret;
}




////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*****************DUKPT***********************/

int get_enc_PIN_DUKPT (unsigned char *pan, unsigned char *encpin,char* amount,int isDCC,unsigned char* ksn,unsigned char * encstate)
{
 unsigned char buffer[21];
 unsigned short us;
 unsigned char pucBuffer[36];
 int ret;
 LOGF_TRACE("PAN BEFORE ENCRYPTION=%s", pan);
 memset(buffer,0,sizeof(buffer));
 memcpy(buffer, pan, 8);
 ret=ucInputPIN(1,amount,isDCC);
 LOGF_TRACE("get_enc_PIN ucInputPIN ->ret:%d",ret);
 if(ret==EMV_CT_PIN_INPUT_OKAY)
   {
	 ret=iPS_ExecuteScript(VSS_SUBDEV, VSS_ENCRYPT_PIN_3DES_DUKPT, 8, buffer, 36, &us, pucBuffer);
	 LOGF_TRACE("get_enc_PIN iPS_ExecuteScript ->PIN encryption result:%d",ret);
	 LOGF_TRACE("L: %02X%02X%02X%02X%02X%02X%02X%02X R: %02X%02X%02X%02X%02X%02X%02X%02X KSN: %02X%02X%02X%02X%02X%02X%02X%02X%02X%02X PINBLOCK:%02X%02X%02X%02X%02X%02X%02X%02X",
	 			pucBuffer[11],pucBuffer[12],pucBuffer[13],pucBuffer[14],pucBuffer[15],pucBuffer[16],pucBuffer[17],pucBuffer[18],
	 			pucBuffer[19],pucBuffer[20],pucBuffer[21],pucBuffer[22],pucBuffer[23],pucBuffer[24],pucBuffer[25],pucBuffer[26],
	 			pucBuffer[0],pucBuffer[1],pucBuffer[2],pucBuffer[3],pucBuffer[4],pucBuffer[5],pucBuffer[6],pucBuffer[7],pucBuffer[8],pucBuffer[9],
				pucBuffer[27],pucBuffer[28],pucBuffer[29],pucBuffer[30],pucBuffer[31],pucBuffer[32],pucBuffer[33],pucBuffer[34]);
	 if (ret==0)
	 {
		 memcpy(encstate,"VALID",sizeof("VALID"));

	 }
	 else
	 {
		 memcpy(encstate,"INVALID",sizeof("INVALID"));

	 }
	 LOGF_TRACE("ENCRYPTION STATE IS %s",encstate);
	 unsigned char KSN[10];
	 unsigned short c =0,x=27;
	 while (c < 10) {
		 ksn[c] = pucBuffer[c];
	      c++;
	   }
	 ksn[c] = '\0';
	 c=0;
	 while (c < 8) {
		 encpin[c] = pucBuffer[x];
		      c++;
		      x++;
		   }
	 encpin[c] = '\0';
  }

  return ret;

}
int vss_inject_dukpt_key(unsigned char *iepk, unsigned char *ksn)
{
	unsigned char input_dukpt_buffer[KSN_SIZE + DOUBLE_LENGTH_KSIZE],
		 output_buffer[KSN_SIZE + DOUBLE_LENGTH_KSIZE + 1];
	char log_buffer[128];
	int iRetVal;
	unsigned short outdata_size;
	//put ksn to buffer
	memcpy(input_dukpt_buffer, ksn, KSN_SIZE);
	//put derived key to buffer
	memcpy(input_dukpt_buffer + KSN_SIZE, iepk, DOUBLE_LENGTH_KSIZE);


	LOGF_TRACE("%s: ksn+iepk:[%s]", __FUNCTION__, log_buffer);

	iRetVal = iPS_ExecuteScript(VSS_SUBDEV, VSS_INIT_3DES_DUKPT,
					KSN_SIZE + DOUBLE_LENGTH_KSIZE, input_dukpt_buffer,
					KSN_SIZE + DOUBLE_LENGTH_KSIZE + 1,
					&outdata_size, output_buffer);
	LOGF_TRACE("-----iPS_ExecuteScript VSS_INIT_3DES_DUKPT returned %d\n", iRetVal);

	if(iRetVal){
		LOGF_TRACE("Failed loading dukpt keys %d", iRetVal);
		return iRetVal;
	}
	LOGF_TRACE("-----iPS_ExecuteScript KSN %02X%02X%02X%02X%02X%02X%02X%02X%02X%02X\n", output_buffer[0],output_buffer[1],output_buffer[2],output_buffer[3],output_buffer[4],output_buffer[5],output_buffer[6],output_buffer[7],output_buffer[8],output_buffer[9]);
	LOGF_TRACE("-----iPS_ExecuteScript IPEK %02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X%02X\n", output_buffer[10],output_buffer[11],output_buffer[12],output_buffer[13],output_buffer[14],output_buffer[15],output_buffer[16],output_buffer[17],output_buffer[18],output_buffer[19],output_buffer[20],output_buffer[21],output_buffer[22],output_buffer[23],output_buffer[24],output_buffer[25],output_buffer[26]);

	return iRetVal;
}

int vdGetKeyStatus()
{
	char pchKeyType[30], pchKeyStatus[30], pchKeyStrength[10];
	int retval = 0;
	unsigned char pucBuffer[30];
	unsigned short usDataSize;

	memset(pucBuffer, 0, sizeof(pucBuffer));

	retval = iPS_ExecuteScript(VSS_SUBDEV, VSS_GET_KEY_STATUS, 0, pucBuffer, 27, &usDataSize, pucBuffer); //Get DUKPT Key Status, pucBuffer, Future Keys
	LOGF_TRACE("-----iPS_ExecuteScript KEY_STATUS returned %d\n", retval);
	LOGF_TRACE("-----iPS_ExecuteScript KSN %02X%02X%02X%02X%02X%02X%02X%02X%02X%02X\n", pucBuffer[0],pucBuffer[1],pucBuffer[2],pucBuffer[3],pucBuffer[4],pucBuffer[5],pucBuffer[6],pucBuffer[7],pucBuffer[8],pucBuffer[9]);

	retval=0;
	switch(pucBuffer[10]){
		case 0:
		case 1:
			sprintf(pchKeyStatus, "%d = KEY_PRESENT", pucBuffer[10]);
			retval=SUCCESS;
			break;
		case 2:
			sprintf(pchKeyStatus, "%d = NO_KEY_LOADED", pucBuffer[10]);
			retval=-1;
			break;
		case 3:
			sprintf(pchKeyStatus, "%d = DUKPT KEY EXHAUSTED", pucBuffer[10]);
			retval=-1;
			break;
	}

	sprintf(pchKeyStrength,"%s\n", (pucBuffer[10]==0x00) ? "DES" : (pucBuffer[10]==0x01) ? "3DES": "NO_KEYS");

	switch(VSS_DUKPT_KEYS){
		case VSS_MS_KEYS:
			strcpy(pchKeyType, "VSS_MASTER_SESSION_KEYS");
			break;
		case VSS_DUKPT_KEYS:
			strcpy(pchKeyType, "VSS_DUKPT_KEYS");
			break;
		default:
			printf("-----Key Status: UNKNOWN KEYSPACE!!!\n");
			return -1;

	}
	printf("-----Key Status: %s\n", pchKeyType);
	printf("	Status:   %s\n", pchKeyStatus);	//
	printf("	Strength: %s\n", pchKeyStrength);
	return retval;
}
int vss_encrypt_pin_DUKPT(unsigned char *pan, unsigned char *pinblock,char* amount,int isDCC,unsigned char *KSN,unsigned char *encrtyptionstate)
{
	int ret;
	unsigned char pucBuffer[30];
	unsigned short usDataSize;
	vss_reinstall_3DES_script();

	// GET KEY STATUS
	/*memset(pucBuffer,0,sizeof(pucBuffer));
	ret = iPS_ExecuteScript(VSS_SUBDEV, VSS_GET_KEY_STATUS, 0, pucBuffer, 27, &usDataSize, pucBuffer); //Get DUKPT Key Status, pucBuffer, Future Keys
	LOGF_TRACE("-----iPS_ExecuteScript KEY_STATUS returned %d\n", ret);
	LOGF_TRACE("-----iPS_ExecuteScript KSN %02X%02X%02X%02X%02X%02X%02X%02X%02X%02X\n", pucBuffer[0],pucBuffer[1],pucBuffer[2],pucBuffer[3],pucBuffer[4],pucBuffer[5],pucBuffer[6],pucBuffer[7],pucBuffer[8],pucBuffer[9]);*/
	ret=vdGetKeyStatus();

if (ret!=SUCCESS)
{
	//Init DUKPT
	PrepareDUKPTkey prepare;
	ret=prepare.execute();
	if (ret!=SUCCESS)
	return ret;

}

	//encryption
	unsigned char  SZPAN[20];
	utility::util::hex2bin((char*)pan, (char*)SZPAN);
	ret= get_enc_PIN_DUKPT(SZPAN,pinblock,amount,isDCC,KSN,encrtyptionstate);
	LOGF_TRACE("PinBlock=%X%X%X%X%X%X%X%X", pinblock[0],pinblock[1],pinblock[2],pinblock[3],pinblock[4],pinblock[5],pinblock[6],pinblock[7]);
	LOGF_TRACE("PAN=%s", pan);

	return ret;
}
int vss_decrypt_cbc_3des(unsigned char *ivv, unsigned char *ikey,unsigned char *cipher,unsigned char * decryptedData,int keylen)
{
		int ret;
		unsigned char pucBuffer[30];
		unsigned short usDataSize;
		vss_reinstall_3DES_script();
		memset(pucBuffer,0,sizeof(pucBuffer));
		//INIT CBC & INJECT IV
		unsigned char bufferivv[8];
		memset(bufferivv,0,sizeof(bufferivv));
		memcpy(bufferivv,ivv,8);
		ret = iPS_ExecuteScript(VSS_SUBDEV, VSS_INIT_CBC_3DES, 8, bufferivv, 0, &usDataSize, pucBuffer); //Get DUKPT Key Status, pucBuffer, Future Keys
		LOGF_TRACE("-----iPS_ExecuteScript VSS_INIT_CBC_3DES returned %d\n", ret);
		if (ret!=0)
		{
			  return ret;
		}
		//Load KEY
		std::string EMAD=util::buffer_to_string(ikey,24);
		LOGF_TRACE("EMAD CLEAR VALUE = %s",EMAD.c_str());
		unsigned char Kbuffer[24];
		memset(Kbuffer,0,sizeof(Kbuffer));
		memcpy(Kbuffer, ikey, 24);
		ret = iPS_ExecuteScript(VSS_SUBDEV, VSS_LOAD_CBC_KEY, 24, Kbuffer, 0, &usDataSize, pucBuffer); //Get DUKPT Key Status, pucBuffer, Future Keys
		LOGF_TRACE("-----iPS_ExecuteScript VSS_LOAD_CBC_KEY returned %d\n", ret);
		if (ret!=0)
			{
				  return ret;
			}
	//CBC DECRYPTION
		 unsigned char cipherbuff[24];
		memset(cipherbuff,0,sizeof(cipherbuff));
		memcpy(cipherbuff, cipher, 24);
		ret=iPS_ExecuteScript(VSS_SUBDEV, VSS_DECRYPT_CBC_3DES, 24, cipherbuff, 24, &usDataSize, decryptedData);
		LOGF_TRACE("-----iPS_ExecuteScript VSS_DECRYPT_CBC_3DES returned %d\n", ret);
		if (ret!=0)
			{
				  return ret;
			}
		LOGF_TRACE("END DECYPT");
		std::string CIPHER=util::buffer_to_string(decryptedData,24);
		LOGF_TRACE("DECRYPTED CLEAR VALUE = %s",CIPHER.c_str());
		return ret;
}
