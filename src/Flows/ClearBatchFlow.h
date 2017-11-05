

#ifndef CLEARBATCHFLOW_H
#define CLEARBATCHFLOW_H

#include "BaseFlow.h"

namespace RefPayApp {

/*
 *
 */
class ClearBatchFlow : public BaseFlow {
public:
	ClearBatchFlow();
    virtual ~ClearBatchFlow();

    virtual FlowReturn execute();

private:
	bool confirmTxn();
};

} /* namespace RefPayApp */
#endif /* CLEARBATCHFLOW_H */
