/****************************************************************************
 * NAS game browser — list games from configured NAS directory
 ***************************************************************************/
#include <unistd.h>
#include <stdio.h>
#include <vector>

#include "NasGameBrowser.hpp"
#include "network/NasClient.h"
#include "settings/CSettings.h"
#include "prompts/PromptWindows.h"
#include "prompts/ProgressWindow.h"
#include "GUI/gui.h"
#include "GUI/gui_optionbrowser.h"
#include "GUI/OptionList.hpp"
#include "themes/CTheme.h"
#include "language/gettext.h"
#include "menu.h"
#include "gecko.h"
#include "sys.h"

extern u8 shutdown;
extern u8 reset;

static const char *FormatSize(u64 bytes, char *buf, size_t buflen)
{
	if (bytes >= (1024ull * 1024ull * 1024ull))
		snprintf(buf, buflen, "%.2f GB", bytes / (1024.0 * 1024.0 * 1024.0));
	else if (bytes >= (1024ull * 1024ull))
		snprintf(buf, buflen, "%.1f MB", bytes / (1024.0 * 1024.0));
	else if (bytes >= 1024ull)
		snprintf(buf, buflen, "%.0f KB", bytes / 1024.0);
	else if (!bytes)
		snprintf(buf, buflen, "%s", tr("Folder"));
	else
		snprintf(buf, buflen, "%llu B", (unsigned long long)bytes);
	return buf;
}

int ShowNasGameBrowser()
{
	if (!Settings.NasEnabled)
	{
		WindowPrompt(tr("NAS Games"), tr("Enable NAS in Global Settings > NAS Settings first."), tr("OK"));
		return -1;
	}
	if (Settings.NasHost[0] == 0 || Settings.NasShare[0] == 0)
	{
		WindowPrompt(tr("NAS Games"), tr("Please configure NAS host and share first."), tr("OK"));
		return -1;
	}

	StartProgress(tr("Connecting to NAS..."), tr("Please wait"), 0, false, true);
	ShowProgress(0, 1);

	std::vector<NasRemoteEntry> entries;
	char errorMsg[192];
	s32 result = NasListRemoteGames(entries, errorMsg, sizeof(errorMsg));
	ProgressStop();

	if (result != NAS_LIST_OK)
	{
		WindowPrompt(tr("Error:"), errorMsg[0] ? errorMsg : tr("Could not list NAS games."), tr("OK"));
		return result;
	}

	OptionList options;
	for (u32 i = 0; i < entries.size(); ++i)
	{
		char sizeBuf[32];
		FormatSize(entries[i].isDirectory ? 0 : entries[i].size, sizeBuf, sizeof(sizeBuf));
		options.SetName(i, "%s%s", entries[i].name.c_str(), entries[i].isDirectory ? "/" : "");
		options.SetValue(i, "%s", sizeBuf);
	}

	GuiImageData *dialogBox = Resources::GetImageData("dialogue_box.png");
	GuiImageData *btnOutline = Resources::GetImageData("button_dialogue_box.png");

	GuiImage dialogBoxImg(dialogBox);
	dialogBoxImg.SetAlignment(ALIGN_CENTER, ALIGN_MIDDLE);

	GuiText titleTxt(tr("NAS Games"), 26, thColor("r=0 g=0 b=0 a=255 - prompt windows text color"));
	titleTxt.SetAlignment(ALIGN_CENTER, ALIGN_TOP);
	titleTxt.SetPosition(0, -210);
	titleTxt.SetMaxWidth(400, SCROLL_HORIZONTAL);

	char subtitle[160];
	snprintf(subtitle, sizeof(subtitle), "%s: %u", tr("Found"), (unsigned)entries.size());
	GuiText subTxt(subtitle, 18, thColor("r=0 g=0 b=0 a=255 - prompt windows text color"));
	subTxt.SetAlignment(ALIGN_CENTER, ALIGN_TOP);
	subTxt.SetPosition(0, -175);

	GuiOptionBrowser optionBrowser(396, 220, &options, "bg_options_settings.png");
	optionBrowser.SetAlignment(ALIGN_CENTER, ALIGN_MIDDLE);
	optionBrowser.SetPosition(0, -20);

	GuiTrigger trigA;
	trigA.SetSimpleTrigger(-1, WPAD_BUTTON_A | WPAD_CLASSIC_BUTTON_A, PAD_BUTTON_A);
	GuiTrigger trigB;
	trigB.SetButtonOnlyTrigger(-1, WPAD_BUTTON_B | WPAD_CLASSIC_BUTTON_B, PAD_BUTTON_B);

	GuiText backTxt(tr("Back"), 22, (GXColor){0, 0, 0, 255});
	GuiImage backImg(btnOutline);
	GuiButton backBtn(backImg.GetWidth(), backImg.GetHeight());
	backBtn.SetAlignment(ALIGN_CENTER, ALIGN_BOTTOM);
	backBtn.SetPosition(0, -40);
	backBtn.SetLabel(&backTxt);
	backBtn.SetImage(&backImg);
	backBtn.SetTrigger(&trigA);
	backBtn.SetTrigger(&trigB);
	backBtn.SetEffectGrow();
	backBtn.SetSoundOver(btnSoundOver);
	backBtn.SetSoundClick(btnSoundClick2);

	GuiWindow promptWindow(dialogBoxImg.GetWidth(), dialogBoxImg.GetHeight());
	promptWindow.SetAlignment(ALIGN_CENTER, ALIGN_MIDDLE);
	promptWindow.Append(&dialogBoxImg);
	promptWindow.Append(&titleTxt);
	promptWindow.Append(&subTxt);
	promptWindow.Append(&optionBrowser);
	promptWindow.Append(&backBtn);

	HaltGui();
	promptWindow.SetEffect(EFFECT_SLIDE_TOP | EFFECT_SLIDE_IN, 50);
	mainWindow->SetState(STATE_DISABLED);
	mainWindow->Append(&promptWindow);
	ResumeGui();

	int selected = -1;
	while (selected < 0)
	{
		usleep(10000);

		if (shutdown)
			Sys_Shutdown();
		else if (reset)
			Sys_Reboot();

		if (backBtn.GetState() == STATE_CLICKED)
			break;

		int click = optionBrowser.GetClickedOption();
		if (click >= 0 && click < (int)entries.size())
		{
			char msg[256];
			snprintf(msg, sizeof(msg), "%s\n%s",
					 entries[click].relativePath.c_str(),
					 tr("Copy from NAS will be available in a later update."));
			WindowPrompt(entries[click].name.c_str(), msg, tr("OK"));
			optionBrowser.ResetState();
		}
	}

	promptWindow.SetEffect(EFFECT_SLIDE_TOP | EFFECT_SLIDE_OUT, 50);
	while (promptWindow.GetEffect() > 0)
		usleep(100);

	HaltGui();
	mainWindow->Remove(&promptWindow);
	mainWindow->SetState(STATE_DEFAULT);
	ResumeGui();

	delete dialogBox;
	delete btnOutline;

	return (int)entries.size();
}
