/**
 * @file
 * @brief Declaration of interface UIProxy
 */

#ifndef UIPROXY_H_
#define UIPROXY_H_

#include "utility/string_utils.h"
#include "ui.h"
#include "async.h"

namespace ui
{

/**
 * @brief Abstract interface to User Interface for business logic
 *
 * This class defines interface that is used by business logic components
 * (namespace business_logic) in order to abstract the interactions with the user
 * in various setups (main "driver" being the VPI). The default implementation of
 * this interface is the UIProxyDirect class which implements the UIProxy methods
 * using the "direct" GUI library. Other possible implementation is the one that
 * will support the VPI interface (TBD).
 */
class UIProxy
{
protected:

    /// Destructor, callable by subclasses only
    virtual ~UIProxy()
    {
    }

public:

    /// Container type for passing arguments to formatter
    typedef utility::FormatArgs FormatArgs;

    /**
     * @brief Display non-modal screen, i.e., one that does not expect user input
     * @param[in] intent            associated intent tag
     * @param[in] args              list of positional arguments to substitute into message text (if
     *                              message text contains placeholders)
     * @return one of Result values
     */
    virtual Result showMessage(Intent intent, const FormatArgs& args = FormatArgs()) = 0;

    /**
     * @brief Display modal message box.
     * @param[in] intent            associated intent tag
     * @param[in] buttons           indication which buttons to display
     * @param[in] timeout           form timeout in milliseconds
     * @param[in] args              list of positional arguments to substitute into message text (if
     *                              message text contains placeholders)
     * @return one of Result values, ui::TimedOut if @a timeout elapsed
     */
    virtual Result showMessageBox(Intent intent, Buttons buttons, int timeout, const FormatArgs& args =
                                      FormatArgs()) = 0;

    /**
     * @brief Display modal message box asynchronously.
     * @param[in] intent            associated intent tag
     * @param[in] buttons           indication which buttons to display
     * @param[in] aop               asynchronous operation tracker
     * @param[in] args              list of positional arguments to substitute into message text (if
     *                              message text contains placeholders)
     * @return ui::Error on error, or ui::Pending if operation has been initiated successfully.
     * @details
     * Use @a aop to wait for the completion of the UI operation and to retrieve its results.
     */
    virtual Result showMessageBox(Intent intent, Buttons buttons, AsyncOp& aop, const FormatArgs& args =
                                      FormatArgs()) = 0;

    /**
     * @brief Display modal selection dialog.
     * @param[in] intent            associated intent tag
     * @param[in] timeout           form timeout in milliseconds
     * @param[in] elements          list of strings to be shown as selectable items
     * @param[in,out] selected      index of the item to be selected on entry, or index of selected item on exit (if returned result is OK)
     * @return one of Result values, ui::TimedOut if @a timeout elapsed
     */
    virtual Result showSelectionDialog(Intent intent, int timeout, const SelectItemArray& elements, int& selected) = 0;

    /**
     * @brief Display modal selection dialog asynchronously.
     * @param[in] intent            associated intent tag
     * @param[in] aop               asynchronous operation tracker
     * @param[in] elements          list of strings to be shown as selectable items
     * @param[in] selected          index of the item to be selected on entry
     * @return ui::Error on error, or ui::Pending if operation has been initiated successfully.
     * @details
     * Use @a aop to wait for the completion of the UI operation and to retrieve its results.
     */
    virtual Result showSelectionDialog(Intent intent, AsyncOp& aop, const SelectItemArray& elements, int selected) = 0;

    /**
     * @brief Display modal form
     * @param[in] intent            associated intent tag
     * @param[in] timeout           form timeout in milliseconds
     * @param[in,out] values        form values, modified on return
     * @param[out] dialogResult     if form returns successfully, then this arg will contain numeric return code. On error, it will not be updated (errors are returned via return value)
     * @return one of Result values, ui::TimedOut if @a timeout elapsed
     */
    virtual Result showDialog(Intent intent, int timeout, FormValues& values, int& dialogResult) = 0;

    /**
     * @brief Display modal form asynchronously
     * @param[in] intent            associated intent tag
     * @param[in] aop               asynchronous operation tracker
     * @param[in] values            initial form values
     * @return ui::Error on error, or ui::Pending if operation has been initiated successfully.
     * @details
     * Use @a aop to wait for the completion of the UI operation and to retrieve its results.
     */
    virtual Result showDialog(Intent intent, AsyncOp& aop, const FormValues& values) = 0;
};

}    // namespace

#endif /* UIPRPOXY_H_ */
