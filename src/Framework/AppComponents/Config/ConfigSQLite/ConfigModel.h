/*
 * ConfigModel.h
 *
 *  Created on: Apr 24, 2014
 *      Author: kasin1
 */

#ifndef CONFIGMODEL_H_
#define CONFIGMODEL_H_
#include <string>
#include <map>
#include <sqlite/sqlite3.h>


namespace config
{
    class ConfigTable
    {
        sqlite3_stmt *stmt;
        std::map<std::string, int> columnList;
        sqlite3_int64 rowId;
        bool lockedByChange;
    public:
        ConfigTable();
        ~ConfigTable();
        sqlite3_stmt* getSqlStatement();
        void setSqlStatement(sqlite3_stmt *statement);
        std::map<std::string, int> getColumnList();
        void setColumnList(std::map<std::string, int> columnList);
        void updateColumnListByStatement();

        bool isLockedByChange() const;
        void setLockedByChange(bool lockedByChange);
        sqlite3_int64 getRowId() const;
        void setRowId(sqlite3_int64 rowId);
};


}



#endif /* CONFIGMODEL_H_ */
