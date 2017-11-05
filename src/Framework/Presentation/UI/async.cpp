/**
 * @file
 * @brief Implementation of class AsyncOp
 */

#include "async.h"
#include <html/gui_error.h>

namespace ui
{

using namespace vfigui;

AsyncOp::AsyncOp() :
    m_backend(NULL), m_rawResult(UI_ERR_FAIL), m_result(Error)
{
}

AsyncOp::~AsyncOp()
{
    reset(NULL);
}

Result AsyncOp::wait(int msec)
{
    if ((m_result == Pending) && m_backend)
        m_result = m_backend->wait(msec, m_values, m_rawResult);

    return m_result;
}

void AsyncOp::cancel()
{
    if (m_backend && (m_result == Pending))
    {
        m_backend->cancel();
        m_result = Dismissed;
        m_rawResult = UI_ERR_CANCELLED;
    }
}

void AsyncOp::reset(AsyncOpBackend* backend)
{
    if (m_backend)
    {
        AsyncOpBackend* back = m_backend;
        m_backend = NULL;
        if (m_result == Pending)
            back->cancel();
        back->release();
    }
    m_backend = backend;
    m_result = (m_backend ? Pending : Error);
    m_rawResult = (m_backend ? UI_ERR_OK : UI_ERR_FAIL);
    m_values.clear();
}

}    // namespace ui
