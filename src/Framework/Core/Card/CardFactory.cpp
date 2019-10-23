/*
 * CardFactory.cpp
 *
 *  Created on: May 17, 2014
 *      Author: KasiN1
 */

#include "CardFactory.h"
//#include "ManualCardTransaction.h"
#include "MsrCardTransaction.h"
#include "EMVCTCardTransaction.h"
#include "EMVCTLSCardTransaction.h"
#include "ManualCardTransaction.h"

namespace card
{

ICard * CardFactory::GetCard(int id)
{
    ICard * card;
    switch(id)
    {
    case ICard::MANUAL:
        card = new ManualCardTransaction();
        break;

    case ICard::MSR:
        card = new MsrCardTransaction();
        break;
    case ICard::CONTACT:
        card = new EMVCTCardTransaction();
        break;
    case ICard::CTLS:
        card = new EMVCTLSCardTransaction();
        break;
    default:
        card = NULL;
    }

    return card;
}
} /* namespace Card */
