/****************************************************************************
 * NAS client — list remote game candidates (SMB2)
 ***************************************************************************/
#ifndef _NAS_CLIENT_H_
#define _NAS_CLIENT_H_

#include <string>
#include <vector>
#include <gctypes.h>

struct NasRemoteEntry
{
	std::string name;
	std::string relativePath;
	bool isDirectory;
	u64 size;
};

enum
{
	NAS_LIST_OK = 0,
	NAS_LIST_DISABLED = -1,
	NAS_LIST_NO_HOST = -2,
	NAS_LIST_NO_SHARE = -3,
	NAS_LIST_NETWORK = -4,
	NAS_LIST_CONNECT = -5,
	NAS_LIST_SMB = -6,
	NAS_LIST_AUTH = -7,
	NAS_LIST_TREE = -8,
	NAS_LIST_DIR = -9,
	NAS_LIST_EMPTY = -10
};

//! List game-like files/folders under the configured NAS share + directory.
//! Returns NAS_LIST_* and fills outEntries with candidates (.wbfs/.iso/.ciso/.gcm and game-like dirs).
s32 NasListRemoteGames(std::vector<NasRemoteEntry> &outEntries, char *errorMsg, u32 errorMsgSize);

#endif
