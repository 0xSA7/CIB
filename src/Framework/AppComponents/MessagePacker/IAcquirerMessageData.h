/*
 * IAcquierMessageData.h
 *
 *  Created on: 02/07/2014
 *      Author: LionelB1
 */
#ifdef _WE_DONT_NEED_THIS
#ifndef IACQUIERMESSAGEDATA_H_
#define IACQUIERMESSAGEDATA_H_

#include <map>

namespace transaction
{
	class GenericDataContainer ;
}


struct MessageParams
{
    std::string SecondaryBitmap;
    std::string ProcCode;
    std::string NMIC;
};



class IAcquirerMessageData
{

public:

	// get the value of a Field
	virtual void GetFieldValue ( DL_UINT16  msgId, DL_UINT16 fieldNum, std::string& fieldValue, DL_UINT16& fieldLength ) = 0;
	// set the value of a Field
	virtual void SetFieldValue ( DL_UINT16  msgId, DL_UINT16 fieldNum, std::string fieldValue, DL_UINT16 fieldLength ) = 0;

	virtual void setTransactionDataContainer(transaction::GenericDataContainer* TxnDataContainer) = 0;

	virtual transaction::GenericDataContainer* getTransactionDataContainer(void) = 0;

	virtual void setMessageParams(MessageParams* MsgDef) = 0;

	virtual void Initialize(void) = 0;

	virtual void GetRequestData(std::map<int, std::string> &ReqData) = 0;

	virtual void GetResponseData(std::map<int, std::string> &RespData) = 0;

	virtual int AddTLV(char* buffer, int bufferSize, unsigned int bufferUsed, char * tag, unsigned int tagSize, char * value, unsigned int valueSize) = 0;

	virtual int FindTLV(const char* buffer, int bufferSize, char * tag, unsigned int tagSize, char* value, unsigned int maxValueSize) = 0;

} ;

#endif /* IACQUIERMESSAGEDATA_H_ */
#endif
