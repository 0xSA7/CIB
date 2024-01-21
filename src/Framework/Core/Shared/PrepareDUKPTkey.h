/*
 * PrepareDUKPTkey.h
 *
 *  Created on: Mar 13, 2022
 *      Author: Emad
 */

#ifndef SRC_FRAMEWORK_CORE_SHARED_PREPAREDUKPTKEY_H_
#define SRC_FRAMEWORK_CORE_SHARED_PREPAREDUKPTKEY_H_

#include <string>
#include <sstream>
#include <iostream>
using namespace std;
#include <algorithm>
#include <sstream>
#include <fcntl.h>
#include <fstream>
#include "Flows/BaseFlow.h"

class PrepareDUKPTkey {
	private:
	std::string XORsrings(std::string str1 , std::string str2);
    int hexCharToInt(char a);
    int keylen;
   public:
	PrepareDUKPTkey();
	PrepareDUKPTkey(int len);
	virtual ~PrepareDUKPTkey();
	int execute();
	static int execute_00();
	int CheckDUKPUTkeystatus();
};

#endif /* SRC_FRAMEWORK_CORE_SHARED_PREPAREDUKPTKEY_H_ */
