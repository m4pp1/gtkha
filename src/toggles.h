#pragma once
#include "common.h"
#include "util/ConfigFile.h"
#include <gtk/gtk.h>

struct Toggle
{
	std::string mLabel;
	std::string mCheck;
	std::string mEnable;
	std::string mDisable;
	std::string mPage;

	bool mEnabled = false;
	GtkWidget* mWidget = nullptr;

	bool Read(const ConfigFile::Section& section);
};

class Toggles
{
public:
	Toggles() {}
	void Init(const ConfigFile& config);

	void Attach(GtkWidget* window, GtkWidget* parent, GtkCssProvider* provider, const char* pageFilter);
	void Refresh(const char* pageFilter = nullptr);

private:
	static void toggle_clicked(GtkWidget *widget, gpointer data);

	std::vector<Toggle> mToggles;
	bool mRunCallbacks = true;
};