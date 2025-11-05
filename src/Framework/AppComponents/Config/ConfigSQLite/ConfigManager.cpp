/*
 * ConfigManager.cpp
 *
 *  Created on: Mar 25, 2014
 *      Author: KasiN1
 */

#include <iostream>
#include <cstdlib>
#include <algorithm>
#include <cstdio>
#include <string>
#include <sstream>
#include <set>
#include <map>
#include <vector>
#include <log/liblog.h>
#include <inf/inf_util.h>
#include "Framework\Core\PlatformSpecific\vrx_compat.h"
#include "Framework\Core\PlatformSpecific\PlatformDependencyOwner.h"
#include "ConfigManager.h"
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Core\Utilities\bcd_utils.h"
#include "Framework\Core\Utilities\util.h"
#include <inf/inf_util/backend_api.h>
#ifdef _VRXEVO
#include <svc.h>
#else
#include <memory>
#endif
#include "Framework\Core\Shared\FileIO.h"

#include "Framework/Presentation/Controllers/AlertMessageViewController.h"

#define SQLITE_BUSY_TIMEOUT_IN_MS 1000

#define OMIT_BACKEND_XMLFILE
#define OMIT_BACKEND_SQLITE

#ifndef OMIT_BACKEND_XMLFILE
REGISTER_STATIC_BACKEND(XMLFileBackend);
#endif

#ifndef OMIT_BACKEND_SQLITE
REGISTER_STATIC_BACKEND(SQLiteBackend);
#endif

namespace config
{

ConfigManager * ConfigManager::configManager = 0;
#ifdef _VRXEVO
pthread_mutex_t ConfigManager::configMutex = PTHREAD_RECURSIVE_MUTEX_INITIALIZER;
#else
pthread_mutex_t ConfigManager::configMutex = PTHREAD_RECURSIVE_MUTEX_INITIALIZER_NP;
#endif

static std::string BASE_DIR="./flash/";

int upper(char c)
{
    return std::toupper((unsigned char)c);
}


std::string convertINT64ToString(sqlite3_int64 val)
{
    char buffer[65] = {0};
    // TODO: need to work for long long type
    sprintf(buffer, "%ld", (long int)val);
    std::string valStr = (const char *)buffer;
    return valStr;
}

ConfigManager * ConfigManager::getInstance(std::string aBaseDir)
{
    DBGF_TRACE("getInstance called");
    pthread_mutex_lock(&configMutex);

    if (!configManager)
    {
        configManager = new ConfigManager(aBaseDir);
        configManager->initialize();
    }

    pthread_mutex_unlock(&configMutex);
    return configManager;
}

int ConfigManager::DestroyConfigInstance()
{
	 DBGF_TRACE("DestroyConfigInstance called");
//	pthread_mutex_lock(&configMutex);

	if (configManager)
	{
		delete configManager;
		configManager=NULL;
	}

//	pthread_mutex_unlock(&configMutex);
	return SUCCESS;
}
ConfigManager::ConfigManager(std::string aBaseDir)
{
	ConfigMgrInitialized = false;
    sqliteDb = NULL;
    configSearchContexts = std::map<std::string, config::ConfigTable * > ();
    sqliteCommands = std::vector<std::string> ();
    tableDetails =  std::map<std::string, std::vector<FieldDetails> > ();
    sqliteFieldCommands = std::vector<std::string> ();
    sqliteCommands.push_back("LIMIT");
    sqliteCommands.push_back("GROUP BY");
    sqliteCommands.push_back("OFFSET");
    sqliteCommands.push_back("ORDER BY");
    sqliteFieldCommands.push_back("HAVING");
    sqliteFieldCommands.push_back("LIKE");

	mBaseDir=BASE_DIR;
	if(!aBaseDir.empty())
	{
		mBaseDir+=aBaseDir;
	}

	mDB_FILE_NAME_CONFIG = mBaseDir+DB_FILE_NAME_CONFIG;
	mDB_FILE_NAME_CONFIG_BKUP =  mBaseDir+DB_FILE_NAME_CONFIG_BKUP;
	mDB_FILE_NAME_COMMS = mBaseDir+DB_FILE_NAME_COMMS;
	mDB_FILE_NAME_COMMS_BKUP = mBaseDir+DB_FILE_NAME_COMMS_BKUP;
	mDB_FILE_NAME_ONSITE_CONFIG = mBaseDir+DB_FILE_NAME_ONSITE_CONFIG;
    DBGF_TRACE("ConfigManager constructor");

}

void ConfigManager::clearConfigManager()
{
    DBGF_TRACE("ConfigManager clearConfigManager");
    std::map<std::string, config::ConfigTable * >::iterator it = configSearchContexts.begin();
    for(; it != configSearchContexts.end(); it++)
    {
        if( it->second->getSqlStatement())
            sqlite3_finalize(it->second->getSqlStatement());

        delete it->second;
        configSearchContexts.erase(it);
    }
    configSearchContexts.clear();
	ConfigMgrInitialized = false;
}
ConfigManager::~ConfigManager()
{
    clearConfigManager();
    disConnectToDatabase();
    DBGF_TRACE("ConfigManager destructor");
}

bool ConfigManager::save()
{
    return true;
}
bool ConfigManager::load()
{
    return true;
}


int ConfigManager::connectToDatabase()
{
    std::string fileName =mDB_FILE_NAME_CONFIG;

    if(sqliteDb)
    {
        DBGF_TRACE("DB is already initialized");
        return 0;
    }

    int rc = 0;
    rc = sqlite3_open((const char *)fileName.c_str(), &sqliteDb);
    if( rc != SQLITE_OK ){
        DBGF_TRACE( "Can't open database: %s\n", sqlite3_errmsg(sqliteDb));
        return -1;
    }

    rc = sqlite3_busy_timeout(sqliteDb, SQLITE_BUSY_TIMEOUT_IN_MS);
    if(rc != SQLITE_OK)
    {
        DBGF_TRACE( "Can't set timeout for database: %s\n", sqlite3_errmsg(sqliteDb));
        return -1;
    }

    DBGF_TRACE( "database is opened successfully: %s\n",fileName.c_str());

    return 0;
}

int ConfigManager::disConnectToDatabase()
{
	LOGF_ERROR("CMgr Disconnect Called");

	pthread_mutex_lock(&configMutex);

    if(!sqliteDb)
    {
    	 DBGF_TRACE( "sqliteDb is NULL");
        pthread_mutex_unlock(&configMutex);
        DBGF_TRACE( "sqliteDb is NULL return 0");
        return 0;
    }

    DBGF_TRACE( "try to close the DB");
    int rc = 0;
    rc = sqlite3_close(sqliteDb);
    if( rc ){
        DBGF_TRACE("Can't Close database: [%d] %s", rc, sqlite3_errmsg(sqliteDb));
        pthread_mutex_unlock(&configMutex);
       return rc;
    }else{
        DBGF_TRACE( "database is closed successfully");
        sqliteDb = NULL;
    }

    pthread_mutex_unlock(&configMutex);
    return 0;
}

bool ConfigManager::reset(std::string key,std::string value)
{
    pthread_mutex_lock(&configMutex);

	DBGF_TRACE(" reset()");
	int ret=0;
	char * errMsg = NULL;
	std::string tablename,columnname;
	if(!getFieldAndTableNameFromKey(key,columnname,tablename,TABLE_COLUMN_SEPARATOR))
    {
        DBGF_TRACE("Invalid Key [%s] ", key.c_str());
        pthread_mutex_unlock(&configMutex);
        return false;
    }
	tablename = tablename.substr(tablename.find(".")+1);
	std::string sql;
	sql=(char *)"UPDATE "+tablename+" SET "+columnname+"='"+value+"';";
	ret = sqlite3_exec(sqliteDb, sql.c_str(), NULL, NULL, &errMsg);
	if( ret != SQLITE_OK ){
		DBGF_TRACE("SQL error: [%d][%s]", ret, errMsg);
		sqlite3_free(errMsg);
		pthread_mutex_unlock(&configMutex);
		return false;
	}
	sqlite3_free(errMsg);

	pthread_mutex_unlock(&configMutex);
	return true;
}
bool ConfigManager::getFieldNameFromKey(std::string key, std::string & fieldName, std::string separator)
{
    std::size_t indexSep = 0;
    std::string temp;

    fieldName = key;
    if((indexSep = key.find(separator)) == std::string::npos)
    {
        return false;
    }

    temp = key.substr(indexSep+1);
    if((indexSep = temp.find(separator)) == std::string::npos)
    {
        return false;
    }

    fieldName = temp.substr(indexSep+1);
    if(fieldName.empty())
    {
        return false;
    }

    return true;
}

bool ConfigManager::getTableNameFromKey(std::string key, std::string & tableName, std::string separator)
{
    std::size_t indexSep = 0;
    std::string databaseName,temp;
    if((indexSep = key.find(separator)) == std::string::npos)
    {
        return false;
    }

    databaseName = key.substr(0, indexSep);
    temp = key.substr(indexSep+1);

    if((indexSep = temp.find(separator)) == std::string::npos)
    {
           return false;
    }

    tableName = databaseName + separator + temp.substr(0, indexSep);

    if(tableName.empty())
    {
        return false;
    }

    return true;
}

bool ConfigManager::getTableNameValue(std::string tableName, std::string & tableNameValue, std::string separator)
{
    std::size_t indexSep = 0;

    if((indexSep = tableName.find(separator)) == std::string::npos)
    {
        return false;
    }

    tableNameValue = tableName.substr(indexSep+1);

    if(tableNameValue.empty())
    {
        return false;
    }

    return true;
}
bool ConfigManager::getDatabaseNameFromKey(std::string key, std::string & databaseName, std::string separator)
{
    std::size_t indexSep = 0;
    if((indexSep = key.find(separator)) == std::string::npos)
    {
        return false;
    }

    databaseName = key.substr(0, indexSep);
    if(databaseName.empty())
    {
        return false;
    }

    return true;
}

bool ConfigManager::getFieldAndTableNameFromKey(std::string key, std::string & fieldName, std::string & tableName, std::string separator)
{
    std::size_t indexSep = 0;
    std::string databaseName,temp;

    if((indexSep = key.find(TABLE_COLUMN_SEPARATOR)) == std::string::npos)
    {
        return false;
    }

    databaseName = key.substr(0, indexSep);
    temp = key.substr(indexSep+1);

    if((indexSep = temp.find(TABLE_COLUMN_SEPARATOR)) == std::string::npos)
    {
        return false;
    }

    tableName = databaseName + separator + temp.substr(0, indexSep);
    fieldName = temp.substr(indexSep+1);

    if(tableName.empty() || fieldName.empty())
    {
        return false;
    }

    return true;
}


bool ConfigManager::getFielTabledAndDatabaseNameFromKey(std::string key, std::string & fieldName, std::string & tableName, std::string & databaseName, std::string separator)
{
    std::size_t indexSep = 0;
    std::string temp;

    if((indexSep = key.find(TABLE_COLUMN_SEPARATOR)) == std::string::npos)
    {
        return false;
    }

    databaseName = key.substr(0, indexSep);

    if(databaseName.empty())
    {
    	return false;
    }

    temp = key.substr(indexSep+1);

    if((indexSep = temp.find(TABLE_COLUMN_SEPARATOR)) == std::string::npos)
    {
        return false;
    }

    tableName = databaseName + separator + temp.substr(0, indexSep);
    fieldName = temp.substr(indexSep+1);

    if(tableName.empty() || fieldName.empty())
    {
        return false;
    }

    return true;
}

std::map<std::string, int> ConfigManager::getColumnListByStatement(sqlite3_stmt * stmt)
{
    std::map<std::string, int> columnList = std::map<std::string, int>();

    int colCnt = sqlite3_column_count(stmt);
    for(int i = 0; i < colCnt; i++)
    {
        std::string fieldName = sqlite3_column_name(stmt, i);
        std::transform(fieldName.begin(), fieldName.end(), fieldName.begin(), upper);
        columnList[fieldName] = i;
    }

    return columnList;
}

std::string ConfigManager::formSelectSqlQuery(std::string tableName, std::map<std::string, std::string> searchContext,
                                                std::map<std::string, compare> predMap)
{
    std::string commandList = "";
    bool isWhereAdded = false;
    // rowid column is implicitly created by sqlite for a table; this value will be assigned by DB whe there is an entry
    std::string query;// = "select rowid,* from " + tableName;

    if(!searchContext.empty())
    {


        for(std::map<std::string, std::string>::iterator it = searchContext.begin(); it != searchContext.end(); it++)
        {
            // Avoiding the column name that are specified in the predMap bcz value are checked with customised functions
            if(predMap.find(it->first) != predMap.end())
            {
                continue;
            }

            std::string fieldNameUpper;
            getFieldNameFromKey(it->first, fieldNameUpper);
            std::transform(fieldNameUpper.begin(), fieldNameUpper.end(), fieldNameUpper.begin(), upper);
            if(std::find(sqliteCommands.begin(), sqliteCommands.end(), fieldNameUpper ) !=  sqliteCommands.end())
            {
                commandList += " " + it->second;
                continue;
            }

             if(!isWhereAdded)
            {
                query += " where";
                isWhereAdded = true;
            }
            else
            {
                query += " and";
            }

            if(std::find(sqliteFieldCommands.begin(), sqliteFieldCommands.end(), fieldNameUpper) !=  sqliteFieldCommands.end())
            {
                query += it->second;
            }
            else
                query += " " + fieldNameUpper + " = '" + it->second +"'" ;
        }
    }

    if(isWhereAdded)
    {
    	query ="select rowid,* from " + tableName + query;
    }
    else
    {
    	query = "select rowid,* from " + tableName+" ORDER BY ID"+ query ;
    }
    query += commandList + ";";
    return query;
}

std::string ConfigManager::formUpdateSqlQuery(std::string tableName, ConfigTable * configTable, std::map<std::string, std::string> updateFieldList)
{
    std::string query = "UPDATE " + tableName + " ";
    std::string whereClause = "";
    bool isWhereClauseAdded = false;
    if(updateFieldList.empty())
    {
        return "";
    }

    //sqlite3_stmt *stmt = configTable->getSqlStatement();
    //int colCnt = 0;
    //if(configTable->getSqlStatement() == NULL || ((configTable->getRowId() < 0) && (colCnt = sqlite3_data_count(stmt)) <= 0))
    if(configTable->getRowId() <= 0)
    {
        return "";
    }

    // Form List of fields to be updated.
    std::map<std::string, std::string>::iterator it = updateFieldList.begin();
    for(; it != updateFieldList.end(); it++)
    {
        if(it == updateFieldList.begin())
            query += "Set ";
        else
            query += ", ";

        query += it->first + "='" + it->second + "' ";
    }

    // Add where clause
    // For Where clause for this record
    std::string rowIdStr = convertINT64ToString(configTable->getRowId());
    if(configTable->getRowId() > 0)
    {
        whereClause = "where rowid='" +  rowIdStr + "'";
    }

    query += whereClause + ";";
    return query;
}


bool ConfigManager::updateContextAndValidate(std::string tableName, std::string fieldName)
{

    std::string tableNameValue;

    if(!getTableNameValue(tableName,tableNameValue))
    {
        return false;
    }

    if(configSearchContexts.find(tableNameValue) == configSearchContexts.end())
    {
        // Table is not loaded; Loading the first record of the table
        std::map<std::string, std::string> searchContext ;
        DBGF_INFO("Table[%s]is not available in the context; Need to load first record ", tableNameValue.c_str());
        searchContext["LIMIT"] = "LIMIT 1";
        if(loadConfig(tableName, searchContext) == false)
        {
            DBGF_TRACE("Can not Load table: fieldName [%s] Table [%s] ", fieldName.c_str(), tableName.c_str());
            return false;
        }
    }

    // Checking the field name is available in the table
    if(configSearchContexts.find(tableNameValue)->second->getColumnList().find(fieldName) ==  configSearchContexts.find(tableNameValue)->second->getColumnList().end())
    {
        DBGF_TRACE("Field Name is Not available: Table [%s] Field Name [%s]", tableNameValue.c_str(), fieldName.c_str());
        return false;
    }
    DBGF_TRACE("UpdateContextAndValidate Pass; Field[%s]", fieldName.c_str());
    return true;
}

bool ConfigManager::getTableNameList(std::vector<std::string> & tableNames)
{
    if(!sqliteDb)
    {
        DBGF_TRACE("Database is not opened");
        return false;
    }

    int rc = 0;
    int ret = 0;
    sqlite3_stmt * stmt = NULL;
    std::string sqlQuery = "select distinct tbl_name from sqlite_master where type='table';";
    rc = sqlite3_prepare(sqliteDb, sqlQuery.c_str(), -1, &stmt, NULL);
    if((rc != SQLITE_OK))
    {
        DBGF_TRACE("sqlite3_prepare [%d] sqlite3_step [%d]", rc, ret);
        return false;
    }

    while((rc = sqlite3_step(stmt)) == SQLITE_ROW)
    {
        std::string tableName = (const char *)sqlite3_column_text(stmt, 0);
        tableNames.push_back(tableName);
    }

    sqlite3_finalize(stmt);
    if(tableNames.empty())
    {
        DBGF_TRACE("Error: sqlite3_step [%d]", rc);
        return false;
    }
    return true;
}

bool ConfigManager::dropTable(std::string tableName)
{
    int ret = 0;
    char *errMsg = 0;

    std::string sqlQuery = "DROP table " + tableName + ";";
    DBGF_TRACE("dropTable query [%s]", tableName.c_str());
    ret = sqlite3_exec(sqliteDb, sqlQuery.c_str(), NULL, NULL, &errMsg);
    if( ret != SQLITE_OK ){
        DBGF_TRACE("SQL error: [%d][%s]", ret, errMsg);
        sqlite3_free(errMsg);
        return false;
    }

    return true;
}

bool ConfigManager::dropDatabase()
{
    // Get Table Name list // select tbl_name from sqlite_master where type='table';
    std::vector<std::string> tableNames = std::vector<std::string>();
    if(!getTableNameList(tableNames))
    {
        DBGF_TRACE("Tables are not available or tables retrieval failed");
        return false;
    }

    // drop table
    std::vector<std::string>::iterator it = tableNames.begin();
    for(; it != tableNames.end(); it++)
    {
        std::string name = *it;
        dropTable(name);
    }

    return true;
}
bool ConfigManager::getByIndex(const std::string &key, std::string & value,int index)
{
    pthread_mutex_lock(&configMutex);

	if(key.find("/")!=std::string::npos)
	{
		InfoDBHandle *handle = info_opendb(mDB_FILE_NAME_COMMS.c_str(), INFO_READ_WRITE);
		if(handle != NULL)
		{
			char *val=NULL;
			int rc = info_readString(handle, INFO_ROOT, key.c_str(), &val);
			info_closedb(handle);
			if(rc != INFO_OK)
			{
			    pthread_mutex_unlock(&configMutex);
				return false;
			}
			if(val!=NULL)
			{
				value = val;
				free(val);
			}
		}
		pthread_mutex_unlock(&configMutex);
		return true;
	}

    sqlite3_stmt *stmt = NULL;

    if(!getContextByIndex(key, &stmt,index))//elshal
    {
        DBGF_TRACE("get failed [%s]", key.c_str());
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    const unsigned char * text = sqlite3_column_text(stmt, 0);
    value = (const char *)text;
    DBGF_TRACE("ConfigManager::get value[%s]", value.c_str());
    sqlite3_finalize(stmt);

    pthread_mutex_unlock(&configMutex);
    return true;
}
bool ConfigManager::getByID(const std::string &key, std::string & value,int index)
{
    pthread_mutex_lock(&configMutex);

	if(key.find("/")!=std::string::npos)
	{
		InfoDBHandle *handle = info_opendb(mDB_FILE_NAME_COMMS.c_str(), INFO_READ_WRITE);
		if(handle != NULL)
		{
			char *val=NULL;
			int rc = info_readString(handle, INFO_ROOT, key.c_str(), &val);
			info_closedb(handle);
			if(rc != INFO_OK)
			{
			    pthread_mutex_unlock(&configMutex);
				return false;
			}
			if(val!=NULL)
			{
				value = val;
				free(val);
			}
		}
		pthread_mutex_unlock(&configMutex);
		return true;
	}

    sqlite3_stmt *stmt = NULL;

    if(!getContextByIndex(key, &stmt,index))//elshal
    {
        DBGF_TRACE("get failed [%s]", key.c_str());
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    const unsigned char * text = sqlite3_column_text(stmt, 0);
    value = (const char *)text;
    DBGF_TRACE("ConfigManager::get value[%s]", value.c_str());
    sqlite3_finalize(stmt);

    pthread_mutex_unlock(&configMutex);
    return true;
}
bool ConfigManager::get(const std::string &key, std::string & value)
{
    pthread_mutex_lock(&configMutex);

	if(key.find("/")!=std::string::npos)
	{
		InfoDBHandle *handle = info_opendb(mDB_FILE_NAME_COMMS.c_str(), INFO_READ_WRITE);
		if(handle != NULL)
		{
			char *val=NULL;
			int rc = info_readString(handle, INFO_ROOT, key.c_str(), &val);
			info_closedb(handle);
			if(rc != INFO_OK)
			{
			    pthread_mutex_unlock(&configMutex);
				return false;
			}
			if(val!=NULL)
			{
				value = val;
				free(val);
			}
		}
		pthread_mutex_unlock(&configMutex);
		return true;
	}

    sqlite3_stmt *stmt = NULL;

    if(!getContext(key, &stmt))
    {
        DBGF_TRACE("get failed [%s]", key.c_str());
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    const unsigned char * text = sqlite3_column_text(stmt, 0);
    value = (const char *)text;
    DBGF_TRACE("ConfigManager::get value[%s]", value.c_str());
    sqlite3_finalize(stmt);

    pthread_mutex_unlock(&configMutex);
    return true;
}


bool ConfigManager::get(const std::string &key, bool & value)
{
    pthread_mutex_lock(&configMutex);

    sqlite3_stmt *stmt = NULL;

    if(!getContext(key, &stmt))
    {
        DBGF_TRACE("get failed [%s]", key.c_str());
        pthread_mutex_unlock(&configMutex);
        return false;
    }
    const unsigned char * text=sqlite3_column_text(stmt, 0);
    std::string str=(const char *)text;

    value = ((str == "Y") ||  (sqlite3_column_int(stmt, 0) == 1)) ? true : false;
    sqlite3_finalize(stmt);

    pthread_mutex_unlock(&configMutex);
    return true;
}

bool ConfigManager::get(const std::string &key, int & value)
{
    pthread_mutex_lock(&configMutex);

    sqlite3_stmt *stmt = NULL;

    if(!getContext(key, &stmt))
    {
        DBGF_TRACE("get failed [%s]", key.c_str());
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    value = sqlite3_column_int(stmt, 0);
    sqlite3_finalize(stmt);

    pthread_mutex_unlock(&configMutex);
    return true;
}

bool ConfigManager::get(const std::string &key, long & value)
{
    pthread_mutex_lock(&configMutex);

    sqlite3_stmt *stmt = NULL;

    if(!getContext(key, &stmt))
    {
        DBGF_TRACE("get failed [%s]", key.c_str());
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    value = (long)sqlite3_column_int(stmt, 0);
    sqlite3_finalize(stmt);

    pthread_mutex_unlock(&configMutex);

    return true;
}

bool ConfigManager::get(const std::string &key, std::map<std::string, std::string> & value)  //  used for tagged array
{
    return true;
}

bool ConfigManager::setByIndex(const std::string &key, const std::string& value,int index)
{
    pthread_mutex_lock(&configMutex);
	if(key.find("/")!= std::string::npos)
	{
		int rc = INFO_FAIL;
		InfoDBHandle *handle = info_opendb(mDB_FILE_NAME_COMMS.c_str(), INFO_READ_WRITE);
		if(handle !=NULL)
			rc = info_writeString(handle, INFO_ROOT, key.c_str(), value.c_str());
		info_closedb(handle);

		pthread_mutex_unlock(&configMutex);

		if(rc != INFO_OK)
			return false;
		return true;
	}

    std::string tableName,tableNameValue;
    std::string fieldName;
    std::map<std::string, std::string> updateFieldList;

    // Divide the key into table name and field name
    if(!getFieldAndTableNameFromKey(key, fieldName, tableName))
    {
        DBGF_TRACE("Invalid Key [%s] ", key.c_str());
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    if(!getTableNameValue(tableName,tableNameValue))
    {
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    // Converting to upper case
    std::transform(fieldName.begin(), fieldName.end(), fieldName.begin(), upper);

    // check field is available in the context
    if(!updateContextAndValidate(tableName, fieldName))
    {
        DBGF_TRACE("Get Failed %s ; Record is not selected", key.c_str());
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    updateFieldList[fieldName] = value;
    ConfigTable * configTable = configSearchContexts.find(tableNameValue)->second;

    configTable->setRowId(index);
    std::string updateQuery = formUpdateSqlQuery(tableNameValue, configTable, updateFieldList);
    if(updateQuery.empty())
    {
        DBGF_TRACE("Update Query is empty [%s]", tableNameValue.c_str());
        pthread_mutex_unlock(&configMutex);
        return false;
    }
    DBGF_TRACE("Table[%s]; Update query [%s]", tableNameValue.c_str(), updateQuery.c_str());

    char *errMsg = 0;
    int ret = 0;
    ret = sqlite3_exec(sqliteDb, updateQuery.c_str(), NULL, NULL, &errMsg);
    if( ret != SQLITE_OK ){
        DBGF_TRACE("SQL error: [%d][%s]", ret, errMsg);
        sqlite3_free(errMsg);
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    configTable->setLockedByChange(true);
    //sqlite3_reset(configTable->getSqlStatement());

    pthread_mutex_unlock(&configMutex);

    return true;
}
bool ConfigManager::set(const std::string &key, const std::string& value)
{
    pthread_mutex_lock(&configMutex);
	if(key.find("/")!= std::string::npos)
	{
		int rc = INFO_FAIL;
		InfoDBHandle *handle = info_opendb(mDB_FILE_NAME_COMMS.c_str(), INFO_READ_WRITE);
		if(handle !=NULL)
			rc = info_writeString(handle, INFO_ROOT, key.c_str(), value.c_str());
		info_closedb(handle);

		pthread_mutex_unlock(&configMutex);

		if(rc != INFO_OK)
			return false;
		return true;
	}

    std::string tableName,tableNameValue;
    std::string fieldName;
    std::map<std::string, std::string> updateFieldList;

    // Divide the key into table name and field name
    if(!getFieldAndTableNameFromKey(key, fieldName, tableName))
    {
        DBGF_TRACE("Invalid Key [%s] ", key.c_str());
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    if(!getTableNameValue(tableName,tableNameValue))
    {
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    // Converting to upper case
    std::transform(fieldName.begin(), fieldName.end(), fieldName.begin(), upper);

    // check field is available in the context
    if(!updateContextAndValidate(tableName, fieldName))
    {
        DBGF_TRACE("Get Failed %s ; Record is not selected", key.c_str());
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    updateFieldList[fieldName] = value;
    ConfigTable * configTable = configSearchContexts.find(tableNameValue)->second;
    std::string updateQuery = formUpdateSqlQuery(tableNameValue, configTable, updateFieldList);
    if(updateQuery.empty())
    {
        DBGF_TRACE("Update Query is empty [%s]", tableNameValue.c_str());
        pthread_mutex_unlock(&configMutex);
        return false;
    }
    DBGF_TRACE("Table[%s]; Update query [%s]", tableNameValue.c_str(), updateQuery.c_str());

    char *errMsg = 0;
    int ret = 0;
    ret = sqlite3_exec(sqliteDb, updateQuery.c_str(), NULL, NULL, &errMsg);
    if( ret != SQLITE_OK ){
//        DBGF_TRACE("SQL error: [%d][%s]", ret, errMsg);
//        sqlite3_free(errMsg);
//        pthread_mutex_unlock(&configMutex);
//        return false;
    	DBGF_TRACE("SQL error: [%d][%s]", ret, errMsg);
		std::string str_errMsg(errMsg);
		utility::toUpper(str_errMsg);
		sqlite3_free(errMsg);
		pthread_mutex_unlock(&configMutex);
		if((str_errMsg.find("NO SUCH COLUMN")!=std::string::npos)
				&&AddNewConfig(tableNameValue.c_str(), fieldName)){
			pthread_mutex_lock(&configMutex);
			ret =sqlite3_exec(sqliteDb, updateQuery.c_str(), NULL, NULL, &errMsg);
			if( ret != SQLITE_OK ){
				DBGF_TRACE("SQL error after add new config: [%d][%s]", ret, errMsg);
				sqlite3_free(errMsg);
				pthread_mutex_unlock(&configMutex);
				return false;
			}
		}
		else{
			sqlite3_free(errMsg);
			pthread_mutex_unlock(&configMutex);
			return false;
		}
    }

    configTable->setLockedByChange(true);
    //sqlite3_reset(configTable->getSqlStatement());

    pthread_mutex_unlock(&configMutex);

    return true;
}

bool ConfigManager::set(const std::string &key, int value)
{
    std::string str = convertINT64ToString(value);

    // No need to lock the mutex here as it will be locked by the below call

    return set(key, str);
}


bool ConfigManager::set(const std::string &key, long value)
{
    std::string str = convertINT64ToString(value);

    // No need to lock the mutex here as it will be locked by the below call

    return set(key, str);
}

bool ConfigManager::set(const std::string &key, bool value)
{
    std::string str = value ? "1" : "0";

    // No need to lock the mutex here as it will be locked by the below call

    return set(key, str);
}

bool ConfigManager::set(const std::string &key, std::string value, int len)
{
    std::string tableName,tableNameValue;
    std::string fieldName;
    int ret = 0;

    pthread_mutex_lock(&configMutex);

    DBGF_TRACE("Setting Field ConfigManager::set[%s]", key.c_str());
    // Divide the key into table name and field name
    if(!getFieldAndTableNameFromKey(key, fieldName, tableName))
    {
        DBGF_TRACE("Invalid Key [%s] ", key.c_str());
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    if(!getTableNameValue(tableName,tableNameValue))
    {
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    // Converting to upper case
    std::transform(fieldName.begin(), fieldName.end(), fieldName.begin(), upper);

    // check field is available in the context
    if(!updateContextAndValidate(tableName, fieldName))
    {
        DBGF_TRACE("Get Failed %s ; Record is not selected", key.c_str());
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    ConfigTable * configTable = configSearchContexts.find(tableNameValue)->second;
    std::string rowIdStr = convertINT64ToString(configTable->getRowId());

    std::string updateQuery = "UPDATE "+ tableNameValue +" set "+ fieldName + "=?1 ";
	if(configTable->getRowId() > 0)
	{
		updateQuery += "where rowid='" +  rowIdStr + "'";
	}
	updateQuery += ";";

	DBGF_TRACE("Table[%s]; Update query [%s]", tableNameValue.c_str(), updateQuery.c_str());

    sqlite3_stmt *stmt;
    if (sqlite3_prepare_v2(sqliteDb, updateQuery.c_str(), -1, &stmt, NULL) != SQLITE_OK)
    {
        DBGF_TRACE("Prepare failed [%s]", sqlite3_errmsg(sqliteDb));
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    sqlite3_bind_blob(stmt, 1, value.c_str(), value.length(), SQLITE_STATIC);

    ret = sqlite3_step(stmt);
    sqlite3_finalize(stmt);
    if(ret != SQLITE_DONE)
    {
        DBGF_TRACE("Set failed");
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    configTable->setLockedByChange(true);

    pthread_mutex_unlock(&configMutex);
    return true;
}

bool ConfigManager::getContext(std::string key, sqlite3_stmt ** stmt)
{
    std::string tableName, tableNameValue;
    std::string fieldName;

    DBGF_TRACE("Retrieving Field ConfigManager::get[%s]", key.c_str());

    // Divide the key into table name and field name
    if(!getFieldAndTableNameFromKey(key, fieldName, tableName))
    {
        DBGF_TRACE("Invalid Key [%s] ", key.c_str());
        return false;
    }

    if(!getTableNameValue(tableName,tableNameValue))
    {
            DBGF_TRACE("Invalid Key [%s] ", tableName.c_str());
            return false;
    }
    // Converting to upper case
    std::transform(fieldName.begin(), fieldName.end(), fieldName.begin(), upper);

    // check field is available in the context
    if(!updateContextAndValidate(tableName, fieldName))
    {
        DBGF_TRACE("Get Failed %s", key.c_str());
        return false;
    }

    // Check the context is the latest one. if it is updated Need to reload the table with rowid
    if(configSearchContexts.find(tableNameValue)->second->isLockedByChange())
    {
        DBGF_INFO("Table:record is changed And Re-Initializing with rowid");
        sqlite3_int64 rowId = configSearchContexts.find(tableNameValue)->second->getRowId();
        std::string rowIdStr = convertINT64ToString(rowId);

        std::map<std::string, std::string> searchContext ;
        searchContext["rowid"] = rowIdStr;
        // Reload the record with rowid=XXX
        if(!loadConfig(tableName, searchContext))
        {
            DBGF_TRACE("Can not reload table after update; Table name [%s] KeyName [%s] Rowid[%s][%ld]", tableName.c_str(), key.c_str(), rowIdStr.c_str(), (long int)rowId);
            return false;
        }
    }

    int rowId = configSearchContexts.find(tableNameValue)->second->getRowId();

    std::string query = "SELECT " + fieldName + " FROM " + tableNameValue + " WHERE rowid= '" + utility::inttostr(rowId) + "';";

    //DBGF_TRACE("query: %s", query.c_str());
    if(sqlite3_prepare_v2(sqliteDb, query.c_str(), -1, stmt, NULL) != SQLITE_OK)
    {
        DBGF_TRACE("Prepare failed");
        return false;
    }

    int result = -1;
    if((result = sqlite3_step(*stmt)) != SQLITE_ROW)
    {
        DBGF_TRACE("Step failed: %d", result);
        sqlite3_finalize(*stmt);
        return false;
    }

    if(sqlite3_column_type(*stmt, 0) == SQLITE_NULL)
    {
        DBGF_TRACE("Value is NULL key[%s] Error Msg[%s]", key.c_str(), sqlite3_errmsg(sqliteDb));
        sqlite3_finalize(*stmt);
        return false;
    }

    return true;
}

bool ConfigManager::getContextByIndex(std::string key, sqlite3_stmt ** stmt,int index)
{
    std::string tableName, tableNameValue;
    std::string fieldName;

    DBGF_TRACE("Retrieving Field ConfigManager::get[%s]", key.c_str());

    // Divide the key into table name and field name
    if(!getFieldAndTableNameFromKey(key, fieldName, tableName))
    {
        DBGF_TRACE("Invalid Key [%s] ", key.c_str());
        return false;
    }

    if(!getTableNameValue(tableName,tableNameValue))
    {
            DBGF_TRACE("Invalid Key [%s] ", tableName.c_str());
            return false;
    }
    // Converting to upper case
    std::transform(fieldName.begin(), fieldName.end(), fieldName.begin(), upper);

  /*  // check field is available in the context
    if(!updateContextAndValidate(tableName, fieldName))
    {
        DBGF_TRACE("Get Failed %s", key.c_str());
        return false;
    }

    // Check the context is the latest one. if it is updated Need to reload the table with rowid
    if(configSearchContexts.find(tableNameValue)->second->isLockedByChange())
    {
        DBGF_INFO("Table:record is changed And Re-Initializing with rowid");
        sqlite3_int64 rowId = configSearchContexts.find(tableNameValue)->second->getRowId();
        std::string rowIdStr = convertINT64ToString(rowId);

        std::map<std::string, std::string> searchContext ;
        searchContext["rowid"] = rowIdStr;
        // Reload the record with rowid=XXX
        if(!loadConfig(tableName, searchContext))
        {
            DBGF_TRACE("Can not reload table after update; Table name [%s] KeyName [%s] Rowid[%s][%ld]", tableName.c_str(), key.c_str(), rowIdStr.c_str(), (long int)rowId);
            return false;
        }
    }
*/
    int rowId = index ;//configSearchContexts.find(tableNameValue)->second->getRowId();

    std::string query = "SELECT " + fieldName + " FROM " + tableNameValue + " WHERE rowid= '" + utility::inttostr(rowId) + "';";

    //DBGF_TRACE("query: %s", query.c_str());
    if(sqlite3_prepare_v2(sqliteDb, query.c_str(), -1, stmt, NULL) != SQLITE_OK)
    {
        DBGF_TRACE("Prepare failed");
        return false;
    }

    int result = -1;
    if((result = sqlite3_step(*stmt)) != SQLITE_ROW)
    {
        DBGF_TRACE("Step failed: %d", result);
        sqlite3_finalize(*stmt);
        return false;
    }

    if(sqlite3_column_type(*stmt, 0) == SQLITE_NULL)
    {
        DBGF_TRACE("Value is NULL key[%s] Error Msg[%s]", key.c_str(), sqlite3_errmsg(sqliteDb));
        sqlite3_finalize(*stmt);
        return false;
    }

    return true;
}
bool ConfigManager::getContextByID(std::string key, sqlite3_stmt ** stmt,int index)
{
    std::string tableName, tableNameValue;
    std::string fieldName;

    DBGF_TRACE("Retrieving Field ConfigManager::get[%s]", key.c_str());

    // Divide the key into table name and field name
    if(!getFieldAndTableNameFromKey(key, fieldName, tableName))
    {
        DBGF_TRACE("Invalid Key [%s] ", key.c_str());
        return false;
    }

    if(!getTableNameValue(tableName,tableNameValue))
    {
            DBGF_TRACE("Invalid Key [%s] ", tableName.c_str());
            return false;
    }
    // Converting to upper case
    std::transform(fieldName.begin(), fieldName.end(), fieldName.begin(), upper);

  /*  // check field is available in the context
    if(!updateContextAndValidate(tableName, fieldName))
    {
        DBGF_TRACE("Get Failed %s", key.c_str());
        return false;
    }

    // Check the context is the latest one. if it is updated Need to reload the table with rowid
    if(configSearchContexts.find(tableNameValue)->second->isLockedByChange())
    {
        DBGF_INFO("Table:record is changed And Re-Initializing with rowid");
        sqlite3_int64 rowId = configSearchContexts.find(tableNameValue)->second->getRowId();
        std::string rowIdStr = convertINT64ToString(rowId);

        std::map<std::string, std::string> searchContext ;
        searchContext["rowid"] = rowIdStr;
        // Reload the record with rowid=XXX
        if(!loadConfig(tableName, searchContext))
        {
            DBGF_TRACE("Can not reload table after update; Table name [%s] KeyName [%s] Rowid[%s][%ld]", tableName.c_str(), key.c_str(), rowIdStr.c_str(), (long int)rowId);
            return false;
        }
    }
*/
    int rowId = index ;//configSearchContexts.find(tableNameValue)->second->getRowId();

    std::string query = "SELECT " + fieldName + " FROM " + tableNameValue + " WHERE ID= '" + utility::inttostr(rowId) + "';";

    //DBGF_TRACE("query: %s", query.c_str());
    if(sqlite3_prepare_v2(sqliteDb, query.c_str(), -1, stmt, NULL) != SQLITE_OK)
    {
        DBGF_TRACE("Prepare failed");
        return false;
    }

    int result = -1;
    if((result = sqlite3_step(*stmt)) != SQLITE_ROW)
    {
        DBGF_TRACE("Step failed: %d", result);
        sqlite3_finalize(*stmt);
        return false;
    }

    if(sqlite3_column_type(*stmt, 0) == SQLITE_NULL)
    {
        DBGF_TRACE("Value is NULL key[%s] Error Msg[%s]", key.c_str(), sqlite3_errmsg(sqliteDb));
        sqlite3_finalize(*stmt);
        return false;
    }

    return true;
}
bool ConfigManager::get(const std::string &key, std::string & value, int & len)
{
    pthread_mutex_lock(&configMutex);

    sqlite3_stmt *stmt = NULL;

    if(!getContext(key, &stmt))
    {
        DBGF_TRACE("get failed [%s]", key.c_str());
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    len = sqlite3_column_bytes(stmt, 0);
    value.assign((const char *)sqlite3_column_blob(stmt, 0), len);
    sqlite3_finalize(stmt);

    pthread_mutex_unlock(&configMutex);
    return true;
}

bool ConfigManager::loadConfig(std::string tableName, int index)
{
    pthread_mutex_lock(&configMutex);

    if(!sqliteDb)
    {
        DBGF_TRACE("DB Connection is closed");
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    if(tableName.empty())
    {
        DBGF_TRACE("Table Name is Empty");
        pthread_mutex_unlock(&configMutex);
        return false;
    }
    std::string tableNameValue;
    if(!getTableNameValue(tableName,tableNameValue))
    {
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    std::string sqlQuery = "select rowid,* from " + tableNameValue + " LIMIT 1 OFFSET " + utility::inttostr(index) + " ;";
    DBGF_TRACE("Table [%s] searchContext is Initialized; \nquery [%s]", tableNameValue.c_str(), sqlQuery.c_str());

    // Execute the query
    sqlite3_stmt *stmt;
    int rc = 0;

    rc = sqlite3_prepare(sqliteDb, sqlQuery.c_str(), -1, &stmt, NULL);
    if(rc != SQLITE_OK)
    {
        DBGF_TRACE("sqlite3_prepare [%d] Error[%s]", rc, sqlite3_errmsg(sqliteDb));
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    rc = sqlite3_step(stmt);
    if(rc != SQLITE_ROW)
    {
        DBGF_TRACE("sqlite3_step [%d] Error[%s]", rc, sqlite3_errmsg(sqliteDb));
        sqlite3_finalize(stmt);
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    ConfigTable * table = new ConfigTable;
    if(!table)
    {
        LOGF_ERROR("Memory Allocation Failed");
        sqlite3_finalize(stmt);
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    //Erasing the previous
    std::map<std::string, config::ConfigTable * >::iterator it = configSearchContexts.find(tableNameValue);
    if(it != configSearchContexts.end())
    {
        delete it->second;
        configSearchContexts.erase(it);
    }

    //table->setSqlStatement(stmt);
    //table->setColumnList(columnList);
    table->setRowId(sqlite3_column_int64(stmt, 0));
    //table->setLockedByChange(false);
    configSearchContexts[tableNameValue] = table;
    DBGF_TRACE("Context is Initialized; Customised compare is empty");
    DBGF_TRACE("Column name %s value %ld", sqlite3_column_name(stmt, 0), (long int )sqlite3_column_int64(stmt, 0));
    sqlite3_finalize(stmt);

    pthread_mutex_unlock(&configMutex);
    return true;

}
bool ConfigManager::loadConfig(std::string tableName, std::map<std::string, std::string> searchContext,
                                std::map<std::string, compare> predMap)
{
    pthread_mutex_lock(&configMutex);

    if(!sqliteDb)
    {
    	DBGF_TRACE("DB Connection is closed");
    	pthread_mutex_unlock(&configMutex);
        return false;
    }

    if(tableName.empty())
    {
        DBGF_TRACE("Table Name is Empty");
        pthread_mutex_unlock(&configMutex);
        return false;
    }
    std::string tableNameValue;
    if(!getTableNameValue(tableName,tableNameValue))
    {
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    // Form a query
    std::string sqlQuery = formSelectSqlQuery(tableNameValue, searchContext, predMap);
    DBGF_TRACE("Table [%s] searchContext is Initialized; \nquery [%s]", tableNameValue.c_str(), sqlQuery.c_str());

    // Execute the query
    sqlite3_stmt *stmt;
    int rc = 0;

    if ((rc = sqlite3_prepare(sqliteDb, sqlQuery.c_str(), -1, &stmt, NULL)) != SQLITE_OK)
    {
        DBGF_TRACE("sqlite3_prepare [%d] Error [%s]", rc, sqlite3_errmsg(sqliteDb));
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    if((rc = sqlite3_step(stmt)) != SQLITE_ROW)
    {
        DBGF_TRACE("sqlite3_step [%d] Error [%s]", rc, sqlite3_errmsg(sqliteDb));
        sqlite3_finalize(stmt);
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    std::map<std::string, int> columnList = getColumnListByStatement(stmt);
    if(predMap.empty())
    {
        ConfigTable * table = new ConfigTable;
        if(!table)
        {
            LOGF_ERROR("Memory Allocation Failed");
            sqlite3_finalize(stmt);
            pthread_mutex_unlock(&configMutex);
            return false;
        }

        //Erasing the previous
        std::map<std::string, config::ConfigTable * >::iterator it = configSearchContexts.find(tableNameValue);
        if(it != configSearchContexts.end())
        {
            delete it->second;
            configSearchContexts.erase(it);
        }

        //table->setSqlStatement(stmt);
        //table->setColumnList(columnList);
        table->setRowId(sqlite3_column_int64(stmt, 0));
        //table->setLockedByChange(false);
        configSearchContexts[tableNameValue] = table;
        DBGF_TRACE("Context is Initialized; Customised compare is empty");
        DBGF_TRACE("Column name %s value %ld", sqlite3_column_name(stmt, 0), (long int )sqlite3_column_int64(stmt, 0));
        sqlite3_finalize(stmt);
        pthread_mutex_unlock(&configMutex);
        return true;
    }

    bool recordMatched = true;
    // If customized search is available, Iterate the record via statement and identify it using customized compare fn
    while(1)
    {
        recordMatched = true;
        std::map<std::string, compare>::iterator it = predMap.begin();
        for(; it != predMap.end() && (recordMatched == true); it++)
        {
            std::string columnName = it->first.substr(tableName.length()+1);
            if(columnList.find(columnName) == columnList.end())
                continue;

            std::string columnValue = (const char *)sqlite3_column_text(stmt, columnList.find(columnName)->second);
            recordMatched = (*it->second)(searchContext.find(it->first)->second, columnValue);
        }
        if(recordMatched)
            break;
        if(sqlite3_step(stmt) != SQLITE_ROW)
        {
            recordMatched = false;
            break;
        }
    }

    if(recordMatched)
    {
        ConfigTable * table = new ConfigTable;
        if(!table)
        {
            LOGF_ERROR("Memory Allocation Failed");
            sqlite3_finalize(stmt);
            pthread_mutex_unlock(&configMutex);
            return false;
        }

        //Erasing the previous
        std::map<std::string, config::ConfigTable * >::iterator it = configSearchContexts.find(tableNameValue);
        if(it != configSearchContexts.end())
        {
            delete it->second;
            configSearchContexts.erase(it);
        }

        //table->setSqlStatement(stmt);
        //table->setColumnList(columnList);
        table->setRowId(sqlite3_column_int64(stmt, 0));
        //table->setLockedByChange(false);
        configSearchContexts[tableNameValue] = table;
    }

    sqlite3_finalize(stmt);
    pthread_mutex_unlock(&configMutex);
    return recordMatched;
}

bool ConfigManager::deleteConfig(std::string tableName)
{//TODO --HSHM--310817  need to release the tables
    return true;
}

bool ConfigManager::appendConfigRecord(std::map<std::string, std::string> values, std::string tableName, Position pos)
{
    return true;
}

bool ConfigManager::readConfigRecord(std::string tableName, std::map<std::string, std::string> & record, Position pos)
{
    return true;
}

bool ConfigManager::deleteConfigRecord(std::string tableName, std::map<std::string, std::string> searchContext,
                                        std::map<std::string, compare> predMap)
{
    return true;
}

int ConfigManager::AttachDB(sqlite3 * dbPtr, std::string dbFileName, std::string dbAliasName)
{
    DBGF_TRACE("AttachDB ");
    int ret=0;
    char * errMsg = NULL;
    std::string sql;
    //ATTACH DATABASE 'DatabaseName' As 'Alias-Name';
    sql = "ATTACH DATABASE \'" + dbFileName + "\' AS " + dbAliasName +";";
    ret = sqlite3_exec(dbPtr, sql.c_str(), NULL, NULL, &errMsg);
    if (ret != SQLITE_OK)
    {
        DBGF_TRACE("SQL error: [%d][%s]", ret, errMsg);
        sqlite3_free(errMsg);
        return -1;
    }
    return SUCCESS;
}

int ConfigManager::DetachDB(sqlite3 * dbPtr, std::string dbAliasName)
{
    DBGF_TRACE("DetachDB ");
    int ret=0;
    char * errMsg = NULL;
    std::string sql;
    //DETACH DATABASE 'Alias-Name';
    sql = "DETACH DATABASE " + dbAliasName + ";";
    ret = sqlite3_exec(dbPtr, sql.c_str(), NULL, NULL, &errMsg);
    if (ret != SQLITE_OK)
    {
        DBGF_TRACE("SQL error: [%d][%s]", ret, errMsg);
        sqlite3_free(errMsg);
        return -1;
    }
    return SUCCESS;
}

int ConfigManager::GetOnsiteDbRecords(sqlite3 * sqliteOnsiteDb, bool isActive, std::vector<OnsiteConfigRec> & onsiteCfgDetail)
{
    // Prepare a query to fetch all the records in a table
    std::string sqlRecordCountQuery = "SELECT ID,NAME,VALUE,TYPE,SOURCE,DESTINATION FROM BK_UP WHERE STATUS='";
    if (isActive)
        sqlRecordCountQuery += "A';";
    else
        sqlRecordCountQuery += "I';";

    int recordCount = 0;
    sqlite3_stmt * stmt = NULL;

    if (sqlite3_prepare_v2(sqliteOnsiteDb, sqlRecordCountQuery.c_str(), -1, &stmt, NULL) != SQLITE_OK)
    {
        DBGF_TRACE("query %s", sqlRecordCountQuery.c_str());
        DBGF_TRACE("sqlite3_prepare_v2 record count: failed");
        return -1;
    }

    int rc = sqlite3_step(stmt);
    for (; rc == SQLITE_ROW; (rc = sqlite3_step(stmt)))
    {
        OnsiteConfigRec onsiteRec;
        const char * columnText = NULL;

        // NULL should not be assigned to std::string
        onsiteRec.id = ((columnText = (const char *) sqlite3_column_text(stmt, 0)) == NULL ? "" : columnText);  // ID
        onsiteRec.name = ((columnText = (const char *) sqlite3_column_text(stmt, 1)) == NULL ? "" : columnText);  // Name
        onsiteRec.value = ((columnText = (const char *) sqlite3_column_text(stmt, 2)) == NULL ? "" : columnText);  // Value
        onsiteRec.dataType = ((columnText = (const char *) sqlite3_column_text(stmt, 3)) == NULL ? "" : columnText);  // Type
        onsiteRec.source = ((columnText = (const char *) sqlite3_column_text(stmt, 4)) == NULL ? "" : columnText);  // Source
        onsiteRec.destination = ((columnText = (const char *) sqlite3_column_text(stmt, 5)) == NULL ? "" : columnText);  // Destination

        DBGF_TRACE("Onsite record Col Name [%s]", onsiteRec.name.c_str());
        DBGF_TRACE("Src [%s] Dest [%s]", onsiteRec.source.c_str(), onsiteRec.destination.c_str());
        onsiteCfgDetail.push_back(onsiteRec);
    }
    sqlite3_finalize(stmt);
    return SUCCESS;
}

int ConfigManager::UpdateOnsiteDB(sqlite3 * sqliteOnsiteDb, std::vector<OnsiteConfigRec> & onsiteCfgDetail)
{
    // This loop will fetch the data from config db and update to onsite db
    // Note: While combining the query, sqlite is throwing an error as SQLITE_BUSY
    std::vector<OnsiteConfigRec>::iterator it = onsiteCfgDetail.begin();
    for (; it != onsiteCfgDetail.end(); it++)
    {
        char *errMsg;
        std::string value = "";

        get(it->source,value);
        DBGF_TRACE(" UpdateOnsiteDB Field Value [%s] ", value.c_str());

        // Update onsite configuration
        std::string updateQuery = "UPDATE BK_UP SET VALUE=\'" + value + "\', STATUS='A' WHERE ID=" + it->id + ";";
        int ret = sqlite3_exec(sqliteOnsiteDb, updateQuery.c_str(), NULL, NULL, &errMsg);
        if (ret != SQLITE_OK)
        {
            DBGF_TRACE("SQL error: [%d][%s]", ret, errMsg);
            DBGF_TRACE("Update query [%s]", updateQuery.c_str());
            sqlite3_free(errMsg);
            errMsg = 0;
        }
    }

    return SUCCESS;
}

int ConfigManager::UpdateConfigDB(sqlite3 * sqliteOnsiteDb, std::vector<OnsiteConfigRec> & onsiteCfgDetail)
{
    // Retrieving the data from onsite DB and updating to new DB
    std::vector<OnsiteConfigRec>::iterator it = onsiteCfgDetail.begin();
    for (; it != onsiteCfgDetail.end(); it++)
    {
        set(it->destination,it->value);
        DBGF_TRACE("UpdateConfigDB %s %s",it->destination.c_str(), it->value.c_str());
    }

    return SUCCESS;
}

/**
 * Need to back up the previous config DB values.
 *
 * Assuming this is called before initializing the config DB so that
 * Config DB will be opened and closed as part of this API
 */
int ConfigManager::BackupOnsiteConfiguration(bool & result)
{
    DBGF_TRACE("BackupOnsiteConfiguration");
    std::vector<OnsiteConfigRec> onsiteCfgDetail = std::vector<OnsiteConfigRec>();
    result = false;
    // Validate onsite config db schema file
    if (!platform::PlatformDependencyOwner::getStub().fileExists((mBaseDir+DB_FILE_NAME_ONSITE_CONFIG).c_str()))
    {
        DBGF_TRACE("Input onsite DB [%s] is not available; Skip Back up", (mBaseDir+DB_FILE_NAME_ONSITE_CONFIG).c_str());
        return SUCCESS;
    }

    // Validate config db schema file
    if (!platform::PlatformDependencyOwner::getStub().fileExists(mDB_FILE_NAME_CONFIG.c_str()))
    {
        DBGF_TRACE("Config DB [%s] is not available; Skip Back up",mDB_FILE_NAME_CONFIG.c_str());
        result=true;
        return SUCCESS;
    }
    connectToDatabase();
    if (!platform::PlatformDependencyOwner::getStub().fileExists(mDB_FILE_NAME_COMMS.c_str()))
    {
	   DBGF_TRACE("Comms DB [%s] is not available; Skip Back up", mDB_FILE_NAME_COMMS.c_str());
	   result=true;
	   return SUCCESS;
    }

    // Open the onsite database
    std::string fileName = mBaseDir+DB_FILE_NAME_ONSITE_CONFIG;
    sqlite3 * sqliteOnsiteDb = NULL;

    int rc = 0;
    rc = sqlite3_open_v2(fileName.c_str(), &sqliteOnsiteDb, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, NULL);
    if (rc != SQLITE_OK)
    {
        DBGF_TRACE( "Can't open database: %s", sqlite3_errmsg(sqliteOnsiteDb));
        return -1;
    }

    rc = sqlite3_busy_timeout(sqliteOnsiteDb, SQLITE_BUSY_TIMEOUT_IN_MS);
    if (rc != SQLITE_OK)
    {
        DBGF_TRACE( "Can't set timeout for database: %s", sqlite3_errmsg(sqliteDb));
        sqlite3_close_v2(sqliteOnsiteDb);
        return -1;
    }

   if (GetOnsiteDbRecords(sqliteOnsiteDb, false, onsiteCfgDetail) != SUCCESS)
   {
	   sqlite3_close(sqliteOnsiteDb);
	   DBGF_TRACE("Unable to fetch Onsite DB records");
	   return -1;
   }

    if(UpdateOnsiteDB(sqliteOnsiteDb, onsiteCfgDetail)==SUCCESS)
    	result = true;

    sqlite3_close(sqliteOnsiteDb);
    onsiteCfgDetail.clear();
    return SUCCESS;
}

/**
 * Will restore the previous value in config DB.
 *
 * Assuming this is called after initializing the config DB and before connecting to config DB
 * Config DB will be opened and closed as part of this API
 */
int ConfigManager::RestoreOnsiteConfiguration(bool & result)
{
    DBGF_TRACE("RestoreOnsiteConfiguration");
    std::vector<OnsiteConfigRec> onsiteCfgDetail = std::vector<OnsiteConfigRec>();
    result = false;
    // Validate config db schema file
    if(!platform::PlatformDependencyOwner::getStub().fileExists(mDB_FILE_NAME_CONFIG.c_str()))
    {
        DBGF_TRACE("Config DB [%s] is not available; Skip Back up", mDB_FILE_NAME_CONFIG.c_str());
        return SUCCESS;
    }

    if(!platform::PlatformDependencyOwner::getStub().fileExists(mDB_FILE_NAME_ONSITE_CONFIG.c_str()))
    {
        DBGF_TRACE("Onsite Config DB [%s] is not available; Skip Back up", mDB_FILE_NAME_ONSITE_CONFIG.c_str());
        result=true;
        return SUCCESS;
    }

    if (!platform::PlatformDependencyOwner::getStub().fileExists(mDB_FILE_NAME_COMMS.c_str()))
	 {
	   DBGF_TRACE("Comms DB [%s] is not available; Skip Back up", mDB_FILE_NAME_COMMS.c_str());
	   result=true;
	   return SUCCESS;
	 }
    // Open the onsite database
    std::string fileName = mDB_FILE_NAME_ONSITE_CONFIG;
    std::string configDbAliasName = "CONFIG";
    sqlite3 * sqliteOnsiteDb = NULL;

    int rc = 0;
    rc = sqlite3_open_v2((const char *)fileName.c_str(), &sqliteOnsiteDb, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, NULL);
    if (rc != SQLITE_OK)
    {
        DBGF_TRACE( "Can't open database: %s\n", sqlite3_errmsg(sqliteOnsiteDb));
        return -1;
    }

    rc = sqlite3_busy_timeout(sqliteOnsiteDb, SQLITE_BUSY_TIMEOUT_IN_MS);
    if(rc != SQLITE_OK)
    {
        DBGF_TRACE( "Can't set timeout for database: %s\n", sqlite3_errmsg(sqliteDb));
        return -1;
    }

    if (GetOnsiteDbRecords(sqliteOnsiteDb, true, onsiteCfgDetail) != SUCCESS)
    {
        DetachDB(sqliteOnsiteDb, configDbAliasName);
        sqlite3_close(sqliteOnsiteDb);
        DBGF_TRACE("Unable to fetch Onsite DB records");
        return -1;
    }
    connectToDatabase();
    // Reset the status flag to 'I'
    // Note: Onsite DB is deleted at the end of this fn. No need to reset the status.
    if(UpdateConfigDB(sqliteOnsiteDb, onsiteCfgDetail)==SUCCESS)
    	result = true;

    sqlite3_close(sqliteOnsiteDb);
    onsiteCfgDetail.clear();

    remove(DB_FILE_NAME_ONSITE_CONFIG.c_str());
    return SUCCESS;
}

int ConfigManager::ReInitialize()
{
	disConnectToDatabase();
	connectToDatabase();
	return 0;
}

bool ConfigManager::InitializeOnsiteConfigDatabase()
{
    std::string migrateDbSchemafile = /*BASE_DIR*/ mBaseDir + "migrate_db_schema.xml";
    std::string migrateFileFormat = /*BASE_DIR*/ mBaseDir + "migrate_file_format.xml";
    std::string migrateDataFile = /*BASE_DIR*/ mBaseDir + "migrate_file_data.xml";

    std::string onsiteDbSchemafile = /*BASE_DIR*/ mBaseDir + "onsite_db_schema.xml";
    std::string onsiteFileFormat = /*BASE_DIR*/ mBaseDir+ "onsite_file_format.xml";
    std::string onsiteDataFile = /*BASE_DIR*/mBaseDir + "onsite_file_data.xml";

    if (platform::PlatformDependencyOwner::getStub().fileExists(migrateDbSchemafile.c_str()) &&
            platform::PlatformDependencyOwner::getStub().fileExists(migrateFileFormat.c_str()) &&
            platform::PlatformDependencyOwner::getStub().fileExists(migrateDataFile.c_str()))
    {
        DBGF_TRACE("Migration XMLs are used");
        remove(onsiteDbSchemafile.c_str());
        remove(onsiteFileFormat.c_str());
        remove(onsiteDataFile.c_str());

#ifdef _VRXEVO
        _rename(migrateDbSchemafile.c_str(), onsiteDbSchemafile.c_str());
        _rename(migrateFileFormat.c_str(), onsiteFileFormat.c_str());
        _rename(migrateDataFile.c_str(), onsiteDataFile.c_str());
#endif
    }

    DBGF_TRACE("ConfigManager::InitializeOnsiteConfigDatabase called");
    // Validate config db schema file
    if(onsiteDbSchemafile.empty() || !platform::PlatformDependencyOwner::getStub().fileExists(onsiteDbSchemafile.c_str()))
    {
        DBGF_TRACE("ConfigManager::Initialize DB Schema file[%s] is not available ", onsiteDbSchemafile.c_str());
        return true;
    }
    DBGF_TRACE("ConfigManager::Initialize DB Schema file[%s] is  available ", onsiteDbSchemafile.c_str());
    // Validate config File format file
    if(onsiteFileFormat.empty() || !platform::PlatformDependencyOwner::getStub().fileExists(onsiteFileFormat.c_str()))
    {
        DBGF_TRACE("ConfigManager::Initialize Data File format file[%s] is not available", onsiteFileFormat.c_str());
        return true;
    }
    DBGF_TRACE("ConfigManager::Initialize Data File format file[%s] is available", onsiteFileFormat.c_str());

    // Validate config data file
    if(onsiteDataFile.empty() || !platform::PlatformDependencyOwner::getStub().fileExists(onsiteDataFile.c_str()))
    {
        DBGF_TRACE("ConfigManager::Initialize  Data file[%s] is not available", onsiteDataFile.c_str());
        return true;
    }
    DBGF_TRACE("ConfigManager::InitializeOnsiteConfigDatabase  Data file[%s] is available", onsiteDataFile.c_str());

    std::auto_ptr<ErrorInfo> error(new ErrorInfo());

    remove(DB_FILE_NAME_ONSITE_CONFIG.c_str());
    ErrorCode rc = info_import(onsiteFileFormat.c_str(), onsiteDbSchemafile.c_str(), DB_FILE_NAME_ONSITE_CONFIG.c_str(), onsiteDataFile.c_str(), error.get());
    if(rc != INFO_E_OK)
    {
        DBGF_TRACE("ConfigManager::Initialize info_import failed[%d]", rc);
        DBGF_TRACE("Error Info [%d] [%s] [%s] [%s]",error->errorCode,error->extendedMessage,error->location,error->shortMessage );
        return false;
    }
    DBGF_TRACE("ConfigManager::InitializeOnsiteConfigDatabase info_import success [%d]", rc);

    remove(onsiteDbSchemafile.c_str());
    remove(onsiteFileFormat.c_str());
    remove(onsiteDataFile.c_str());
    return true;
}

bool ConfigManager::InitializeConfigDatabase()
{
	std::string configDbSchemafile = /*BASE_DIR*/ mBaseDir +"config_db_schema.xml";
	std::string configFileFormat = /*BASE_DIR*/ mBaseDir + "config_file_format.xml";
	std::string configDataFile = /*BASE_DIR*/ mBaseDir + "config_file_data.xml";
	ConfigMgrInitialized = true;

	DBGF_TRACE("ConfigManager::initialize called");

//	if (platform::PlatformDependencyOwner::getStub().fileExists(mDB_FILE_NAME_CONFIG.c_str()))
//	{
//		DBGF_TRACE("Config DB is already initialized; No need to initialize again", mDB_FILE_NAME_CONFIG.c_str());
//	    remove(configDbSchemafile.c_str());
//	    remove(configFileFormat.c_str());
//	    remove(configDataFile.c_str());
//		return true;
//	}

	// Validate config db schema file
	if(configDbSchemafile.empty() || !platform::PlatformDependencyOwner::getStub().fileExists(configDbSchemafile.c_str()))
	{
		DBGF_TRACE("ConfigManager::Initialize DB Schema file[%s] is not available ", configDbSchemafile.c_str());
		return true;
	}
	DBGF_TRACE("ConfigManager::Initialize DB Schema file[%s] is  available ", configDbSchemafile.c_str());
	// Validate config File format file
	if(configFileFormat.empty() || !platform::PlatformDependencyOwner::getStub().fileExists(configFileFormat.c_str()))
	{
		DBGF_TRACE("ConfigManager::Initialize Data File format file[%s] is not available", configFileFormat.c_str());
		return true;
	}
	DBGF_TRACE("ConfigManager::Initialize Data File format file[%s] is available", configFileFormat.c_str());

	// Validate config data file
	if(configDataFile.empty() || !platform::PlatformDependencyOwner::getStub().fileExists(configDataFile.c_str()))
	{
		DBGF_TRACE("ConfigManager::Initialize  Data file[%s] is not available", configDataFile.c_str());
		return true;
	}
	DBGF_TRACE("ConfigManager::Initialize  Data file[%s] is available", configDataFile.c_str());

	std::auto_ptr<ErrorInfo> error(new ErrorInfo());

	disConnectToDatabase();
	remove(mDB_FILE_NAME_CONFIG.c_str());
	DBGF_TRACE("ConfigManager::Initialize  try info_import for DB Schema file[%s] Data File format file[%s] Data file[%s]", configDbSchemafile.c_str(), configFileFormat.c_str(), configDataFile.c_str());
	//--HSHM--300817-- for some reason the "info_import" fails
	//--HSHM-- the case of incomplete import process should be considered as failure even if the DB file is created
	ErrorCode rc = info_import(configFileFormat.c_str(), configDbSchemafile.c_str(), mDB_FILE_NAME_CONFIG.c_str(), configDataFile.c_str(), error.get());
	if(rc != INFO_E_OK)
	{
		DBGF_TRACE("ConfigManager::Initialize info_import failed[%d]", rc);
		DBGF_TRACE("Error Info [%d] [%s] [%s] [%s]",error->errorCode,error->extendedMessage,error->location,error->shortMessage );
		ConfigMgrInitialized = false;
		remove(mDB_FILE_NAME_CONFIG.c_str());
		return false;
	}
	DBGF_TRACE("ConfigManager::Initialize info_import success[%d]", rc);

    remove(configDbSchemafile.c_str());
    remove(configFileFormat.c_str());
    remove(configDataFile.c_str());
    remove(mDB_FILE_NAME_CONFIG_BKUP.c_str());

    //20-09-2020 AELSHAL remove journal after init new db.
    std::string journalPath =mBaseDir +"journal.db";
    remove(journalPath.c_str());

    std::string batchHistoryLoc = utility::util::getBatchHistoryLocation(mBaseDir);
    DBGF_TRACE("ConfigManager::Initialize BatchHistory location [%s]", batchHistoryLoc.c_str());
    remove(/*"/mnt/flash/logs/share/BatchHistory.png"*/batchHistoryLoc.c_str());

    //--EMAD--200122-- Reremove batchHistory to make sure that they were deleted
    for (int i=1;i<=10;i++)
    {
    	std::string num;
    	num="";
    	num=utility::inttostr(i);
    	batchHistoryLoc="/mnt/flash/logs/share/APP"+num+"BatchHistory.png";
        DBGF_TRACE("Remove BatchHistory location [%s]", batchHistoryLoc.c_str());
    	 remove(batchHistoryLoc.c_str());
    }

	bool b = FOLEIO::BinFile::Copy(mDB_FILE_NAME_CONFIG.c_str(), mDB_FILE_NAME_CONFIG_BKUP.c_str());
	DBGF_TRACE("ConfigManager::Backup created[%d] %s=>%s", b, mDB_FILE_NAME_CONFIG.c_str(), mDB_FILE_NAME_CONFIG_BKUP.c_str());

	return true;
}

int callback_types(void *data, const char *path, struct InfoReference *info)
{
	InfoResult rc;
	InfoType type;
	//get type of a current node
	info_nodeGetType(info, &type);
	switch(type)
	{
	case INFO_VOID:
		break;
	case INFO_INTEGER:
		int ival;
		rc = info_nodeReadInt(info, &ival);
		LOGF_ERROR("%s %d", path, ival);
		break;
	case INFO_NUMBER:
		double dval;
		rc = info_nodeReadDouble(info, &dval);
		LOGF_ERROR("%s %f", path, dval);
		break;
	case INFO_STRING:
		{
			char *str = NULL;
			rc = info_nodeReadString(info, &str);
			LOGF_ERROR("%s [%s]", path, str);
			if(str)
				free(str);
			break;
		}
	case INFO_BINARY:
		{
			char *bin = NULL;
			int size;
			rc = info_nodeReadBinary(info, (void **)&bin, &size);
			LOGF_ERROR("Got binary of size :%d", size);
			if(bin)
				free(bin);
			break;

		}
	}
	return 0;
}

void ConfigManager::traceCommDB()
{
	DBGF_TRACE("WalkTree for COMM");
	InfoNode node;

	InfoDBHandle *handle = info_opendb(mDB_FILE_NAME_COMMS.c_str(), INFO_READ_WRITE);
	
	InfoResult rc = info_walkTree(handle, INFO_ROOT, "", callback_types, NULL);
	
	DBGF_TRACE("End of WalkTree for COMM");

	info_closedb(handle);
}

bool ConfigManager::InitializeCommsDatabase()
{

    std::string commsDbSchemaFile = /*BASE_DIR*/ mBaseDir + "comms_db_schema.xml";
    std::string commsFileFormat = /*BASE_DIR*/ mBaseDir +"comms_file_format.xml";
    std::string commsDataFile = /*BASE_DIR*/ mBaseDir + "comms_file_data.xml";
	ConfigMgrInitialized = true;

//	if (platform::PlatformDependencyOwner::getStub().fileExists(mDB_FILE_NAME_COMMS.c_str()))
//	{
//	    DBGF_TRACE("COMMS DB is already initialized; No need to initialize again", mDB_FILE_NAME_COMMS.c_str());
//		remove(commsDbSchemaFile.c_str());
//		remove(commsDataFile.c_str());
//		remove(commsDataFile.c_str());
//	    return true;
//	}
    // Validate comms db schema file
	if(commsDbSchemaFile.empty() || !platform::PlatformDependencyOwner::getStub().fileExists(commsDbSchemaFile.c_str()))
	{
		DBGF_TRACE("ConfigManager::Initialize DB Schema file[%s] is not available ", commsDbSchemaFile.c_str());
		return true;
	}
	DBGF_TRACE("ConfigManager::Initialize DB Schema file[%s] is  available ", commsDbSchemaFile.c_str());

	// Validate comms File format file
	if(commsFileFormat.empty() || !platform::PlatformDependencyOwner::getStub().fileExists(commsFileFormat.c_str()))
	{
		DBGF_TRACE("ConfigManager::Initialize Data File format file[%s] is not available", commsFileFormat.c_str());
		return true;
	}
	DBGF_TRACE("ConfigManager::Initialize DB Schema file[%s] is  available ", commsDbSchemaFile.c_str());

	// Validate comms data file
	if(commsDataFile.empty() || !platform::PlatformDependencyOwner::getStub().fileExists(commsDataFile.c_str()))
	{
		DBGF_TRACE("ConfigManager::Initialize  Data file[%s] is not available", commsDataFile.c_str());
		return true;
	}
	DBGF_TRACE("ConfigManager::Initialize DB Schema file[%s] is  available ", commsDbSchemaFile.c_str());

	std::auto_ptr<ErrorInfo> error(new ErrorInfo());

	remove(mDB_FILE_NAME_COMMS.c_str());
	int rc = info_import(commsFileFormat.c_str(), commsDbSchemaFile.c_str(), mDB_FILE_NAME_COMMS.c_str(), commsDataFile.c_str(), error.get());
	if(rc != INFO_E_OK)
	{
		DBGF_TRACE("cooms::Initialize info_import failed[%d] [%d] [%s] [%s] [%s]", rc,error->errorCode,error->extendedMessage,error->location,error->shortMessage);
		ConfigMgrInitialized = false;
		return false;
	}
	DBGF_TRACE("comms::Initialize info_import success[%d]", rc);

	remove(commsDbSchemaFile.c_str());
	remove(commsFileFormat.c_str());
	remove(commsDataFile.c_str());
	remove(mDB_FILE_NAME_COMMS_BKUP.c_str());

	bool b = FOLEIO::BinFile::Copy(mDB_FILE_NAME_COMMS.c_str(), mDB_FILE_NAME_COMMS_BKUP.c_str());
	DBGF_TRACE("ConfigManager::Comms Backup Created[%d] %s=>%s", b, mDB_FILE_NAME_COMMS.c_str(), mDB_FILE_NAME_COMMS_BKUP.c_str());

//	traceCommDB();

    return true;
}

bool ConfigManager::initialize()
{
	if(!InitializeConfigDatabase())
		return false;
	if(!InitializeCommsDatabase())
		return false;

	if(!importPartialDB())
		return false;

	if(connectToDatabase())
		return false;

	return true;
}

bool ConfigManager::restore()
{
    clearConfigManager();
    disConnectToDatabase();

	remove(mDB_FILE_NAME_CONFIG.c_str());

	bool bOK = FOLEIO::BinFile::Copy(mDB_FILE_NAME_CONFIG_BKUP.c_str(), mDB_FILE_NAME_CONFIG.c_str());

	remove(mDB_FILE_NAME_COMMS.c_str());

	bOK = bOK && FOLEIO::BinFile::Copy(mDB_FILE_NAME_COMMS_BKUP.c_str(), mDB_FILE_NAME_COMMS.c_str());
	if(!bOK)
		return false;

    pthread_mutex_lock(&configMutex);
	int r = connectToDatabase();
	if(r != 0)
	{
		pthread_mutex_unlock(&configMutex);
		return false;
	}

	ConfigMgrInitialized = true;
    pthread_mutex_unlock(&configMutex);

    return true;
}

bool ConfigManager::exportDB(std::string fileName)
{
    return true;
}

bool ConfigManager::importPartialDB(){

    //	adding new tables into the existing DB

    std::string NEW_BASE_DIR = mBaseDir + "newTables/";
    std::string configDbSchemafile = NEW_BASE_DIR +"config_db_schema.xml";
	std::string configFileFormat = NEW_BASE_DIR + "config_file_format.xml";
	std::string configDataFile = NEW_BASE_DIR + "config_file_data.xml";


    // Validate config db schema file
    if(configDbSchemafile.empty() || !platform::PlatformDependencyOwner::getStub().fileExists(configDbSchemafile.c_str()))
    {
        DBGF_TRACE("ConfigManager::Initialize DB Schema file[%s] is not available ", configDbSchemafile.c_str());
        return true;
    }
    DBGF_TRACE("ConfigManager::Initialize DB Schema file[%s] is  available ", configDbSchemafile.c_str());
    // Validate config File format file
    if(configFileFormat.empty() || !platform::PlatformDependencyOwner::getStub().fileExists(configFileFormat.c_str()))
    {
        DBGF_TRACE("ConfigManager::Initialize Data File format file[%s] is not available", configFileFormat.c_str());
        return true;
    }
    DBGF_TRACE("ConfigManager::Initialize Data File format file[%s] is available", configFileFormat.c_str());

    // Validate config data file
    if(configDataFile.empty() || !platform::PlatformDependencyOwner::getStub().fileExists(configDataFile.c_str()))
    {
        DBGF_TRACE("ConfigManager::Initialize  Data file[%s] is not available", configDataFile.c_str());
        return true;
    }
    DBGF_TRACE("ConfigManager::InitializeUpdateConfigDatabase  Data file[%s] is available", configDataFile.c_str());

	ErrorInfo error;
    ErrorCode rc = info_partial_import(configFileFormat.c_str(), configDbSchemafile.c_str(), mDB_FILE_NAME_CONFIG.c_str(), configDataFile.c_str(), &error);
	if(rc != INFO_E_OK)
	{
		DBGF_TRACE("ConfigManager::importPartialParams failed[%d]", rc);
		DBGF_TRACE("Error Info [%d] [%s] [%s] [%s]",error.errorCode,error.extendedMessage,error.location,error.shortMessage );
        return false;
    }

    remove(configDbSchemafile.c_str());
    remove(configFileFormat.c_str());
    remove(configDataFile.c_str());

    DBGF_TRACE("ConfigManager::importPartialParams success[%d]", rc);
    return true;
}

bool ConfigManager::dumpRecord(std::string tableName)
{
    std::string tableNameValue;
    DBGF_TRACE("DumpRecord[%s]", tableName.c_str());

    pthread_mutex_lock(&configMutex);

    if(!getTableNameValue(tableName,tableNameValue))
    {
        pthread_mutex_unlock(&configMutex);
        return false;
    }
    if(configSearchContexts.find(tableNameValue) == configSearchContexts.end())
    {
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    std::map<std::string, config::ConfigTable * >::iterator it = configSearchContexts.find(tableNameValue);
    sqlite3_stmt * stmt;
    DBGF_TRACE("DumpRecord Data");
    stmt = it->second->getSqlStatement();
    if(!stmt)
    {
        DBGF_TRACE("stmt is NULL");
        pthread_mutex_unlock(&configMutex);
        return false;
    }
    int colCnt = sqlite3_column_count(stmt);
    int rc = sqlite3_column_count(stmt) > 0 ? SQLITE_ROW : SQLITE_ERROR;
    DBGF_TRACE("");
    for(int i = 0; i < colCnt ;i++)
    {
        DBGF_TRACE("%10s  ", sqlite3_column_name(stmt, i));
    }

    for(;rc == SQLITE_ROW; (rc = sqlite3_step(stmt)) )
    {
        DBGF_TRACE("");
        for(int i = 0; i < colCnt; i++)
        {
            DBGF_TRACE("%10s  ", sqlite3_column_text(stmt, i));
        }
    }

    pthread_mutex_unlock(&configMutex);

    return true;
}

int getRecordCount(sqlite3 * dbPointer, std::string tableName)
{
    std::string sqlRecordCountQuery = "SELECT COUNT(*) FROM " + tableName + ";";
    int recordCount=0;
    sqlite3_stmt * stmt = NULL;

    if (sqlite3_prepare(dbPointer, sqlRecordCountQuery.c_str(), -1, &stmt, NULL) != SQLITE_OK)
    {
        DBGF_TRACE("query %s",sqlRecordCountQuery.c_str());
        DBGF_TRACE("sqlite3_prepare record count: failed");
        return -1;
    }

    if (sqlite3_step(stmt) == SQLITE_ROW)
    {
        recordCount = sqlite3_column_int64(stmt, 0);
        DBGF_TRACE("record count is %ld",recordCount);
    }

    sqlite3_finalize(stmt);
    return recordCount;
}

bool ConfigManager::getConfigRecordCount(std::string tableName, int & recordCount,
        std::vector<std::string> & recordNames)
{
    pthread_mutex_lock(&configMutex);

    if (!sqliteDb)
    {
        DBGF_TRACE("DB Connection is closed");
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    if (tableName.empty())
    {
        DBGF_TRACE("Table Name is Empty");
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    std::string tableNameValue;
    if (!getTableNameValue(tableName, tableNameValue))
    {
        DBGF_TRACE("table name value invalid");
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    sqlite3_stmt * stmt = NULL;
    int rc = 0;
    // get the number of records in the table
    recordCount = getRecordCount(sqliteDb, tableNameValue );
    if (recordCount <= 0)
    {
        DBGF_TRACE("record count is zero");
        pthread_mutex_unlock(&configMutex);
        return false;
    }
    // get the title field from definition table
    std::string sqlGetFieldQuery = "SELECT FIELD_NAME FROM " + tableNameValue + "_DEFINITION WHERE TITLE = 1;";

    if ((rc = sqlite3_prepare(sqliteDb, sqlGetFieldQuery.c_str(), -1, &stmt, NULL)) != SQLITE_OK)
    {
        DBGF_TRACE("query %s",sqlGetFieldQuery.c_str());
        DBGF_TRACE("sqlite3_prepare get title field name: failed");
        DBGF_TRACE("sqlite error %ld", rc);
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    std::string fieldName;
    if (sqlite3_step(stmt) == SQLITE_ROW )
    {
        fieldName = (const char *) sqlite3_column_text(stmt, 0);
        DBGF_TRACE("title is %s\n",fieldName.c_str());
    }
    sqlite3_finalize(stmt);
    stmt = NULL;
    DBGF_TRACE("title is %s",fieldName.c_str());
    if (fieldName.empty())
    {
           DBGF_TRACE("field name is empty");
           pthread_mutex_unlock(&configMutex);
           return false;
    }

    // get all the title form the table
    std::string sqlRecordTitlesQuery = "SELECT " + fieldName + " FROM " + tableNameValue + " ORDER BY rowid;";

    if ((rc = sqlite3_prepare(sqliteDb, sqlRecordTitlesQuery.c_str(), -1, &stmt, NULL)) != SQLITE_OK)
    {
        DBGF_TRACE("sqlite3_prepare get record title: failed");
        DBGF_TRACE("sqlite error %ld", rc);
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    while (sqlite3_step(stmt) == SQLITE_ROW)
    {
        std::string recordName = (const char *) sqlite3_column_text(stmt, 0);
        DBGF_TRACE("Title is %s", recordName.c_str());
        recordNames.push_back(recordName);
    }

    sqlite3_finalize(stmt);

    pthread_mutex_unlock(&configMutex);

    if (recordNames.empty())
    {
        DBGF_TRACE("record names are empty");
        return false;
    }

    return true;
}
bool ConfigManager::getConfigRecordName(std::string tableNameValue, int recordId,
        std::string& recordName)
{
    pthread_mutex_lock(&configMutex);

    if (!sqliteDb)
    {
        DBGF_TRACE("DB Connection is closed");
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    if (tableNameValue.empty())
    {
        DBGF_TRACE("Table Name is Empty");
        pthread_mutex_unlock(&configMutex);
        return false;
    }

//    std::string tableNameValue;
//    if (!getTableNameValue(tableName, tableNameValue))
//    {
//        DBGF_TRACE("table name value invalid");
//        pthread_mutex_unlock(&configMutex);
//        return false;
//    }

    sqlite3_stmt * stmt = NULL;
    int rc = 0;
    // get the number of records in the table
//    int recordCount = getRecordCount(sqliteDb, tableNameValue );
//    if (recordCount <= 0)
//    {
//        DBGF_TRACE("record count is zero");
//        pthread_mutex_unlock(&configMutex);
//        return false;
//    }
    // get the title field from definition table
    std::ostringstream sqlGetFieldQuery;
    sqlGetFieldQuery<< "SELECT FIELD_NAME FROM " << tableNameValue << "_DEFINITION WHERE ID = " << recordId <<" ;";

    if ((rc = sqlite3_prepare(sqliteDb, sqlGetFieldQuery.str().c_str(), -1, &stmt, NULL)) != SQLITE_OK)
    {
        DBGF_TRACE("query %s",sqlGetFieldQuery.str().c_str());
        DBGF_TRACE("sqlite3_prepare get title field name: failed");
        DBGF_TRACE("sqlite error %ld", rc);
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    if (sqlite3_step(stmt) == SQLITE_ROW )
    {
    	recordName = (const char *) sqlite3_column_text(stmt, 0);
        DBGF_TRACE("recordName is %s\n",recordName.c_str());
    }
    sqlite3_finalize(stmt);
    stmt = NULL;
    DBGF_TRACE("title is %s",recordName.c_str());
    if (recordName.empty())
    {
           DBGF_TRACE("field name is empty");
           pthread_mutex_unlock(&configMutex);
           return false;
    }



    sqlite3_finalize(stmt);

    pthread_mutex_unlock(&configMutex);



    return true;
}
bool ConfigManager::DeleteConfig(const std::string key,const std::string value)
{
    pthread_mutex_lock(&configMutex);

	DBGF_TRACE("DeleteConfig()");
	int ret=0;
	char * errMsg = NULL;
	std::string tablename,columnname;
	if(!getFieldAndTableNameFromKey(key,columnname,tablename,TABLE_COLUMN_SEPARATOR))
    {
        DBGF_TRACE("Invalid Key [%s] ", key.c_str());
        pthread_mutex_unlock(&configMutex);
        return false;
    }
	tablename = tablename.substr(tablename.find(".")+1);
	std::string sql;
	sql = "DELETE FROM "+tablename+" WHERE "+columnname+"='"+value+"';";
	ret = sqlite3_exec(sqliteDb, sql.c_str(), NULL, NULL, &errMsg);
	if( ret != SQLITE_OK ){
		DBGF_TRACE("SQL error: [%d][%s]", ret, errMsg);
		sqlite3_free(errMsg);
		pthread_mutex_unlock(&configMutex);
		return false;
	}
	sqlite3_free(errMsg);

	pthread_mutex_unlock(&configMutex);
	return true;
}

bool ConfigManager::ResetConfig(const std::string &configId)
{
    pthread_mutex_lock(&configMutex);

	DBGF_TRACE("ResetConfig()");
	int ret=0;
	char * errMsg = NULL;
	std::string sql;
	sql = "DELETE FROM "+configId+";";
	ret = sqlite3_exec(sqliteDb, sql.c_str(), NULL, NULL, &errMsg);
	if( ret != SQLITE_OK ){
		DBGF_TRACE("SQL error: [%d][%s]", ret, errMsg);
		sqlite3_free(errMsg);
		pthread_mutex_unlock(&configMutex);
		return false;
	}

	pthread_mutex_unlock(&configMutex);
	return true;
}

bool ConfigManager::AddConfig(const std::string &configId, const std::string &keyId, const std::string &values)
{
    pthread_mutex_lock(&configMutex);

    int ret=0;
    char * errMsg = NULL;
    std::string sql;
    if(keyId == "ALL")
    {
        sql=(char *)"INSERT INTO "+configId+" VALUES ('"+values+"');";
    }
    else
    {
        sql=(char *)"INSERT INTO "+configId+" ("+keyId+") VALUES ('"+values+"');";
    }
    ret = sqlite3_exec(sqliteDb, sql.c_str(), NULL, NULL, &errMsg);
    if( ret != SQLITE_OK ){
        DBGF_TRACE("SQL error: [%d][%s]", ret, errMsg);
        DBGF_TRACE("InsertIntoTable FAILS [%s]", sql.c_str());
        sqlite3_free(errMsg);
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    pthread_mutex_unlock(&configMutex);

    return true;
}

bool ConfigManager::AddNewConfig(const std::string TableName, const std::string ColumnName)
{
    pthread_mutex_lock(&configMutex);

    int ret=0;
    char * errMsg = NULL;
    std::string sql;

    //ALTER TABLE table_name
    //ADD column_name data_type column_constraint;

    sql=(char *)"ALTER TABLE "+TableName+" ADD COLUMN  "+ ColumnName +" TEXT DEFAULT 'NA';";

    ret = sqlite3_exec(sqliteDb, sql.c_str(), NULL, NULL, &errMsg);
    if( ret != SQLITE_OK ){
        DBGF_TRACE("SQL error: [%d][%s]", ret, errMsg);
        DBGF_TRACE("InsertIntoTable FAILS [%s]", sql.c_str());
        sqlite3_free(errMsg);
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    pthread_mutex_unlock(&configMutex);

    return true;
}
bool ConfigManager::UpdateConfig(const std::string &configId,const std::string &keyId,const std::string &values)
{
    pthread_mutex_lock(&configMutex);

	int ret=0;
	char * errMsg = NULL;
	std::string sql;
	if (keyId == "ALL")
	{
        sql=(char *)"INSERT OR REPLACE INTO "+configId+" VALUES ('"+values+"');";
    }
	else
	{
		sql=(char *)"INSERT OR REPLACE INTO "+configId+" ("+keyId+") VALUES ('"+values+"');";
	}
	ret = sqlite3_exec(sqliteDb, sql.c_str(), NULL, NULL, &errMsg);
	if( ret != SQLITE_OK ){
		DBGF_TRACE("SQL error: [%d][%s]", ret, errMsg);
		DBGF_TRACE("UpdateConfig:InsertIntoTable FAILS [%s]", sql.c_str());
		sqlite3_free(errMsg);
		pthread_mutex_unlock(&configMutex);
		return false;
	}

	pthread_mutex_unlock(&configMutex);
	return true;
}

bool ConfigManager::getConfigRecordData(std::string tableName, int recordNumber, std::vector<FieldDetails> & recordData)
{

    int recordsFound = 0;

    pthread_mutex_lock(&configMutex);

    if (!sqliteDb)
    {
        DBGF_TRACE("DB Connection is closed");
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    if (tableName.empty())
    {
        DBGF_TRACE("Table Name is Empty");
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    int recordCount=0;
    int numberofCol = 0;
    std::string tableNameValue;
    sqlite3_stmt * stmt = NULL;
    std::string sqlQuery;
    std::string recordIndex;

    // check if defination exits
    std::map<std::string, std::vector<FieldDetails> >::iterator it = tableDetails.find(tableName);
    if(it != tableDetails.end())
    {
        recordData = it->second;
        recordsFound = 1;
    }

    if (!getTableNameValue(tableName, tableNameValue))
    {
        DBGF_TRACE("table name value invalid");
        pthread_mutex_unlock(&configMutex);
        return false;
    }
    // get the number of records in the table
    recordCount = getRecordCount(sqliteDb, tableNameValue );
    if (recordCount < 0 || recordNumber > recordCount )
    {
        DBGF_TRACE("record number not found");
        pthread_mutex_unlock(&configMutex);
        return false;
    }
    DBGF_TRACE("record count is %ld",recordCount);

    // get the number of coloums in the each reord
    numberofCol = getRecordCount(sqliteDb, tableNameValue+"_DEFINITION");
    if (!numberofCol)
    {
        DBGF_TRACE("data defeination table in empty");
        pthread_mutex_unlock(&configMutex);
        return false;
    }
    DBGF_TRACE("record index is %ld",recordNumber);
    int value = 0, rc=0;
    std::string tempData, valueName;
    FieldDetails fieldDetailsData;
    std::string tableDeffName = tableNameValue + "_DEFINITION";
    std::string fieldName, promptName;
    int type, editOption, viewOption, title;

    // if definition does not exits read only definition from the table deff
    if(!recordsFound)
    {
        sqlQuery = "SELECT FIELD_NAME,PROMPT_NAME,TYPE,EDIT_OPTION,VIEW_OPTION,TITLE FROM " + tableDeffName + ";";
        DBGF_TRACE("sqlquery is %s",sqlQuery.c_str());

        if (sqlite3_prepare(sqliteDb, sqlQuery.c_str(), -1, &stmt, NULL) != SQLITE_OK)
        {
            DBGF_TRACE("sqlquery is %s",sqlQuery.c_str());
            DBGF_TRACE("sqlite3_prepare get record title: failed");
            pthread_mutex_unlock(&configMutex);
            return false;
        }

        while(sqlite3_step(stmt) == SQLITE_ROW)
        {
            fieldName = (const char *) sqlite3_column_text(stmt, 0);
            promptName = (const char *) sqlite3_column_text(stmt, 1);
            type = sqlite3_column_int64(stmt, 2);
            editOption = sqlite3_column_int64(stmt, 3);
            viewOption = sqlite3_column_int64(stmt, 4);
            title = sqlite3_column_int64(stmt, 5);

            fieldDetailsData.setFieldName(fieldName);
            fieldDetailsData.setPromptName(promptName);
            fieldDetailsData.setType((DataType)type);
            fieldDetailsData.setEditOption(editOption);
            fieldDetailsData.setViewOption(viewOption);
            fieldDetailsData.setTitle(title);
            recordData.push_back(fieldDetailsData);
        }
        sqlite3_finalize(stmt);
        stmt = NULL;
    }


  	// read the value 
    sqlQuery = "SELECT ";
    int separtorEnabled = 0;
    std::vector<FieldDetails>::iterator itDetails = recordData.begin();
    for(;itDetails != recordData.end(); itDetails ++)
    {
        if(separtorEnabled)
            sqlQuery += ",";
        fieldName = itDetails->getFieldName();
        sqlQuery += fieldName;
        separtorEnabled = 1;
    }

    sqlQuery += " FROM " + tableNameValue + " LIMIT 1";
    DBGF_TRACE("record index is %ld",recordNumber);
    if(recordNumber-1 == 0)
    {
        sqlQuery += ";";
    }
    else
    {
        std::stringstream ss;
        ss << (recordNumber-1) ;
        recordIndex = ss.str();
        sqlQuery += " OFFSET " + recordIndex + ";";
    }
    DBGF_TRACE("sqlquery is %s",sqlQuery.c_str());
    if (sqlite3_prepare(sqliteDb, sqlQuery.c_str(), -1, &stmt, NULL) != SQLITE_OK)
    {
        DBGF_TRACE("sqlquery is %s",sqlQuery.c_str());
        DBGF_TRACE("sqlite3_prepare get record title: failed");
        pthread_mutex_unlock(&configMutex);
        return false;
    }

    if(sqlite3_step(stmt) == SQLITE_ROW)
    {
        int count = 0;
        itDetails = recordData.begin();
        for(;itDetails != recordData.end(); itDetails ++)
        {
            tempData = (const char *) sqlite3_column_text(stmt, count);
            itDetails->setValue(tempData);
            count++;
        }
    }
    sqlite3_finalize(stmt);

    // update the record data
    if(!recordsFound)
        tableDetails[tableName] = recordData;

    pthread_mutex_unlock(&configMutex);
    return true;
}

bool ConfigManager::IsConfigManagerInitialized()
{
	return ConfigMgrInitialized;
}

bool ConfigManager::reset()
{
	return restore();
}

} /* namespace config */
