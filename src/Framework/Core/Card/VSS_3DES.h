/*
 * VSS_3DES.h
 *
 *  Created on: Sep 27, 2017
 *      Author: Hisham Zaher
 */

#ifndef SRC_FRAMEWORK_CORE_CARD_VSS_3DES_H_
#define SRC_FRAMEWORK_CORE_CARD_VSS_3DES_H_

#ifndef SUCCESS
#define    SUCCESS    0x00000000
#endif

int vss_encrypt_pin_3DES(unsigned char *pan, unsigned char *pinblock,int isDCC);
int vdGetKeyStatus();

#endif /* SRC_FRAMEWORK_CORE_CARD_VSS_3DES_H_ */
