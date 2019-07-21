/*
 * UX300IdleViewController.cpp
 *
 *  Created on: Apr 11, 2018
 *      Author: Eid
 */


#include "Framework\Presentation\Views\AlertMessageView.h"
#include "Framework\Presentation\Views\Common4Views.h"
#include "UX300IdleViewController.h"
#include "UX300-Sielaff.h"

using namespace generic;

namespace RefPayApp {


UX300IdleViewController::UX300IdleViewController():
		BViewController(view_controller::vcIDAlert)
{
  init();
}

UX300IdleViewController::~UX300IdleViewController()
{

}

void UX300IdleViewController::init()
{
	AlertMessageView *view =  view = new AlertMessageView();

	view->setTitle("Pharma Vending");
	view->setHeader("CIB");
	view->setMessage("Please select product from vending machine");

	addView("main", view);
	setActiveViewByName("main");

//	ProcessVendingMahchine();
}



}
