/****************************************************************************
 * NAS connection helpers for USB Loader GX
 *
 * Step 1: reachability only (DNS + TCP connect).
 * SMB session / listing / copy come in later steps.
 ***************************************************************************/
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <network.h>
#include <ogc/lwp_watchdog.h>

#include "NasConnect.h"
#include "networkops.h"
#include "dns.h"
#include "settings/CSettings.h"
#include "gecko.h"

#define NAS_CONNECT_TIMEOUT_MS 10000

static bool IsIpv4Literal(const char *str)
{
	if (!str || !*str)
		return false;

	int dots = 0;
	int digits = 0;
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

static s32 TcpConnect(const char *host, u16 port, s32 *failCode)
{
	struct sockaddr_in sin;
	s32 sock;
	s32 ret;
	u32 ipaddress;
	u64 start;

	if (IsIpv4Literal(host))
		ipaddress = inet_addr(host);
	else
		ipaddress = getipbynamecached((char *)host);

	if (ipaddress == 0)
	{
		if (failCode)
			*failCode = NAS_TEST_RESOLVE;
		return -1;
	}

	memset(&sin, 0, sizeof(sin));
	sin.sin_family = AF_INET;
	sin.sin_port = htons(port);
	sin.sin_addr.s_addr = ipaddress;

	sock = net_socket(AF_INET, SOCK_STREAM, IPPROTO_IP);
	if (sock < 0)
	{
		if (failCode)
			*failCode = NAS_TEST_CONNECT;
		return sock;
	}

	net_fcntl(sock, F_SETFL, 4); // non-blocking
	start = gettime();

	while (ticks_to_millisecs(diff_ticks(start, gettime())) < NAS_CONNECT_TIMEOUT_MS)
	{
		ret = net_connect(sock, (struct sockaddr *)&sin, sizeof(sin));
		if (ret < 0)
		{
			if (ret == -EISCONN)
				return sock;
			if (ret == -EINPROGRESS || ret == -EALREADY)
			{
				usleep(10000);
				continue;
			}
			net_close(sock);
			if (failCode)
				*failCode = NAS_TEST_CONNECT;
			return ret;
		}
		return sock;
	}

	net_close(sock);
	if (failCode)
		*failCode = NAS_TEST_TIMEOUT;
	return -1;
}

s32 NasTestConnection(void)
{
	Settings.NasConnected = OFF;

	if (Settings.NasHost[0] == 0)
		return NAS_TEST_NO_HOST;

	Initialize_Network();
	if (!IsNetworkInit())
		return NAS_TEST_NO_NETWORK;

	u16 port = Settings.NasPort ? Settings.NasPort : 445;
	gprintf("NAS test: connecting to %s:%u\n", Settings.NasHost, port);

	s32 failCode = NAS_TEST_CONNECT;
	s32 sock = TcpConnect(Settings.NasHost, port, &failCode);
	if (sock < 0)
	{
		gprintf("NAS test failed: %d\n", failCode);
		return failCode;
	}

	net_close(sock);
	Settings.NasConnected = ON;
	gprintf("NAS test succeeded\n");
	return NAS_TEST_OK;
}
