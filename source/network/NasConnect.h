/****************************************************************************
 * NAS connection helpers for USB Loader GX
 ***************************************************************************/
#ifndef _NAS_CONNECT_H_
#define _NAS_CONNECT_H_

#include <gctypes.h>

enum
{
	NAS_TEST_OK = 0,
	NAS_TEST_NO_HOST = -1,
	NAS_TEST_NO_NETWORK = -2,
	NAS_TEST_RESOLVE = -3,
	NAS_TEST_TIMEOUT = -4,
	NAS_TEST_CONNECT = -5
};

#ifdef __cplusplus
extern "C"
{
#endif

	//! Initialize network and attempt a TCP reachability check to the configured NAS host/port.
	//! Returns NAS_TEST_* codes.
	s32 NasTestConnection(void);

#ifdef __cplusplus
}
#endif

#endif
