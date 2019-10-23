/****************************************************************************
*  Product:     InFusion Reference Application
*  Company:     VeriFone
*  Author:      GSS
****************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sys/time.h"

#include <log/liblog.h>
#include "Framework\Core\PlatformSpecific\PlatformDependencyOwner.h"
#include "EMV/EMV_CT_Interface.h"
#include "EMV/EMV_CTLS_Interface.h"


#include "DemoFrameworkCallback.h"
#include "Framework\Core\Utilities\util.h"

#include "DemoForConfig.h"

unsigned int AutoRetap = 0;

//###############################################################################################################################################################

static void setupVirtualLEDs();

static bool isApplicationConfigExists_Contact(void)
{
   return utility::util::isFileExists(CONFIG_NAME_APPLICATIONS_CONTACT);
}

static bool isApplicationConfigExists_Contactless(void)
{
   return utility::util::isFileExists(CONFIG_NAME_APPLICATIONS_CONTACTLESS);
}

static bool isKeysConfigExists_Contact(void)
{
   return utility::util::isFileExists(CONFIG_NAME_KEYS_CONTACT);
}

static bool isKeysConfigExists_Contactless(void)
{
   return utility::util::isFileExists(CONFIG_NAME_KEYS_CONTACTLESS);
}

static bool isTerminalConfigExists_Contact(void)
{
   return utility::util::isFileExists(CONFIG_NAME_TERMINAL_CONTACT);
}

static bool isTerminalConfigExists_Contactless(void)
{
   return utility::util::isFileExists(CONFIG_NAME_TERMINAL_CONTACTLESS);
}

//#########################################################################################################################################################

bool isConfigurationConsistent(void)
{
    if(!isApplicationConfigExists_Contact())
        return false;

    if(!isApplicationConfigExists_Contactless())
        return false;

    if(!isKeysConfigExists_Contact())
        return false;

    if(!isKeysConfigExists_Contactless())
        return false;

    if(!isTerminalConfigExists_Contact())
        return false;

    if(!isTerminalConfigExists_Contactless())
        return false;

    return true;
}

/*******************************************************************************
* EMV_InitEMV
* Purpose: Initialize the EMV application
*
* @author
* @date created:
*      modified:
*
* @param[in]    none
*
* @param[out]   none
* @return       LONG            Upper 2 bytes indicate the EMV init error code
*                               Lower 2 bytes indicate the EMV_ADK_INFO returned
*******************************************************************************/
unsigned long EMV_InitEMV(unsigned char virtualTerminal, unsigned char EnableTRACE, unsigned char ReloadConfig, int display_width)
{
  EMV_ADK_INFO        erg;
  unsigned long       virtTerm;
  unsigned long       Result;
  struct timeval      startTime, endTime;

  virtTerm = ((virtualTerminal << 24) & 0xFF000000);
  DBGF_TRACE("virtTerm %x", virtTerm);

  DBGF_TRACE("EnableTRACE %d", EnableTRACE);
  // Init Framework
  // trace off
  DBGF_TRACE("EMV_CT_Init_Framework...");
  if(!EnableTRACE)
    erg = EMV_CT_Init_Framework(64, (EMV_CT_CALLBACK_FnT)FrameworkEMVCallbackFunction, (void*)NULL, (virtTerm | EMV_CT_INIT_OPT_CONFIG_MODE | EMV_CT_INIT_OPT_L1_DUMP));
  // trace on
  else
    erg = EMV_CT_Init_Framework(64, (EMV_CT_CALLBACK_FnT)FrameworkEMVCallbackFunction, (void*)NULL, (virtTerm | EMV_CT_INIT_OPT_CONFIG_MODE | EMV_CT_INIT_OPT_L1_DUMP | EMV_CT_INIT_OPT_TRACE | EMV_CT_INIT_OPT_TRACE_CLT| EMV_CTLS_INIT_OPT_TRACE_ADK_LOG));

  DBGF_TRACE("EMV_CT_Init_Framework returned %d", erg);
  if(erg != EMV_ADK_OK)
  {
      DBGF_TRACE("Init EMV framework returned %d", erg);
      return(EMV_INIT_ERR_INIT_KERNEL);
  }

#ifndef NO_CONTACTLESS
  // trace off
  DBGF_TRACE("EMV_CTLS_Init_Framework...");
  if(!EnableTRACE)
    erg = EMV_CTLS_Init_Framework(64, (EMV_CT_CALLBACK_FnT)FrameworkEMVCallbackFunction, (void*)NULL, (virtTerm | EMV_CTLS_INIT_OPT_CONFIG_MODE | EMV_CTLS_INIT_OPT_L1_DUMP | EMV_CTLS_INIT_OPT_AUTO_RETAP|EMV_CTLS_INIT_OPT_NEW_CFG_INTF), &Result );
  // trace on
  else
    erg = EMV_CTLS_Init_Framework(64, (EMV_CT_CALLBACK_FnT)FrameworkEMVCallbackFunction, (void*)NULL, virtTerm | EMV_CTLS_INIT_OPT_CONFIG_MODE | EMV_CTLS_INIT_OPT_L1_DUMP | EMV_CTLS_INIT_OPT_AUTO_RETAP | EMV_CTLS_INIT_OPT_NEW_CFG_INTF | EMV_CTLS_INIT_OPT_TRACE | EMV_CTLS_INIT_OPT_TRACE_CLT| EMV_CTLS_INIT_OPT_TRACE_ADK_LOG, &Result );

  DBGF_TRACE("EMV_CTLS_Init_Framework returned %d", erg);
  if(erg != EMV_ADK_OK)
  {
      DBGF_TRACE("Init EMV framework returned %d", erg);
      return(EMV_INIT_ERR_INIT_KERNEL);
  }



#endif
  /****************************************************************/
  /* Check if XML files already configured                        */
  /* If yes: Reuse them, except if reset by menu                  */
  /****************************************************************/
  DBGF_TRACE("ReloadConfig %d", ReloadConfig);
  if (!ReloadConfig)
  {
    EMV_CT_TERMDATA_TYPE xEMVTermdata;
    EMV_CT_APPLI_TYPE xAID;
    EMV_CT_APPLIDATA_TYPE xAppliData;

    if((EMV_CT_GetTermData(&xEMVTermdata) == EMV_ADK_OK) &&  (EMV_CT_GetAppliData(EMV_ADK_READ_FIRST, (EMV_CT_APPLI_TYPE*)&xAID, (EMV_CT_APPLIDATA_TYPE*)&xAppliData) == EMV_ADK_OK))
      // && TODO: No Menu Reset to Default
      return(EMV_INIT_ERR_NONE);
  }

  // check if files exist
  // and do rewrite only if at least one file is missing
  DBGF_TRACE("isConfigurationConsistent...");
  if(!isConfigurationConsistent())
  {

     DBGF_TRACE("isConfigurationConsistent returned false");
//     if(!setEmvConfiguration(CONFIG_SET_DEFAULT))
//     {
//        DBGF_TRACE("Init EMV framework setting new configuration failed");
//        return(EMV_INIT_ERR_APPLY_CFG);
//     }
   }
  else
  {

	     DBGF_TRACE("isConfigurationConsistent returned true");


#ifdef TEST_FORCE_NEW_AID
    // update params of all the AID parameters sets
    EMV_CTLS_APPLI_TYPE xAID_CTLS = {0};
    EMV_CTLS_APPLIDATA_TYPE xAppliData_CTLS = {0};

    memcpy((void*)xAID_CTLS.AID, "\xA0\x00\x00\x00\x42\x10\x10", 7);
    xAID_CTLS.aidlen = 7;
    xAppliData_CTLS.App_CountryCodeTerm[0] = 0x77;
    xAppliData_CTLS.App_CountryCodeTerm[1] = 0x77;
    xAppliData_CTLS.Info_Included_Data[2] = INPUT_CTLS_APL_COUNTRY_CODE;
    DBGF_TRACE("update params of all the AID parameters sets");
    erg =EMV_CTLS_SetAppliData(EMV_ADK_SET_ONE_RECORD, (EMV_CTLS_APPLI_TYPE*)&xAID_CTLS, (EMV_CTLS_APPLIDATA_TYPE*)&xAppliData_CTLS);
    //erg =EMV_CTLS_SetAppliData(EMV_ADK_CLEAR_ONE_RECORD, (EMV_CTLS_APPLI_TYPE*)&xAID_CTLS, (EMV_CTLS_APPLIDATA_TYPE*)&xAppliData_CTLS);
#endif
  }

//  EMV_CTLS_APPLI_KERNEL_TYPE lpxAID;
//  EMV_CTLS_APPLIDATA_SCHEME_SPECIFIC_TYPE lpxAppliData;
//
//  memset((void*)&lpxAID,0,sizeof(lpxAID));
//
//  memset((void*)&lpxAppliData,0,sizeof(lpxAppliData));
//  memcpy((void*)lpxAID.AID, "\xA0\x00\x00\x00\x42\x10\x10", 7);
//  lpxAID.aidlen=7;
//  memcpy((void*)lpxAID.KernelID,"\x02\x00\x00",3);
//  memcpy((void*)lpxAppliData.Scheme.MK.TerminalCountryCode_9F1A,"\x08\x18",2);
//  memcpy((void*)lpxAppliData.Scheme.MK.FloorLimit_DF8123,"\x00\x00\x00\x00\x00\x00",6);                       ///< TempUpdate allowed: YES @n Description: Reader Contactless Floor Limit (n12) @n Use '999999999999' to disable. @n Availability bit: #INPUT_CTLS_APL_MK_DF8123_1  @n TLV tag: #TAG_DF8123_FLOOR_LIMIT, @n XML Tag: #XML_TAG_AD_MK_DF8123_FLOOR_LIMIT
//  memcpy((void*)lpxAppliData.Scheme.MK.TransactionLimitNoOnDevice_DF8124,"\x00\x00\x99\x99\x99x99",6);                       ///< TempUpdate allowed: YES @n Description: Reader Contactless Transaction Limit (No On-device CVM) (n12) @n Availability bit: #INPUT_CTLS_APL_MK_DF8124_1 @n  TLV tag #TAG_DF8124_READER_CTLS_TRX_LIMIT__NO_ON_DEV_CVM, @n XML Tag: #XML_TAG_AD_MK_DF8124_TRX_LIMIT_NO_ON_DEVICE
//  memcpy((void*)lpxAppliData.Scheme.MK.TransactionLimitOnDevice_DF8125,"\x00\x00\x99\x99\x99x99",6);                       ///< TempUpdate allowed: YES @n Description: Reader Contactless Transaction Limit (On-device CVM) (n12) @n Availability bit: #INPUT_CTLS_APL_MK_DF8125_1 @n  TLV tag #TAG_DF8125_READER_CTLS_TRX_LIMIT__ON_DEVICE_CVM, @n XML Tag: #XML_TAG_AD_MK_DF8125_TRX_LIMIT_ON_DEVICE
//  lpxAppliData.Scheme.MK.IncludedData[0]|=INPUT_CTLS_APL_MK_9F1A_0;
//  lpxAppliData.Scheme.MK.IncludedData[1]|=INPUT_CTLS_APL_MK_DF8123_1;
//  lpxAppliData.Scheme.MK.IncludedData[1]|=INPUT_CTLS_APL_MK_DF8124_1;
//  lpxAppliData.Scheme.MK.IncludedData[1]|=INPUT_CTLS_APL_MK_DF8125_1;
//
//  if(EMV_ADK_OK!=EMV_CTLS_SetAppliDataSchemeSpecific(EMV_ADK_SET_ONE_RECORD,&lpxAID,&lpxAppliData))
//  {
//
//	    DBGF_TRACE("EMV_CTLS_SetAppliDataSchemeSpecific Failed!!!!!");
//  }
//  else{
//
//	    DBGF_TRACE("EMV_CTLS_SetAppliDataSchemeSpecific success!!!!!");
//  }
  /* 5. VFI Reader needs injection of the Configuration, also for storing a config session */

     DBGF_TRACE("EMV_CTLS_ApplyConfiguration...");
     erg = EMV_CTLS_ApplyConfiguration(CTLS_APPLY_CFG_ALL);
     if(erg != EMV_ADK_OK)
     {
       DBGF_TRACE("VFI Reader Injection failed %d", erg);
       return(EMV_INIT_ERR_APPLY_CFG + ((long)erg & 0x0FFFF));
     }
     EMV_CTLS_APPLI_KERNEL_TYPE l_AID;
    	 EMV_CTLS_APPLIDATA_SCHEME_SPECIFIC_TYPE l_AppliData;
    	 EMV_ADK_INFO EMV_ADK_INFO_res;

    	    EMV_ADK_READAPPLI_TYPE recType =EMV_ADK_READ_FIRST;
//    	do
//    	 {
//
//    		 EMV_ADK_INFO_res=EMV_CTLS_GetAppliDataSchemeSpecific(recType,&l_AID, &l_AppliData);
//    		 if(EMV_ADK_OK==EMV_ADK_INFO_res){
//    		 DBGF_TRACE("EMV_CTLS_GetAppliDataSchemeSpecific: AID: %s  ,KerneID: %s",l_AppliData.DefaultApplicationName_DFAB22,l_AID.KernelID);
//    		 }
//    		 else{
//    			 DBGF_TRACE("EMV_CTLS_GetAppliDataSchemeSpecific: %d",EMV_ADK_INFO_res);
//    		 }
//    		 recType =EMV_ADK_READ_NEXT;
//    	 } while(EMV_ADK_OK==EMV_ADK_INFO_res );
  gettimeofday(&startTime, NULL);

  // Exit Frameworks in Config mode
  DBGF_TRACE("EMV_CT_Exit_Framework...");
  EMV_CT_Exit_Framework();
  DBGF_TRACE("EMV_CT_Exit_Framework...");
  EMV_CTLS_Exit_Framework();

  gettimeofday(&endTime, NULL);
  fprintf(stderr,"\n============ TIME after Config: %lu ...\n",
          (endTime.tv_sec * 1000 + endTime.tv_usec / 1000 - startTime.tv_sec * 1000 - startTime.tv_usec / 1000) );

  // Enter Frameworks again in non config mode
  // Init Framework
  DBGF_TRACE("EMV_CT_Init_Framework...");
   // trace off
   if(!EnableTRACE)
     erg = EMV_CT_Init_Framework(64, (EMV_CT_CALLBACK_FnT)FrameworkEMVCallbackFunction, (void*)NULL, (virtTerm | EMV_CT_INIT_OPT_L1_DUMP));
   // trace on
   else
     erg = EMV_CT_Init_Framework(64, (EMV_CT_CALLBACK_FnT)FrameworkEMVCallbackFunction, (void*)NULL, (virtTerm | EMV_CT_INIT_OPT_L1_DUMP | EMV_CT_INIT_OPT_TRACE | EMV_CT_INIT_OPT_TRACE_CLT| EMV_CTLS_INIT_OPT_TRACE_ADK_LOG));

   DBGF_TRACE("EMV_CT_Init_Framework returned %d", erg);
   if(erg != EMV_ADK_OK)
   {
       DBGF_TRACE("Init EMV framework returned %d", erg);
     return(EMV_INIT_ERR_INIT_KERNEL);
   }

#ifndef NO_CONTACTLESS
   DBGF_TRACE("EMV_CTLS_Init_Framework...");
    // trace off
    if(!EnableTRACE)
     erg = EMV_CTLS_Init_Framework(64, (EMV_CT_CALLBACK_FnT)FrameworkEMVCallbackFunction, (void*)NULL, (virtTerm | EMV_CTLS_INIT_OPT_L1_DUMP /*| EMV_CTLS_INIT_OPT_LED_CBK_EXT*/ | AutoRetap| EMV_CTLS_INIT_OPT_NEW_CFG_INTF), &Result );
    // trace on
    else
     erg = EMV_CTLS_Init_Framework(64, (EMV_CT_CALLBACK_FnT)FrameworkEMVCallbackFunction, (void*)NULL, (virtTerm | EMV_CTLS_INIT_OPT_L1_DUMP /*| EMV_CTLS_INIT_OPT_LED_CBK_EXT*/ | AutoRetap | EMV_CTLS_INIT_OPT_NEW_CFG_INTF | EMV_CTLS_INIT_OPT_TRACE | EMV_CTLS_INIT_OPT_TRACE_CLT | EMV_CTLS_INIT_OPT_TRACE_ADK_LOG/*|EMV_CTLS_LED_CALLBACK_EXT*/), &Result );

    DBGF_TRACE("EMV_CTLS_Init_Framework returned %d", erg);
    if(erg != EMV_ADK_OK)
    {
       DBGF_TRACE("Init EMV framework returned %d", erg);
     return(EMV_INIT_ERR_CTLS_ONLY);
    }
#endif
    /* 4. Set virtual LED if needed */
    setupVirtualLEDs();

    /* 5. VFI Reader needs injection of the Configuration, also for storing a config session */

    DBGF_TRACE("EMV_CTLS_ApplyConfiguration...");
    erg = EMV_CTLS_ApplyConfiguration(CTLS_APPLY_CFG_ALL);
    if(erg != EMV_ADK_OK)
    {
      DBGF_TRACE("VFI Reader Injection failed %d", erg);
      return(EMV_INIT_ERR_APPLY_CFG + ((long)erg & 0x0FFFF));
    }

//    EMV_CTLS_APPLI_KERNEL_TYPE l_AID;
//	 EMV_CTLS_APPLIDATA_SCHEME_SPECIFIC_TYPE l_AppliData;
//	 EMV_ADK_INFO EMV_ADK_INFO_res;
    recType =EMV_ADK_READ_FIRST;
	do
	 {

		 EMV_ADK_INFO_res=EMV_CTLS_GetAppliDataSchemeSpecific(recType,&l_AID, &l_AppliData);
		 if(EMV_ADK_OK==EMV_ADK_INFO_res){
		 DBGF_TRACE("EMV_CTLS_GetAppliDataSchemeSpecific: AID: %s  ,KerneID: %s",l_AppliData.DefaultApplicationName_DFAB22,l_AID.KernelID);
		 }
		 else{
			 DBGF_TRACE("EMV_CTLS_GetAppliDataSchemeSpecific: %d",EMV_ADK_INFO_res);
		 }
		 recType =EMV_ADK_READ_NEXT;
	 } while(EMV_ADK_OK==EMV_ADK_INFO_res );
  return(EMV_INIT_ERR_NONE);
}

void setupVirtualLEDs()
{
    if(platform::PlatformDependencyOwner::getCapChecker().hasPhysicalLEDs())
        return;

    unsigned char rgb_color_on[3];
    unsigned char rgb_color_off[3];

    rgb_color_off[0] = 0xE5;
    rgb_color_off[1] = 0xE6;
    rgb_color_off[2] = 0xE7;

    rgb_color_on[0] = 0x87;
    rgb_color_on[1] = 0xC4;
    rgb_color_on[2] = 0x3F;

    DBGF_TRACE("+++ Setting virtual LEDs +++");

    /// @param[in]   width ... width of the rectangular LED
    /// @param[in]   height ... height of the rectangular LED
    /// @param[in]   color_off ... off color (24bit) (usually black == 0)
    /// @param[in]   color_on ... color of the LED (24bit)
    /// @param[in]   xRegion ... x coordinate of the LED Region (upper left corner)
    /// @param[in]   yRegion ... y coordinate of the LED Region (upper left corner)
    /// @param[in]   wRegion ... width of the LED Region
    /// @param[in]   hRegion ... height of the LED Region
//        if (display_width >= 800)  // use bigger LEDs for MX925
//            //EMV_CTLS_LED_ConfigDesign(60, 40, rgb_color_off, rgb_color_on, 0, 0, display_width, 40);
//            EMV_CTLS_LED_ConfigDesign(20, 30, rgb_color_off, rgb_color_on, 53, 109, 285, 30);
//        else


    // here is the formula from EMV for x and y
    // x=(2*led_id+1)*region_w/8-led_w/2+region_x;
    // y=(region_h-led_h)/2+region_y;

    // rectFill(x,y,led_w,led_h,onoff?color_on:color_off);

    // use the next formula to define xRegion and wRegion. the rest are obvious
    // wRegion = (led_width + led_gap) * 4
    // xRegion = first_led_xpos + led_width/2 - wRegion/8
    std::string device_name = platform::PlatformDependencyOwner::getCapChecker().getDeviceName();

    if (device_name.compare(0, strlen("P400"), "P400") == 0)
    {
        DBGF_TRACE("device is P400 family");
        EMV_CTLS_LED_ConfigDesign(20, 30, rgb_color_off, rgb_color_on, 33, 109, 243, 30);
    }

    if (device_name.compare(0, strlen("F200"), "F200") == 0)
    {
        DBGF_TRACE("device is F200 family");
        EMV_CTLS_LED_ConfigDesign(15, 20, rgb_color_off, rgb_color_on, 42, 73, 148, 20);

    }

}


