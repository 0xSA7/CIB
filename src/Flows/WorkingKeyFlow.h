

#ifndef WORKINGKEYFLOW_H
#define WORKINGKEYFLOW_H

#include "BaseFlow.h"

namespace RefPayApp {

/*
 *
 */
class WorkingKeyFlow : public BaseFlow {
public:
	WorkingKeyFlow();
	WorkingKeyFlow(bool displayError);
    virtual ~WorkingKeyFlow();

    virtual FlowReturn execute();
private:
    bool display;
};

} /* namespace RefPayApp */
#endif /* WORKINGKEYFLOW_H */
