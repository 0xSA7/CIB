//  AppException.h
//  VrX
//
//  Created by Munikrishna R on 6/19/14.
//
//

#ifndef _APP_EXCEPTION_H_
#define _APP_EXCEPTION_H_
#include <string>
#include<iostream>
#include <sstream>
#include <vector>
#include <log/liblog.h>

using namespace std;
/*
#ifdef _EXCEPTION_LOGGING
#define     ERROR_RETURN(ErrorCode)         {std::stringstream FTrace;\
                                            FTrace<< __func__<<":"<<__LINE__ <<";";\
                                            std::string FuncTrace = FTrace.str();\
                                            AppException *Expt = AppException::GetInstance();\
                                            Expt->SetErrorCode(ErrorCode);Expt->SetFunctionTrace(FuncTrace);\
                                            return ErrorCode;}
#else
#define     ERROR_RETURN(ErrorCode)         { return ErrorCode; }
#endif
*/
#define     ERROR_RETURN(ErrorCode)         {							\
	DBGF_TRACE("ERROR_RETURN(%x)..%s %d", ErrorCode, __FILE__, __LINE__); \
 												return ErrorCode;										\
 											}

#define    DUMP_EXCEPTION()                 {LogException();}


#define     LOG_HEAP_STATUS(Location)       {std::stringstream stream;\
                                            stream << __FILE__<<":"<<__LINE__ <<":" << Location << ":"<< "  MAX HEAP:" <<_heap_max() << "  HEAP CURRENT:" <<_heap_current();\
                                            LogHeapStatus(stream.str());}


#define     CHECK_HEAP()         {checkHeap();}


/**
 * @brief This class is a storage class for the error code and tracing of the function calls in case of exceptions
 */

class AppException
{
    public:
    /**
	* @brief GetInstance
	*
	* @param[None] 
	*/
    static AppException* GetInstance();

    /**
    * @brief DestroyAppException
    *
    * @param[None] 
    */
    static void  DestroyAppException();

    void SetErrorCode(int Error)
    {
        if(ErrorCode == 0)
            ErrorCode = Error;
    }
    int GetErrorCode()
    {
        return ErrorCode;
    }
    void SetFunctionTrace(std::string func)
    {
        ErrorBranch.append(func.c_str(),func.length());
    }
    std::string GetFunctionTrace()
    {
        return ErrorBranch;
    }
    void clear()
    {
        ErrorCode = 0;
        ErrorBranch.clear();
    }
    private:
        static AppException* ptrAppExceptionInstance;
        int ErrorCode;
        std::string ErrorBranch;

    AppException()
    {
        ErrorCode = 0;
        ErrorBranch.clear();
    }
    AppException(AppException const &Obj){};

    AppException* operator=(AppException const &Obj){return ptrAppExceptionInstance;};

    // de-allocating memory as req
    // returns: none 
    ~AppException()
    {
        if(ptrAppExceptionInstance)
        {
            delete ptrAppExceptionInstance;
            ptrAppExceptionInstance = NULL;
        }
    }
};

void LogException();
void LogHeapStatus(std::string stream);
void checkHeap ();


inline void ClearException()
{
    AppException *Expt = AppException::GetInstance();
    if(Expt!=NULL)
    Expt->clear();
}

inline int GetErrorCode()
{
    AppException *Expt = AppException::GetInstance();
    return Expt->GetErrorCode();
}

#endif /* _APP_EXCEPTION_H_ */

