/*
 * ConfigDB.h
 *
 *  Created on: 31 Oct 2019
 *      Author: Eid
 */

#ifndef SRC_FRAMEWORK_CORE_TMS_CONFIGDB_H_
#define SRC_FRAMEWORK_CORE_TMS_CONFIGDB_H_

#include <map>
#include <string>

//FORMAT   :  CONFIG TYPE  , TABLE NAME  ,  COLUMN NAME  , ROWID
//=====Config Type=======//
//1  APP CONFIG  DB
//2  COMM DB
//=========Tables========//
//  CONFIG                COMM
//1  Acquirer     ,     "con/misr/ETH/"
//2  Merchant     ,		"con/misr/GPRS/"
//3  Terminal	  ,		"networks/misr/"
//4  Card
//5  Issuer
//6  HostMerchantConfig
//7  Installment
//=========CONFIG/COMM TABLES COLUMNS===========//
//  CONFIG                    COMM
//1  Acquirer columns ,     {"ETH0/","SSL/","TMS/"}
//2  Merchant columns ,     {"VODAFONE/","ORANGE/","ETISALAT/"}
//3  Terminal columns ,     {"ETH/","GPRS/"}
//4  Card	columns   ,
//5  Issuer columns	  ,
//6  HostMerchantConfig columns,
//7  Installment columns ,
//=========ROW IDS===========//
//in case CONFIG  it loads ROWID
//in case COMM
//1   {"0/","1/"}
//2 {"TMS/0/","CLEAR/0/","SSL/0/"}
//3  {"ETH0/","VODAFONE/","ORANGE/","ETISALAT/"}

/////////////////////////////////////////////////////////////////////////

#define CONFIG_TYPE_SIZE        10
#define TABLE_NAME_SIZE         30
#define COLUMN_NAME_SIZE        50
#define MIN_PARAM_LEN			7   // #.#.#.#

#define CONFIG_FILE_NAME        "/mnt/flash/config/config.usr1"

//////////////////////////////////////////////////
extern const char ConfigTypes[][CONFIG_TYPE_SIZE] ;

extern const char ConfigTables[][TABLE_NAME_SIZE];
extern const char CommTables[][TABLE_NAME_SIZE] ;


extern const std::map<std::string,int> ConfigTableNames;
extern const std::map<std::string,int> CommTableNames;
///////////////////////////////////////////////////////////
extern const char ConfigTable1Columns[][COLUMN_NAME_SIZE] ;
extern const char ConfigTable2Columns[][COLUMN_NAME_SIZE] ;
extern const char ConfigTable3Columns[][COLUMN_NAME_SIZE] ;
extern const char ConfigTable4Columns[][COLUMN_NAME_SIZE] ;
extern const char ConfigTable5Columns[][COLUMN_NAME_SIZE] ;
extern const char ConfigTable6Columns[][COLUMN_NAME_SIZE] ;
extern const char ConfigTable7Columns[][COLUMN_NAME_SIZE] ;
///////////////////////////////////////////////////////////
extern const char CommTable1Columns[3][TABLE_NAME_SIZE] ;
extern const char CommTable2Columns[3][TABLE_NAME_SIZE] ;
extern const char CommTable3Columns[3][TABLE_NAME_SIZE] ;
///////////////////////////////////////////////////////////
extern const char CommTable1RowIDs[3][TABLE_NAME_SIZE] ;
extern const char CommTable2RowIDs[3][TABLE_NAME_SIZE] ;
extern const char CommTable3RowIDs[4][TABLE_NAME_SIZE] ;


#endif /* SRC_FRAMEWORK_CORE_TMS_CONFIGDB_H_ */
