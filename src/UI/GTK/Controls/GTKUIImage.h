#pragma once
#include "UI/GTK/GTKUIControl.h"
#include <gtk/gtk.h>
#include "Util/Profile.h"

class GtkUIImage : public GtkUIControl
{
public:
	GtkUIImage(const GtkUIFactoryState& globals, const UIImage& uiState)
		: GtkUIControl(globals, uiState)
	{
		GtkWidget* image = gtk_image_new();

		mWidget = image;
	}

	virtual void CopyNativeToUIControl(UIControl& control) const override
	{
		UIImage& image = UICast::ToImage(control);

		GtkUIControl::CopyNativeToUIControl(image);
	}
	virtual void CopyUIControlToNative(const UIControl& control) override
	{
		const UIImage& image = UICast::ToImage(control);

		GtkUIControl::CopyUIControlToNative(image);

	}

	void CopyToImage(GdkPixbuf* pixBuf)
	{
		//ProfileBlock profile("gtk_image_set_from_pixbuf");
		gtk_image_set_from_pixbuf(GTK_IMAGE(mWidget), pixBuf);
	}
};
