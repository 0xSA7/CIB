/*
 * TimerUtil.h
 *
 *  Created on: Apr 11, 2018
 *      Author: Administrator
 */

#ifndef SRC_FRAMEWORK_CORE_UTILITIES_TIMERUTIL_H_
#define SRC_FRAMEWORK_CORE_UTILITIES_TIMERUTIL_H_

#ifndef TIMERUTIL_H
#define TIMERUTIL_H
#include <stdlib.h>

typedef enum
{
TIMER_SINGLE_SHOT = 0, /*Periodic Timer*/
TIMER_PERIODIC         /*Single Shot Timer*/
} t_timer;

typedef void (*time_handler)(size_t timer_id, void * user_data);

int initialize();
size_t start_timer(unsigned int interval, time_handler handler, t_timer type, void * user_data);
void stop_timer(size_t timer_id);
void finalize();

#endif




#endif /* SRC_FRAMEWORK_CORE_UTILITIES_TIMERUTIL_H_ */
