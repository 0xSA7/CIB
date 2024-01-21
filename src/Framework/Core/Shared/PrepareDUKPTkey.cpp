/*
 * PrepareDUKPTkey.cpp
 *
 *  Created on: Mar 13, 2022
 *      Author: Emad
 */

#include "PrepareDUKPTkey.h"
#include <sstream>
#include <cstring>
#include <stdio.h>
#include <stdlib.h>
#include <iostream>
#include <sstream>

#include <iomanip>
#include <stdlib.h>
#include <log/liblog.h>
#include <ipc/jsobject.h>
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Core\Utilities\bcd_utils.h"
#include "Framework\Core\Utilities\util.h"
#include "Framework\Core\Shared\FileIO.h"
#include "Framework\AppComponents\Config\ConfigINI\ConfigINI.h"
#include <com/libcom.h>
#include "Framework/AppComponents/Config/keys_config.h"
#include "Framework/AppComponents/AppComponents.h"
#include "svc.h"
#include "Framework\Presentation\Controllers\AlertYesNoViewController.h"
#include "Framework/Presentation/Controllers/AlertMessageViewController.h"
using namespace utility;
extern int vss_decrypt_cbc_3des(unsigned char *ivv, unsigned char *ikey,unsigned char *cipher,unsigned char * decryptedData,int keylen);
extern int vss_inject_dukpt_key(unsigned char *iepk, unsigned char *ksn);
extern int vdGetKeyStatus();
PrepareDUKPTkey::PrepareDUKPTkey() {
	// TODO Auto-generated constructor stub
}
PrepareDUKPTkey::PrepareDUKPTkey(int len) {
	keylen=len;
}

PrepareDUKPTkey::~PrepareDUKPTkey() {
	// TODO Auto-generated destructor stub
}

int	PrepareDUKPTkey:: hexCharToInt(char a){
    if(a>='0' && a<='9')
        return(a-48);
    else if(a>='A' && a<='Z')
        return(a-55);
    else
        return(a-87);
}
std::string PrepareDUKPTkey::XORsrings(std::string str1 ,std::string str2)
 {

    std::stringstream XORString;
    for(int i=0;i<str2.length();i++){
        XORString << hex << (hexCharToInt(str1[i])^hexCharToInt(str2[i]));
    }
    return XORString.str();
}
int	PrepareDUKPTkey:: CheckDUKPUTkeystatus(){
	int ret=-1;
	ret=vdGetKeyStatus();
	return ret;

}
int PrepareDUKPTkey::execute()
{
	int ret;
	std::string TR31;
	ConfigINI TR31file("TR31.ini", true);\
	TR31file.get("TR31", TR31);
	if (TR31.length()==0) {
		ret = -1;
	}
	std::string ZK = "";
	ConfigINI lZfile("ZK.ini", true);
	lZfile.get("ZK",ZK);
	if(ZK.length()==0)
	{
		generic::AlertMessageViewController::displayError("Dukpt Key","Please Inject the key");

		return -1;
	}
	//parase TR-31
	//////////////////////////////////////////////////////////////////////////////////////
	unsigned short pos = TR31.find('A');

	//extract IV
	std::string ASCIV = TR31.substr(pos, 8);
	DBGF_TRACE("ASCIV = %s", ASCIV.c_str());
	stringstream HExbuffer;
	for (int i = 0; i < ASCIV.length(); i++) {
		HExbuffer << hex << (int) ASCIV[i];
	}
	std::string sHexBuffer;
	sHexBuffer = HExbuffer.str();
	DBGF_TRACE("IVVHEX = %s", sHexBuffer.c_str());
	unsigned char *ivv;
	ivv = util::string_to_buffer(sHexBuffer);
	////
	//extract cipher
	std::string CIPHER = TR31.substr(16 + pos, 48);
	unsigned char * cipher;
	cipher = util::string_to_buffer(CIPHER);
	DBGF_TRACE("CIPHER = %s", CIPHER.c_str());

	//XOR injected key
	//--EMAD--110822-- change the key receiver depends on the length of the key
	std::string E=""; //-EMAD--030822-- Depends On the Length of Injected Key we Xor it with Hex vale of E
    int i=0;
    for(i=0;i<keylen/2; i++) {
        E+= "45";
    }
	std::string xORKEY = E;
	std::string clearkey;
	clearkey = XORsrings(ZK, xORKEY);
	DBGF_TRACE("CLEAR KEY = %s", clearkey.c_str());
	unsigned char *clrkey;
	clrkey = util::string_to_buffer(clearkey);

	/////////////////////////////////////////////////////////////

	//CBC decryption
	unsigned char decryptedvalue[100];
	memset(decryptedvalue, 0, sizeof(decryptedvalue));
	ret = vss_decrypt_cbc_3des(ivv, clrkey, cipher, decryptedvalue,keylen);
	if (ret!=0)
		return ret;
	std::string DECRYPTEDCLEAR=util::buffer_to_string(decryptedvalue,24);

	//Parse DUKPUT key
	 std::string DUKPUTKEY=DECRYPTEDCLEAR.substr(4,32);
	 LOGF_TRACE("DUKPUT KEY VALUE = %s",DUKPUTKEY.c_str());

	 //inject DUKPUTKEY&KSN

	std::string IKSN = "";
	AppComponents::getInstance()->getConfig()->get(
			std::string(config::CONFIG_ACQUIRER_KSN), IKSN);
	if(IKSN.length()==0)
		return -1;
	unsigned char * iepk;
	unsigned char * ksn;
	iepk = util::string_to_buffer(DUKPUTKEY);
	ksn = util::string_to_buffer(IKSN);
	ret = vss_inject_dukpt_key(iepk, ksn);

	return ret;
}

//--EMAD--061223--
int PrepareDUKPTkey::execute_00(){
int ret =-1;
std::string DUKPUTKEY="3B1367E646432957F2979810153149E3";
//inject DUKPUTKEY&KSN

std::string IKSN = "FFFF0C00010000000000";

if(IKSN.length()==0)
return -1;
unsigned char * iepk;
unsigned char * ksn;
iepk = util::string_to_buffer(DUKPUTKEY);
ksn = util::string_to_buffer(IKSN);
ret = vss_inject_dukpt_key(iepk, ksn);

return ret;


}
