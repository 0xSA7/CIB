/**
 * @file
 * @brief Common logging interface
 */
#ifndef VRX_COMPAT_H_
#define VRX_COMPAT_H_

#if 0
#ifdef _VRXEVO

#include <eoslog.h>
#define LOGF_ERROR(format, ...) LOG_PRINTFF(1, format, ## __VA_ARGS__)
#define DBGF_WARN(format, ...)  LOG_PRINTFF(2, format, ## __VA_ARGS__)
#define DBGF_INFO(format, ...)  LOG_PRINTFF(3, format, ## __VA_ARGS__)
#define DBGF_TRACE(format, ...) LOG_PRINTFF(4, format, ## __VA_ARGS__)
#define LOGAPI_HEXDUMP_TRACE( Y, data, size ) dbdump(data, size)

#endif

#endif
#endif /* VRX_COMPAT_H_ */
