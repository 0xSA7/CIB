/*
 * PresentCard.cpp
 *
 *  Created on: July 9, 2014
 *  Author: John Gummadi
 */

#include "Framework\Core\Events\BaseEvents.h"
#include <tec/tec.h>
#include <log/liblog.h>
#include "Card.h"
#include <string.h>
#include <stdlib.h>
#include "PresentCardMonitor.h"
#include "Framework\Core\PlatformSpecific\PlatformDependencyOwner.h"

#include <msr/msr.h>

using namespace std;
namespace card
{

void TraceCallback(const char *str, void *data)
{
    DBGF_TRACE("------------- TraceCallback: %s", str);
}

void MSR_CallbackImpl(void *data)
{
    DBGF_TRACE("MSR_CallbackImpl...");

//    MSR_TrackData trackData;
//    MSR_DecodedData decodedData;
//    int errcode = MSR_GetData(1000, &trackData, &decodedData);
//    DBGF_TRACE("requested data from MSR. errcode %d", errcode);
//
//    if (errcode == MSR_OK)
//    {
//        DBGF_TRACE("track1 status %d data %s", trackData.t1.status, trackData.t1.data);
//        DBGF_TRACE("track2 status %d data %s", trackData.t2.status, trackData.t2.data);
//        DBGF_TRACE("track3 status %d data %s", trackData.t3.status, trackData.t3.data);
//
//        DBGF_TRACE("decoded track1:"
//                "\nPAN: %s"
//                "\nNAME: %s"
//                "\nEXP: %s"
//                "\nDISC: %s"
//                "\nSERVICE: %s"
//                "\nValid: %d",
//                decodedData.t1.pan,
//                decodedData.t1.name,
//                decodedData.t1.exp_date,
//                decodedData.t1.disc_data,
//                decodedData.t1.service_code,
//                decodedData.t1.valid);
//
//        DBGF_TRACE("decoded track2:"
//                        "\nPAN: %s"
//                        "\nEXP: %s"
//                        "\nDISC: %s"
//                        "\nSERVICE: %s"
//                        "\nValid: %d",
//                        decodedData.t2.pan,
//                        decodedData.t2.exp_date,
//                        decodedData.t2.disc_data,
//                        decodedData.t2.service_code,
//                        decodedData.t2.valid);
//
//        DBGF_TRACE("Card swiped %s", decodedData.t1.pan);
//    }

    BaseEvents* pEvents = BaseEvents::getInstance();
    pEvents->signalCardEvent();
}

PresentCardMonitor::PresentCardMonitor()
{
	;
}

PresentCardMonitor::~PresentCardMonitor()
{
	;
}


int PresentCardMonitor::TranslateTecSelNames(int techs) // translateTecSelNames
{
    int tecSel = 0;
    if (techs & card::ICard::MSR)
    {
    	tecSel |= CTS_MSR;
    }

    if (techs & card::ICard::CONTACT)
    {
    	tecSel |= CTS_CHIP;
    }

    if (techs & card::ICard::CTLS)
    {
    	tecSel |= CTS_CTLS;
    }
    return tecSel;
}

int PresentCardMonitor::TranslateCTSToCardEntryMode(int tech)
{
	int ret = card::ICard::CARD_TECH_UNDEFINED;

    switch (tech)
    {
        case CTS_MSR:
            ret = card::ICard::MSR;
            break;

        case CTS_CHIP:
            ret = card::ICard::CONTACT;
            break;

        case CTS_CTLS:
            ret = card::ICard::CTLS;
            break;
    }

	return ret;
}

void PresentCardMonitor::CtsCallbackImpl(void *data)
{
    DBGF_TRACE("CtsCallbackImpl...");
    platform::PlatformDependencyOwner::getStub().sleep(1);

//    int techSelected = 0;
//    int errcode = PresentCardMonitor::GetSelectedTechnology(techSelected);
//    DBGF_TRACE("Selected tech %x errcode %x", techSelected, errcode);

    BaseEvents* pEvents = BaseEvents::getInstance();
	pEvents->signalCardEvent();
}

void PresentCardMonitor::CtsCardRemovalCallbackImpl(void *data)
{
    DBGF_TRACE("CtsCardRemovalCallbackImpl...");
    BaseEvents* pEvents = BaseEvents::getInstance();
    pEvents->signalCardRemovalEvent();
}

int PresentCardMonitor::Start(int monitorTechnologies, int timeout)
{
    DBGF_TRACE("Start monitorTechnologies %x", monitorTechnologies);

    char version[64];
    cts_Version(version, 64);
    DBGF_TRACE("cts_Version %s", version);
//    MSR_Version(version, 64);
//    DBGF_TRACE("MSR_Version %s", version);

    cts_SetTraceCallback(TraceCallback, NULL);
//    MSR_SetTraceCallback(TraceCallback, NULL);

	unsigned char *options = new unsigned char[1];
	memcpy(options, "\0", 1);
	unsigned char options_len = 0;
//
	int tecSel = TranslateTecSelNames(monitorTechnologies);
	DBGF_TRACE("monitorTechnologies %x", monitorTechnologies);
	int res = cts_StartSelection(tecSel, timeout, &PresentCardMonitor::CtsCallbackImpl, NULL, NULL, options_len);
	delete [] options;
	DBGF_TRACE("cts_StartSelection [%d]", res);
    return res;

//    DBGF_TRACE("MSR supported only!!!!");
//    int errcode = MSR_Activate(MSR_CallbackImpl, NULL);
//    DBGF_TRACE("Started MSR monitor. %d", errcode);

//    return errcode;
}

int PresentCardMonitor::GetSelectedTechnology(int & technology)
{
	unsigned char technologySelected = 0;
	unsigned char buffer[100] = {0};
	unsigned short buffersize = sizeof(buffer);
	int rc = cts_WaitSelection(&technologySelected, buffer, &buffersize,/* 60000*/0);//--HSHM--240817-- as we use CB function we should use zero timeout
	DBGF_TRACE("cts_WaitSelection tec [%x] rc [%x]", technologySelected, rc);

	if (rc == CTS_NO_CHIP)
	{
	    return CARD_CHIP_NOT_INITIALIZED;
	}
	else if(rc != CTS_OK)
	{
        return CARD_INTERNAL_ERROR;
	}


	/* NOTE: cts_WaitSelection returns a bunch of values like CTS_CARDFOUND, CTS_NOCHIP, CTS_INPROGRESS, etc.,
	 * but, we only care if it is CTS_CARDFOUND, and for rest of the return values, the technologySelected will
	 * be zero or something like that!
	 */
	technology = TranslateCTSToCardEntryMode(technologySelected);

//    technology = card::ICard::MSR;

	return CARD_SUCCESS;
}

int PresentCardMonitor::Stop()
{
//    return MSR_Deactivate();
    return cts_StopSelection();
}

int PresentCardMonitor::RemoveCard()
{
    int ret = cts_WaitCardRemoval(PresentCardMonitor::CtsCardRemovalCallbackImpl, 0);
    if ((ret != CTS_OK) || (ret != CTS_IN_PROGRESS))
    {
        DBGF_TRACE("cts_WaitCardRemoval failed");
        CtsCardRemovalCallbackImpl(0);
    }

    return CARD_SUCCESS;
}
} /* namespace Card */
