#include "toggles.h"
#include "ConfigFile.h"
#include <stdlib.h>

//
//
//

bool Toggle::Read(const ConfigFile::Section& section)
{
	const char* label = section.GetValue("label");
  const char* check = section.GetValue("check");
  const char* enable = section.GetValue("enable");
  const char* disable = section.GetValue("disable");
  const char* page = section.GetValue("page");

  if (label && check && enable && disable)
  {
  	mLabel = label;
  	mCheck = check;
  	mEnable = enable;
  	mDisable = disable;
  	mPage = page ? page : "";
  	return true;
  }

  return false;
}

//
//
//

void Toggles::Init(const ConfigFile& config)
{
  for(const ConfigFile::Section& section : config.GetSections())
  {
  	if (section.m_name == "toggle")
  	{
  		Toggle toggle;
  		if (toggle.Read(section))
  		{
  			mToggles.push_back(toggle);
  		}
  		else
  			; // TODO: something
  	}
  }
}

void Toggles::Attach(GtkWidget* window, GtkWidget* parent, GtkCssProvider* provider, const char* pageFilter)
{
	printf("Toggles::Attach()\n");

  GtkWidget *grid = gtk_grid_new();
  gtk_container_add(GTK_CONTAINER(parent), grid);

  int row = 0;
	for(Toggle& toggle : mToggles)
	{
		if (pageFilter)
			if (toggle.mPage != pageFilter)
				continue;

    if (GtkWidget* button = gtk_toggle_button_new_with_label(toggle.mLabel.c_str()))
    {
	    g_signal_connect(button, "clicked", G_CALLBACK(toggle_clicked), this);
	    gtk_grid_attach(GTK_GRID(grid), button, 0, row++, 1, 1);

			toggle.mWidget = button;
    }
	}

	Refresh();
}

void Toggles::Refresh()
{
	printf("Toggles::Refresh()\n");
	for(Toggle& toggle : mToggles)
	{
		const char* cmd = toggle.mCheck.c_str();
		int ret = system(cmd);
		// grep -c returning a count of 0 returns error code 1, non-zero returns a code of 0
		// ie. the opposite of what you'd expect, so the test should be ==0, rather than !=0
		bool enabled = (ret == 0);

		printf("Toggles: refresh: %s returned %d (%s)\n", cmd, ret, enabled ? "on" : "off");
		toggle.mEnabled = enabled;

		mRunCallbacks = false;
		gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(toggle.mWidget), toggle.mEnabled);
		mRunCallbacks = true;
	}
}

void Toggles::toggle_clicked(GtkWidget *widget, gpointer data)
{
	Toggles* toggles = (Toggles*)data;
	assert(toggles);

	if (!toggles->mRunCallbacks)
		return;

	for(Toggle& toggle : toggles->mToggles)
	{
		if (toggle.mWidget == widget)
		{
			bool pressed = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(widget));
			const char* cmd = pressed ? toggle.mEnable.c_str() : toggle.mDisable.c_str();
			int ret = system(cmd);

			printf("Toggles: click: %s returned %d\n", cmd, ret);

			// note: we'll leave the button state in the 'new' state and assume it worked
			// rather than Refresh()ing now

			return;
		}
	}

	assert(false);
}
