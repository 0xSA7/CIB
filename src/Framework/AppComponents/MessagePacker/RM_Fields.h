/*
 * RM_Fields.h
 *
 *  Created on: Oct 22, 2020
 *      Author: Lenovo
 */

#ifndef SRC_FRAMEWORK_APPCOMPONENTS_MESSAGEPACKER_RM_FIELDS_H_
#define SRC_FRAMEWORK_APPCOMPONENTS_MESSAGEPACKER_RM_FIELDS_H_
#include "map"
enum RM_FIELDS_index {
   RM_Vendor,//"Vendor":"NEWLAND",
   RM_TermType,//"TermType":"SP600",
   RM_TermSerial,//"TermSerial":"J74B00296393",
   RM_StatMsgInterval,//"StatMsgInterval":"000100",
   RM_Software_Ver,//"Software_Ver":"2020082705",
   RM_Software_UTD,//"Software_UTD":true,
   RM_Software_LUDT,//"Software_LUDT":"26/08/2020 07:00:00",
   RM_Firmware_Ver,//"Firmware_Ver":"8.1.0.1_20200529",
   RM_Firmware_UTD,//"Firmware_UTD":true,
   RM_Firmware_LUDT,//"Firmware_LUDT":"26/08/2020 07:00:00",
   RM_AppData,//"AppData":[
//      {
   RM_TermID,//"TermID":"81878801",
   RM_MerchantID,//"MerchantID":"001700000002 ",
   RM_MasterApp,//"MasterApp":true,
   RM_Config_Ver,//"Config_Ver":"8",
   RM_Config_UTD,//"Config_UTD":true,
   RM_TraceNo,//"TraceNo":null,
   RM_Config_LUDT,//"Config_LUDT":"26/08/2020 07:00:00",
   RM_BatchData,//"BatchData":[
//            {
   RM_BatchNo,//"BatchNo":1,
   RM_ApprovedTrans,//"ApprovedTrans":5,
   RM_RejectedTrans,//"RejectedTrans":""
//            },
//            {
//               "BatchNo":2,
//               "ApprovedTrans":0,
//               "RejectedTrans":""
//            }
//         ]
//      }
//   ],
   RM_TNeeded,//"TNeeded":false,
   RM_TEnquiry,//"TEnquiry":false,
   RM_TChoosed,//"TChoosed":1,
   RM_TicketID,//"TicketID":0,
   RM_AutoTicket,//"AutoTicket":0,
   RM_TVisit,//"TVisit":false,
   RM_TVisitorId,//"TVisitorId":0,
   RM_SimData,//"SimData":[
//      {
   RM_SimSerial,//"SimSerial":"8920022022638467117",
   RM_SimMCCMNC,//"SimMCCMNC":60202,
   RM_SimSuccConnCount,//"SimSuccConnCount":5,
   RM_SimChangedCount,//"SimChangedCount":0,
   RM_CurrentSim,//"CurrentSim":true,
   RM_LocalIP,//"LocalIP":"221.66.86.10"
 //     },
 //    {
//"SimSerial":"8920022022638468227",
//"SimMCCMNC":60201,
//"SimSuccConnCount":0,
//"SimChangedCount":0,
//"CurrentSim":false,
//"LocalIP":""
//      }
//   ],
   RM_CellTowersData,//"CellTowersData":[
//      {
   RM_MCC,//"MCC":602,
   RM_MNC,//"MNC":2,
   RM_LAC,//"LAC":21832,
   RM_CID,//"CID":4712,
   RM_SigStrength//"SigStrength":-53
//      }
//   ]
};
   static std::map<int,std::string> RM_FIELDS_STR = {
		   {RM_Vendor,"Vendor"},
		   {RM_TermType,"TermType"},
		   {RM_TermSerial,"TermSerial"},
		   {RM_StatMsgInterval,"StatMsgInterval"},
		   {RM_Software_Ver,"Software_Ver"},
		   {RM_Software_UTD,"Software_UTD"},
		   {RM_Software_LUDT,"Software_LUDT"},
		   {RM_Firmware_Ver,"Firmware_Ver"},
		   {RM_Firmware_UTD,"Firmware_UTD"},
		   {RM_Firmware_LUDT,"Firmware_LUDT"},
		   {RM_AppData,"AppData"},
		   {RM_TermID,"TermID"},
		   {RM_MerchantID,"MerchantID"},
		   {RM_MasterApp,"MasterApp"},
		   {RM_Config_Ver,"Config_Ver"},
		   {RM_Config_UTD,"Config_UTD"},
		   {RM_TraceNo,"TraceNo"},
		   {RM_Config_LUDT,"Config_LUDT"},
		   {RM_BatchData,"BatchData"},
		   {RM_BatchNo,"BatchNo"},
		   {RM_ApprovedTrans,"ApprovedTrans"},
		   {RM_RejectedTrans,"RejectedTrans"},
		   {RM_TNeeded,"TNeeded"},
		   {RM_TEnquiry,"TEnquiry"},
		   {RM_TChoosed,"TChoosed"},
		   {RM_TicketID,"TicketID"},
		   {RM_AutoTicket,"AutoTicket"},
		   {RM_TVisit,"TVisit"},
		   {RM_TVisitorId,"TVisitorId"},
		   {RM_SimData,"SimData"},
		   {RM_SimSerial,"SimSerial"},
		   {RM_SimMCCMNC,"SimMCCMNC"},
		   {RM_SimSuccConnCount,"SimSuccConnCount"},
		   {RM_SimChangedCount,"SimChangedCount"},
		   {RM_CurrentSim,"CurrentSim"},
		   {RM_LocalIP,"LocalIP"},
		   {RM_CellTowersData,"CellTowersData"},
		   {RM_MCC,"MCC"},
		   {RM_MNC,"MNC"},
		   {RM_LAC,"LAC"},
		   {RM_CID,"CID"},
		   {RM_SigStrength,"SigStrength"}
   };

#endif /* SRC_FRAMEWORK_APPCOMPONENTS_MESSAGEPACKER_RM_FIELDS_H_ */
