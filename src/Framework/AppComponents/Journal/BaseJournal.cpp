/*
 * BaseJournal.cpp
 *
 *  Created on: 09-May-2014
 *      Author: vinnoth_k1
 */

#include <log/liblog.h>

#include "BaseJournal.h"
#include "Framework\Core\Shared\AppException.h"
#include "Framework\Core\Utilities\string_utils.h"
#include "Framework\Core\Utilities\util.h"
#include "Framework\AppComponents\AppComponents.h"

using namespace journal;

#define SQLITE_BUSY_TIMEOUT_IN_MS 1000

BaseJournal::BaseJournal(std::string aBaseDir)
{
	mBaseDir=BASE_DIR;
	if(!aBaseDir.empty())
	{
		mBaseDir+=aBaseDir;
	}

    sqliteDb = NULL;
    journalFieldDef = FieldDefinition();
    journalFieldData = FieldValue();
    primaryKey = "";
    offset = 0;

    configProvider = AppComponents::getInstance()->getConfig();
    if(!configProvider)
    {
        DBGF_TRACE("Instance of configManager is not available");
    }
}

BaseJournal::~BaseJournal()
{
    Close();
}

int BaseJournal::UpdateJournalEntry(JournalNames journalNames, unsigned short journalType)
{
    int result = -1;
    JournalNames::const_iterator JournalNameit;

    if(journalFieldDef.empty())
        ERROR_RETURN(JOURNAL_FIELD_DEFINITION_EMPTY);

    if(journalFieldData.empty())
        ERROR_RETURN(JOURNAL_FIELD_DATA_EMPTY);

    if((journalType & JOURNAL_ALL) || (journalType & JOURNAL_PFR))
    {
        JournalNameit = journalNames.find(PFR_TXN_JOURNAL_NAME);

        if(JournalNameit == journalNames.end())
            ERROR_RETURN(JOURNAL_NAME_EMPTY);

        if((result = Create(JournalNameit->second)) != SUCCESS)
            ERROR_RETURN(result);

        if((result = UpdateRecord(JournalNameit->second)) != SUCCESS)
        {
            if(result != JOURNAL_NO_MATCHING_RECORD_FOUND)
                ERROR_RETURN(result);

            if((result = AppendRecord(JournalNameit->second)) != SUCCESS)
                ERROR_RETURN(result);
        }
    }

    if((journalType & JOURNAL_ALL) || (journalType & JOURNAL_DEFAULT))
    {
        JournalNameit = journalNames.find(DEFAULT_JOURNAL_NAME);

        if(JournalNameit == journalNames.end())
            ERROR_RETURN(JOURNAL_NAME_EMPTY);

        if((result = Create(JournalNameit->second)) != SUCCESS)
            ERROR_RETURN(result);

        FieldValue searchContext;
        searchContext = FieldValue();
        FieldValue::iterator primaryKeyIt = journalFieldData.find(primaryKey);
        if(primaryKeyIt == journalFieldData.end())
            ERROR_RETURN(JOURNAL_PRIMARY_KEY_VALUE_UNKNOWN);

        searchContext[primaryKey] = primaryKeyIt->second;
        if((result = UpdateRecord(JournalNameit->second, searchContext)) != SUCCESS)
        {
            if(result != JOURNAL_NO_MATCHING_RECORD_FOUND)
                ERROR_RETURN(result);

            if((result = AppendRecord(JournalNameit->second)) != SUCCESS)
                ERROR_RETURN(result);
        }
    }

    if((journalType & JOURNAL_ALL) || (journalType & JOURNAL_LAST))
    {
        JournalNameit = journalNames.find(LAST_TXN_JOURNAL_NAME);

        if(JournalNameit == journalNames.end())
            ERROR_RETURN(JOURNAL_NAME_EMPTY);

        if((result = Create(JournalNameit->second)) != SUCCESS)
            ERROR_RETURN(result);

        if((result = UpdateRecord(JournalNameit->second)) != SUCCESS)
        {
            if(result != JOURNAL_NO_MATCHING_RECORD_FOUND)
                ERROR_RETURN(result);

            if((result = AppendRecord(JournalNameit->second)) != SUCCESS)
                ERROR_RETURN(result);
        }
    }

    return SUCCESS;
}

int BaseJournal::UpdateJournalEntryFields(std::string query)
{
    int result = -1;

    if((result = UpdateRecordFields(query)) != SUCCESS)
        ERROR_RETURN(result);

    return SUCCESS;
}

int BaseJournal::ReadJournalEntry(std::string journalName, SearchMethod method, int &totalCount, Position pos, FieldValue searchContext)
{
    int result = -1;

    if((result = GetRecordCount(journalName, totalCount, method, searchContext)) != SUCCESS)
        ERROR_RETURN(result);

    if(totalCount <= 0)
        ERROR_RETURN(JOURNAL_INTERNAL_ERROR);

    switch(pos)
    {
        case First_Record:
            offset = 0;
            break;

        case Next_Record:
            if(offset + 1 >= totalCount)
                ERROR_RETURN(JOURNAL_INTERNAL_ERROR);

            ++offset;
            break;

        case Previous_Record:
            if(offset - 1 < 0)
                ERROR_RETURN(JOURNAL_INTERNAL_ERROR);

            --offset;
            break;

        case Last_Record:
            offset = totalCount - 1;
            break;

        default:
            ERROR_RETURN(JOURNAL_INTERNAL_ERROR);
    }

    if((result = ReadRecord(journalName, method, searchContext)) != SUCCESS)
        ERROR_RETURN(result);

    return SUCCESS;
}

int BaseJournal::ReadJournalEntry(std::string query)
{
    int result = -1;

    if((result = ReadRecord(query)) != SUCCESS)
        ERROR_RETURN(result);

    return SUCCESS;
}

int BaseJournal::GetJournalCountAndTotal(std::string query, int &count, common::Amount &totalAmt)
{
    int result = -1;

    if((result = GetCountAndTotal(query, count, totalAmt)) != SUCCESS)
        ERROR_RETURN(result);

    return SUCCESS;
}

int BaseJournal::GetJournalCountAndTotal(std::string query, std::map<std::string, CountAndTotal> &countandTotal)
{
    int result = -1;

    if((result = GetCountAndTotal(query, countandTotal)) != SUCCESS)
        ERROR_RETURN(result);

    return SUCCESS;
}

int BaseJournal::CountJournalEntries(std::string journalName, SearchMethod method, int &totalCount, FieldValue searchContext)
{
    int result = -1;

    if((result = GetRecordCount(journalName, totalCount, method, searchContext)) != SUCCESS)
        ERROR_RETURN(result);

    return SUCCESS;
}

int BaseJournal::CountJournalEntries(std::string query, int &totalCount)
{
    int result = -1;

    if((result = GetRecordCount(query, totalCount)) != SUCCESS)
        ERROR_RETURN(result);

    return SUCCESS;
}

int BaseJournal::DeleteJournalEntry(std::string journalName, SearchMethod method, FieldValue searchContext)
{
    int result = -1;

    if(searchContext.empty())
    {
        if((result = DeleteJournal(journalName)) != SUCCESS)
            ERROR_RETURN(result);

        return SUCCESS;
    }

    if((result = DeleteRecord(journalName, method, searchContext)) != SUCCESS)
        ERROR_RETURN(result);

    return SUCCESS;
}

int BaseJournal::DeleteJournalEntry(std::string sqlQuery)
{
	int result = -1;

    if((result = DeleteRecord(sqlQuery)) != SUCCESS)
        ERROR_RETURN(result);

    return SUCCESS;
}

int BaseJournal::Open()
{
	std::string DB_file(mBaseDir+JOURNAL_DB_FILENAME);
    DBGF_TRACE("open %s", DB_file.c_str());
    if (sqliteDb)
    {
        DBGF_TRACE("DB is already initialised");
        return SUCCESS;
    }

    if (sqlite3_open(DB_file.c_str(), &sqliteDb) != SQLITE_OK)
    {
        DBGF_TRACE( "Can't open database: %s\n", sqlite3_errmsg(sqliteDb));
        ERROR_RETURN(JOURNAL_DB_OPEN_ERROR);
    }

    if(sqlite3_busy_timeout(sqliteDb, SQLITE_BUSY_TIMEOUT_IN_MS) != SQLITE_OK)
    {
        DBGF_TRACE( "Can't set timeout for database: %s\n", sqlite3_errmsg(sqliteDb));
        ERROR_RETURN(JOURNAL_INTERNAL_ERROR);
    }

    DBGF_TRACE( "database is opened successfully");
    return SUCCESS;
}

int BaseJournal::Close()
{
    if (!sqliteDb)
    {
        DBGF_TRACE( "database is not initialised");
        return SUCCESS;
    }

    if (sqlite3_close(sqliteDb) != SQLITE_OK)
    {
        DBGF_TRACE("Can't Close database: %s", sqlite3_errmsg(sqliteDb));
        ERROR_RETURN(JOURNAL_DB_CLOSE_ERROR);
    }

    DBGF_TRACE( "database is closed successfully");
    sqliteDb = NULL;
    return SUCCESS;
}

int BaseJournal::Create(std::string journalName)
{
    int result = -1;
    bool exists = false;
    char *errMsg = NULL;
    std::string sqlCreateQuery = "create TABLE ";

    if((result = JournalExist(journalName, exists)) != SUCCESS)
        ERROR_RETURN(result);

    // return success, if table already exists
    if(exists)
        return SUCCESS;

    if((result = Open()) != SUCCESS)
        ERROR_RETURN(result);

    // Start the table
    sqlCreateQuery += journalName + '(';

    // Iterate to create the table
    for (FieldDefinition::iterator it = journalFieldDef.begin(); it != journalFieldDef.end();)
    {
        sqlCreateQuery += "\'" + it->first + "\'" + ' ';

        switch(it->second)
        {
            case Integer:
            case Long:
            case Bool:
            case Character:
                sqlCreateQuery += "INTEGER";
                break;

            case Binary:
                sqlCreateQuery += "BLOB";
                break;

            case Text:
            case DateAndTime:
            case Amount:
                sqlCreateQuery += "TEXT";
                break;
        }

        it++;
        if (it != journalFieldDef.end())
            sqlCreateQuery += ',';
    }

    // End the table
    sqlCreateQuery += ");";

    DBGF_TRACE("sqlCreateQuery: %s", sqlCreateQuery.c_str());
    if (sqlite3_exec(sqliteDb, sqlCreateQuery.c_str(), NULL, NULL, &errMsg) != SQLITE_OK)
    {
        DBGF_TRACE("SQL Create table error: [%s]", errMsg);
        sqlite3_free(errMsg);
        ERROR_RETURN(JOURNAL_TABLE_CREATION_ERROR);
    }

    if((result = Close()) != SUCCESS)
        ERROR_RETURN(result);

    return SUCCESS;
}

int BaseJournal::JournalExist(std::string journalName, bool & exist)
{
    int result = -1;
    std::string sqlQuery = "SELECT tbl_name FROM sqlite_master WHERE type='table' AND tbl_name='" + journalName + "';";
    sqlite3_stmt *statementChk = NULL;

    if((result = Open()) != SUCCESS)
        ERROR_RETURN(result);

    DBGF_TRACE("SQL Query statement: %s", sqlQuery.c_str());

    if (sqlite3_prepare_v2(sqliteDb, sqlQuery.c_str(), -1, &statementChk, NULL) != SQLITE_OK)
    {
        LOGF_ERROR("sqlite3_prepare failed");
        Close();
        ERROR_RETURN(JOURNAL_INTERNAL_ERROR);
    }

    if (sqlite3_step(statementChk) == SQLITE_ROW)
        exist = true;
    else
        exist = false;

    sqlite3_finalize(statementChk);
    DBGF_TRACE("Table %s exists: %d", journalName.c_str(), exist);
    Close();

    return SUCCESS;
}

int BaseJournal::UpdateRecord(std::string journalName, FieldValue searchContext)
{
    char *errMsg = NULL;
    int ret = 0;
    sqlite3_stmt *stmt = NULL;
    std::string sqlQueryUpdate = "UPDATE " + journalName + " SET ";

    if((ret = Open()) != SUCCESS)
        ERROR_RETURN(ret);

    //Order of value should be compliance with the order of field definition used during table creation.
    FieldDefinition::iterator it;
    FieldValue::iterator it1;
    for (it = journalFieldDef.begin(); it != journalFieldDef.end();)
    {
        it1 = journalFieldData.find(it->first);

        // value present for particular field
        if (it1 != journalFieldData.end())
        {
            if(it->second == Binary)
                sqlQueryUpdate += "\'" + it->first + "\'" + " = " + "?";
            else
                sqlQueryUpdate += "\'" + it->first + "\'" + " = " + "\'" + it1->second + "\'";
        }

        it++;
        if (it != journalFieldDef.end())
            sqlQueryUpdate += ", ";
    }

    if(!searchContext.empty())
    {
        bool moreThanOneCondition = false;
        sqlQueryUpdate += " WHERE ";

        for (it1 = searchContext.begin(); it1 != searchContext.end(); it1++)
        {
            if(moreThanOneCondition)
                sqlQueryUpdate += " AND ";

            sqlQueryUpdate += "\"" + it1->first + "\"" + " = " + "\'" + it1->second + "\'";
            moreThanOneCondition = true;
        }
    }

    // End the table
    sqlQueryUpdate += ";";

    DBGF_TRACE("SQL Query statement: %s", sqlQueryUpdate.c_str());
    if((ret = sqlite3_prepare_v2(sqliteDb, sqlQueryUpdate.c_str(), -1, &stmt, NULL)) != SQLITE_OK)
    {
        DBGF_TRACE("Update: Prepare failed %d [%s]", ret, sqlite3_errmsg(sqliteDb));
        Close();
        ERROR_RETURN(JOURNAL_UPDATE_RECORD_FAILED);
    }

    int count = 0;
    for(it = journalFieldDef.begin(); it != journalFieldDef.end(); it++)
    {
        if(it->second != Binary)
            continue;

        count++;

        it1 = journalFieldData.find(it->first);
        if (it1 == journalFieldData.end())
            continue;

        if((ret = sqlite3_bind_blob(stmt, count, it1->second.c_str(), it1->second.length(), SQLITE_TRANSIENT)) != SQLITE_OK)
        {
            DBGF_TRACE("sqlite3_bind_blob: %d, count %d tag [%s]", ret, count, it->first.c_str());
            sqlite3_finalize(stmt);
            Close();
            ERROR_RETURN(JOURNAL_UPDATE_RECORD_FAILED);
        }
    }

    if((ret = sqlite3_step(stmt)) != SQLITE_DONE)
    {
        sqlite3_finalize(stmt);
        Close();
        ERROR_RETURN(JOURNAL_UPDATE_RECORD_FAILED);
    }

    if((ret = sqlite3_finalize(stmt)) != SQLITE_OK)
    {
        Close();
        ERROR_RETURN(JOURNAL_UPDATE_RECORD_FAILED);
    }

    if((ret = sqlite3_changes(sqliteDb)) <= 0)
    {
        DBGF_TRACE("Changes affected: %d", ret);
        Close();
        return JOURNAL_NO_MATCHING_RECORD_FOUND;
    }

    Close();

    return SUCCESS;
}

int BaseJournal::UpdateRecordFields(std::string query)
{
    int result = -1;
    sqlite3_stmt *stmt = NULL;

    if((result = Open()) != SUCCESS)
        ERROR_RETURN(result);

    if(query.empty())
    {
        Close();
        ERROR_RETURN(JOURNAL_QUERY_EMPTY);
    }

    DBGF_TRACE("SQL Query: %s", query.c_str());
    if(sqlite3_prepare_v2(sqliteDb, query.c_str(), -1, &stmt, NULL) != SQLITE_OK)
    {
        Close();
        ERROR_RETURN(JOURNAL_UPDATE_RECORD_FAILED);
    }

    if(sqlite3_step(stmt) != SQLITE_DONE)
    {
        sqlite3_finalize(stmt);
        Close();
        ERROR_RETURN(JOURNAL_UPDATE_RECORD_FAILED);
    }

    if(sqlite3_finalize(stmt) != SQLITE_OK)
    {
        Close();
        ERROR_RETURN(JOURNAL_UPDATE_RECORD_FAILED);
    }

    Close();
    DBGF_TRACE("UpdateRecord successful...!!!");
    return SUCCESS;
}

int BaseJournal::AppendRecord(std::string journalName)
{
    int ret = -1;
    char *errMsg = NULL;
    sqlite3_stmt *stmt = NULL;
    std::string sqlQueryInsert = "INSERT INTO " + journalName + " VALUES";

    if((ret = Open()) != SUCCESS)
        ERROR_RETURN(ret);

    // Start the table
    sqlQueryInsert += "(";

    //Order of value should be compliance with the order of field definition used during table creation.
    FieldDefinition::iterator it;
    FieldValue::iterator it1;
    for (it = journalFieldDef.begin(); it != journalFieldDef.end();)
    {
        it1 = journalFieldData.find(it->first);

        // value present for particular field
        if (it1 != journalFieldData.end())
        {
            if(it->second == Binary)
                sqlQueryInsert +=  "?";
            else
                sqlQueryInsert += "\'" + it1->second + "\'";
        }

        it++;
        if (it != journalFieldDef.end())
            sqlQueryInsert += ',';
    }

    // End the table
    sqlQueryInsert += ");";

    DBGF_TRACE("SQL Query statement: %s", sqlQueryInsert.c_str());
    if(sqlite3_prepare_v2(sqliteDb, sqlQueryInsert.c_str(), -1, &stmt, NULL) != SQLITE_OK)
    {
        Close();
        ERROR_RETURN(JOURNAL_APPEND_RECORD_FAILED);
    }

    int count = 0;
    for(it = journalFieldDef.begin(); it != journalFieldDef.end(); it++)
    {
        if(it->second != Binary)
            continue;

        it1 = journalFieldData.find(it->first);
        if (it1 == journalFieldData.end())
            continue;

        count++;

        if((ret = sqlite3_bind_blob(stmt, count, it1->second.c_str(), it1->second.length(), SQLITE_TRANSIENT)) != SQLITE_OK)
        {
            DBGF_TRACE("sqlite3_bind_blob: %d, count %d tag [%s]", ret, count, it->first.c_str());
            sqlite3_finalize(stmt);
            Close();
            ERROR_RETURN(JOURNAL_APPEND_RECORD_FAILED);
        }
    }

    if(sqlite3_step(stmt) != SQLITE_DONE)
    {
        sqlite3_finalize(stmt);
        Close();
        ERROR_RETURN(JOURNAL_APPEND_RECORD_FAILED);
    }

    if(sqlite3_finalize(stmt) != SQLITE_OK)
    {
        Close();
        ERROR_RETURN(JOURNAL_APPEND_RECORD_FAILED);
    }

    Close();
    return SUCCESS;
}

int BaseJournal::ReadRecord(std::string journalName, SearchMethod method, FieldValue searchContext)
{
    int result = -1;
    char *errMsg = NULL;
    int ret = 0;
    sqlite3_stmt *stmt;
    std::string sqlQueryRead = "SELECT * FROM " + journalName;

    if((result = Open()) != SUCCESS)
        ERROR_RETURN(result);

    if(!searchContext.empty())
    {
        bool moreThanOneCondition = false;
        sqlQueryRead += " WHERE ";

        for (FieldValue::iterator it = searchContext.begin(); it != searchContext.end(); it++)
        {
            if(moreThanOneCondition)
                sqlQueryRead += " AND ";

            if(method == Bitwise)
                sqlQueryRead += "(\"" + it->first + "\"" + " & " + it->second + ")" + " >  0";
            else
                sqlQueryRead += "\"" + it->first + "\"" + " = \'" + it->second + "\'";

            moreThanOneCondition = true;
        }
    }

    DBGF_TRACE("Offset is %d", offset);
    if(offset >= 0)
        sqlQueryRead += " LIMIT 1 OFFSET " + utility::inttostr(offset);

    sqlQueryRead += ";";

    DBGF_TRACE("SQL Query: %s", sqlQueryRead.c_str());
    if(sqlite3_prepare_v2(sqliteDb, sqlQueryRead.c_str(), -1, &stmt, NULL) != SQLITE_OK)
    {
        Close();
        ERROR_RETURN(JOURNAL_READ_RECORD_FAILED);
    }

    if(sqlite3_step(stmt) != SQLITE_ROW)
    {
        sqlite3_finalize(stmt);
        Close();
        ERROR_RETURN(JOURNAL_NO_MATCHING_RECORD_FOUND);
    }

    journalFieldData = FieldValue();
    // FieldDefinition::iterator it = journalFieldDef.begin();
    std::string data = "";

    int coloumnCount = sqlite3_column_count(stmt);
    int column = 0;

    DBGF_TRACE("coloumnCount: %d", coloumnCount);
    while(column < coloumnCount)
    {
    	const char* colName = sqlite3_column_name(stmt, column);

    	    	// Check if this column exists in field definition
    	    	FieldDefinition::iterator it = journalFieldDef.find(colName);
    	    	if (it == journalFieldDef.end())
    	    		continue;   // column not required

        ret = sqlite3_column_type(stmt, column);
        switch(ret)
        {
            case SQLITE_NULL:
                break;

            case SQLITE_BLOB:
                data = "";
                data.append((const char*)sqlite3_column_blob(stmt, column), sqlite3_column_bytes(stmt, column));
                journalFieldData[it->first] = data;
                break;

            default:
                journalFieldData[it->first] = (const char*)sqlite3_column_text(stmt, column);
                break;
        }

        column++;
        it++;
    }

    sqlite3_finalize(stmt);
    Close();
    DBGF_TRACE("ReadRecord successful...!!!");
    return SUCCESS;
}

int BaseJournal::ReadRecord(std::string query)
{
    int result = -1;
    char *errMsg = NULL;
    int ret = 0;
    sqlite3_stmt *stmt;

    if((result = Open()) != SUCCESS)
        ERROR_RETURN(result);

    if(query.empty())
    {
        Close();
        ERROR_RETURN(JOURNAL_QUERY_EMPTY);
    }

    DBGF_TRACE("SQL Query: %s", query.c_str());
    if(sqlite3_prepare_v2(sqliteDb, query.c_str(), -1, &stmt, NULL) != SQLITE_OK)
    {
        Close();
        ERROR_RETURN(JOURNAL_READ_RECORD_FAILED);
    }

    if(sqlite3_step(stmt) != SQLITE_ROW)
    {
        sqlite3_finalize(stmt);
        Close();
        ERROR_RETURN(JOURNAL_NO_MATCHING_RECORD_FOUND);
    }

    journalFieldData = FieldValue();
//    FieldDefinition::iterator it = journalFieldDef.begin();
    std::string data = "";

    int coloumnCount = sqlite3_column_count(stmt);
    int column = 0;

    DBGF_TRACE("coloumnCount: %d", coloumnCount);
    DBGF_TRACE(" --------------------ReadRecord Start--------------------");
    while(column < coloumnCount)
    {
    	ret = sqlite3_column_type(stmt, column);
    	const char* colName = sqlite3_column_name(stmt, column);
    	// Check if this column exists in field definition
    	FieldDefinition::iterator it = journalFieldDef.find(colName);
    	if (it == journalFieldDef.end())
    		continue;   // column not required

    	switch(ret)
        {
            case SQLITE_NULL:
                break;

            case SQLITE_BLOB:
                data = "";
                data.append((const char*)sqlite3_column_blob(stmt, column), sqlite3_column_bytes(stmt, column));
                break;

            default:
            	const unsigned char* txt = sqlite3_column_text(stmt, column);
            	if (txt)
            	    data.assign((const char*)(txt));
            	else
            	    data.clear();
//            	 data = "";
//            	 data.append((const char*)sqlite3_column_text(stmt, column));
                break;
        }
        journalFieldData[it->first] = data;

        DBGF_TRACE(" [%s] : [%s]",it->first.c_str(), (ret == SQLITE_BLOB ? "<BLOB>" : data.c_str()));

        column++;

    }
    DBGF_TRACE(" --------------------ReadRecord End--------------------");
    sqlite3_finalize(stmt);
    Close();
    DBGF_TRACE("ReadRecord successful...!!!");
    return SUCCESS;
}

int BaseJournal::GetCountAndTotal(std::string sqlQueryRead, int &count, common::Amount &totalAmt)
{
    int result = -1;
    sqlite3_stmt *stmt;

    if ((result = Open()) != SUCCESS)
        ERROR_RETURN(result);

    if(sqlQueryRead.empty())
    {
        Close();
        ERROR_RETURN(JOURNAL_QUERY_EMPTY);
    }

    DBGF_TRACE("SQL Query: %s", sqlQueryRead.c_str());
    if(sqlite3_prepare_v2(sqliteDb, sqlQueryRead.c_str(), -1, &stmt, NULL) != SQLITE_OK)
    {
        Close();
        ERROR_RETURN(JOURNAL_READ_RECORD_FAILED);
    }

    if(sqlite3_step(stmt) != SQLITE_ROW)
    {
        sqlite3_finalize(stmt);
        Close();
        ERROR_RETURN(JOURNAL_NO_MATCHING_RECORD_FOUND);
    }

    // Get the count
    count = sqlite3_column_int(stmt, 0);

    // Get the totals
    long long total = sqlite3_column_int64(stmt, 1);

    totalAmt = common::Amount(total);
    sqlite3_finalize(stmt);
    Close();
    //DBGF_TRACE("Count: %d, Total: %d [%s]", count, total, totalAmt.GetValue().c_str());
    DBGF_TRACE("Count: %d, Total: %s", count, totalAmt.GetValue().c_str());
    return SUCCESS;
}

int BaseJournal::GetCountAndTotal(std::string sqlQueryRead, std::map<std::string, CountAndTotal> &countandTotal)
{
    int result = -1;
    sqlite3_stmt *stmt;

    if ((result = Open()) != SUCCESS)
        ERROR_RETURN(result);

    DBGF_TRACE("SQL Query: %s", sqlQueryRead.c_str());
    if(sqlite3_prepare_v2(sqliteDb, sqlQueryRead.c_str(), -1, &stmt, NULL) != SQLITE_OK)
    {
        Close();
        ERROR_RETURN(JOURNAL_READ_RECORD_FAILED);
    }

    CountAndTotal totals;
    std::string data;

    countandTotal = std::map<std::string, CountAndTotal> ();

    while(sqlite3_step(stmt) == SQLITE_ROW)
    {
        totals.count  = sqlite3_column_int(stmt, 0);

        data = "";
        data.append((const char*)sqlite3_column_blob(stmt, 1), sqlite3_column_bytes(stmt, 1));

        totals.total = common::Amount((long long)sqlite3_column_int64(stmt, 2));

        countandTotal[data] = totals;

        DBGF_TRACE("Field: %s, Count: %d, Total: %s", data.c_str(), totals.count, totals.total.GetValue().c_str());
    }

    sqlite3_finalize(stmt);
    Close();
    return SUCCESS;
}

int BaseJournal::DeleteJournal(std::string journalName)
{
    int result = -1;
    int ret = 0;
    char *errMsg = NULL;
    std::string sqlDropQuery = "DROP TABLE " + journalName + ";";

    if((result = Open()) != SUCCESS)
        ERROR_RETURN(result);

    DBGF_TRACE("SQL Query: %s", sqlDropQuery.c_str());
    ret = sqlite3_exec(sqliteDb, sqlDropQuery.c_str(), NULL, NULL, &errMsg);
    if (ret != SQLITE_OK)
    {
        DBGF_TRACE("SQL error: [%d][%s]", ret, errMsg);
        sqlite3_free(errMsg);
        Close();
        ERROR_RETURN(JOURNAL_DELETE_FAILED);
    }

    Close();
    return SUCCESS;
}

int BaseJournal::DeleteRecord(std::string journalName, SearchMethod method, FieldValue searchContext)
{
    int result = -1;
    int ret = 0;
    char *errMsg = NULL;
    std::string sqlDeleteQuery = "DELETE FROM " + journalName;

    if((result = Open()) != SUCCESS)
        ERROR_RETURN(result);

    if(!searchContext.empty())
    {
        bool moreThanOneCondition = false;
        sqlDeleteQuery += " WHERE ";

        for (FieldValue::iterator it = searchContext.begin(); it != searchContext.end(); it++)
        {
            if(moreThanOneCondition)
                sqlDeleteQuery += " AND ";

            if(method == Bitwise)
                sqlDeleteQuery += "(\"" + it->first + "\"" + " & " + it->second + ") " + " > 0";
            else
                sqlDeleteQuery += "\"" + it->first + "\"" + " = \'" + it->second + "\'";

            moreThanOneCondition = true;
        }
    }

    sqlDeleteQuery += ";";

    DBGF_TRACE("SQL Query: %s", sqlDeleteQuery.c_str());
    ret = sqlite3_exec(sqliteDb, sqlDeleteQuery.c_str(), NULL, NULL, &errMsg);
    if (ret != SQLITE_OK)
    {
        DBGF_TRACE("SQL error: [%d][%s]", ret, errMsg);
        sqlite3_free(errMsg);
        Close();
        ERROR_RETURN(JOURNAL_DELETE_FAILED);
    }

    Close();
    return SUCCESS;
}

int BaseJournal::DeleteRecord(std::string sqlDeleteQuery)
{
    int result = -1;
    char *errMsg = NULL;

    if((result = Open()) != SUCCESS)
        ERROR_RETURN(result);

    if(sqlDeleteQuery.empty())
    {
        Close();
        ERROR_RETURN(JOURNAL_QUERY_EMPTY);
    }

    DBGF_TRACE("SQL Query: %s", sqlDeleteQuery.c_str());
    result = sqlite3_exec(sqliteDb, sqlDeleteQuery.c_str(), NULL, NULL, &errMsg);
    if (result != SQLITE_OK)
    {
        DBGF_TRACE("SQL error: [%d][%s]", result, errMsg);
        sqlite3_free(errMsg);
        Close();
        ERROR_RETURN(JOURNAL_DELETE_FAILED);
    }

    Close();
    return SUCCESS;
}

int BaseJournal::GetRecordCount(std::string journalName, int &totalRecordCount, SearchMethod method, FieldValue searchContext)
{
    int result = -1;
    char *errMsg = NULL;
    int ret = 0;
    sqlite3_stmt *stmt;
    std::string sqlQueryCount = "SELECT COUNT(*) FROM " + journalName;

    if((result = Open()) != SUCCESS)
         ERROR_RETURN(result);

     if(!searchContext.empty())
     {
         bool moreThanOneCondition = false;
         sqlQueryCount += " WHERE ";

         for (FieldValue::iterator it = searchContext.begin(); it != searchContext.end(); it++)
         {
             if(moreThanOneCondition)
                 sqlQueryCount += " AND ";

             if(method == Bitwise)
                 sqlQueryCount += "(\"" + it->first + "\"" + " & " + it->second + ")" + " > 0";
             else
                 sqlQueryCount += "\"" + it->first + "\"" + " = \'" + it->second + "\'";

             moreThanOneCondition = true;
         }
     }

     sqlQueryCount += ";";

     // To Count no of transaction with matching criteria
     DBGF_TRACE("SQL Query: %s", sqlQueryCount.c_str());
     if(sqlite3_prepare_v2(sqliteDb, sqlQueryCount.c_str(), -1, &stmt, NULL) != SQLITE_OK)
     {
         Close();
         ERROR_RETURN(JOURNAL_READ_RECORD_FAILED);
     }

     if(sqlite3_step(stmt) != SQLITE_ROW)
     {
         sqlite3_finalize(stmt);
         Close();
         ERROR_RETURN(JOURNAL_NO_MATCHING_RECORD_FOUND);
     }

     totalRecordCount = sqlite3_column_int64(stmt, 0);
     DBGF_TRACE("Total Record Count: %d", totalRecordCount);
     sqlite3_finalize(stmt);
     Close();
     return SUCCESS;
}

int BaseJournal::GetRecordCount(std::string query, int &totalRecordCount)
{
    int result = -1;
    char *errMsg = NULL;
    int ret = 0;
    sqlite3_stmt *stmt;

    if((result = Open()) != SUCCESS)
         ERROR_RETURN(result);

    if(query.empty())
    {
        Close();
        ERROR_RETURN(JOURNAL_QUERY_EMPTY);
    }

     // To Count no of transaction with matching criteria
     DBGF_TRACE("SQL Query: %s", query.c_str());
     if(sqlite3_prepare_v2(sqliteDb, query.c_str(), -1, &stmt, NULL) != SQLITE_OK)
     {
         Close();
         ERROR_RETURN(JOURNAL_READ_RECORD_FAILED);
     }

     if(sqlite3_step(stmt) != SQLITE_ROW)
     {
         sqlite3_finalize(stmt);
         Close();
         ERROR_RETURN(JOURNAL_NO_MATCHING_RECORD_FOUND);
     }

     totalRecordCount = sqlite3_column_int64(stmt, 0);
     DBGF_TRACE("Total Record Count: %d", totalRecordCount);
     sqlite3_finalize(stmt);
     Close();
    return SUCCESS;
}

int BaseJournal::GetJournalNames(std::vector<std::string> &journalNames)
{
    int ret = 0;
    sqlite3_stmt * stmt = NULL;
    std::string sqlJournalNameQuery = "SELECT distinct tbl_name FROM sqlite_master WHERE type='table';";

    if((ret = Open()) != SUCCESS)
         ERROR_RETURN(ret);

    if (sqlite3_prepare(sqliteDb, sqlJournalNameQuery.c_str(), -1, &stmt, NULL) != SQLITE_OK)
    {
        Close();
        ERROR_RETURN(JOURNAL_NAME_RETRIEVE_FAILED);
    }

    while (sqlite3_step(stmt) == SQLITE_ROW)
    {
        std::string journalName = (const char *) sqlite3_column_text(stmt, 0);
        DBGF_TRACE("GetJournalName : %s", journalName.c_str());
        journalNames.push_back(journalName);
    }

    sqlite3_finalize(stmt);
    if (journalNames.empty())
    {
        Close();
        ERROR_RETURN(JOURNAL_NAME_EMPTY);
    }

    Close();
    return SUCCESS;
}


int BaseJournal::DeleteJournalDB(){
	std::string path(mBaseDir+JOURNAL_DB_FILENAME);

	DBGF_TRACE("DeleteJournalDB : %s", path.c_str());
	remove(path.c_str());
	return SUCCESS;
}
