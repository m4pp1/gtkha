#pragma once
#include "GTK/GTKUIControl.h"

class GtkUIImage : public GtkUIControl
{
public:
	GtkUIImage(const GtkGlobals& globals, int propertyID, const UIImage& uiState)
		: GtkUIControl(globals, uiState)
	{
		GtkWidget* image = gtk_image_new();

		mWidget = image;
	}

	virtual void Read(UIControl& control) const override
	{
		UIImage& image = ToImage(control);

		GtkUIControl::Read(image);
	}
	virtual void Write(const UIControl& control) override
	{
		const UIImage& image = ToImage(control);

		GtkUIControl::Write(image);

		if (image.mPixBuf)
		{
			gtk_image_set_from_pixbuf(GTK_IMAGE(mWidget), image.mPixBuf);

			// TODO: clear image.mPixBuf pointer and g_object_unref() it?
		}
	}
};
