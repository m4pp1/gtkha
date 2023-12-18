// needs apt package: libgtk-3-dev libcurl4-openssl-dev (since i use openssl)
//
// gtk
// - https://docs.gtk.org/gtk3/getting_started.html
// - ToggleButton: https://python-gtk-3-tutorial.readthedocs.io/en/latest/button_widgets.html

#include <gtk/gtk.h>
#include <assert.h>
#include <string>
#include <map>
//#include "curl.h"
#include "json.h"
#include "hue.h"
#include "nest.h"
#include "ConfigFile.h"
//#include "crc32.h"

ConfigFile gConfig("gtkha.ini");
Curl gCurl;
std::vector<Source*> gSources;
static bool gInCallback = false;

// TODO: move to own file
struct EnabledDevice
{
  EnabledDevice(Device* device)
    : mDevice(device)
  {
  }
  ~EnabledDevice()
  {
    //delete mDevice; << can't do this here due to copy ctor use during add
  }

  // TODO: probably move activate() code in here

  void ReadStateFromUI(Source::UIState& uiState)
  {
    uiState.mEnableButtonPressed = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(mButton));
    uiState.mValueButtonEnabled = gtk_widget_get_sensitive(mSlider);
    uiState.mValue = gtk_range_get_value(GTK_RANGE(mSlider));
  }

  void WriteStateToUI(const Source::UIState& uiState)
  {
    gInCallback = true;
    gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(mButton), uiState.mEnableButtonPressed);
    gtk_widget_set_sensitive(mSlider, uiState.mValueButtonEnabled);
    gtk_range_set_value(GTK_RANGE(mSlider), uiState.mValue);
    gInCallback = false;
  }

  Device* mDevice;

  // TODO: store these as the derived types
  GtkWidget* mButton = nullptr;
  GtkWidget* mSlider = nullptr;
};
std::vector<EnabledDevice> gEnabledDevices;

void AddSources()
{
  gSources.push_back(new HueSource(gConfig, gCurl));
  gSources.push_back(new NestSource(gConfig, gCurl));
}

void InitEnabledDevices()
{
  for(Source* source : gSources)
  {
    // populate the device list for this source
    std::vector<Device*> devices;
    source->Populate(devices);

    for(Device* device : devices)
    {
      bool isEnabled = source->IsEnabled(device->mName);

      printf("%d %s %s: %d %.02f %s\n", 
        device->mIDInt, device->mIDStr.c_str(), device->mName.c_str(), 
        device->mEnabled, device->mValue,
        isEnabled ? "[enabled]" : "");

      if (isEnabled)
        gEnabledDevices.push_back(EnabledDevice(device));
      else
        delete device;
    }
  }
}

EnabledDevice* FindDeviceForID(int id)
{
  for(EnabledDevice& enabledDevice : gEnabledDevices)
    if (enabledDevice.mDevice->mIDInt == id)
      return &enabledDevice;
  return nullptr;
}

void RefreshEnabledDevices()
{
  for(Source* source : gSources)
  {
    // populate the device list for this source
    std::vector<Device*> newDevices;
    source->Populate(newDevices);

    for(Device* newDevice : newDevices)
    {
      // if this is a known device
      if (EnabledDevice* oldEnabledDevice = FindDeviceForID(newDevice->mIDInt))
      {
        // tell the source to update the devices state from the new state
        Device* oldDevice = oldEnabledDevice->mDevice;
        source->UpdateState(*newDevice, *oldDevice);

        // re-fetch the ui state
        Source::UIState uiState;
        uiState.mText = oldDevice->mName;
        source->GetState(*oldDevice, uiState);

        // apply it
        oldEnabledDevice->WriteStateToUI(uiState);
      }

      // delete the temp device
      delete newDevice;
    }
  }  
}

void FreeEnabledDevices()
{
  for(EnabledDevice& enabledDevice : gEnabledDevices)
    delete enabledDevice.mDevice;

  gEnabledDevices.clear();
}


enum class Event
{
  EnableClicked,
  ValueChanged,
};

static void device_common(GtkWidget *widget, gpointer data, Event event)
{
  if (gInCallback)
    return;

  EnabledDevice* enabledDevice = FindDeviceForID((int)data);
  assert(enabledDevice);

  Device* device = enabledDevice->mDevice;
  Source* source = device->mSource;

  // read widget states
  Source::UIState uiState;
  enabledDevice->ReadStateFromUI(uiState);

  // update device state
  switch(event)
  {
  case Event::EnableClicked:
    source->EnabledClicked(*device, uiState);
    break;

  case Event::ValueChanged:
    source->ValueChanged(*device, uiState);
    break;
  }

  // update widget states
  enabledDevice->WriteStateToUI(uiState);
}

static void device_toggle(GtkWidget *widget, gpointer data)
{
  device_common(widget, data, Event::EnableClicked);
}

static void device_setvalue(GtkWidget* widget, gpointer data)
{
  device_common(widget, data, Event::ValueChanged);
}

static void refresh_devices(GtkWidget* widget, gpointer data)
{
  RefreshEnabledDevices();
}

//
//
//

static void
activate (GtkApplication* app,
          gpointer        user_data)
{
  const int SliderWidth = 200;

  printf("activate\n");

  GtkWidget *window = gtk_application_window_new (app);
  gtk_window_set_title (GTK_WINDOW (window), "Window");
  gtk_window_set_default_size (GTK_WINDOW (window), 400, 200);

  GtkWidget *grid = gtk_grid_new();
  gtk_container_add(GTK_CONTAINER(window), grid);

  int row = 0;
  for(EnabledDevice& enabledDevice : gEnabledDevices)
  {
    Device* device = enabledDevice.mDevice;
    assert(device);

    Source* source = device->mSource;
    assert(source);

    int deviceID = device->mIDInt;

    Source::UIState uiState;
    uiState.mText = device->mName;
    source->GetState(*device, uiState);

    {
      GtkWidget* button = gtk_toggle_button_new_with_label(uiState.mText.c_str());
      //gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(button), uiState.mEnableButtonPressed);
      g_signal_connect(button, "clicked", G_CALLBACK(device_toggle), gpointer(deviceID));
      gtk_grid_attach(GTK_GRID(grid), button, 0, row, 1, 1);
      enabledDevice.mButton = button;
    }

    {
      GtkWidget* slider = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, uiState.mMin, uiState.mMax, uiState.mStep);
      gtk_widget_set_size_request(slider, SliderWidth, 1);
      //gtk_range_set_value(GTK_RANGE(slider), device->mValue);
      //gtk_widget_set_sensitive(slider, uiState.mValueButtonEnabled);
      g_signal_connect(slider, "value-changed", G_CALLBACK(device_setvalue), gpointer(deviceID));
      gtk_grid_attach(GTK_GRID(grid), slider, 1, row, 1, 1);
      enabledDevice.mSlider = slider;
    }

    enabledDevice.WriteStateToUI(uiState);

    row++;
  }

  {
    GtkWidget* button = gtk_toggle_button_new_with_label("refresh");
    g_signal_connect(button, "clicked", G_CALLBACK(refresh_devices), nullptr);
    gtk_grid_attach(GTK_GRID(grid), button, 0, row, 1, 1);
  }

  gtk_widget_show_all (window);
}

int
main (int    argc,
      char **argv)
{
  AddSources();
  InitEnabledDevices();

  //Hue::Init(gConfig);
  //Nest::Init(gConfig, gCurl);

#if 0
  //CurlDemo();
  //DecodeLights();
  //DecodeNests();

  return 0;
#else
  GtkApplication *app;
  int status;

  app = gtk_application_new ("org.gtk.example", G_APPLICATION_FLAGS_NONE);
  g_signal_connect (app, "activate", G_CALLBACK (activate), NULL);
  status = g_application_run (G_APPLICATION (app), argc, argv);
  g_object_unref (app);

  return status;
  #endif
}
