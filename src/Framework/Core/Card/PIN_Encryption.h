
#ifndef _PIN_ECRYPTION_
#define _PIN_ECRYPTION_
/*
;|===========================================================================+
;| NOTE: | INCLUDES
;|===========================================================================+
*/
#include <stdio.h>
#include <string.h>

using namespace std;

//-----------------------------------------------
enum Options {
	vss_encrypt_dukpt=1,
	vss_encrypt_master_session
};

#ifdef _VRXEVO

int vss_init();
void vss_close_crypto();
void grant_crypto(int id);
void revoke_crypto();
#endif

int encrypt_pin(int encryption_method, string &PAN, string &PINBLOCK,char* amount, int isDCC,string &KSN,string &ENC_STATE);
#endif
