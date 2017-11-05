
#include <stdio.h>
#include <iostream>

#include <log/liblog.h>
#include "AppException.h"
#include "CallStackReport.h"

using namespace std;

AppException* AppException::ptrAppExceptionInstance = NULL;  


AppException* AppException::GetInstance()
{
	if (!ptrAppExceptionInstance)		// Only allow one instance of class to be generated.
		ptrAppExceptionInstance = new AppException;
	
	return ptrAppExceptionInstance;
}

void AppException::DestroyAppException()
{
	if (ptrAppExceptionInstance!=NULL)		// Only allow one instance of class to be generated.
		delete ptrAppExceptionInstance;
	
	ptrAppExceptionInstance = NULL;
}

void LogException()
{
	//#ifdef _VRXEVO

	CallStackReport rep;

	std::string LogLine;
	AppException *Expt = AppException::GetInstance();
	LOGF_ERROR("AppException Error: %x", Expt->GetErrorCode());
	// DBGF_TRACE("AppException Length:%d Function Trace: %s", Expt->GetFunctionTrace().length(), Expt->GetFunctionTrace().c_str());

	rep.AddLineFormat("AppException Error: %x", Expt->GetErrorCode());

	for (int index = 0; index < Expt->GetFunctionTrace().length(); index += 60)
	{
		LogLine = Expt->GetFunctionTrace().substr(index,60);
		LOGF_ERROR("%s", LogLine.c_str());
		rep.AddLine(LogLine.c_str());
	}

	//rep.Print(); - Commented for Demo
	//#endif
}

void LogHeapStatus(std::string log)
{
	LOGF_ERROR("LogHeapStatus. %s",log.c_str());
}



void checkHeap ()
{
	int   err;
	void *addr;
	unsigned long  hdr;
	  char szBuf[80] = {'\0'} ;

#ifdef _VRXEVO
	err = check_heap(&addr, &hdr);
#else
	err = 1 ;
#endif
	  if (err){
			sprintf(szBuf,"Err	%d\naddr %p\nhdr  %08lX\n", err, addr, hdr) ;
			DBGF_TRACE("HEAP Not Ok:%s",szBuf);
	  }
	  else{
			DBGF_TRACE("heap ok\n");
	  }
}



