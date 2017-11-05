/**
 * @file
 * @brief Declaration of class AsyncOp
 */

#ifndef ASYNC_H_
#define ASYNC_H_

#include "ui.h"

namespace ui
{

/**
 * @brief Interface for asynchronous UI operation implementation
 * @details
 * This interface must be implemented by any UI implementation in order to provide support for asynchronous operations.
 */
class AsyncOpBackend
{
protected:
    /// Destructor, empty
    virtual ~AsyncOpBackend()
    {
    }
public:
    /**
     * @brief Wait for modal UI operation to complete
     * @param[in] msec number of msecs to wait, -1 for infinity
     * @param[out] values reference to map that will accept values entered in the UI form
     * @param[out] rawResult result code returned by low-level UI function
     * @return one of Result codes, where ui::Pending means that the operation is still running (wait timeout)
     */
    virtual Result wait(int msec, FormValues& values, int& rawResult) = 0;

    /**
     * @brief Cancel ongoing asynchronous UI operation
     */
    virtual void cancel() = 0;

    /**
     * @brief Destroy the backend object
     */
    virtual void release() = 0;
};

/**
 * @brief Class for working with asynchronous UI operations
 * @details
 * This class tracks one asynchronous UI operation. It has methods for waiting for completion, cancellation, and result access.
 */
class AsyncOp
{
public:
    /// Constructor
    AsyncOp();

    /// Destructor
    ~AsyncOp();

    /**
     * @brief Retrieve most recent result obtained from backend
     * @return most recent result code or ui::Error
     */
    Result result() const
    {
        return m_result;
    }

    /**
     * @brief Retrieve map of values most recently obtained from backend
     * @return reference to internal map that might have been populated by most recent call to backend
     */
    FormValues& values()
    {
        return m_values;
    }

    /**
     * @brief Retrieve raw result code most recently obtained from backend
     * @return most recent raw result code or UI_ERR_FAIL
     */
    int rawResult() const
    {
        return m_rawResult;
    }

    /**
     * @brief Prepare this AsyncOp for a new asynchronous operation
     * @param[in] backend pointer to associated backend or @c NULL
     * @details
     * This method resets internal state of this asnyc operation tracker. If @a backend is @c NULL, then m_result will be set to ui::Error,
     * and m_rawResult to UI_ERR_FAIL. Otherwise m_result will be set to ui::Pending and m_rawResult tp UI_ERR_OK. Old backend, if any, will
     * be released.
     * @note This method is typically called by UI functions as part of internal logic only.
     */
    void reset(AsyncOpBackend* backend);

    /**
     * @brief Wait for asynchronous operation completion
     * @param msec length of timeout, in msecs. If -1, then means forever.
     * @return the result of the waiting. If timeout has elapsed with no completion, then this method will return ui::Pending. Otherwise it will
     * return whatever the underlying UI function has returned, translated to one of ui::Result codes.
     */
    Result wait(int msec);

    /**
     * @brief Cancel ongoing UI call
     */
    void cancel();

private:
    AsyncOpBackend* m_backend;    ///< Stored pointer to backend object
    int m_rawResult;    ///< Last raw result code
    Result m_result;    ///< Last translated result code
    FormValues m_values;    ///< Map of form values populated by backend

private:
    /// Copy ctor DISABLED
    AsyncOp(const AsyncOp&);
    /// Assignment DISABLED
    void operator=(const AsyncOp&);
};

}    // namespace ui

#endif /* ASYNC_H_ */
