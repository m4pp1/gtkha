#pragma once
#include "common.h"
#include <gtk/gtk.h>

class MPD;

class Chooser
{
public:
    Chooser(MPD& MPD);

	void Attach(GtkWidget* window, GtkWidget* parent, GtkCssProvider* provider, bool usePages);

private:
    static void StaticRowSelected(GtkListBox* self, GtkListBoxRow* row, gpointer userData)
    {
        ((Chooser*)userData)->RowSelected(self, row, userData);
    }

    void RowSelected(GtkListBox* self, GtkListBoxRow* row, gpointer user_data);

    void PopulateListbox();
    void AddRow(const char* label, const bool isDir);
    bool ChangeDirectory(const char* relativePath);

private:
    MPD& mMPD;
    GtkWidget* mPathWidget = nullptr;

    PangoAttrList* mAttrList;
    GtkWidget* mScroll;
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

    std::string mCurrPath;
};
