/****************************************************************************
*  Product:     InFusion Reference Application
*  Company:     VeriFone
*  Author:      GSS
****************************************************************************/


#ifndef DEMOFORCONFIG_H_
#define DEMOFORCONFIG_H_

#include <stdbool.h>

/*******************************************************************************
* define
*******************************************************************************/

//error code for emv init
#define EMV_INIT_ERR_NONE             0x00
#define EMV_INIT_ERR_GET_MEM          0x010000
#define EMV_INIT_ERR_INIT_KERNEL      0x020000
#define EMV_INIT_ERR_INIT_PP_COMM_BUF 0x030000
#define EMV_INIT_ERR_PP_IDENT         0x040000
#define EMV_INIT_ERR_SET_TERM_DATA    0x050000
#define EMV_INIT_ERR_SET_APPLI_DATA   0x060000
#define EMV_INIT_ERR_SET_CAP_KEY      0x070000
#define EMV_INIT_ERR_APPLY_CFG        0x080000
#define EMV_INIT_ERR_CTLS_ONLY        0x090000


typedef enum
{
   TRACK2_SC_BYTE1_INT_INTERCHANGE_OK       = '1',
   TRACK2_SC_BYTE1_INT_INTERCHANGE_USE_CHIP = '2',
   TRACK2_SC_BYTE1_NAT_INTERCHANGE          = '5',
   TRACK2_SC_BYTE1_NAT_INTERCHANGE_USE_CHIP = '6',
   TRACK2_SC_BYTE1_NO_INTERCHANGE           = '7',
   TRACK2_SC_BYTE1_TEST                     = '9'

}TRACK2_SC_BYTE1;

typedef enum
{
	CONFIG_SET_DEFAULT = 0,
	CONFIG_SET_TT_22,
	CONFIG_SET_TT_25,
	CONFIG_SET_ONLINE_ONLY,
	CONFIG_SET_OFFLINE_ONLY,

	CONFIG_SET_MAX_ID
}CONFIG_SET;


//TODO --HSHM--170917-- need to know the default paths

#define CONFIG_NAME_APPLICATIONS_CONTACT       "./flash/EMV_Applications.xml"  //TODO: HOW TO GET IT FROM KERNELS??!!!
#define CONFIG_NAME_APPLICATIONS_CONTACTLESS   "./flash/EMV_CTLS_Applications.xml"

#define CONFIG_NAME_KEYS_CONTACT               "./flash/EMV_Keys.xml"
#define CONFIG_NAME_KEYS_CONTACTLESS           "./flash/EMV_CTLS_Keys.xml"

#define CONFIG_NAME_TERMINAL_CONTACT           "./flash/EMV_Terminal.xml"
#define CONFIG_NAME_TERMINAL_CONTACTLESS       "./flash/EMV_CTLS_Terminal.xml"

unsigned long EMV_InitEMV(unsigned char virtualTerminal, unsigned char EnableTRACE, unsigned char ReloadConfig, int display_width);

bool isConfigurationConsistent(void);

#endif /* DEMOFORCONFIG_H_ */
