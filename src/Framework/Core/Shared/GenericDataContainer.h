//
//  TransactionDataContainer.h
//  VrX
//
//  Created by Martin Stoufer on 4/9/14.
//
//

#ifndef GenericDataContainer_
#define GenericDataContainer_

#include <iostream>
//#include <array>
// include time.h. For VRX its time2.h for VOS its time.h (std from linux)
#ifdef _VRXEVO
#include <time2.h>
#endif

#ifdef _VOS
#include <time.h>
#endif
#include <map>
#include "Common.h"
#include "TransactionTags.h"
#include "Amount.h"

namespace transaction
{
	enum TagStatus
	{
		TAG_FOUND=0,
		TAG_NOTFOUND
	};
	//Class To Store and Retrieve Transaction Details
    class GenericDataContainer
    {

    public:
        GenericDataContainer(common::TransactionType type);
        GenericDataContainer();
       // virtual ~GenericDataContainer();
        /*To Prevent any unintentional deletion of Generic Data Container
         * */
        virtual ~GenericDataContainer();
        void DeleteGenericDataContainer(GenericDataContainer *ptr=NULL);
        void SetDataAmount(const std::string tag, common::Amount value);
        void SetDataBool(const std::string tag, bool value);
        void SetDataInt(const std::string tag, int value);
        void SetDataLong(const std::string tag, long value);
        void SetDataString(const std::string tag, std::string value);
        void SetDataBinary(const std::string tag,int length, const char *buffer);
        void SetDateTime(const std::string tag,struct tm datatime);
        void SetDataChar(const std::string tag,unsigned char charValue);

        void Reset();

        transaction::TagStatus GetDataAmount(const std::string tag, common::Amount & amountValue);
        transaction::TagStatus GetDataBool(const std::string tag,bool &boolValue);
        transaction::TagStatus GetDataLong(const std::string tag,long &longValue);
        transaction::TagStatus GetDataInt(const std::string tag,int &intValue);
        transaction::TagStatus GetDataString(const std::string tag,std::string &stringValue);
        transaction::TagStatus GetDataBinary(const std::string tag,std::string &binaryValue);
        transaction::TagStatus GetDateTime(const std::string tag,struct tm& dateTime);
        transaction::TagStatus GetDataChar(const std::string tag,unsigned char &charValue);

    private:
        std::map<const std::string, common::Amount>::const_iterator itAmount;
        std::map<const std::string, std::string>::const_iterator itString;
        std::map<const std::string, long>::const_iterator itLong;
        std::map<const std::string, int>::const_iterator itInt;
        std::map<const std::string, bool>::const_iterator itBool;
        std::map<const std::string, struct tm>::iterator itDateTime;
        std::map<const std::string, unsigned char>::iterator itChar;

        std::map<const std::string, common::Amount> txnDataAmount;
        std::map<const std::string, std::string> txnDataString;
        std::map<const std::string, long> txnDataLong;
        std::map<const std::string, int> txnDataInt;
        std::map<const std::string, bool> txnDataBool;
        std::map<const std::string, struct tm> txnDateTime;
        std::map<const std::string, unsigned char> txnChar;
    };
}
#endif /* defined(GenericDataContainer_) */
