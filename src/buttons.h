#pragma once
#include "common.h"
#include "util/ConfigFile.h"
#include <gtk/gtk.h>

struct Button
{
	std::string mLabel;
	std::string mClick;
	std::string mPage;

	GtkWidget* mWidget = nullptr;

	bool Read(const ConfigFile::Section& section);
};

class Buttons
{
public:
	Buttons() {}
	void Init(const ConfigFile& config);

	void Attach(GtkWidget* window, GtkWidget* parent, GtkCssProvider* provider, const char* pageFilter);
private:
	static void button_clicked(GtkWidget *widget, gpointer data);

	std::vector<Button> mButtons;
};
