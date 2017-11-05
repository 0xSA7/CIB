/**
 * @file
 * @brief Declarations for namespace ui
 */

#ifndef UI_H_
#define UI_H_

#include <string>
#include <vector>
#include <map>
#include <html/types.h>

/**
 * @brief UI-related functionality
 */
namespace ui
{

/**
 * @brief Result codes for UI operations
 */
enum Result
{
    Ok,    ///< Success, or user selected OK button/key
    Yes = Ok,    ///< For Yes/No dialogs, user selected Yes
    Cancel,    ///< User selected Cancel button/key
    No = Cancel,    ///< For Yes/No and Ok/Cancel dialogs, user selected negative answer button
    Dismissed,    ///< The dialog has been closed without returning clear answer
    TimedOut,    ///< The dialog has timed out
    Error,    ///< Error occured
    Pending
///< Asynchronous operation is in progress
};

/**
 * @brief Flags for buttons combination to show in a dialog
 */
enum Buttons
{
    OkOnly,    ///< OK only
    CancelOnly,    ///< Cancel only
    OkCancel,    ///< OK and Cancel
    YesNo,    ///< Yes and No
    __Buttons_Count
};

struct SelectItem
{
    SelectItem(const std::string& text, const std::string& key = "", const int retcode = 0, bool isEnabled = true) :
        m_text(text), m_key(key), m_retcode(retcode), m_isEnabled(isEnabled)
    {
    }
    std::string m_text;
    std::string m_key;
    std::string m_image;
    int m_retcode;
    bool m_isEnabled;
};

/// Container for selection dialog items
typedef std::vector<SelectItem> SelectItemArray;

/// Container for item states (for multiselect)
typedef std::vector<bool> SelectStateArray;

/// Container for in/out values in forms
//typedef std::map<std::string, std::string> FormValues;
typedef vfihtml::stringmap FormValues;

/// Type for tags to associate UI calls to business functions
typedef unsigned long Intent;

/**
 * @brief Various integer constants
 */
enum
{
    uiMultiSelectOK = 777
///< code returned by multiselection dialog form when OK key pressed
};

}    // namespace ui

#endif /* UI_H_ */
