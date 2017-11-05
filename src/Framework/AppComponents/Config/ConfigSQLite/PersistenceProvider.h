/**
 * @file
 * @brief Declaration of class PersistenceProvider
 */

#ifndef PERSISTENCEPROVIDER_H_
#define PERSISTENCEPROVIDER_H_

#include "config.h"

namespace config {

/**
 * @brief Interface for configuration persistence providers
 */
class PersistenceProvider
{
public:

    /**
     * @brief Save configuration data to persistent storage
     * @param[in] data the configuration data to be saved
     * @throw std::exception or derived exception on error
     */
    virtual void save(const ConfigData* data) = 0;

    /**
     * @brief Load configuration data from the persistent storage
     * @param[in,out] data pointer to configuration object to be filled with loaded data
     * @throw std::exception or derived exception on error
     */
    virtual void load(ConfigData* data) = 0;

public:

    /// Destructor
    virtual ~PersistenceProvider()
    {
    }
};

} /* namespace config */
#endif /* PERSISTENCEPROVIDER_H_ */
