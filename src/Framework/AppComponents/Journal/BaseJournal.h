/*
 * BaseJournal.h
 *
 *  Created on: 09-May-2014
 *      Author: vinnoth_k1
 */

#ifndef BASEJOURNAL_H_
#define BASEJOURNAL_H_

#include <map>
#include <vector>
#include <sqlite/sqlite3.h>
#include "JournalError.h"
#include "Framework\AppComponents\Config\keys.h"
#include "Framework\AppComponents\Config\IConfigProvider.h"
#include "IJournal.h"
#include "Framework\Core\Shared\Amount.h"

namespace journal
{

// VOS needs to be checked. it supposed to behave like VOS2
#if _VOS2
    #define JOURNAL_DB_FILENAME "journal.db"
#elif _VOS
	#define JOURNAL_DB_FILENAME "journal.db" //--HSHM-- have to SAVE it in flash otherwise it is gone after poweroff
#else
    #define JOURNAL_DB_FILENAME "journal.db"
#endif
#define BASE_DIR "./flash/"
class BaseJournal : public IJournal
{
public:

    typedef enum
    {
        Default = 0,
        Bitwise
    }SearchMethod;

    typedef enum
    {
        Text = 1,
        Integer,
        Long,
        Character,
        Bool,
        Binary,
        DateAndTime,
        Amount
    }FieldType;

    typedef struct _JournalFields
    {
        std::string tag;
        FieldType dataType;
    }JournalFields;

    typedef struct _CountAndTotal
    {
        int count;
        common::Amount total;
    }CountAndTotal;

    typedef std::map<std::string, FieldType> FieldDefinition;
    typedef std::map<std::string, std::string> FieldValue;
    typedef std::map<std::string, std::string> JournalNames;

    BaseJournal(std::string aBaseDir="");

    ~BaseJournal();

protected:

    FieldDefinition journalFieldDef;
    FieldValue journalFieldData;
    std::string primaryKey;
    config::IConfigProvider *configProvider;

    int JournalExist(std::string journalName, bool &exist);

    int GetJournalNames(std::vector<std::string> &journalNames);

    int UpdateJournalEntry(JournalNames journalNames, unsigned short journalType = JOURNAL_ALL);

    int UpdateJournalEntryFields(std::string query);

    int ReadJournalEntry(std::string journalName, SearchMethod method, int &totalCount, Position pos, FieldValue searchContext = FieldValue());

    int ReadJournalEntry(std::string query);

    int GetJournalCountAndTotal(std::string query, int &count, common::Amount &total);

    int GetJournalCountAndTotal(std::string query, std::map<std::string, CountAndTotal> &countandTotal);

    int CountJournalEntries(std::string journalName, SearchMethod method, int &totalCount, FieldValue searchContext = FieldValue());

    int CountJournalEntries(std::string query, int &totalCount);

    int DeleteJournalEntry(std::string journalName, SearchMethod method, FieldValue searchContext = FieldValue());

    int DeleteJournalEntry(std::string sqlQuery);

    int DeleteJournalDB();

private:

    int Open();

    int Close();

    int Create(std::string journalName);

    int UpdateRecord(std::string journalName, FieldValue searchContext = FieldValue());

    int UpdateRecordFields(std::string query);

    int AppendRecord(std::string journalName);

    int ReadRecord(std::string journalName, SearchMethod method, FieldValue searchContext = FieldValue());

    int ReadRecord(std::string query);

    int GetCountAndTotal(std::string sqlQueryRead, int &count, common::Amount &total);

    int GetCountAndTotal(std::string sqlQueryRead, std::map<std::string, CountAndTotal> &countandTotal);

    int DeleteRecord(std::string journalName, SearchMethod method, FieldValue searchContext = FieldValue());

    int DeleteRecord(std::string sqlDeleteQuery);

    int DeleteJournal(std::string journalName);

    int GetRecordCount(std::string journalName, int &recordCount, SearchMethod method, FieldValue searchContext = FieldValue());

    int GetRecordCount(std::string query, int &totalRecordCount);

    short offset;
    sqlite3 *sqliteDb;
    std::string mBaseDir;
};

}/* namespace journal */

#endif /* BASEJOURNAL_H_ */
