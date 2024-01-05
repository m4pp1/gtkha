#include "uidevice.h"
#include "sources/source.h"

//
//
//

const int SliderWidth = 200;
const int SliderHeight = -1;

//
//
//

std::vector<UIDevice> gEnabledDevices;

UIDevice* FindDeviceForID(int id)
{
  for(UIDevice& enabledDevice : gEnabledDevices)
    if (enabledDevice.mDevice->mIDInt == id)
      return &enabledDevice;
  return nullptr;
}

//
//
//

bool UIDevice::gInCallback;

void UIDevice::CreateUI(GtkWidget* grid, int row)
{
  assert(mDevice);
  Source* source = mDevice->mSource;
  assert(source);

  int deviceID = mDevice->mIDInt;

  UIState uiState;
  uiState.mText = mFriendlyName;
  mDevice->GetState(uiState);

  {
    GtkWidget* button = gtk_toggle_button_new_with_label(uiState.mText.c_str());
    g_signal_connect(button, "clicked", G_CALLBACK(device_toggle), gpointer(deviceID));
    gtk_grid_attach(GTK_GRID(grid), button, 0, row, 1, 1);
    mButton = button;
  }

  {
    GtkWidget* slider = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, uiState.mMin, uiState.mMax, uiState.mStep);
    gtk_scale_set_value_pos(GTK_SCALE(slider), GTK_POS_RIGHT);
    gtk_widget_set_size_request(slider, SliderWidth, SliderHeight);
    g_signal_connect(slider, "value-changed", G_CALLBACK(device_setvalue), gpointer(deviceID));
    gtk_grid_attach(GTK_GRID(grid), slider, 1, row, 1, 1);
    mSlider = slider;
  }

  WriteStateToUI(uiState);
}

void UIDevice::AttachUI(GtkWidget* button, GtkWidget* slider)
{
  assert(mDevice);
  Source* source = mDevice->mSource;
  assert(source);

  int deviceID = mDevice->mIDInt;

  UIState uiState;
  uiState.mText = mFriendlyName;
  mDevice->GetState(uiState);

  {
    assert(button);
    gtk_button_set_label(GTK_BUTTON(button), uiState.mText.c_str());
    g_signal_connect(button, "clicked", G_CALLBACK(device_toggle), gpointer(deviceID));
    mButton = button;
  }

  {
    assert(slider);

    #if 1
    // idk if this is enough to update the range, it certainly doesn't set the step
    // gtk_scale_new_with_range() calls: adj = gtk_adjustment_new (min, min, max, step, 10 * step, 0);
    gtk_range_set_range(GTK_RANGE(slider), uiState.mMin, uiState.mMax);
    #else
    GtkWidget* slider = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, uiState.mMin, uiState.mMax, uiState.mStep);
    #endif

    gtk_widget_set_size_request(slider, SliderWidth, SliderHeight);
    g_signal_connect(slider, "value-changed", G_CALLBACK(device_setvalue), gpointer(deviceID));
    mSlider = slider;
  }

  WriteStateToUI(uiState);
}

void UIDevice::ReadStateFromUI(UIState& uiState)
{
  uiState.mEnableButtonPressed = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(mButton));
  uiState.mValueButtonEnabled = gtk_widget_get_sensitive(mSlider);
  uiState.mValue = gtk_range_get_value(GTK_RANGE(mSlider));
}

void UIDevice::SetRefreshing(bool refreshing)
{
  mRefreshing = refreshing;
}

void UIDevice::WriteStateToUI(const UIState& uiState, bool isRefresh)
{
  if (!isRefresh)
  {
    // if this message isn't from the refresh system (it's from the ui)
    // and refresh in progress, mark to ignore the refresh data when it comes in
    if (mRefreshing)
      mChangedSinceRefresh = true;
  }
  else
  {
    // else if it is a refresh, and it's stale data
    if (mChangedSinceRefresh)
    {
      // clear the flag and abort
      mChangedSinceRefresh = false;
      return;
    }
  }

  gInCallback = true;
  gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(mButton), uiState.mEnableButtonPressed);
  gtk_widget_set_sensitive(mSlider, uiState.mValueButtonEnabled);
  gtk_range_set_value(GTK_RANGE(mSlider), uiState.mValue);
  gInCallback = false;
}

void UIDevice::device_common(GtkWidget *widget, gpointer data, Event event)
{
  if (gInCallback)
    return;

  UIDevice* enabledDevice = FindDeviceForID((int)data);
  assert(enabledDevice);

  Device* device = enabledDevice->mDevice;
  Source* source = device->mSource;

  // read widget states
  UIState uiState;
  enabledDevice->ReadStateFromUI(uiState);

  // update device state
  switch(event)
  {
  case Event::EnableClicked:
    device->EnabledClicked(uiState);
    break;

  case Event::ValueChanged:
    device->ValueChanged(uiState);
    break;
  }

  // update widget states
  enabledDevice->WriteStateToUI(uiState);
}

void UIDevice::device_toggle(GtkWidget *widget, gpointer data)
{
  device_common(widget, data, Event::EnableClicked);
}

void UIDevice::device_setvalue(GtkWidget* widget, gpointer data)
{
  float value = gtk_range_get_value(GTK_RANGE(widget));
  printf("device_setvalue(%d) %.02f (%d)\n", (int)data, value, gInCallback);

  device_common(widget, data, Event::ValueChanged);
}
