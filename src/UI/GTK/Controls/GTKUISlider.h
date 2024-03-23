#pragma once
#include "UI/GTK/GTKUIControl.h"

class GtkUISlider : public GtkUIControl
{
public:
	GtkUISlider(const GtkUIFactoryState& globals, const UISlider& uiState, bool drawValue)
		: GtkUIControl(globals, uiState)
	{
		GtkWidget* slider = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, uiState.mMin, uiState.mMax, uiState.mStep);
		gtk_scale_set_value_pos(GTK_SCALE(slider), GTK_POS_RIGHT);
		gtk_widget_set_size_request(slider, SliderWidth, SliderHeight);

		if (GtkStyleContext* context = gtk_widget_get_style_context(GTK_WIDGET(slider)))
			gtk_style_context_add_provider(context, GTK_STYLE_PROVIDER(globals.mProvider), GTK_STYLE_PROVIDER_PRIORITY_USER);

		if (drawValue == false)
			gtk_scale_set_draw_value(GTK_SCALE(slider), false);

		mWidget = slider;
	}

	virtual void AttachSignals(void* callbackData) override
	{
		g_signal_connect(mWidget, "value-changed", G_CALLBACK(Static_DeviceSetValue), callbackData);
	}

	virtual void Read(UIControl& control) const override
	{
		UISlider& slider = UIState::ToSlider(control);

		GtkUIControl::Read(slider);
		GtkRange* range = GTK_RANGE(mWidget);

		slider.mValue = gtk_range_get_value(range);

		// since WriteStateToUI() is now using gtk_set_range, 
		// then we need to populate uiState.mMin etc, however there is no gtk_range_get_range()
		GtkAdjustment* adjustment = gtk_range_get_adjustment(range);
		slider.mMin = gtk_adjustment_get_lower(adjustment);
		slider.mMax = gtk_adjustment_get_upper(adjustment);
		slider.mStep = gtk_adjustment_get_step_increment(adjustment);
	}
	virtual void Write(const UIControl& control) override
	{
		const UISlider& slider = UIState::ToSlider(control);

		GtkUIControl::Write(slider);
		GtkRange* range = GTK_RANGE(mWidget);

		gtk_range_set_value(range, slider.mValue);

		#if 1
		GtkAdjustment* adjustment = gtk_range_get_adjustment(range);
		gtk_adjustment_set_lower(adjustment, slider.mMin);
		gtk_adjustment_set_upper(adjustment, slider.mMax);
		gtk_adjustment_set_step_increment(adjustment, slider.mStep); // isn't working
		#else
		// TODO: step
		gtk_range_set_range(GTK_RANGE(mSlider), uiState.mMin, uiState.mMax);
		#endif
	}

private:
	static void Static_DeviceSetValue(GtkWidget* widget, gpointer data)
	{
		Static_SendMessage(widget, data);
	}
};
