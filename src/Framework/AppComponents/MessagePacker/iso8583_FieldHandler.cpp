//  ISO8583FieldHandler.cpp
//  VrX
//
//  Created by Iyappan Arunachalam on 5/4/14.
//
//
#include "iso8583/dl_iso8583.h"
#include "iso8583_FieldHandler.h"


static DL_ISO8583_MSG_HANDLER _handler;	
	
/********************************************************************************************************************/

void DL_ISO8583_DEFS_2003_GetHandler ( DL_ISO8583_HANDLER *oHandler )
{
	DL_ISO8583_COMMON_SetHandler(
		_iso8583_2003_fields,
		(DL_UINT8)(sizeof(_iso8583_2003_fields)/sizeof(DL_ISO8583_FIELD_DEF)),
		oHandler);

	return;
}

/********************************************************************************************************************/

DL_ISO8583_MSG_HANDLER *ISO8583_DEFS_2003_GetHandler ( DL_ISO8583_MSG_FIELD_DEF* _ptrFields )
{
    // sets the specified iso handler
	DL_ISO8583_DEFS_2003_GetHandler ( &_handler.isoHandler );

	_handler.fieldArr = _ptrFields;
	_handler.fieldItems = (DL_UINT8)(sizeof(_ptrFields)/sizeof(DL_ISO8583_MSG_FIELD_DEF));

	return &_handler;
}

/********************************************************************************************************************/
