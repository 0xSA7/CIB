/**
 * @file
 * @brief Declarations of ui::direct namespace
 */

#ifndef DIRECT_H_
#define DIRECT_H_

#include "ui.h"
#include "async.h"

// forward declaration
namespace app_controller
{
class ApplicationContext;
}

namespace ui
{

/**
 * @brief Wrappers for GUI library
 */
namespace direct
{

/// Default file name for modeless message
extern const char* DEFAULT_MESSAGE_FILENAME;

/// Default file name for message box with 1 button
extern const char* DEFAULT_MSGBOX_1BTN_FILENAME;

/// Default file name for message box with 1 button
extern const char* DEFAULT_MSGBOX_2BTN_FILENAME;

/// Default file name for single selection list
extern const char* DEFAULT_SINGLE_SELECT_FILENAME;

/// Default file name for multiple selection list
extern const char* DEFAULT_MULTI_SELECT_FILENAME;

/**
 * @brief Show simple modeless message form
 * @param[in] fileName name of HTML resource file to use. If @c NULL or empty string, #DEFAULT_MESSAGE_FILENAME will be used
 * @param[in] title text to be used as "title" parameter to the HTML form
 * @param[in] text text to be used as "text" parameter to the HTML form
 * @return ui::Ok on success, or ui::Error otherwise
 *
 * This function uses vfigui::uiInvokeURL() to show simple form with two arguments -- @a title and @a text. Although its name implies
 * that the form is modeless (i.e., does not expect user input and does not wait for that), nothing prevents this function from displaying
 * modal forms too. The only difference in that case is that it has very limited input parameter set, and the output values are lost.
 */
Result show_message(const char* fileName, const std::string& title = "", const std::string& text = "");

/**
 * @brief Show modal message box
 * @param[in] fileName name of HTML resource file to use. If @c NULL or empty string, default file name will be used depending on the
 *                      number of buttons requested (#DEFAULT_MSGBOX_1BTN_FILENAME or #DEFAULT_MSGBOX_2BTN_FILENAME)
 * @param[in] buttons value that indicates the type of the dialog to show, i.e., which buttons it will display and, as a result,
 *                      which return codes it may produce
 * @param[in] timeout dialog timeout in milliseconds, or negative value to wait forever. If timeout elapses before the user responds
 *                      to the dialog, this function returns ui::TimedOut.
 * @param[in] title text to be used as "title" parameter to the HTML form
 * @param[in] text text to be used as "text" parameter to the HTML form
 * @return result of the GUI call as translated by translate_gui_result() function. Also, will return ui::Error if @a buttons parameter
 *                      has invalid value.
 */
Result show_message_box(const char* fileName, Buttons buttons, int timeout, const std::string& title = "",
                        const std::string& text = "");

/**
 * @brief Show modal message box asynchronously
 * @param[in] fileName name of HTML resource file to use. If @c NULL or empty string, default file name will be used depending on the
 *                      number of buttons requested (#DEFAULT_MSGBOX_1BTN_FILENAME or #DEFAULT_MSGBOX_2BTN_FILENAME)
 * @param[in] buttons value that indicates the type of the dialog to show, i.e., which buttons it will display and, as a result,
 *                      which return codes it may produce
 * @param[in,out] aop asynchronous operation tracker that will be set by this method
 * @param[in] title text to be used as "title" parameter to the HTML form
 * @param[in] text text to be used as "text" parameter to the HTML form
 * @return ui::Error if call failed, or ui::Pending if asynchronous operation has been initiated successfully.
 * @details
 * If this method succeeds, use @a aop object to wait for the completion of the UI operation and to retrieve its results.
 */
Result show_message_box(const char* fileName, Buttons buttons, AsyncOp& aop, const std::string& title = "",
                        const std::string& text = "");

/**
 * @brief Show styled single selection list
 * @param[in] fileName name of HTML resource file to use. If @c NULL or empty string, #DEFAULT_SINGLE_SELECT_FILENAME will be used
 * @param[in] timeout dialog timeout in milliseconds, or negative value to wait forever. If timeout elapses before the user responds
 *                      to the dialog, this function returns ui::TimedOut.
 * @param[in] title text to be used as "title" parameter to the HTML form
 * @param[in] elements the list of strings to be shown as select list items
 * @param[in,out] selected on entry, the 0-based index of element to be pre-selected. On @b successful exit, the index of element that has
 *                      been selected by the user (if this function returns any other code than ui::Ok, the value of @a selected is not changed).
 * @param[in,out] otherValues if not @c NULL, then points to vector of UI values that should be passes to the form along with the list of items.
 *                      On exit, the vector pointed to by @a otherValues will be updated with actual values from the form.
 * @return result of the GUI call as translated by translate_gui_result() function.
 */
Result show_single_selection_dialog(const char* fileName, int timeout, const std::string& title,
                                    const SelectItemArray& elements, int& selected, FormValues* otherValues = NULL);

/**
 * @brief Show styled single selection list asynchronously
 * @param[in] fileName name of HTML resource file to use. If @c NULL or empty string, #DEFAULT_SINGLE_SELECT_FILENAME will be used
 * @param[in,out] aop asynchronous operation tracker that will be set by this method
 * @param[in] title text to be used as "title" parameter to the HTML form
 * @param[in] elements the list of strings to be shown as select list items
 * @param[in] selected the 0-based index of element to be pre-selected
 * @param[in,out] otherValues if not @c NULL, then points to vector of UI values that should be passes to the form along with the list of items.
 *                      On exit, the vector pointed to by @a otherValues will be updated with actual values from the form.
 * @return ui::Error if call failed, or ui::Pending if asynchronous operation has been initiated successfully.
 * @details
 * If this method succeeds, use @a aop object to wait for the completion of the UI operation and to retrieve its results.
 */
Result show_single_selection_dialog(const char* fileName, AsyncOp& aop, const std::string& title,
                                    const SelectItemArray& elements, int selected, FormValues* otherValues = NULL);

/**
 * @brief Show multiple selection list
 * @param[in] fileName name of HTML resource file to use. If @c NULL or empty string, #DEFAULT_MULTI_SELECT_FILENAME will be used
 * @param[in] timeout dialog timeout in milliseconds, or negative value to wait forever. If timeout elapses before the user responds
 *                      to the dialog, this function returns ui::TimedOut.
 * @param[in] title text to be used as "title" parameter to the HTML form
 * @param[in] elements array of select list items. For each item, its initial selection state is specified in @a selection at the same
 *                      index.
 * @param[in,out] selection array of bool values each corresponding to the state of @a elements item at the same index. On entry,
 *                      this array specifies the initial states of the items. On exit, the array is updated to reflect which items
 *                      have been selected. The order of elements is preserved. Note that this array is updated even if the function
 *                      returns any other code than ui::Ok.
 * @param[in,out] otherValues if not @c NULL, then points to vector of UI values that should be passes to the form along with the list of items.
 *                      On exit, the vector pointed to by @a otherValues will be updated with actual values from the form.
 * @return result of the GUI call as translated by translate_gui_result() function.
 * @note Only synchronous variant of this function is implemented.
 */
Result show_multiple_selection_dialog(const char* fileName, int timeout, const std::string& title,
                                      const SelectItemArray& elements, SelectStateArray& selection,
                                      FormValues* otherValues = NULL);

/**
 * @brief Show arbitrary dialog form
 * @param[in] fileName name of HTML resource file to use. Note that there is no default file name for this function.
 * @param[in] timeout dialog timeout in milliseconds, or negative value to wait forever. If timeout elapses before the user responds
 *                      to the dialog, this function returns ui::TimedOut.
 * @param[in,out] values map of key-value pairs (string, string) that carry values for HTML form parameters on entry, and return the
 *                      entered/changed values on exit.
 * @param[out] dialogResult the original result code returned by the HTML form, for example, as a result of @c action="return 1"
 * @return result of the GUI call as translated by translate_gui_result() function.
 */
Result show_dialog(const char* fileName, int timeout, FormValues& values, int& dialogResult);

/**
 * @brief Show arbitrary dialog form asynchronously
 * @param[in] fileName name of HTML resource file to use. Note that there is no default file name for this function.
 * @param[in,out] aop asynchronous operation tracker that will be set by this method.
 * @param[in] values map of key-value pairs (string, string) that carry values for HTML form parameters.
 * @return ui::Error if call failed, or ui::Pending if asynchronous operation has been initiated successfully.
 * @details
 * If this method succeeds, use @a aop object to wait for the completion of the UI operation and to retrieve its results.
 */
Result show_dialog(const char* fileName, AsyncOp& aop, const FormValues& values);

/**
 * @brief Helper to translate VFIGUI return code depending on the context
 * @param[in] buttons the combination of buttons that could be used by the user to close the dialog
 * @param[in] r the VFIGUI return code
 * @return one of ui::Result values, as determined by @a r and @a buttons
 *
 * This function narrows the range of return codes by applying some context to the GUI call. For example,
 * if there was only an OK button on a form and that form returned 123 as a result of @c action="return 123",
 * then this function will return ui::Ok (because the outcome of the form was a success). Also, it performs
 * mapping of return codes to ui::Yes and ui::No.
 */
Result translate_gui_result(Buttons buttons, int r);

/**
 * @brief Display and run the configuration menu
 * @param context the current application context
 */
void show_config_menu(app_controller::ApplicationContext* context);

/**
 * @brief Return the original, not locale-specific resource directory
 */
const std::string& get_resource_base_dir();

/**
 * @brief Return current, probably locale-specific, resource directory
 */
std::string get_resource_dir();

/**
 * @brief Set the current resource directory
 * @param[in] path the full path of the new resource dir
 * @return whether operation succeeded or not
 */
bool set_resource_dir(const std::string& path);

/**
 * @brief Set the catalog for string resources
 * @param[in] filename a name of the catalog
 * @return outcome
 */
bool set_res_catalog(const std::string& filename);

/**
 * @brief Plumbing function for conversions <br> -> \n.
 * In future it will be disposed, if GUI supports HTML parsing inside <?var ?>
 * @param[in] toReplace reference to string with "<br>"
 * @return boolean showing if there was at least one substitution
 */
bool replace_break_newline(std::string& toReplace);

/**
 * @brief Check override resource file or default file and return the one that is available
 * @param[in] overrideFile name of optional file
 * @param[in] defaultFile name of default file
 * @return @a optionalFile if exists, or @a defaultFile otherwise
 */
const char* resolve_template_override(const char* overrideFile, const char* defaultFile);

std::string resolve_file_name(const char* overrideFile, const char* defaultFile);

void fill_selection_values(FormValues& values, const SelectItemArray& items, const SelectStateArray* selections,
                                  const char* selectedChar, const char* unselectedChar, size_t highlighted);
}    // namespace direct

}    // namespace ui

#endif /* DIRECT_H_ */
