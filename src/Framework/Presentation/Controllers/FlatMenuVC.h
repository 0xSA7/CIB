/*
 * FlatMenuVC.h
 *
 *  Created on: Apr 14, 2014
 *      Author: Alex Paniutin
 */

#ifndef FLATMENUVC_H_
#define FLATMENUVC_H_

#include <string>

#include "BViewController.h"
#include "Framework\Core\Shared\Common.h"
#include "FilteredButtonsVC.h"

namespace flatMenuVCNS
{
    const int baseButtonRetCode = VC_EVT_RET_FLAT_MENU_BASE;
} // namespace

namespace generic
{

/**
 * The FlatMenu View Controller class provides user interface functionality for the App's flat menu screen
 * This class is derived from FilteredButtonsVC
 */
class FlatMenuVC : public generic::FilteredButtonsVC
{
public:
	/**
	 * class constructor
	 * Constructor calls the init()
	 */
    FlatMenuVC();
    /**
     * class destructor
     */
    virtual ~FlatMenuVC();

    /**
     *      Sets the default value for transaction type
     *      @param[in] TransactionType type defined in common.h
     */
    void setTransactionType(common::TransactionType type);

    /**
     *      Gets the selected transaction type.
     *      @param[out] TransactionType
     */
    common::TransactionType getTransactionType();

protected:

    /**
     * Function adds a flatmenu item
     * @param[in] Flatmenu name as string
     * @param[in] Flatmenu menu code as string
     * @param[in] Flatmenu menu type as TransactionType
     */
    void addFlatMenuItem(const std::string &name, const std::string &code, common::TransactionType type);

    /**
     * This function handles view events appropriately
     * @param[in]  return code
     * @param[out] return code
     * @return returns ContinueExecution in case of continuing execution
     * 		   returns TerminateExecution in case of terminating execution
     * 		   returns list of common return codes defined in Common4Views.h
     */
    virtual int handleUIEvent(int returnCode);

private:
    void init();
    int nextFreeRetCode;

    common::TransactionType type;
    std::map<int, common::TransactionType> mapButtons;
};

} // namespace generic
#endif /* TRANSTYPEVIEWCONTROLLER_H_ */
