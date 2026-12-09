/****************************************************************************
 * NAS Settings Menu
 *
 * Step 1: configure host/share credentials and test TCP reachability.
 ***************************************************************************/
#include <stdio.h>
#include <string.h>

#include "NasSettingsMenu.hpp"
#include "settings/CSettings.h"
#include "settings/SettingsEnums.h"
#include "network/NasConnect.h"
#include "prompts/PromptWindows.h"
#include "language/gettext.h"
#include "gecko.h"

static const char *OnOffText[] =
{
	trNOOP("OFF"),
	trNOOP("ON")
};

static const char *NasProtocolText[] =
{
	trNOOP("SMB")
};

NasSettingsMenu::NasSettingsMenu()
	: SettingsMenu(tr("NAS Settings"), &GuiOptions, MENU_NONE)
{
	SetOptionNames();
	SetOptionValues();
}

void NasSettingsMenu::SetOptionNames()
{
	int Idx = 0;

	Options->SetName(Idx++, "%s", tr("NAS Enabled"));
	Options->SetName(Idx++, "%s", tr("NAS Protocol"));
	Options->SetName(Idx++, "%s", tr("NAS Host"));
	Options->SetName(Idx++, "%s", tr("NAS Share"));
	Options->SetName(Idx++, "%s", tr("NAS Directory"));
	Options->SetName(Idx++, "%s", tr("NAS Username"));
	Options->SetName(Idx++, "%s", tr("NAS Password"));
	Options->SetName(Idx++, "%s", tr("NAS Port"));
	Options->SetName(Idx++, "%s", tr("Test Connection"));
}

void NasSettingsMenu::SetOptionValues()
{
	int Idx = 0;

	Options->SetValue(Idx++, "%s", tr(OnOffText[Settings.NasEnabled == ON ? ON : OFF]));

	if (Settings.NasProtocol < 0 || Settings.NasProtocol >= NAS_PROTO_MAX)
		Settings.NasProtocol = NAS_PROTO_SMB;
	Options->SetValue(Idx++, "%s", tr(NasProtocolText[Settings.NasProtocol]));

	if (Settings.NasHost[0] != 0)
		Options->SetValue(Idx++, "%s", Settings.NasHost);
	else
		Options->SetValue(Idx++, tr("Not set"));

	if (Settings.NasShare[0] != 0)
		Options->SetValue(Idx++, "%s", Settings.NasShare);
	else
		Options->SetValue(Idx++, tr("Not set"));

	if (Settings.NasDirectory[0] != 0)
		Options->SetValue(Idx++, "%s", Settings.NasDirectory);
	else
		Options->SetValue(Idx++, tr("Root"));

	if (Settings.NasUsername[0] != 0)
		Options->SetValue(Idx++, "%s", Settings.NasUsername);
	else
		Options->SetValue(Idx++, tr("Not set"));

	if (Settings.NasPassword[0] != 0)
		Options->SetValue(Idx++, "********");
	else
		Options->SetValue(Idx++, tr("Not set"));

	Options->SetValue(Idx++, "%u", Settings.NasPort ? Settings.NasPort : 445);

	if (Settings.NasConnected)
		Options->SetValue(Idx++, tr("Connected"));
	else
		Options->SetValue(Idx++, tr("Click"));
}

int NasSettingsMenu::GetMenuInternal()
{
	int ret = optionBrowser->GetClickedOption();
	if (ret < 0)
		return MENU_NONE;

	int Idx = -1;

	//! NAS Enabled
	if (ret == ++Idx)
	{
		if (++Settings.NasEnabled >= MAX_ON_OFF)
			Settings.NasEnabled = OFF;
		Settings.NasConnected = OFF;
	}

	//! NAS Protocol
	else if (ret == ++Idx)
	{
		if (++Settings.NasProtocol >= NAS_PROTO_MAX)
			Settings.NasProtocol = NAS_PROTO_SMB;
		Settings.NasConnected = OFF;
	}

	//! NAS Host
	else if (ret == ++Idx)
	{
		char entered[sizeof(Settings.NasHost)];
		snprintf(entered, sizeof(entered), "%s", Settings.NasHost);
		if (OnScreenKeyboard(entered, sizeof(entered), 0, false, true))
		{
			snprintf(Settings.NasHost, sizeof(Settings.NasHost), "%s", entered);
			Settings.NasConnected = OFF;
		}
	}

	//! NAS Share
	else if (ret == ++Idx)
	{
		char entered[sizeof(Settings.NasShare)];
		snprintf(entered, sizeof(entered), "%s", Settings.NasShare);
		if (OnScreenKeyboard(entered, sizeof(entered), 0))
		{
			snprintf(Settings.NasShare, sizeof(Settings.NasShare), "%s", entered);
			Settings.NasConnected = OFF;
		}
	}

	//! NAS Directory (path inside the share; empty = share root)
	else if (ret == ++Idx)
	{
		char entered[sizeof(Settings.NasDirectory)];
		snprintf(entered, sizeof(entered), "%s", Settings.NasDirectory);
		if (OnScreenKeyboard(entered, sizeof(entered), 0))
		{
			// Normalize separators and trim trailing slash (except keep empty = root)
			for (char *p = entered; *p; ++p)
			{
				if (*p == '\\')
					*p = '/';
			}
			size_t len = strlen(entered);
			while (len > 0 && entered[len - 1] == '/')
				entered[--len] = 0;
			while (entered[0] == '/')
				memmove(entered, entered + 1, strlen(entered));

			snprintf(Settings.NasDirectory, sizeof(Settings.NasDirectory), "%s", entered);
			Settings.NasConnected = OFF;
		}
	}

	//! NAS Username
	else if (ret == ++Idx)
	{
		char entered[sizeof(Settings.NasUsername)];
		snprintf(entered, sizeof(entered), "%s", Settings.NasUsername);
		if (OnScreenKeyboard(entered, sizeof(entered), 0))
		{
			snprintf(Settings.NasUsername, sizeof(Settings.NasUsername), "%s", entered);
			Settings.NasConnected = OFF;
		}
	}

	//! NAS Password
	else if (ret == ++Idx)
	{
		char entered[sizeof(Settings.NasPassword)];
		snprintf(entered, sizeof(entered), "%s", Settings.NasPassword);
		if (OnScreenKeyboard(entered, sizeof(entered), 0, true))
		{
			snprintf(Settings.NasPassword, sizeof(Settings.NasPassword), "%s", entered);
			Settings.NasConnected = OFF;
		}
	}

	//! NAS Port
	else if (ret == ++Idx)
	{
		char entered[8];
		snprintf(entered, sizeof(entered), "%u", Settings.NasPort ? Settings.NasPort : 445);
		if (OnScreenNumpad(entered, sizeof(entered)))
		{
			int port = atoi(entered);
			if (port < 1 || port > 65535)
				WindowPrompt(tr("Error:"), tr("Please enter a valid port (1-65535)."), tr("OK"));
			else
			{
				Settings.NasPort = (u16)port;
				Settings.NasConnected = OFF;
			}
		}
	}

	//! Test Connection
	else if (ret == ++Idx)
	{
		if (!Settings.NasEnabled)
		{
			WindowPrompt(tr("NAS Settings"), tr("Enable NAS before testing the connection."), tr("OK"));
		}
		else
		{
			HaltGui();
			s32 result = NasTestConnection();
			ResumeGui();

			const char *msg = tr("Could not connect to NAS host.");
			if (result == NAS_TEST_OK)
				msg = tr("Connected to NAS host.");
			else if (result == NAS_TEST_NO_HOST)
				msg = tr("Please enter a NAS host.");
			else if (result == NAS_TEST_NO_NETWORK)
				msg = tr("Network is not initialized.");
			else if (result == NAS_TEST_RESOLVE)
				msg = tr("Could not resolve NAS host.");
			else if (result == NAS_TEST_TIMEOUT)
				msg = tr("Connection to NAS timed out.");

			if (result == NAS_TEST_OK)
				WindowPrompt(tr("Success:"), msg, tr("OK"));
			else
				WindowPrompt(tr("Error:"), msg, tr("OK"));
		}
	}

	SetOptionValues();

	return MENU_NONE;
}
