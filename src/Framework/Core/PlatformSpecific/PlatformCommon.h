/**
 * @file
 * @brief Declaration of namespace platform::common
 */

#ifndef COMMON_H_
#define COMMON_H_


//#define TR_FAIL business_logic::Transaction::trFail

namespace platform
{
    /**
     * @namespace platform::common Everything common to clasess in #platform:: namespace
     */
    namespace common
    {
        
        /**
         * @brief Represents common
         * capabilities for both VOS and Verix platforms
         */
        enum Capabilities
        {
            TOUCH_SCREEN = 0x1, COLOR_SCREEN = 0x2, BARCODE_READER = 0x4, INTERNAL_PRINTER = 0x8, MAGSTRIPE_READER = 0x10, CTLS_SUPPORT = 0x20
        };

    } /*namespace common */
} /* namespace platform */

#endif /* COMMON_H_ */
