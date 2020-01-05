/*
 * InstallmentPlanes.h
 *
 *  Created on: 21 Dec 2019
 *      Author: AELSHAL
 */

#ifndef SRC_PRESENTATION_CONTROLLERS_INSTALLMENTPLANES_H_
#define SRC_PRESENTATION_CONTROLLERS_INSTALLMENTPLANES_H_


#include "Framework/Presentation/Controllers/BViewController.h"
#include "Framework/Core/Shared/Common.h"
#include "Framework/Core/Shared/TransactionTags.h"
#include "Framework/Core/Shared/GenericDataContainer.h"
#include "Framework/Presentation/Views/ScrollListView.h"

struct InstallmentData{
	std::string name;
	std::string fees;
	std::string plan;
	std::string beneficiry;
};

class InstallmentPlanes : public BViewController
{
public:
	InstallmentPlanes();
	virtual ~InstallmentPlanes();
	virtual void init();
	int getSelectedPlan();
protected:
	virtual int handleUIEvent(int retcode);
private:

	const std::string InstallmentId;
	BaseView *m_InstallmentView;
	int mSeclectedPlan;
	std::vector<InstallmentData> insData;
};




#endif /* SRC_PRESENTATION_CONTROLLERS_INSTALLMENTPLANES_H_ */
