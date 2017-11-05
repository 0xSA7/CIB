/**
 * @file
 * @brief Implementation of namespace ui::direct
 */

#include "direct.h"

#include <assert.h>

#include <html/gui.h>
#include <log/liblog.h>

#include "UIDefines.h"
#include "Translation.h"
#include "async.h"
#include "Framework\Core\PlatformSpecific\PlatformDependencyOwner.h"

namespace ui
{

namespace direct
{

using namespace vfigui;

/**
 * @brief Asynchronous operation tracker for "direct" UI
 */
class AsyncOpDirect: public ui::AsyncOpBackend
{
public:

    /// What UI operation
    enum Op
    {
        opInvokeURL,    ///< uiInvokeURLAsync() has been used
        opMenu
    ///< uiMenuAsync() has been used
    };

    /**
     * @brief Constructor
     * @param op kind of UI operation that we track
     * @param buttons "buttons" code for return value translation
     * @param handle id of the asynchronous operation as returned by vfigui
     */
    AsyncOpDirect(Op op, Buttons buttons, int handle) :
        AsyncOpBackend(), m_op(op), m_buttons(buttons), m_handle(handle)
    {
    }

    /**
     * @brief Dispatch to the proper wait function
     * @param[in] msec timeout or -1
     * @param[out] values the map to receive form values, if any
     * @param[out] rawResult will receive raw result code from vfigui
     * @return result of the wait operation translated by translate_gui_result(), or ui:Error
     */
    virtual Result wait(int msec, FormValues& values, int &rawResult)
    {
        rawResult = 0;

        switch (m_op)
        {
            case opInvokeURL:
                rawResult = uiInvokeWait(m_handle, values, msec);
                break;
            case opMenu:
                rawResult = uiMenuWait(m_handle, msec);
                break;
            default:
                assert(!"invalid m_op");
                LOGF_ERROR("bad m_op (%d)", (int)m_op);
                rawResult = UI_ERR_FAIL;
                return Error;
        }

        return translate_gui_result(m_buttons, rawResult);
    }

    /// Cancellation is a no-op
    virtual void cancel()
    {
        // no special handling of cancellation for local GUI -- there is no way to cancel a dialog.
        m_handle = UI_ERR_FAIL;
    }

    /// "Delete this"
    virtual void release()
    {
        delete this;
    }

private:
    Op m_op;    ///< saved operation kind code
    Buttons m_buttons;    ///< saved buttons code
    int m_handle;    ///< saved operation handle (which may change in the course of waiting)
};

/// VFIGUI map to pass key-value pairs to and from HTML forms
typedef std::map<std::string, std::string> UIParams;

const char* DEFAULT_MESSAGE_FILENAME = "message_0btn.html";
const char* DEFAULT_MSGBOX_1BTN_FILENAME = "message_1btn.html";
const char* DEFAULT_MSGBOX_2BTN_FILENAME = "message_2btn.html";
const char* DEFAULT_SINGLE_SELECT_FILENAME = "single_select.html";
const char* DEFAULT_MULTI_SELECT_FILENAME = "multiselect.html";

/**
 * @internal
 * @brief UTF-8 symbol to be used for checked checkbox
 */
const char* CHECKBOX_CHECKED = "\xE2\x98\x92";

/**
 * @internal
 * @brief UTF-8 symbol to be used for unchecked checkbox
 */
const char* CHECKBOX_CLEARED = "\xE2\x98\x90";

/**
 * @internal
 * @brief UTF-8 symbol to be used for selected radio button
 */
const char* RADIO_SELECTED = "\xE2\x97\x89";

/**
 * @internal
 * @brief UTF-8 symbol to be used for cleared radio button
 */
const char* RADIO_CLEARED = "\xE2\x97\x8B";

/**
 * @internal
 * @brief Saved base dir for resources, i.e., not locale-specific
 */
static std::string s_res_base;

Result show_message(const char* fileName, const std::string& title, const std::string& text)
{
    UIParams values;
    values["title"] = title;
    values["text"] = text;
    if (!fileName || !*fileName)
        fileName = DEFAULT_MESSAGE_FILENAME;

    int res = uiInvokeURL(values, fileName);
    if (res == UI_ERR_OK)
        return Ok;
    else
        return Error;
}

bool replace_break_newline(std::string& toReplace)
{
    bool res = false;
    do
    {
        size_t index = toReplace.find("<br>");
        if (index != std::string::npos)
        {
            toReplace.replace(index, 4, "\n");
            res = true;
        }
        else
            break;
    } while (1);
    return res;
}

Result show_message_box(const char* fileName, Buttons buttons, int timeout, const std::string& title,
                        const std::string& text)
{
    AsyncOp aop;
    int prev_timeout;
    uiGetPropertyInt(UI_PROP_TIMEOUT, &prev_timeout);
    uiSetPropertyInt(UI_PROP_TIMEOUT, timeout);

    // call the async variant
    Result async_res = show_message_box(fileName, buttons, aop, title, text);


    if (async_res == Pending)
    {
        async_res = aop.wait(-1);    // wait until idle timeout kicks out
        if (async_res == Pending)
            async_res = TimedOut;
    }


    uiSetPropertyInt(UI_PROP_TIMEOUT, prev_timeout);
    return async_res;
}

Result show_message_box(const char* fileName, Buttons buttons, AsyncOp& aop, const std::string& title,
                        const std::string& text)
{
    aop.reset(NULL);

    UIParams values;
    values["title"] = title;
    values["text"] = text;

    replace_break_newline(values["text"]);

    switch (buttons)
    {
        case OkOnly:
            values["button0"] = UI_STR_BUTTON_OK;
            if (!fileName || !*fileName)
                fileName = DEFAULT_MSGBOX_1BTN_FILENAME;
            break;
        case CancelOnly:
            values["button0"] = UI_STR_BUTTON_CANCEL;
            if (!fileName || !*fileName)
                fileName = DEFAULT_MSGBOX_1BTN_FILENAME;
            break;
        case OkCancel:
            values["button0"] = UI_STR_BUTTON_OK;
            values["button1"] = UI_STR_BUTTON_CANCEL;
            if (!fileName || !*fileName)
                fileName = DEFAULT_MSGBOX_2BTN_FILENAME;
            break;
        case YesNo:
            values["button0"] = UI_STR_BUTTON_YES;
            values["button1"] = UI_STR_BUTTON_NO;
            if (!fileName || !*fileName)
                fileName = DEFAULT_MSGBOX_2BTN_FILENAME;
            break;
        default:
            assert(!"invalid buttons value!");
            LOGF_ERROR("invalid buttons value: %d", (int)buttons);
            return Error;
    }

    int r = uiInvokeURLAsync(values, fileName);

    DBGF_TRACE("uiInvokeURLAsync(%s) returned %d", fileName, r);

    if (r < 0)
        return Error;
    else
    {
        AsyncOpDirect* op_impl = new AsyncOpDirect(AsyncOpDirect::opInvokeURL, buttons, r);
        aop.reset(op_impl);
        return Pending;
    }
}

Result show_single_selection_dialog(const char* fileName, int timeout, const std::string& title,
                                    const SelectItemArray& elements, int& selected, FormValues* otherValues)
{
    AsyncOp aop;
    int prev_timeout;
    uiGetPropertyInt(UI_PROP_TIMEOUT, &prev_timeout);
    uiSetPropertyInt(UI_PROP_TIMEOUT, timeout);


    // call the async variant
    Result async_res = show_single_selection_dialog(fileName, aop, title, elements, selected, otherValues);

    if (async_res == Pending)
    {
        async_res = aop.wait(-1);    // wait until idle timeout kicks out
        if (async_res == Ok)
            selected = aop.rawResult();
        if (async_res == Pending)
            async_res = TimedOut;
    }

    uiSetPropertyInt(UI_PROP_TIMEOUT, prev_timeout);
    return async_res;
}

void fill_selection_values(FormValues& values, const SelectItemArray& items, const SelectStateArray* selections,
                                  const char* selectedChar, const char* unselectedChar, size_t highlighted)
{
    if (selections != NULL)
    {
        assert(selections->size() == items.size());
        if (selections->size() != items.size())
        {
            LOGF_ERROR("inconsistent sizes of input arrays");
            return;
        }
    }

    JSObject select_obj, hotkeys_obj;
    for (size_t i = 0; i < items.size(); i++)
    {
        JSObject item_obj;
        bool is_selected = (selections ? (*selections)[i] : (i == highlighted));

        item_obj("idx") = i;
        if(i < 9) // assign a numeric hot-key to 1st 9 items
            item_obj("num_key") = i + 1;
        item_obj("is_selected") = is_selected;
        item_obj("img_name") = items[i].m_image;
        item_obj("highlighted") = ((i == highlighted) ? "selected" : "");
        item_obj("text") = items[i].m_text;
        item_obj("key") = items[i].m_key;
        item_obj("retcode") = items[i].m_retcode;
        if (!items[i].m_isEnabled)
        {
            item_obj("disabled") = "disabled";
        }

        //DBGF_TRACE("item_obj [%d] = %s", i, item_obj.dump().c_str());
        select_obj[i] = item_obj;

        if(i<9)
        {
            // generate hot-key entries for 1st 9 items
            JSObject hotkey_obj;
            hotkey_obj("idx") = i;
            hotkey_obj("num_key") = i + 1;
            hotkeys_obj[i] = hotkey_obj;
        }
    }

    // serialize select_obj into JSON string
    values["select_items"] = select_obj.dump().c_str();

    // serialize hotkeys_obj into JSON string
    values["hotkeys"] = hotkeys_obj.dump();
}

Result show_single_selection_dialog(const char* fileName, AsyncOp& aop, const std::string& title,
                                    const SelectItemArray& elements, int selected, FormValues* otherValues)
{
    aop.reset(NULL);

    if (elements.empty())
        return Error;

    FormValues values_local;
    FormValues& values = (otherValues ? *otherValues : values_local);

    values["caption"] = title;

    fill_selection_values(values, elements, NULL, RADIO_SELECTED, RADIO_CLEARED, selected);

    if (!fileName || !*fileName)
        fileName = DEFAULT_SINGLE_SELECT_FILENAME;

    return show_dialog(fileName, aop, values);
}

Result show_multiple_selection_dialog(const char* fileName, int timeout, const std::string& title,
                                      const SelectItemArray& elements, SelectStateArray& selection,
                                      FormValues* otherValues)
{
    const size_t numItems = elements.size();
    if (numItems < 1)
        return Error;

    if (!fileName || !*fileName)
        fileName = DEFAULT_MULTI_SELECT_FILENAME;

    int selected = 0;    // to have 1st item highlighted by default
    Result res = Ok;

    FormValues values_local;
    FormValues& values = (otherValues ? *otherValues : values_local);

    values["caption"] = title;

    while (true)
    {
        // fill values
        fill_selection_values(values, elements, &selection, CHECKBOX_CHECKED, CHECKBOX_CLEARED, selected);

        int r = -1;
        // display simple menu
        res = show_dialog(fileName, timeout, values, r);

        if (res == Ok)
            selected = r;
        else
            return ((res == Pending) ? TimedOut : res);

        // if we're here, then an item has been selected.
        // invert its state and display menu again on the next iteration

        if (selected == ui::uiMultiSelectOK)
            break;

        assert((selected >= 0) && (selected < (int)numItems));
        if ((selected < 0) || (selected >= (int) numItems))
        {
            LOGF_ERROR("bad selected: %d", selected);
            return Error;
        }

        // Invert "selected" property of an item
        selection[selected] = !selection[selected];

    }    // while

    // all other outcomes should have returned earlier
    return Ok;
}

Result show_dialog(const char* fileName, int timeout, FormValues& values, int& dialogResult)
{
    AsyncOp aop;

    int prev_timeout;
    uiGetPropertyInt(UI_PROP_TIMEOUT, &prev_timeout);
    uiSetPropertyInt(UI_PROP_TIMEOUT, timeout);

    // call the async variant
    Result async_res = show_dialog(fileName, aop, values);

    if (async_res == Pending)
    {
        async_res = aop.wait(-1);    // wait until idle timeout kicks out
        values = aop.values();
        dialogResult = aop.rawResult();
        if (async_res == Pending)
            async_res = TimedOut;
    }

    uiSetPropertyInt(UI_PROP_TIMEOUT, prev_timeout);
    return async_res;
}

Result show_dialog(const char* fileName, AsyncOp& aop, const FormValues& values)
{
    aop.reset(NULL);

    assert(fileName && *fileName);
    if (!fileName || !*fileName)
    {
        return Error;
    }

    int r = uiInvokeURLAsync(values, fileName);

    if (r < 0)
        return Error;
    else
    {
        AsyncOpDirect* op_impl = new AsyncOpDirect(AsyncOpDirect::opInvokeURL, OkCancel, r);
        aop.reset(op_impl);
        //copy existing values to aop's values
        //because uiInvokeWait() does not preserve
        //values given in uiInvokeURLAsync
        aop.values() = values;
        return Pending;
    }
}

Result translate_gui_result(Buttons buttons, int r)
{
    switch (r)
    {
        case UI_ERR_OK:
            return Ok;
        case UI_ERR_ABORT:
            if (buttons != OkOnly)
                return Cancel;
            else
                return Ok;
        case UI_ERR_BACK:
            return Dismissed;
        case UI_ERR_TIMEOUT:
            return TimedOut;
        case UI_ERR_CANCELLED:
            return Dismissed;
        case UI_ERR_WAIT_TIMEOUT:
            return Pending;
        default:
            if (r > 0)
                return Ok;
            else
                return Error;
    }
}

const std::string& get_resource_base_dir()
{
    if (s_res_base.empty())
    {
        char res_path[512] = { 0 };
        uiGetPropertyString(UI_PROP_RESOURCE_PATH, res_path, sizeof(res_path));
        // base dir is actually stored, because it is called in Translation::setLocale() for the first time
        s_res_base = res_path;
    }

    return s_res_base;
}

std::string get_resource_dir()
{
    char res_path[512] = { 0 };
    uiGetPropertyString(UI_PROP_RESOURCE_PATH, res_path, sizeof(res_path));
    return std::string(res_path);
}

bool set_resource_dir(const std::string& path)
{
    int r = uiSetPropertyString(UI_PROP_RESOURCE_PATH, path.c_str());
    return (r == UI_ERR_OK);
}

bool set_res_catalog(const std::string& filename)
{
    int res = uiSetCatalog(filename);
    return (res == UI_ERR_OK);
}

const char* resolve_template_override(const char* overrideFile, const char* defaultFile)
{
    std::string fname = get_resource_base_dir() + "/" + overrideFile;
    if(platform::PlatformDependencyOwner::getStub().fileExists(fname.c_str()))
        return overrideFile;
    return defaultFile;
}

std::string resolve_file_name(const char* overrideFile, const char* defaultFile)
{
    std::string fileName = "";
    const char* fPtr = resolve_template_override(overrideFile, defaultFile);
    if (fPtr != NULL)
    {
        fileName = fPtr;
    }

    return fileName;
}

}    // namespace direct

}    // namespace ui