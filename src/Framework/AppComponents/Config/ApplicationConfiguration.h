/*
 * ApplicationConfiguration.h
 *
 *  Created on: Jul 15, 2014
 *      Author: T_SatishK5
 */

#ifndef APPLICATIONCONFIGURATION_H_
#define APPLICATIONCONFIGURATION_H_

#include <string>
#include <emv/EMV_Common_Interface.h>
#include <emv/EMV_CT_Interface.h>
#include <emv/EMV_CTLS_Interface.h>
#include "ApplicationConfigurationError.h"
namespace config
{
//ApplicationConfiguration class used to initilise EMVCT and EMVCTLess application.
class ApplicationConfiguration
{
    const std::string CONFIG_EMV_DEFAULT;

public:
    static std::string EMVCT_Application_Config_File;
    static std::string EMVCT_CAPK_Config_File;
    static std::string EMVCT_Terminal_Config_File;

    static std::string EMVCTLS_Terminal_Config_File;
    static std::string EMVCTLS_Application_Config_File;
    static std::string EMVCTLS_CAK_Config_File;
    static int ledState;

public:
    ApplicationConfiguration(){}
    virtual ~ApplicationConfiguration();

    int InitializeEMVContact();
    int ConfigureEMVContact();
    int InitializeEMVContactLess();
    int ConfigureEMVContactLess();
    int ConfigureApplication();

    void TestEMVContactLessConfigure();

protected:
    static void EmvCallback(unsigned char *pucSend, unsigned short sSendSize, unsigned char *pucReceive,
            unsigned short *psReceiveSize, void* extra);
    static void EmvCTLSCallback(unsigned char *pucSend, unsigned short sSendSize, unsigned char *pucReceive,
            unsigned short *psReceiveSize, void* extra);

private:
    //ApplicationConfiguration(); Ctor is private as all the initilisation to be done by init()
    // TODO use below function to call above fn and make them as private
    //void init();
    int SetEMVCTTerminalConfiguration();
    int SetEMVCTAIDConfiguration();
    int SetEMVCTCapkConfiguration();

    int SetEMVCTLSTerminalConfiguration();
    int SetEMVCTLSAIDConfiguration();
    int SetEMVCTLSCapkConfiguration();

    bool UpdateCtCDAMode(EMV_CT_APPLIDATA_TYPE & applData, const std::string & aid);

    bool UpdateCtlsMode(EMV_CTLS_APPLIDATA_TYPE & applData, const std::string & aid);
    bool UpdateCtlsApplFlowCapability(EMV_CTLS_APPLIDATA_TYPE & applData, const std::string & aid);
    bool UpdateDynamicReaderLimit(EMV_CTLS_APPLIDATA_TYPE & applData, const std::string & aid);

    void displayCtApplData(EMV_CT_APPLIDATA_TYPE & xAppliData);
    void displayCtTermData(EMV_CT_TERMDATA_TYPE & termData);
    void displayCtKeyData(EMV_CT_CAPKEY_TYPE & keyData);

    void displayCtlsApplData(EMV_CTLS_APPLIDATA_TYPE & xAppliData);
    void displayCtlsTermData(EMV_CTLS_TERMDATA_TYPE & termData);
    void displayCtlsKeyData(EMV_CTLS_CAPKEY_TYPE & keyData);

};
}
#endif /* APPLICATIONCONFIGURATION_H_ */
