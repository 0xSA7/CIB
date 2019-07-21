/****************************************************************************
*  Product:     InFusion Reference Application
*  Company:     VeriFone
*  Author:      R&D Latvia
****************************************************************************/

#ifndef _XDEMOFRAMEWORKCONNECT_H_
#define _XDEMOFRAMEWORKCONNECT_H_

#define EMV_CTLS_PIN_INPUT_ONLINE 0xFF

void FrameworkEMVCallbackFunction(unsigned char *pucSend, unsigned short sSendSize, unsigned char *pucReceive, unsigned short *psReceiveSize, void* externalData);

#endif /* _XDEMOFRAMEWORKCONNECT_H_ */


