#include "buttons.h"

const bool ButtonsNoisy = false;

bool Button::Read(const ConfigFile::Section& section)
{
	const char* label = section.GetValue("label");
  const char* click = section.GetValue("click");
  const char* page = section.GetValue("page");

	if (label && click && page)
	{
		mLabel = label;
		mClick = click;
		mPage = page;

		return true;
	}

	return false;
}

void Buttons::Init(const ConfigFile& config)
{
  for(const ConfigFile::Section& section : config.GetSections())
  {
  	if (section.m_name == "button")
  	{
  		Button button;
  		if (button.Read(section))
  		{
  			mButtons.push_back(button);
  		}
  		else
  			; // TODO: something
  	}
  }
}

void Buttons::Attach(GtkWidget* window, GtkWidget* parent, GtkCssProvider* provider, const char* pageFilter)
{
  GtkWidget *grid = gtk_grid_new();
  gtk_container_add(GTK_CONTAINER(parent), grid);

  int row = 0;
	for(Button& button : mButtons)
	{
		if (pageFilter)
			if (button.mPage != pageFilter)
				continue;

    if (GtkWidget* buttonButton = gtk_button_new_with_label(button.mLabel.c_str()))
    {
	    g_signal_connect(buttonButton, "clicked", G_CALLBACK(button_clicked), this);
	    gtk_grid_attach(GTK_GRID(grid), buttonButton, 0, row++, 1, 1);

			button.mWidget = buttonButton;
    }
	}
}

void Buttons::button_clicked(GtkWidget *widget, gpointer data)
{
	Buttons* buttons = (Buttons*)data;
	assert(buttons);

	for(Button& button : buttons->mButtons)
	{
		if (button.mWidget == widget)
		{
			std::string cmd = button.mClick;

			if (ButtonsNoisy == false)
				cmd += " > /dev/null";

			int ret = system(cmd.c_str());

			if (ButtonsNoisy)
				printf("Buttons: click: %s returned %d\n", cmd.c_str(), ret);

			return;
		}
	}

	assert(false);
}
