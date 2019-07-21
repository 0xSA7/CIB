	/*
 * StartIdleViewController.h
 *
 */

#ifndef UX300IdleViewController_H_
#define UX300IdleViewController_H_


#include "Framework\Presentation\Controllers\BViewController.h"


namespace RefPayApp
{
class UX300IdleViewController : public BViewController {

public:
	/**
	 * Class Constructor
	 */
	UX300IdleViewController();

	/**
	 * Class Destructor
	 */
    virtual ~UX300IdleViewController();

    /**
     *	Create / initialize components here
     *  Create View object, and add the view to the ViewController
     */
    virtual void init();


};


} //namespace RefPayApp

#endif /* UX300IdleViewController_H_ */
