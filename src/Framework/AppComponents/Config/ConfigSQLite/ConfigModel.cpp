/*
 * ConfigModel.cpp
 *
 *  Created on: Apr 24, 2014
 *      Author: kasin1
 */

#include <iostream>
#include <cstdlib>
#include <map>
#include <string>
#include <sqlite/sqlite3.h>
#include <log/liblog.h>
#include "ConfigModel.h"

namespace config
{
    ConfigTable::ConfigTable()
    {
       stmt = NULL;
       columnList = std::map<std::string, int>();
       rowId = -1;
       lockedByChange = false;
       DBGF_TRACE("ConfigTable Constructor is called");
    }

    ConfigTable::~ConfigTable()
    {
       DBGF_TRACE("ConfigTable Destructor is called");
       if(stmt)
       {
           sqlite3_finalize(stmt);
       }
    }

    sqlite3_stmt* ConfigTable::getSqlStatement()
    {
        return stmt;
    }

    void ConfigTable::setSqlStatement(sqlite3_stmt *statement)
    {
        stmt = statement;
    }

    std::map<std::string, int> ConfigTable::getColumnList()
    {
        return columnList;
    }

    void ConfigTable::setColumnList(std::map<std::string, int> columnList)
    {
        this->columnList.clear();
        this->columnList.insert(columnList.begin(), columnList.end());
    }

    void ConfigTable::updateColumnListByStatement()
    {
        this->columnList.clear();
        int colCnt = sqlite3_column_count(stmt);
        for(int i = 0; i < colCnt; i++)
        {
            columnList[sqlite3_column_name(stmt, i)] = i;
        }
    }

    bool ConfigTable::isLockedByChange() const
    {
        return lockedByChange;
    }

    void ConfigTable::setLockedByChange(bool lockedByChange)
    {
        this->lockedByChange = lockedByChange;
    }

    sqlite3_int64 ConfigTable::getRowId() const
    {
        return rowId;
    }

    void ConfigTable::setRowId(sqlite3_int64 rowId)
    {
        this->rowId = rowId;
    }
}



