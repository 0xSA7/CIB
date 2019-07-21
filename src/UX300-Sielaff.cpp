#ifndef _VOS2
#ifndef _VRXEVO

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


extern "C"
{
	#include <svcmgr/svc_mdb.h>
	#include <stbymcu.h>
}


#include <log/liblog.h>
#include <html/gui.h>
#include <time.h>
#include <stdint.h>
#include "UX300-Sielaff.h"
#include "Flows/PurchaseFlow.h"
#include "Framework\Core\PlatformSpecific\PlatformDependencyOwner.h"
#include "Framework/AppComponents/FinancialTransactions/Purchase.h"
#include "Framework\AppComponents\Config\IConfigProvider.h"
#include "Framework\AppComponents\Config\keys_config.h"
#include "Framework\Core\Utilities\string_utils.h"

#include "Framework/AppComponents/Config/keys_config.h"
#include "Flows/SettlementFlow.h"
using namespace RefPayApp;
using namespace vfiafc;
using namespace config;
//using namespace utility;

extern int inGUIInputAction(int inOption, const char *szTitle, char *szAux, char *szResult, int inLength);

std::string GetSettelTime()
{
	IConfigProvider* configProvider = AppComponents::getInstance()->getConfig();
	if(!configProvider)
	{
		DBGF_TRACE("Instance of configManager is not available");
		ERROR_RETURN(NULL);
	}

   std::string settelTime;
   if ((configProvider->get(config::CONFIG_TERMINAL_AUTO_SETTLE_TIME, settelTime)==false) || (settelTime == "NA"))
   {
	LOGF_TRACE("Failed to get if purchase enabled");
	 ERROR_RETURN(NULL);
   }

  // if(!utility::util::ValidateTime(settelTime))
//   ERROR_RETURN(NULL);

   return settelTime;
}

int AutoSettelmentCheck()
{
	std::string currTime;
	IConfigProvider* configProvider = AppComponents::getInstance()->getConfig();
	//Setting the Working Key
	if(!configProvider)
	{
		DBGF_TRACE("Instance of configManager is not available");
		ERROR_RETURN(NULL);
	}
	////--HSHM-- get batch open time YYYYMMDDHHMM after each settlement it should be set to 000000000000
	//if current date >
    std::string batchOpenTime;
    long long ll_batchOpenTime=0L;
    std:string currentDateTime;
	if ((configProvider->get(config::CONFIG_ACQUIRER_BATCH_OPEN_TIME, batchOpenTime)==false) ||
			batchOpenTime.empty())
    {
		LOGF_TRACE("Failed to get  Batch open time: %s",batchOpenTime.c_str());
		ERROR_RETURN(NULL);
    }

	LOGF_TRACE("Get Batch open time: %s",batchOpenTime.c_str());
	utility::getCurrentDateTime(utility::YYYYMMDD,currentDateTime);
	utility::getCurrentDateTime(utility::HHMMSS, currTime);
	currentDateTime=currentDateTime+currTime;
	long long ll_currentDateTime=0L;

	LOGF_TRACE("currentDateTime:%s , batchOpenTime:%s",currentDateTime.c_str(),batchOpenTime.c_str());
	if(currentDateTime.compare(batchOpenTime)<0)
    {
		LOGF_TRACE("currentDateTime < batchOpenTime");
		ERROR_RETURN(NULL);
    }

//	if((!utility::strtoll(batchOpenTime.c_str(),ll_batchOpenTime,10))||(0L==ll_batchOpenTime))
//	{
//		LOGF_TRACE("failed to get batch open time long or no batch exists");
//		ERROR_RETURN(NULL);
//	}
//	if(!utility::strtoll(currentDateTime.c_str(),ll_currentDateTime,10))
//	{
//		LOGF_TRACE("failed to get batch current time long");
//		ERROR_RETURN(NULL);
//	}

	if(
		  (
				  (!utility::strtoll(batchOpenTime.c_str(),ll_batchOpenTime,10))||
				  (0L==ll_batchOpenTime)
		   )||
		   (
				   0==(ll_batchOpenTime=utility::getTimeinSecs(batchOpenTime))
		   )
	   )
	{
		LOGF_TRACE("failed to get batch open time long or no batch exists");
		ERROR_RETURN(NULL);
	}
	if(0==(ll_currentDateTime=utility::getTimeinSecs(currentDateTime)))
	{
		LOGF_TRACE("failed to get batch current time long");
		ERROR_RETURN(NULL);
	}
	if(/*1000000L*/(24*60*60)>(ll_currentDateTime-ll_batchOpenTime))//will fail for last day in month or last day in year so we use seconds instead
	{
		//diff is less than one day
		LOGF_TRACE("diff is less than one day: %d",(ll_currentDateTime-ll_batchOpenTime));


		std::string currentDate;
		utility::getCurrentDateTime(utility::YYYYMMDD,currentDate);
		std::string settleDateTime=batchOpenTime.substr(0,8);
		long long ll_SettlDateTime=0L;

	   std::string settelTime = GetSettelTime();

		if(settelTime.empty())
		{
			LOGF_TRACE("Failed to get Batch open time");
			ERROR_RETURN(NULL);
		}

		settleDateTime=settleDateTime+settelTime;
		ll_SettlDateTime=utility::getTimeinSecs(settleDateTime);
		ll_SettlDateTime+=(24*60*60);
		//long long DiffinSecnds = utility::util::GettimerDiffinSec(currTime,settelTime);

		//return 0;

		return (ll_currentDateTime>=ll_SettlDateTime)?1:0;

	}
	else
		return 1;


	/*
	 *   utility::getCurrentDateTime(utility::HHMMSS, currTime);
	   std::string settelTime = GetSettelTime();

		if(settelTime.empty())
		{
			LOGF_TRACE("Failed to get Batch open time");
			ERROR_RETURN(NULL);
		}

		long long DiffinSecnds = utility::util::GettimerDiffinSec(currTime,settelTime);

		//return 0;
		return (currTime>=settelTime)?1:0;
	 */

}

int ReleaseRcs(MdbConfig * cfg)
{
	if (cfg)
	{
			free(cfg);
	}

	mdb_closeDevices();
	if (errno != 0)
	{
		DBGF_TRACE("Cannot close the MDB devices. Error %d.\n", errno);
		return -1;
	}
	return 0;
}

int GetVendAmt(unsigned char* VendRequest,char* szFormattedAmount,int size)
{
	char tmp[3]; tmp[2] = 0;

	char ActualAmt[12];
	memset(ActualAmt,0,sizeof(ActualAmt));

	for(int j=2;j<size+2;j++)
	{
		sprintf(tmp,"%02X",VendRequest[j]);
		strcat(ActualAmt,tmp);
	}
	char szAmount[10];
	sprintf(szAmount,"%d",((int)strtol(ActualAmt, NULL, 16))/100);
	sprintf((char *)szFormattedAmount,"%s %.2f","LE",atof((char *)szAmount));

	return (int)strtol(ActualAmt, NULL, 16);
}

void DisplayIdle()
{
	vfigui::uiDisplay("<p align='center'>***VENDING***<br/></p><p align='center'>Select product from<br/>Vending and press<br/>Start</p>");
}

void DisplayPleaseWait()
{
	vfigui::uiDisplay("<p align='center'>***NOW VENDING***<br/></p><p align='center'Please Wait<br/></p>");
}

int ProcessVendingMahchine()
{	

	struct MdbConfig * cfg;
	struct MdbCommand * rcvCmd;
	mdb_setupDevices();
	if (errno != 0)
	{
		DBGF_TRACE("Cannot open the MDB devices. Error %d.\n", errno);
		return -1;
	}

	/*** TEST ***/
	stbymcu_open();
	stbymcu_mdb_ready_data_push();
	DBGF_TRACE("ready_for_data_push: %d\n", errno);

	cfg = mdb_getConfig();
	if(errno)
	{
		DBGF_TRACE("failed in mdb_getConfig, quiting...\n");
		return ReleaseRcs(cfg);
	}
	DBGF_TRACE("trying to use cfg\n");
	DBGF_TRACE("Current config: MdbOn=%d, AutoAck=%d, AutoReset=%d, AutoSetup=%d\n", cfg->MdbOn, cfg->AutoACK, cfg->AutoReset, cfg->AutoSetup);
	
	cfg->MdbOn = 1;
	cfg->AutoACK = 1;
	cfg->AutoReset = 0;
	cfg->AutoSetup = 0;
	mdb_setConfig(*cfg);
	if (errno != 0)
	{
		DBGF_TRACE("Cannot configure MCU for MDB usage. Error %d.\n", errno);
		return ReleaseRcs(cfg);
	}
	int block_time = 7;
	errno = mdb_setBusTimings(block_time, 1); //Timings: response block_time ms, inter-byte 1 ms
	if (errno != 0)
		printf("Cannot set timing with mdb_setBusTimings. Error %d.\n", errno);
	else
		printf("set Timings: response %d ms, inter-byte 1 ms", block_time);

	unsigned char readerLevel = 0x03;
	unsigned char countryCode[] = {0x18,0x18};
	//////////////////////////////////////////////////////////////////
	/////////////////////mdb_sendPeripheralId/////////////////////////
	unsigned char manufCode[] = {0x56, 0x46, 0x49}; //VFI
	unsigned char modelNumber[] = {0x41, 0x56, 0x54, 0x2E, 0x63, 0x6F, //"AVT.comp    "UX300       "
								  0x6D, 0x70, 0x20, 0x20, 0x20, 0x20};
	unsigned char softwareVersion[]= {0x04, 0x32};
	unsigned char serialNumber[] = {0x30, 0x30, 0x30, 0x30, 0x30, 0x30,
								   0x30, 0x30, 0x30, 0x30, 0x30, 
								   0x30, 0x41, 0x56, 0x54, 0x2E};
	unsigned int optFeatures = 0x25;//0x27;
	////////////////////////////////////////////////////////////// 00000027D7
	///////////////////mdb_sendDiagnosticResponse//////////////////
	unsigned char diagnostic_data[] = {0x01,0x02,0x03,0x04,0x05};
	//////////////////////////////////////////////////////////////
	unsigned char paymentMediaId[] = {0x00,0x53,0x44,0x16};
	unsigned char paymentType = 0x00;
	unsigned char paymentData[] = {0x00,0x00};
	unsigned char userLanguage[] = "en";
	unsigned char currencyCode[] = {0x18,0x18};
	unsigned char cardOptions = MDB_CARDOPT_DISPLAY;
	unsigned int amount = 200u;
	//////////////////////////////////////////////////////////////
	//--HSHM--190418-- auto settle
	bool isVending=false;
	int isSettlNeeded=AutoSettelmentCheck();
	DBGF_TRACE("Setting optional features mdb_setOptionalFeatures \n");
	errno = mdb_setOptionalFeatures(optFeatures);
	if (errno != 0)
		{
			DBGF_TRACE("can not set optional feature with mdb_setOptionalFeatures. Error %d.\n", errno);
		}
	//////////////////////////////////////////////////////////////
	DisplayIdle();

	int i;
	int j;
	char product_price[5];
	for (i=0;i<1000;i++)
	{
		//DBGF_TRACE("Receving Commands ....\n");
		if ((rcvCmd = mdb_receive()) != NULL)
		{
			unsigned char cmdType;
			cmdType = mdb_cmdType(rcvCmd->cmd, rcvCmd->len);
			printf("Found Command: %d - length:%d\n", cmdType, rcvCmd->len);
			printf("Command Bytes: ");
			for(j=0;j<rcvCmd->len;j++)
				printf("%02X ",rcvCmd->cmd[j]);
			printf("\n");
			
			switch (cmdType)
			{
				case MDB_RESET:
					DBGF_TRACE("Received MDB_RESET \n");
				{
					DBGF_TRACE("calling just reset\n");
					mdb_sendJustReset();
					if (errno != 0)
						DBGF_TRACE("Error sending Just Reset. Error %d.\n", errno);
					break;
				}
				case MDB_SETUP_CONFDATA:
					DBGF_TRACE("Received MDB_SETUP_CONFDATA \n");
				{
					//03 18 18 01 02 19 01
					DBGF_TRACE("columns on display %d\n",rcvCmd->cmd[3]);
					DBGF_TRACE("rows on display %d\n",rcvCmd->cmd[4]);
					DBGF_TRACE("display info%d\n",rcvCmd->cmd[5]);
					mdb_setDisplayData(rcvCmd->cmd[3],rcvCmd->cmd[4],rcvCmd->cmd[5]);
					mdb_sendReaderConfigData(readerLevel, countryCode, 
											 0x01, 0x02, 
											 0x28, 0x01, 0);
                                
                    if (errno != 0)
						DBGF_TRACE("Error mdb_sendReaderConfigData. Error %d.\n", errno);
						break;
				}
				case MDB_IDENT:
					DBGF_TRACE("Received MDB_IDENT \n");
				{

				    mdb_sendPeripheralId(readerLevel, manufCode, modelNumber, softwareVersion, 
									   serialNumber, optFeatures);
					if (errno != 0)
						DBGF_TRACE("Error mdb_sendPeripheralId. Error %d.\n", errno);
						break;
				}
				case MDB_EXP_DIAG:
					DBGF_TRACE("Received MDB_EXP_DIAG \n");
				{
					DBGF_TRACE("sending mdb_sendDiagnosticResponse\n");
					mdb_sendDiagnosticResponse(diagnostic_data,5);
					if (errno != 0)
						DBGF_TRACE("Error mdb_sendDiagnosticResponse. Error %d.\n", errno);
						break;
				}
				case MDB_CANCEL:
					DBGF_TRACE("Received MDB_CANCEL \n");
				{
					DBGF_TRACE("calling mdb_sendCancelled\n");
					mdb_sendCancelled();
					if (errno != 0)
						DBGF_TRACE("Error mdb_sendCancelled. Error %d.\n", errno);
						break;
				}
				case MDB_SESSION_COMPLETE:
					DBGF_TRACE("Received MDB_SESSION_COMPLETE \n");
				{
					DBGF_TRACE("calling mdb_sendEndSession\n");
					mdb_sendEndSession();
					if (errno != 0)
						DBGF_TRACE("Error mdb_sendEndSession. Error %d.\n", errno);


					isVending=false;//--HSHM--190418--
						break;
				}
                case MDB_REVALUE_REQ:
                	DBGF_TRACE("Received MDB_REVALUE_LIMIT_REQ \n");
               {
//					if(1)
//					{
//						DBGF_TRACE("calling mdb_sendRevalueApproved\n");
//						mdb_sendRevalueApproved();
//						if (errno != 0)
//							DBGF_TRACE("Error mdb_sendRevalueApproved. Error %d.\n", errno);
//						break;
//					}
//					else
//					{
//						DBGF_TRACE("calling mdb_sendRevalueDenied\n");
//						mdb_sendRevalueDenied();
//						if (errno != 0)
//							DBGF_TRACE("Error mdb_sendRevalueApproved. Error %d.\n", errno);
//						break;
//					}
                		break;
			    }
				case MDB_REVALUE_LIMIT_REQ:
					DBGF_TRACE("Received MDB_REVALUE_LIMIT_REQ \n");
				{
//					if(1)
//					{
//						DBGF_TRACE("calling mdb_sendRevalueLimitAmount\n");
//						mdb_sendRevalueLimitAmount(readerLevel, 500);
//						if (errno != 0)
//							DBGF_TRACE("Error mdb_sendRevalueLimitAmount. Error %d.\n", errno);
//							break;
//					}
//					else
//					{
//						DBGF_TRACE("calling mdb_sendRevalueDenied\n");
//						mdb_sendRevalueDenied();
//						if (errno != 0)
//							DBGF_TRACE("Error mdb_sendRevalueApproved. Error %d.\n", errno);
//						break;
//					}
					break;
				}	
				case MDB_VEND_REQUEST:
				{
					int iResult=FLOW_RET_FAIL;


					char szFormattedAmount[20];
					memset(szFormattedAmount,0,sizeof(szFormattedAmount));

					int amount = GetVendAmt(rcvCmd->cmd,szFormattedAmount,sizeof(unsigned int));
					printf("Price in Decimal  = %u   piasters\n",amount);
					PurchaseFlow purchaseFlow;//--HSHM--200518--

					if(isSettlNeeded==0)//--HSHM--190418--
					{
						isVending=true;//--HSHM--190418--
						//--HSHM--200518--
						purchaseFlow.setBaseAmount(amount);
						iResult = purchaseFlow.execute();

						if(FLOW_RET_OK == iResult)
						{
							DBGF_TRACE("calling mdb_sendVendApproved\n");
							mdb_sendVendApproved(readerLevel, amount);
							if (errno != 0)
							{
								DBGF_TRACE("Error mdb_sendVendApproved. Error %d.\n", errno);
								purchaseFlow.setVendingResult(false);//--HSHM--200518--
							}
							else
							{
								DisplayPleaseWait();
								//Check for vend SUCCESS or FAILED
								int counter=0;
								bool isVen_Decision_Received=false;//--HSHM--130518--
								while((false==isVen_Decision_Received)&&(counter<1800))// ((rcvCmd = mdb_receive()) != NULL)
								{
									if((rcvCmd = mdb_receive()) == NULL)//--HSHM--130518
									{
										platform::PlatformDependencyOwner::getStub().sleep(100);

										counter++;//--HSHM--130518
										continue;
									}
									unsigned char cmdType;
									cmdType = mdb_cmdType(rcvCmd->cmd, rcvCmd->len);
									printf("Found Command: %d - length:%d\n", cmdType, rcvCmd->len);
									printf("Command Bytes: ");
									for(j=0;j<rcvCmd->len;j++)
										printf("%02X ",rcvCmd->cmd[j]);
									printf("\n");

									switch (cmdType)
									{
										case MDB_VEND_SUCCESS:
											isVen_Decision_Received=true;//--HSHM--130518--

											DBGF_TRACE("Received Decision_Received MDB_VEND_SUCCESS\n");
											purchaseFlow.setVendingResult(true);//--HSHM--200518--
											break;
										case MDB_VEND_FAILURE:
								//		case MDB_VEND_CANCEL://--HSHM--130518-- should we add MDB_VEND_CANCEL //EID removed cancel
											DBGF_TRACE("Received Decision_Received MDB_VEND_FAILURE or MDB_VEND_CANCEL\n");
											isVen_Decision_Received=true;//--HSHM--130518--
											//we should reversal the transaction
											purchaseFlow.setVendingResult(false);//--HSHM--200518--
											break;
									}

									platform::PlatformDependencyOwner::getStub().sleep(100);
									counter++;//--HSHM--130518
								}
								if(isVen_Decision_Received==false)//--HSHM--130518--
								{
									DBGF_TRACE("Decision not Received consider it as MDB_VEND_FAILURE\n");
									isVen_Decision_Received=true;//--HSHM--130518--
									purchaseFlow.setVendingResult(true);//EID--190219-- After Agreement with CIB and Agora, set Vending result to true after
																		//Successful authorisation in case no response from vending machine
								}

								//platform::PlatformDependencyOwner::getStub().sleep(5 * 1000);
							}//(errno != 0)
						}//(FLOW_RET_OK == iResult)
						else
						{
							DBGF_TRACE("calling mdb_sendVendDenied\n");
							mdb_sendVendDenied();
							if (errno != 0)
							DBGF_TRACE("Error mdb_sendVendDenied. Error %d.\n", errno);
						}

						if(isVending)
						{
							purchaseFlow.doCommit();//--HSHM--200518--
						}
						DisplayIdle();
					}//(isSettlNeeded==0)
					break;
				}
                case  MDB_VEND_CANCEL:
                	DBGF_TRACE("Received MDB_VEND_CANCEL \n");
                {
						DBGF_TRACE("calling mdb_sendVendDenied\n");
						mdb_sendVendDenied();
						if (errno != 0)
							DBGF_TRACE("Error mdb_sendVendDenied. Error %d.\n", errno);
							break;		
				}
				case MDB_VEND_REQUEST_NEG:
					DBGF_TRACE("Received MDB_VEND_REQUEST_NEG \n");
				{
//					if(1)
//					{
//						DBGF_TRACE("calling mdb_sendVendApproved\n");
//						mdb_sendVendApproved(readerLevel, 300);
//						if (errno != 0)
//							DBGF_TRACE("Error mdb_sendVendApproved. Error %d.\n", errno);
//							break;
//					}
//					else
//					{
//						DBGF_TRACE("calling mdb_sendVendDenied\n");
//						mdb_sendVendDenied();
//						if (errno != 0)
//							DBGF_TRACE("Error mdb_sendVendDenied. Error %d.\n", errno);
//							break;
//					}
//
					break;
				}
				case MDB_FTLR_REQ_TO_RCV:
					DBGF_TRACE("Received MDB_FTLR_REQ_TO_RCV \n");
				{
					unsigned char ucDestination = rcvCmd->cmd[2];
					//mdb_displayText("sending",3);
					mdb_FTLRespondToReceiveRequest(ucDestination,rcvCmd->cmd[4],(char*)"/dir/myfile",0,NULL,0,NULL,3,0);
					break;
				}
				case MDB_FTLR_REQ_TO_SEND:
					DBGF_TRACE("Received MDB_FTLR_REQ_TO_SEND \n");
				{
					unsigned char ucDestination = rcvCmd->cmd[2];
					DBGF_TRACE("received request to send from VMC\n");
					//mdb_displayText("receiving",3);
					int length=70;
					char data_arr[length];
					
					mdb_FTLReceiveFileExt((unsigned char)rcvCmd->cmd[3],(unsigned char)rcvCmd->cmd[4],(char*)"/dir/myfile",
										  (unsigned char)rcvCmd->cmd[5],(unsigned char)rcvCmd->cmd[6],(unsigned int)300,
										  (unsigned char *)data_arr,(unsigned int *)&length);
					break;
					mdb_FTLReceiveFileExt((unsigned char)rcvCmd->cmd[3],(unsigned char)rcvCmd->cmd[4],(char*)NULL,
							(unsigned char)rcvCmd->cmd[5],(unsigned char)rcvCmd->cmd[6],(unsigned int)300,
							(unsigned char *)data_arr,(unsigned int *)&length);
					DBGF_TRACE("real length %d bytes:\n",length);
					int y;
					for(y=0;y<length;y++)
					{
						DBGF_TRACE("%c",data_arr[y]);
					}
					DBGF_TRACE("\n");
					break;
				}
				case MDB_ENABLE:
					DBGF_TRACE("Received MDB_ENABLE \n");
//					DBGF_TRACE("calling mdb_sendBeginSession\n");
//					mdb_sendBeginSession(readerLevel, amount,paymentMediaId, paymentType,paymentData,
//							userLanguage,currencyCode,cardOptions);
//					if (errno != 0)
//						DBGF_TRACE("Error mdb_sendBeginSession. Error %d.\n", errno);
//
					 break;

				/*case :
					//mdb_sendFTLRequestToSend(unsigned char ucDestination, unsigned char ucFileID,
                    //unsigned char ucAnzBlock, unsigned char bLastSession);
					if (errno != 0)
						DBGF_TRACE("Error mdb_sendFTLRequestToSend\n");
						break;*/
				/*case 
					mdb_sendBeginSession(unsigned char readerLevel, unsigned int amount,
                  unsigned char *paymentMediaId, unsigned char paymentType,
                  unsigned char *paymentData, unsigned char *userLanguage,
                  unsigned char *currencyCode, unsigned char cardOptions);*/
                  /*case :
					//mdb_sendSendDataEntryRequestResp(unsigned char ucDataEntryLength, unsigned char bRepeatedReq,
                    //  const char *pcText, unsigned char ucTime);
                    if (errno != 0)
						DBGF_TRACE("Error mdb_sendSendDataEntryRequestResp\n");
						break;*/
				/*case :
					mdb_sendDataEntryCancel();
					if (errno != 0)
						DBGF_TRACE("Error mdb_sendDataEntryCancel\n");
						break;*/
                /*case 
					mdb_sendDateTime();
					if (errno != 0)
						DBGF_TRACE("Error \n");
						break;
				case 
					mdb_sendDateTimeRequest();
					if (errno != 0)
						DBGF_TRACE("Error \n");
						break;
				case
					mdb_sendOutOfSequence(unsigned char readerLevel, unsigned char state);
					if (errno != 0)
						DBGF_TRACE("Error \n");
						break;
				case
					mdb_sendSessionCancelRequest();
					if (errno != 0)
						DBGF_TRACE("Error \n");
						break;*/	
				default: break;
			}
		}

		if(errno != 0)
		{
			DBGF_TRACE("mdb_test: errorno: %d\n",errno);
		}
		if(i==999)
		{
			i=0;
			DBGF_TRACE(".\x20");
			if(isVending==false)
			{
				//--HSHM--190418-- auto settle
				isSettlNeeded=AutoSettelmentCheck();
				DBGF_TRACE(".\x20 is Settlement needed:%d",isSettlNeeded);
				if(isSettlNeeded)
				{
					DBGF_TRACE("start Settlement");
					BaseFlow *Flow = new SettlementFlow();
					if(Flow)
					{
						if( FLOW_RET_OK ==Flow->execute())
						{
							isSettlNeeded=0;
						}
						DisplayIdle();
					}
				}
			}
		}
	}


	return ReleaseRcs(cfg);
}

#endif
#endif
