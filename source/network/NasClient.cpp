/****************************************************************************
 * Minimal SMB2 client for directory listing
 ***************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>
#include <network.h>
#include <ogc/lwp_watchdog.h>
#include <algorithm>

#include "NasClient.h"
#include "NasConnect.h"
#include "NasCrypto.h"
#include "networkops.h"
#include "dns.h"
#include "settings/CSettings.h"
#include "gecko.h"

#define NAS_IO_TIMEOUT_MS 15000
#define SMB2_MAGIC 0x424D53FE /* little-endian "\xfeSMB" */
#define STATUS_SUCCESS 0x00000000
#define STATUS_MORE_PROCESSING_REQUIRED 0xC0000016
#define STATUS_NO_MORE_FILES 0x80000006
#define FILE_DIRECTORY_INFORMATION 0x01
#define FILE_ATTRIBUTE_DIRECTORY 0x00000010

#pragma pack(push, 1)
struct NbssHeader
{
	u8 type;
	u8 flags;
	u16 length; // big-endian
};

struct Smb2Header
{
	u32 ProtocolId;
	u16 StructureSize;
	u16 CreditCharge;
	u32 Status;
	u16 Command;
	u16 CreditRequest;
	u32 Flags;
	u32 NextCommand;
	u64 MessageId;
	u32 ProcessId;
	u32 TreeId;
	u64 SessionId;
	u8 Signature[16];
};
#pragma pack(pop)

static bool IsIpv4Literal(const char *str)
{
	if (!str || !*str)
		return false;
	int dots = 0, digits = 0;
	for (const char *p = str; *p; ++p)
	{
		if (*p == '.')
		{
			if (digits == 0)
				return false;
			dots++;
			digits = 0;
			continue;
		}
		if (*p < '0' || *p > '9')
			return false;
		if (++digits > 3)
			return false;
	}
	return dots == 3 && digits > 0;
}

static s32 TcpConnectHost(const char *host, u16 port)
{
	struct sockaddr_in sin;
	u32 ip = IsIpv4Literal(host) ? inet_addr(host) : getipbynamecached((char *)host);
	if (ip == 0)
		return -1;

	memset(&sin, 0, sizeof(sin));
	sin.sin_family = AF_INET;
	sin.sin_port = htons(port);
	sin.sin_addr.s_addr = ip;

	s32 sock = net_socket(AF_INET, SOCK_STREAM, IPPROTO_IP);
	if (sock < 0)
		return sock;

	net_fcntl(sock, F_SETFL, 4);
	u64 start = gettime();
	while (ticks_to_millisecs(diff_ticks(start, gettime())) < 10000)
	{
		s32 ret = net_connect(sock, (struct sockaddr *)&sin, sizeof(sin));
		if (ret < 0)
		{
			if (ret == -EISCONN)
			{
				net_fcntl(sock, F_SETFL, 0);
				return sock;
			}
			if (ret == -EINPROGRESS || ret == -EALREADY)
			{
				usleep(10000);
				continue;
			}
			net_close(sock);
			return ret;
		}
		net_fcntl(sock, F_SETFL, 0);
		return sock;
	}
	net_close(sock);
	return -1;
}

static s32 SockWriteAll(s32 sock, const void *buf, s32 len)
{
	const u8 *p = (const u8 *)buf;
	s32 sent = 0;
	u64 start = gettime();
	while (sent < len)
	{
		s32 r = net_write(sock, p + sent, len - sent);
		if (r < 0)
		{
			if (r == -EAGAIN)
			{
				if (ticks_to_millisecs(diff_ticks(start, gettime())) > NAS_IO_TIMEOUT_MS)
					return r;
				usleep(5000);
				continue;
			}
			return r;
		}
		if (r == 0)
			return sent;
		sent += r;
		start = gettime();
	}
	return sent;
}

static s32 SockReadAll(s32 sock, void *buf, s32 len)
{
	u8 *p = (u8 *)buf;
	s32 got = 0;
	u64 start = gettime();
	while (got < len)
	{
		s32 r = net_read(sock, p + got, len - got);
		if (r < 0)
		{
			if (r == -EAGAIN)
			{
				if (ticks_to_millisecs(diff_ticks(start, gettime())) > NAS_IO_TIMEOUT_MS)
					return r;
				usleep(5000);
				continue;
			}
			return r;
		}
		if (r == 0)
			return got;
		got += r;
		start = gettime();
	}
	return got;
}

static void wr16(u8 *p, u16 v) { p[0] = (u8)v; p[1] = (u8)(v >> 8); }
static void wr32(u8 *p, u32 v) { p[0] = (u8)v; p[1] = (u8)(v >> 8); p[2] = (u8)(v >> 16); p[3] = (u8)(v >> 24); }
static void wr64(u8 *p, u64 v) { wr32(p, (u32)v); wr32(p + 4, (u32)(v >> 32)); }
static u16 rd16(const u8 *p) { return (u16)p[0] | ((u16)p[1] << 8); }
static u32 rd32(const u8 *p) { return (u32)p[0] | ((u32)p[1] << 8) | ((u32)p[2] << 16) | ((u32)p[3] << 24); }
static u64 rd64(const u8 *p) { return (u64)rd32(p) | ((u64)rd32(p + 4) << 32); }

static void Utf16FromAscii(const char *src, std::vector<u8> &out, bool upper = false)
{
	out.clear();
	for (const unsigned char *p = (const unsigned char *)src; *p; ++p)
	{
		unsigned char c = *p;
		if (upper && c >= 'a' && c <= 'z')
			c = (unsigned char)(c - 32);
		out.push_back(c);
		out.push_back(0);
	}
}

static bool EndsWithExt(const char *name, const char *ext)
{
	size_t n = strlen(name), e = strlen(ext);
	if (n < e)
		return false;
	return strcasecmp(name + n - e, ext) == 0;
}

static bool IsGameCandidate(const char *name, bool isDir)
{
	if (!name || name[0] == '.' )
		return false;
	if (isDir)
	{
		// GAMEID_Title or TITLE [GAMEID] style folders
		size_t n = strlen(name);
		if (n >= 6)
		{
			bool id = true;
			for (int i = 0; i < 6; i++)
			{
				if (!isalnum((unsigned char)name[i]))
					id = false;
			}
			if (id && (n == 6 || name[6] == '_' || name[6] == ' '))
				return true;
		}
		if (strchr(name, '[') && strchr(name, ']'))
			return true;
		return false;
	}
	return EndsWithExt(name, ".wbfs") || EndsWithExt(name, ".iso") ||
	       EndsWithExt(name, ".ciso") || EndsWithExt(name, ".gcm");
}

class Smb2Session
{
public:
	Smb2Session() : sock(-1), messageId(1), sessionId(0), treeId(0), credit(1) {}
	~Smb2Session() { Close(); }

	bool Open()
	{
		Close();
		Initialize_Network();
		if (!IsNetworkInit())
			return false;

		u16 port = Settings.NasPort ? Settings.NasPort : 445;
		sock = TcpConnectHost(Settings.NasHost, port);
		if (sock < 0)
			return false;

		if (!Negotiate())
			return false;
		if (!SessionSetup())
			return false;
		if (!TreeConnect())
			return false;
		return true;
	}

	void Close()
	{
		if (sock >= 0)
		{
			net_close(sock);
			sock = -1;
		}
		sessionId = 0;
		treeId = 0;
	}

	bool ListPath(const char *path, std::vector<NasRemoteEntry> &entries)
	{
		entries.clear();
		u64 fileId[2];

		std::vector<u8> pathUtf16;
		if (path && path[0])
		{
			// SMB2 paths use '\\' separators
			std::string smbPath = path;
			for (size_t i = 0; i < smbPath.size(); ++i)
			{
				if (smbPath[i] == '/')
					smbPath[i] = '\\';
			}
			Utf16FromAscii(smbPath.c_str(), pathUtf16);
		}

		// CREATE body: StructureSize(2)..Buffer. Fixed part is 56 bytes before name buffer.
		std::vector<u8> createReq(56 + pathUtf16.size(), 0);
		wr16(&createReq[0], 57);
		createReq[2] = 0;
		createReq[3] = 0;
		wr32(&createReq[4], 2); // Impersonation
		memset(&createReq[8], 0, 16);
		wr32(&createReq[24], 0x00100081); // LIST_DIRECTORY | READ_ATTRIBUTES | SYNCHRONIZE
		wr32(&createReq[28], 0);
		wr32(&createReq[32], 0x00000007);
		wr32(&createReq[36], 0x00000001); // FILE_OPEN
		wr32(&createReq[40], 0x00000021); // DIRECTORY | SYNC_IO
		wr16(&createReq[44], 64 + 56); // NameOffset from start of SMB2 header
		wr16(&createReq[46], (u16)pathUtf16.size());
		wr32(&createReq[48], 0);
		wr32(&createReq[52], 0);
		if (!pathUtf16.empty())
			memcpy(&createReq[56], &pathUtf16[0], pathUtf16.size());

		std::vector<u8> resp;
		u32 status = 0;
		if (!Transact(0x0005, &createReq[0], createReq.size(), resp, status))
			return false;
		if (status != STATUS_SUCCESS || resp.size() < 80)
			return false;

		// CREATE response: FileId at body offset 64
		memcpy(fileId, &resp[64], 16);

		// QUERY_DIRECTORY
		const char *pattern = "*";
		std::vector<u8> patternUtf16;
		Utf16FromAscii(pattern, patternUtf16);

		bool first = true;
		while (true)
		{
			std::vector<u8> q(32 + patternUtf16.size(), 0);
			wr16(&q[0], 33);
			q[2] = FILE_DIRECTORY_INFORMATION;
			q[3] = first ? 1 : 0; // Flags: SMB2_RESTART_SCANS
			wr32(&q[4], 0); // FileIndex
			memcpy(&q[8], fileId, 16);
			wr16(&q[24], 64 + 32); // FileNameOffset
			wr16(&q[26], (u16)patternUtf16.size());
			wr32(&q[28], 0x10000); // OutputBufferLength
			if (!patternUtf16.empty())
				memcpy(&q[32], &patternUtf16[0], patternUtf16.size());

			std::vector<u8> qresp;
			if (!Transact(0x000E, &q[0], q.size(), qresp, status))
				return false;

			if (status == STATUS_NO_MORE_FILES)
				break;
			if (status != STATUS_SUCCESS)
				return false;
			if (qresp.size() < 8)
				break;

			u16 outputOffset = rd16(&qresp[2]);
			u32 outputLength = rd32(&qresp[4]);
			if (outputOffset < 64 || outputLength == 0 || outputOffset - 64 + outputLength > qresp.size())
				break;

			const u8 *buf = &qresp[outputOffset - 64];
			u32 pos = 0;
			while (pos + 64 <= outputLength)
			{
				u32 next = rd32(buf + pos);
				u32 fileNameLen = rd32(buf + pos + 60);
				u32 attrs = rd32(buf + pos + 56);
				u64 size = rd64(buf + pos + 40);
				bool isDir = (attrs & FILE_ATTRIBUTE_DIRECTORY) != 0;

				std::string name;
				const u8 *namePtr = buf + pos + 64;
				for (u32 i = 0; i + 1 < fileNameLen; i += 2)
				{
					u8 lo = namePtr[i];
					if (lo == 0 && namePtr[i + 1] == 0)
						break;
					if (namePtr[i + 1] == 0 && lo >= 32 && lo < 127)
						name.push_back((char)lo);
					else if (namePtr[i + 1] == 0)
						name.push_back('?');
				}

				if (IsGameCandidate(name.c_str(), isDir))
				{
					NasRemoteEntry e;
					e.name = name;
					e.isDirectory = isDir;
					e.size = size;
					if (path && path[0])
					{
						e.relativePath = path;
						e.relativePath += "/";
						e.relativePath += name;
					}
					else
						e.relativePath = name;
					entries.push_back(e);
				}

				if (next == 0)
					break;
				pos += next;
			}

			first = false;
			if (outputLength == 0)
				break;
		}

		// CLOSE
		std::vector<u8> closeReq(24, 0);
		wr16(&closeReq[0], 24);
		wr16(&closeReq[2], 0);
		wr32(&closeReq[4], 0);
		memcpy(&closeReq[8], fileId, 16);
		std::vector<u8> closeResp;
		Transact(0x0006, &closeReq[0], closeReq.size(), closeResp, status);
		return true;
	}

private:
	s32 sock;
	u64 messageId;
	u64 sessionId;
	u32 treeId;
	u16 credit;

	bool SendSmb(u16 command, const u8 *body, u32 bodyLen, std::vector<u8> &packet)
	{
		packet.assign(4 + 64 + bodyLen, 0);
		u32 smbLen = 64 + bodyLen;
		packet[0] = 0x00;
		packet[1] = (u8)((smbLen >> 16) & 0xFF);
		packet[2] = (u8)((smbLen >> 8) & 0xFF);
		packet[3] = (u8)(smbLen & 0xFF);

		Smb2Header *hdr = (Smb2Header *)&packet[4];
		hdr->ProtocolId = SMB2_MAGIC;
		hdr->StructureSize = 64;
		hdr->CreditCharge = 1;
		hdr->Status = 0;
		hdr->Command = command;
		hdr->CreditRequest = 31;
		hdr->Flags = 0;
		hdr->NextCommand = 0;
		hdr->MessageId = messageId++;
		hdr->ProcessId = 0xFEFF;
		hdr->TreeId = treeId;
		hdr->SessionId = sessionId;
		if (bodyLen)
			memcpy(&packet[4 + 64], body, bodyLen);

		return SockWriteAll(sock, &packet[0], packet.size()) == (s32)packet.size();
	}

	bool RecvSmb(std::vector<u8> &out, u32 &status)
	{
		u8 nb[4];
		if (SockReadAll(sock, nb, 4) != 4)
			return false;
		u32 len = ((u32)nb[1] << 16) | ((u32)nb[2] << 8) | (u32)nb[3];
		if (len < 64 || len > 0x100000)
			return false;
		out.resize(len);
		if (SockReadAll(sock, &out[0], len) != (s32)len)
			return false;
		Smb2Header *hdr = (Smb2Header *)&out[0];
		if (hdr->ProtocolId != SMB2_MAGIC)
			return false;
		status = hdr->Status;
		sessionId = hdr->SessionId ? hdr->SessionId : sessionId;
		treeId = hdr->TreeId ? hdr->TreeId : treeId;
		credit = hdr->CreditRequest;
		return true;
	}

	bool Transact(u16 command, const u8 *body, u32 bodyLen, std::vector<u8> &respBody, u32 &status)
	{
		std::vector<u8> packet;
		if (!SendSmb(command, body, bodyLen, packet))
			return false;
		std::vector<u8> resp;
		if (!RecvSmb(resp, status))
			return false;
		respBody.assign(resp.begin() + 64, resp.end());
		return true;
	}

	bool Negotiate()
	{
		// SMB2 NEGOTIATE: StructureSize(36) + 2 dialects
		u8 body[40];
		memset(body, 0, sizeof(body));
		wr16(body, 36);			 // StructureSize
		wr16(body + 2, 2);		 // DialectCount
		wr16(body + 4, 1);		 // SecurityMode: signing enabled
		wr16(body + 6, 0);		 // Reserved
		wr32(body + 8, 0);		 // Capabilities
		// ClientGuid 16 bytes already zero at +12
		wr16(body + 36, 0x0202); // SMB 2.0.2
		wr16(body + 38, 0x0210); // SMB 2.1
		std::vector<u8> resp;
		u32 status = 0;
		if (!Transact(0x0000, body, sizeof(body), resp, status))
			return false;
		return status == STATUS_SUCCESS;
	}

	bool SessionSetup()
	{
		// Type 1 NTLMSSP negotiate
		u8 ntlmType1[] = {
			'N','T','L','M','S','S','P',0,
			0x01,0x00,0x00,0x00, // Type 1
			0x07,0x82,0x08,0xa2  // Flags: UNICODE | NT_LM | ALWAYS_SIGN | NTLM | OEM | REQUEST_TARGET | 128 | 56
		};

		std::vector<u8> body(24 + sizeof(ntlmType1), 0);
		wr16(&body[0], 25);
		wr16(&body[2], 0); // flags
		wr16(&body[4], 64 + 24); // SecurityBufferOffset
		wr16(&body[6], sizeof(ntlmType1));
		wr32(&body[8], 0); // PreviousSessionId
		memcpy(&body[24], ntlmType1, sizeof(ntlmType1));
		// fix: StructureSize=25 means 24 fixed + buffer; offset from header
		body.resize(24 + sizeof(ntlmType1));
		wr16(&body[0], 25);
		wr16(&body[4], 64 + 24);
		wr16(&body[6], sizeof(ntlmType1));
		memcpy(&body[24], ntlmType1, sizeof(ntlmType1));

		std::vector<u8> resp;
		u32 status = 0;
		if (!Transact(0x0001, &body[0], body.size(), resp, status))
			return false;

		if (status == STATUS_SUCCESS)
			return true; // anonymous accepted

		if (status != STATUS_MORE_PROCESSING_REQUIRED || resp.size() < 8)
			return false;

		u16 secOff = rd16(&resp[4]);
		u16 secLen = rd16(&resp[6]);
		if (secOff < 64 || secLen == 0 || (secOff - 64 + secLen) > resp.size())
			return false;

		const u8 *challenge = &resp[secOff - 64];
		std::vector<u8> type3;
		if (!BuildNtlmType3(challenge, secLen, type3))
			return false;

		std::vector<u8> body2(24 + type3.size(), 0);
		wr16(&body2[0], 25);
		wr16(&body2[4], 64 + 24);
		wr16(&body2[6], (u16)type3.size());
		memcpy(&body2[24], &type3[0], type3.size());

		std::vector<u8> resp2;
		if (!Transact(0x0001, &body2[0], body2.size(), resp2, status))
			return false;
		return status == STATUS_SUCCESS;
	}

	bool BuildNtlmType3(const u8 *type2, u16 type2Len, std::vector<u8> &out)
	{
		if (type2Len < 32 || memcmp(type2, "NTLMSSP", 7) != 0)
			return false;
		if (rd32(type2 + 8) != 2)
			return false;

		u8 serverChallenge[8];
		memcpy(serverChallenge, type2 + 24, 8);

		const char *user = Settings.NasUsername;
		const char *pass = Settings.NasPassword;
		const char *domain = "";

		// Target info from type2
		u16 targetInfoLen = 0, targetInfoOff = 0;
		if (type2Len >= 48)
		{
			targetInfoLen = rd16(type2 + 40);
			targetInfoOff = rd16(type2 + 42);
		}
		std::vector<u8> targetInfo;
		if (targetInfoLen && targetInfoOff + targetInfoLen <= type2Len)
		{
			targetInfo.assign(type2 + targetInfoOff, type2 + targetInfoOff + targetInfoLen);
		}
		else
		{
			// empty AV_PAIR terminator
			targetInfo.assign(4, 0);
		}

		// NT hash
		std::vector<u8> passUtf16;
		Utf16FromAscii(pass ? pass : "", passUtf16);
		u8 ntHash[16];
		NasMD4(passUtf16.empty() ? (const u8 *)"" : &passUtf16[0], passUtf16.size(), ntHash);

		std::vector<u8> userUpperUtf16, domainUtf16;
		Utf16FromAscii(user ? user : "", userUpperUtf16, true);
		Utf16FromAscii(domain, domainUtf16, true);
		std::vector<u8> identity = userUpperUtf16;
		identity.insert(identity.end(), domainUtf16.begin(), domainUtf16.end());

		u8 responseKey[16];
		NasHmacMD5(ntHash, 16, identity.empty() ? (const u8 *)"" : &identity[0], identity.size(), responseKey);

		// blob: 0x01010000 + reserved + timestamp + client challenge + unknown + targetInfo
		u8 clientChallenge[8];
		u64 t = gettime();
		memcpy(clientChallenge, &t, 8);

		std::vector<u8> blob;
		blob.resize(28 + targetInfo.size());
		memset(&blob[0], 0, blob.size());
		wr32(&blob[0], 0x00000101);
		wr32(&blob[4], 0);
		// timestamp 8 bytes - leave 0
		memcpy(&blob[16], clientChallenge, 8);
		wr32(&blob[24], 0);
		memcpy(&blob[28], &targetInfo[0], targetInfo.size());

		std::vector<u8> temp = std::vector<u8>(serverChallenge, serverChallenge + 8);
		temp.insert(temp.end(), blob.begin(), blob.end());
		u8 ntProof[16];
		NasHmacMD5(responseKey, 16, &temp[0], temp.size(), ntProof);

		std::vector<u8> ntResponse = std::vector<u8>(ntProof, ntProof + 16);
		ntResponse.insert(ntResponse.end(), blob.begin(), blob.end());

		// LM response empty / zeros
		std::vector<u8> lmResponse(16, 0);

		std::vector<u8> userUtf16, domainOutUtf16, workstation;
		Utf16FromAscii(user ? user : "", userUtf16);
		Utf16FromAscii(domain, domainOutUtf16);
		Utf16FromAscii("WII", workstation);

		u32 payloadOff = 88;
		out.assign(payloadOff + lmResponse.size() + ntResponse.size() + domainOutUtf16.size() + userUtf16.size() + workstation.size(), 0);
		memcpy(&out[0], "NTLMSSP", 8);
		wr32(&out[8], 3);
		// Lm
		wr16(&out[12], (u16)lmResponse.size());
		wr16(&out[14], (u16)lmResponse.size());
		wr32(&out[16], payloadOff);
		// Nt
		wr16(&out[20], (u16)ntResponse.size());
		wr16(&out[22], (u16)ntResponse.size());
		wr32(&out[24], payloadOff + lmResponse.size());
		// Domain
		wr16(&out[28], (u16)domainOutUtf16.size());
		wr16(&out[30], (u16)domainOutUtf16.size());
		wr32(&out[32], payloadOff + lmResponse.size() + ntResponse.size());
		// User
		wr16(&out[36], (u16)userUtf16.size());
		wr16(&out[38], (u16)userUtf16.size());
		wr32(&out[40], payloadOff + lmResponse.size() + ntResponse.size() + domainOutUtf16.size());
		// Workstation
		wr16(&out[44], (u16)workstation.size());
		wr16(&out[46], (u16)workstation.size());
		wr32(&out[48], payloadOff + lmResponse.size() + ntResponse.size() + domainOutUtf16.size() + userUtf16.size());
		// Session key empty
		wr16(&out[52], 0);
		wr16(&out[54], 0);
		wr32(&out[56], payloadOff);
		wr32(&out[60], 0x2182); // flags unicode etc
		u32 off = payloadOff;
		memcpy(&out[off], &lmResponse[0], lmResponse.size()); off += lmResponse.size();
		memcpy(&out[off], &ntResponse[0], ntResponse.size()); off += ntResponse.size();
		if (!domainOutUtf16.empty()) { memcpy(&out[off], &domainOutUtf16[0], domainOutUtf16.size()); off += domainOutUtf16.size(); }
		if (!userUtf16.empty()) { memcpy(&out[off], &userUtf16[0], userUtf16.size()); off += userUtf16.size(); }
		if (!workstation.empty()) { memcpy(&out[off], &workstation[0], workstation.size()); }
		return true;
	}

	bool TreeConnect()
	{
		char unc[512];
		snprintf(unc, sizeof(unc), "\\\\%s\\%s", Settings.NasHost, Settings.NasShare);
		// SMB path uses backslash; convert host if needed - already backslash
		std::vector<u8> pathUtf16;
		Utf16FromAscii(unc, pathUtf16);

		std::vector<u8> body(8 + pathUtf16.size(), 0);
		wr16(&body[0], 9);
		wr16(&body[2], 0);
		wr16(&body[4], 64 + 8);
		wr16(&body[6], (u16)pathUtf16.size());
		memcpy(&body[8], &pathUtf16[0], pathUtf16.size());

		std::vector<u8> resp;
		u32 status = 0;
		if (!Transact(0x0003, &body[0], body.size(), resp, status))
			return false;
		return status == STATUS_SUCCESS;
	}
};

s32 NasListRemoteGames(std::vector<NasRemoteEntry> &outEntries, char *errorMsg, u32 errorMsgSize)
{
	outEntries.clear();
	if (errorMsg && errorMsgSize)
		errorMsg[0] = 0;

	auto setErr = [&](const char *msg) {
		if (errorMsg && errorMsgSize && msg)
			snprintf(errorMsg, errorMsgSize, "%s", msg);
	};

	if (!Settings.NasEnabled)
	{
		setErr("NAS is disabled.");
		return NAS_LIST_DISABLED;
	}
	if (Settings.NasHost[0] == 0)
	{
		setErr("Please enter a NAS host.");
		return NAS_LIST_NO_HOST;
	}
	if (Settings.NasShare[0] == 0)
	{
		setErr("Please enter a NAS share.");
		return NAS_LIST_NO_SHARE;
	}

	Initialize_Network();
	if (!IsNetworkInit())
	{
		setErr("Network is not initialized.");
		return NAS_LIST_NETWORK;
	}

	Smb2Session smb;
	gprintf("NAS list: connecting to \\\\%s\\%s path=%s\n", Settings.NasHost, Settings.NasShare,
			Settings.NasDirectory[0] ? Settings.NasDirectory : "(root)");

	if (!smb.Open())
	{
		setErr("Could not open SMB session. Check host, share and credentials.");
		return NAS_LIST_SMB;
	}

	const char *dir = Settings.NasDirectory[0] ? Settings.NasDirectory : "";
	if (!smb.ListPath(dir, outEntries))
	{
		setErr("Could not list NAS directory.");
		return NAS_LIST_DIR;
	}

	std::sort(outEntries.begin(), outEntries.end(),
			  [](const NasRemoteEntry &a, const NasRemoteEntry &b) {
				  return strcasecmp(a.name.c_str(), b.name.c_str()) < 0;
			  });

	if (outEntries.empty())
	{
		setErr("No games found in the NAS directory.");
		return NAS_LIST_EMPTY;
	}

	Settings.NasConnected = ON;
	return NAS_LIST_OK;
}
