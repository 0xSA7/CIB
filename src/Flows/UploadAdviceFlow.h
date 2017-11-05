

#ifndef UPLOADADVICEFLOW_H
#define UPLOADADVICEFLOW_H

#include "BaseFlow.h"

namespace RefPayApp {

/*
 *
 */
class UploadAdviceFlow : public BaseFlow {
public:
	UploadAdviceFlow();
    virtual ~UploadAdviceFlow();

    virtual FlowReturn execute();

private:

	bool ConfirmTxn(int nCount);

};

} /* namespace RefPayApp */
#endif /* UPLOADADVICEFLOW_H */
