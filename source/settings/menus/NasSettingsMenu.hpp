/****************************************************************************
 * NAS Settings Menu
 ***************************************************************************/
#ifndef NAS_SETTINGS_MENU_HPP_
#define NAS_SETTINGS_MENU_HPP_

#include "SettingsMenu.hpp"

class NasSettingsMenu : public SettingsMenu
{
	public:
		NasSettingsMenu();
	protected:
		void SetOptionNames();
		void SetOptionValues();
		int GetMenuInternal();

		OptionList GuiOptions;
};

#endif
