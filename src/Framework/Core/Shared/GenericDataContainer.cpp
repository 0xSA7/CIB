//
//  GenericDataContainer.cpp
//  VrX
//
//  Created by Martin Stoufer on 4/9/14.
//
//

#include "GenericDataContainer.h"

namespace transaction
{
    GenericDataContainer::GenericDataContainer(common::TransactionType type)
    {
    	Reset();

    	SetDataInt(TAG_TXN_TRN_TYPE,type);
    }
    
    GenericDataContainer::GenericDataContainer()
    {
        Reset();
    }

    GenericDataContainer::~GenericDataContainer()
    {
      

    }
    
    void GenericDataContainer::SetDataAmount(const std::string tag, common::Amount value)
    {
        txnDataAmount[tag] = value;
    }

    void GenericDataContainer::SetDataBool(const std::string tag, bool value)
    {
        txnDataBool[tag] = value;
    }

    void GenericDataContainer::SetDataInt(const std::string tag, int value)
    {
        txnDataInt[tag] = value;
    }

    void GenericDataContainer::SetDataLong(const std::string tag, long value)
    {
        txnDataLong[tag] = value;
    }

    void GenericDataContainer::SetDataString(const std::string tag, std::string value)
    {
        txnDataString[tag] = value;
    }

    void GenericDataContainer::SetDataBinary(const std::string tag,int length, const char *value)
    {
    	std::string binaryString;
    	binaryString.append(value,length);
    	txnDataString[tag]=binaryString;
    }

    void GenericDataContainer::SetDateTime(const std::string tag,struct tm datetime)
    {
    	txnDateTime[tag]=datetime;
    }

    void GenericDataContainer::SetDataChar(const std::string tag,unsigned char charValue)
    {
    	txnChar[tag]=charValue;
    }

    transaction::TagStatus GenericDataContainer::GetDataAmount(const std::string tag, common::Amount & amountValue)
    {
        itAmount = txnDataAmount.find(tag);

        if(itAmount == txnDataAmount.end())
            return transaction::TAG_NOTFOUND;

        amountValue = itAmount->second;
        return transaction::TAG_FOUND;
    }

    transaction::TagStatus  GenericDataContainer::GetDataBinary(const std::string tag,std::string &stringValue)
	{
    	itString = txnDataString.find(tag);

		if(itString == txnDataString.end())
			return transaction::TAG_NOTFOUND;

		stringValue=itString->second;
		return transaction::TAG_FOUND;
	}

    transaction::TagStatus GenericDataContainer::GetDateTime(const std::string tag,struct tm& dateTime)
	{
    	itDateTime = txnDateTime.find(tag);
    	if(itDateTime == txnDateTime.end())
    		return transaction::TAG_NOTFOUND;

    	dateTime=itDateTime->second;
    	return transaction::TAG_FOUND;
	}

    transaction::TagStatus GenericDataContainer::GetDataString(const std::string tag,std::string &stringValue)
    {
        itString = txnDataString.find(tag);

        if(itString == txnDataString.end())
        	return transaction::TAG_NOTFOUND;

        stringValue=itString->second;
        return transaction::TAG_FOUND;
    }

    transaction::TagStatus GenericDataContainer::GetDataInt(const std::string tag,int &intValue)
    {
        itInt = txnDataInt.find(tag);

        if(itInt == txnDataInt.end())
            return transaction::TAG_NOTFOUND;

        intValue=itInt->second;
        return transaction::TAG_FOUND;
    }

    transaction::TagStatus GenericDataContainer::GetDataLong(const std::string tag,long &longValue)
    {
        itLong = txnDataLong.find(tag);

        if(itLong == txnDataLong.end())
        	return transaction::TAG_NOTFOUND;

        longValue= itLong->second;
        return transaction::TAG_FOUND;
    }

    transaction::TagStatus GenericDataContainer::GetDataBool(const std::string tag,bool &boolValue)
    {
        itBool = txnDataBool.find(tag);

        if(itBool == txnDataBool.end())
        	return transaction::TAG_NOTFOUND;

        boolValue=itBool->second;
        return transaction::TAG_FOUND;
    }

    transaction::TagStatus GenericDataContainer::GetDataChar(const std::string tag,unsigned char &charValue)
    {
    	itChar=txnChar.find(tag);

    	if(itChar == txnChar.end())
			return transaction::TAG_NOTFOUND;

    	charValue=itChar->second;
		return transaction::TAG_FOUND;
    }

    void GenericDataContainer::DeleteGenericDataContainer(GenericDataContainer *ptr)
    {
    	if(ptr!=NULL)
    		delete ptr;
    	else
    		delete this;
    }

    void GenericDataContainer::Reset()
    {
        txnDataAmount.clear();
        txnDataString.clear();
        txnDataLong.clear();
        txnDataInt.clear();
        txnDataBool.clear();
        txnDateTime.clear();
        txnChar.clear();
    }
}
