/*
 * PIN_Encryption.cpp
 *
 *  Created on: Sep 26, 2017
 *      Author: Hisham Zaher
 */

/*
;|===========================================================================+
;| NOTE: | INCLUDES
;|===========================================================================+
*/

#include <stdio.h>
#include <string.h>
#include <sstream>
#include <iomanip>
#include <svc.h>

#ifdef _VRXEVO
    #include <svctxo.h>
#endif


#ifndef _VOS2
	#include <svc_sec.h>
#endif
#include <log/liblog.h> // ADK Logging
#include "../utilities/util.h"
#include "PIN_Encryption.h"

using namespace std;
/*
;|===========================================================================+
;| NOTE: | GLOBAL VARIABLES
;|===========================================================================+
*/
int hConsole = -1;
int hCrypto = -1;
int iRetVal=-1;


extern int vss_encrypt_pin_3DES(unsigned char *pan, unsigned char *pinblock,char* amount,int isDCC);
extern int vss_encrypt_pin_DUKPT(unsigned char *pan, unsigned char *pinblock,char* amount,int isDCC,unsigned char *KSN,unsigned char *encrtyptionstate);

#ifdef _VRXEVO


int vss_init()
{
	int ret;
	LOGF_TRACE("%s:Opening crypto device...", __FUNCTION__);

    hCrypto = open("/DEV/CRYPTO", O_WRONLY);

    ret =hCrypto >= 0;

    if(!ret){
		LOGF_TRACE("%s:Failed opening crypto device... errno:%s", __FUNCTION__, strerror(errno));
	} else {
		LOGF_TRACE("%s:OK.", __FUNCTION__);
	}

    return !ret;
}

void vss_close_crypto()
{
	close(hCrypto);
}

void grant_crypto(int id)
{
	grant_owner(hCrypto, id);
}
void revoke_crypto()
{
	revoke_owner(hCrypto);
}
#endif


int encrypt_pin(int encryption_method, std::string &PAN, std::string &PINBLOCK,char* amount,int isDCC,std::string &KSN,std::string &ENC_STATE)
{
	unsigned char pinblock[100], pan[20],ksn[30],encrtyptionstate[8];
	int iRetVal = 0;
#ifdef _VRXEVO
	iRetVal=vss_init();
#endif

	memset(pinblock,0,sizeof(pinblock));
	memset(pan,0,sizeof(pan));
	memset(ksn,0,sizeof(ksn));
	memset(encrtyptionstate,0,sizeof(encrtyptionstate));
	//utility::util::hex2bin((char*)PAN.c_str(), (char*)pan);
	switch(encryption_method){
		case vss_encrypt_dukpt:
			iRetVal =vss_encrypt_pin_DUKPT(/*pan*/(unsigned char*)PAN.c_str(), pinblock,amount, isDCC,ksn,encrtyptionstate);
			break;

		case vss_encrypt_master_session:

			iRetVal = vss_encrypt_pin_3DES(/*pan*/(unsigned char*)PAN.c_str(), pinblock,amount, isDCC);
			break;
	}

#ifdef _VRXEVO
	vss_close_crypto();
#endif
	PINBLOCK = utility::util::buffer_to_string(pinblock, 8);
	KSN	=	utility::util::buffer_to_string(ksn, 10);
	ENC_STATE=(char*)encrtyptionstate;
	LOGF_TRACE("PINBLOCK = [%s]\n", PINBLOCK.c_str());
	LOGF_TRACE("KSN = [%s]\n", KSN.c_str());
	LOGF_TRACE("ENC_STATE = [%s]\n", ENC_STATE.c_str());

	return iRetVal;
}
