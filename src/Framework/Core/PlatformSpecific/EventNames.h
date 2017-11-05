/*
 * EventNames.h
 *
 * This file contains all the events for VerixOS only.
 * This should be the only place where you mention native VRX event names
 *
 *  Created on: Apr 24, 2014
 *      Author: Alex Paniutin
 */

#ifndef EVENTNAMES_H_
#define EVENTNAMES_H_


const int EVENT_KBD                 = (1L<<0 );                        /* keyboard input */
const int EVENT_CONSOLE             = (1L<<1 );                        /* display output complete */
const int EVENT_CLK                 = (1L<<2 );                        /* one second clock ticks */
const int EVENT_TIMER               = (1L<<3 );                        /* user-defined timer */
const int EVENT_PIPE                = (1L<<4 );                        /* pipe I/O */
const int EVENT_SOKT                = (1L<<5 );                        /* socket I/O */
const int EVENT_NETWORK             = (1L<<5 );                        /* compatibility */
const int EVENT_COM1                = (1L<<6 );                        /* com 1 I/O */
const int EVENT_COM2                = (1L<<7 );                        /* com 2 I/O */
const int EVENT_COM3                = (1L<<8 );                        /* com 3 I/O */
const int EVENT_COM4                = (1L<<9 );                        /* com 4 I/O */
const int EVENT_COM5                = (1L<<10);                        /* com 5 I/O */
const int EVENT_TMS               	= (1L<<11);                        /* TMS event */ // NOTE: Changed EVT_COM8 to EVT_TMS. Please talk to JohnG if any concerns
const int EVENT_CARD                 = (1L<<12);                        /* card event - MSR/CT/CTLS */
const int EVENT_ICC1_INS            = (1L<<13);                        /* customer smart card I/O */
const int EVENT_USB_CLIENT          = (1L<<15);                        /* USB-slave events */
const int EVENT_ACTIVATE            = (1L<<16);                        /* now can use console handle */
const int EVENT_DEACTIVATE          = (1L<<17);                        /* now cannot use console handle */
const int EVENT_BAR                 = (1L<<18);                        /* Barcode */
const int EVENT_ICC1_REM            = (1L<<19);                        /* customer smart card removed */
const int EVENT_REMOVED             = (1L<<20);                        /* UPT case removal event */
const int EVENT_CTLS                = (1L<<21);                        /* smart card response available */
const int EVENT_IFD_TIMEOUT         = (1L<<22);                        /* smart card response timed out */
const int EVENT_USB                 = (1L<<23);                        /* any (usually, "the") USB device */
const int EVENT_COM6                = (1L<<24);                        /* com 6 I/O */
const int EVENT_COM7                = (1L<<25);                        /* com 7 I/O */
const int EVENT_WLN                 = (1L<<26);                        /* Wireless LAN WiFi */
const int EVENT_SDIO                = (1L<<27);                        /* SD/SDIO device */
const int EVENT_BIO                 = (1L<<28);                        /* MSO300 biometric device */
const int EVENT_USER                = (1L<<29);                        /* post_user_event summary bit */
const int EVENT_SHUTDOWN            = (1L<<30);                        /* powering off soon: all awake! */
const int EVENT_SYSTEM              = ((long)(1UL<<31));               /* dock, unzip completion, ... */


#endif /* EVENTNAMES_H_ */
