//////////////////////////////////////////////////////////////////////////
//
//	ViewControllerType.h
//
//	Created on: May 07, 2014
//	Author: Artak Galstyan
//	Description:
//
//

#ifndef BENDIGO
#define BENDIGO //TODO macro declaration should be moved in make rules
#endif

#ifndef _VIEWCONTROLLERTYPE_H
#define _VIEWCONTROLLERTYPE_H //TODO macro declaration should be moved in make rules

typedef enum _KeyCode
{
    KeyCode_0 = 10,
    KeyCode_1 = 11,
    KeyCode_2 = 12,
    KeyCode_3 = 13,
    KeyCode_4 = 14,
    KeyCode_5 = 15,
    KeyCode_6 = 16,
    KeyCode_7 = 17,
    KeyCode_8 = 18,
    KeyCode_9 = 19,

}KeyCodes;

namespace view_controller
{

#ifdef BENDIGO

	enum VCID
	{
		vcIDUnknown = 0,
		vcIDAlert,
		vcIDAmountEntry,
		vcIDCommSettings,
		vcIDDataEntry,
		vcIDDialupConfig,
		vcIDGetConfirmation,
		vcIDGPRSConfig,
		vcIDHostIPConfig,
		vcIDIdle,
		vcIDMenu,
		vcIDMultiChoice,
		vcIDNII,
		vcIDOutOfBox,
		vcIDPasswordEntry,
		vcIDPinEntry,
		vcIDPresentCard,
		vcIDPrinter,
		vcIDPurchaseReceipt,
		vcIDSettings,
		vcIDStaticIPConfig,
		vcIDTransType,
		vcIDWifiConfig,
		vcIDBendigoSimpleDataEntry,
		vcIDPurchase,
		vcIDReportReceipt,
		vcIDButtonsList,
		vcIDEditConfig,
		vcIDProgress,
		vcIDSimpleQuestion,
		vcIDTipsPurchase,
		vcIDFinishPurchase,
		vcIDProcessing,
		vcIDConfigEntry,
		vcIDManualCardEntry,
		vcIDCardRemoval,

		vcIDButtonsVC,
		vcIDStatusVC,
		vcIDAlertVC,
		vcIDInput,
		vcIDKeyValueVC,

		vcIDSettingsAddServerVC,
		vcIDSettingsMedifyServerVC,
		vcIDSettingsDeleteServerVC,
		vcIDSettingServerPasswordVC,
		vcIDUserManagementVC,
		vcIDUserSetupVC,
		vcIDAboutVC,
		vcIDStatusViewController,
		vcIDButtonsViewController,
		vcSignatureViewController,
		vcIDDisplayTestVC,
		vcIDKeybordTestVC,
		vcMainMenuVC,
		vcTransactionIDVC,
		vcEditConfig,
		vcEditConfigList,
		vcAppSelectionList,
		vcInstallment,
		vcQrMenu,
		vcIPNMenu
	};

#else
	enum VCID
	{
		vcIDUnknown
	};

#endif


}

#endif
