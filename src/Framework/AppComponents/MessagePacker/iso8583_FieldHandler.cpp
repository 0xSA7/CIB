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

DL_ISO8583_MSG_HANDLER *ISO8583_DEFS_2003_GetHandler ( DL_ISO8583_MSG_FIELD_DEF* _ptrFields, bool isDCC )
{
	setDCC(isDCC);
    // sets the specified iso handler
	DL_ISO8583_DEFS_2003_GetHandler ( &_handler.isoHandler );

	_handler.fieldArr = _ptrFields;
	_handler.fieldItems = (DL_UINT8)(sizeof(_ptrFields)/sizeof(DL_ISO8583_MSG_FIELD_DEF));

	return &_handler;
}

/********************************************************************************************************************/

void setDCC(bool isDCC){
	if(isDCC){
		_iso8583_2003_fields[5]  = {kDL_ISO8583_N  , 12,kDL_ISO8583_FIXED  };
		_iso8583_2003_fields[44] = {kDL_ISO8583_ANS, 25,kDL_ISO8583_LLVAR};
		_iso8583_2003_fields[50] = {kDL_ISO8583_ANS , 3 ,kDL_ISO8583_FIXED};
		_iso8583_2003_fields[55] = {kDL_ISO8583_ANS  ,999,kDL_ISO8583_LLLLVAR };
		_iso8583_2003_fields[56] = {kDL_ISO8583_ANS  , 999,kDL_ISO8583_LLLLVAR  };
		_iso8583_2003_fields[57] = {kDL_ISO8583_ANS  ,  999,kDL_ISO8583_LLLLVAR  };
		_iso8583_2003_fields[58] = {kDL_ISO8583_ANS  , 999,kDL_ISO8583_LLLLVAR  };
		_iso8583_2003_fields[59] = {kDL_ISO8583_ANS,999,kDL_ISO8583_LLLLVAR };
		_iso8583_2003_fields[60] = {kDL_ISO8583_ANS,999,kDL_ISO8583_LLLLVAR };
	}else{
		//_iso8583_2003_fields[5]  = {kDL_ISO8583_N  , 16,kDL_ISO8583_FIXED  };
		_iso8583_2003_fields[44] = {kDL_ISO8583_ANSB,9999,kDL_ISO8583_LLLLVAR};
		_iso8583_2003_fields[50] = {kDL_ISO8583_N,3,kDL_ISO8583_FIXED};
		_iso8583_2003_fields[55] = {kDL_ISO8583_B  ,255,kDL_ISO8583_LLLVAR };
		_iso8583_2003_fields[56] = {kDL_ISO8583_N  , 41,kDL_ISO8583_LLVAR  };
		_iso8583_2003_fields[57] = {kDL_ISO8583_N  ,  3,kDL_ISO8583_FIXED  };
		_iso8583_2003_fields[58] = {kDL_ISO8583_N  , 11,kDL_ISO8583_LLVAR  };
		_iso8583_2003_fields[59] = {kDL_ISO8583_ANS,999,kDL_ISO8583_LLLVAR };
		_iso8583_2003_fields[60] = {kDL_ISO8583_ANS,999,kDL_ISO8583_LLLVAR };
	}
}
