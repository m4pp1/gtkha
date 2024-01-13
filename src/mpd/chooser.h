#pragma once
#include "common.h"
#include <gtk/gtk.h>

class MPD;

class Chooser
{
public:
    Chooser(MPD& MPD);

	void Attach(GtkWidget* window, GtkWidget* parent, GtkCssProvider* provider, bool usePages);
    void Tick();

private:
    static void StaticRowSelected(GtkListBox* self, GtkListBoxRow* row, gpointer userData)
    {
        ((Chooser*)userData)->RowSelected(self, row, userData);
    }
	static void StaticButtonPressed(GtkWidget* widget, gpointer userData)
    {
        ((Chooser*)userData)->ButtonPressed(widget);
    }

    void RowSelected(GtkListBox* self, GtkListBoxRow* row, gpointer userData);
    void ButtonPressed(GtkWidget* widget);

    void PopulateListbox(const char* focus = nullptr);
    GtkWidget* AddRow(const char* label, const bool isDir);
    bool ChangeDirectory(const char* relativePath);

private:
    MPD& mMPD;
    GtkWidget* mPathWidget = nullptr;
    GtkWidget* mHomeButton = nullptr;
    GtkWidget* mUpButton = nullptr;
    GtkWidget* mLoadButton = nullptr;

    PangoAttrList* mAttrList;
    GtkWidget* mScroll = nullptr;
    GtkWidget* mListbox = nullptr;
    struct Row
    {
        std::string mName;
        bool mIsDir;

        GtkWidget* mRow;
        GtkWidget* mLabel;
    };
    std::vector<Row> mRows;
    bool mInCallback = false;

    std::string mHomePath;
    std::string mCurrPath;

    GtkWidget* mScrollRow = nullptr;
};
