/****************************************************************************
 * Minimal crypto helpers for NTLM (MD4 / MD5 / HMAC-MD5)
 ***************************************************************************/
#ifndef _NAS_CRYPTO_H_
#define _NAS_CRYPTO_H_

#include <gctypes.h>

#ifdef __cplusplus
extern "C"
{
#endif

	void NasMD4(const u8 *data, u32 len, u8 out[16]);
	void NasMD5(const u8 *data, u32 len, u8 out[16]);
	void NasHmacMD5(const u8 *key, u32 keyLen, const u8 *data, u32 dataLen, u8 out[16]);

#ifdef __cplusplus
}
#endif

#endif
