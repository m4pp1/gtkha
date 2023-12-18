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

void FreeEnabledDevices()
{
  for(EnabledDevice& enabledDevice : gEnabledDevices)
    delete enabledDevice.mDevice;

  gEnabledDevices.clear();
}


#if 0
void DecodeLights()
{
  std::vector<Hue::Light> lights;
  Hue::PopulateLights(gCurl, lights);
  //Hue::PopulateGroups(gCurl, lights);

  for(const Hue::Light& light : lights)
  {
    const char* type = (light.mType == Hue::LightData::Type_LightGroup) ? "group" : "light";
    printf("%s %s state %d brightness %.02f\n", type, light.mName, light.mIsOn, light.mBrightness);
  }
}

void DecodeNests()
{
  std::vector<Nest::Thermostat> nests;
  Nest::PopulateState(gCurl, nests);
}

//
//
//

struct Sensor
{
  GtkWidget* mButton;
  GtkWidget* mSlider;
};

//
//
//

std::map<int, Sensor> gLightData;

static void light_toggle(GtkWidget *widget, gpointer data)
{
  int lightID = (int)data;
  Sensor& sensor = gLightData[lightID];

  bool newState = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(sensor.mButton));
  //printf("toggle light id %d button %p state %d -> %d\n", lightID, button, oldState, newState);
  Hue::SetLightState(gCurl, lightID, newState);

  gtk_widget_set_sensitive(sensor.mSlider, newState);
}

static void light_setvalue(GtkRange* widget, gpointer data)
{
  int lightID = (int)data;
  Sensor& sensor = gLightData[lightID];
  float value = gtk_range_get_value(GTK_RANGE(sensor.mSlider));

  //printf("light %d level %.02f\n", lightID, value);
  Hue::SetLightBrightness(gCurl, lightID, value);
}

//
//
//

const float TempMin = 9.0f;
const float TempMax = 20.0f;
const float TempStep = 1.0f;

struct NestSensor : Sensor
{
  std::string mDeviceID;
  float mCurrent;
};

std::map<int, NestSensor> gNestData;
static bool gInSetValue;

static void nest_toggle(GtkWidget *widget, gpointer data)
{
  if (gInSetValue)
    return;

  NestSensor& sensor = gNestData[(int)data];

  bool newState = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(sensor.mButton));
  float newValue = newState ? TempMax : TempMin;
  gtk_range_set_value(GTK_RANGE(sensor.mSlider), newValue);

  Nest::SetTarget(gCurl, sensor.mDeviceID.c_str(), newValue);
}

static void nest_setvalue(GtkRange* widget, gpointer data)
{
  NestSensor& sensor = gNestData[(int)data];
  float newValue = gtk_range_get_value(GTK_RANGE(sensor.mSlider));

  bool isOn = (newValue > sensor.mCurrent);

  gInSetValue = true;
  gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(sensor.mButton), isOn);
  gInSetValue = false;

  Nest::SetTarget(gCurl, sensor.mDeviceID.c_str(), newValue);
}
#else
static EnabledDevice* FindDeviceForID(int id)
{
  for(EnabledDevice& enabledDevice : gEnabledDevices)
    if (enabledDevice.mDevice->mIDInt == id)
      return &enabledDevice;
  assert(false);
  return nullptr;
}

static bool gInCallback = false;

enum class Event
{
  EnableChanged,
  ValueChanged,
};

static void device_common(GtkWidget *widget, gpointer data, Event event)
{
  if (gInCallback)
    return;

  EnabledDevice* enabledDevice = FindDeviceForID((int)data);
  Device* device = enabledDevice->mDevice;
  Source* source = device->mSource;

  // read widget states
  bool isEnabled = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(enabledDevice->mButton));
  float value = gtk_range_get_value(GTK_RANGE(enabledDevice->mSlider));

  // update device state
  switch(event)
  {
  case Event::EnableChanged:
    source->Cmd_SetEnabled(*device, isEnabled);
    device->mEnabled = isEnabled;
    break;

  case Event::ValueChanged:
    source->Cmd_SetValue(*device, value);
    device->mValue = value;
    break;
  }

  // update UIState
  Source::UIState uiState;
  uiState.mEnableButtonPressed = isEnabled;
  uiState.mValueButtonEnabled = gtk_widget_get_sensitive(enabledDevice->mSlider);
  uiState.mValue = device->mValue;
  switch(event)
  {
  case Event::EnableChanged:
    source->UI_ClickEnabled(*device, uiState);
    break;
  case Event::ValueChanged:
    source->UI_SetValue(*device, uiState);
    break;
  }

  // update widget states
  gInCallback = true;
  gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(enabledDevice->mButton), uiState.mEnableButtonPressed);
  gtk_widget_set_sensitive(enabledDevice->mSlider, uiState.mValueButtonEnabled);
  gtk_range_set_value(GTK_RANGE(enabledDevice->mSlider), uiState.mValue);
  gInCallback = false;
}

static void device_toggle(GtkWidget *widget, gpointer data)
{
  device_common(widget, data, Event::EnableChanged);
}

// TODO: this is pretty much the same as above. add enum EventType and call common function
static void device_setvalue(GtkWidget* widget, gpointer data)
{
  device_common(widget, data, Event::ValueChanged);
}
#endif

//
//
//

static void
activate (GtkApplication* app,
          gpointer        user_data)
{
  const int SliderWidth = 200;

  GtkWidget *window;

  window = gtk_application_window_new (app);
  gtk_window_set_title (GTK_WINDOW (window), "Window");
  gtk_window_set_default_size (GTK_WINDOW (window), 400, 200);

  GtkWidget *grid = gtk_grid_new();
  gtk_container_add(GTK_CONTAINER(window), grid);

#if 1
  printf("activate\n");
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
    source->UI_GetState(*device, uiState);

    {
      GtkWidget* button = gtk_toggle_button_new_with_label(uiState.mText.c_str());
      gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(button), uiState.mEnableButtonPressed);
      g_signal_connect(button, "clicked", G_CALLBACK(device_toggle), gpointer(deviceID));
      gtk_grid_attach(GTK_GRID(grid), button, 0, row, 1, 1);
      enabledDevice.mButton = button;
    }

    {
      GtkWidget* slider = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, uiState.mMin, uiState.mMax, uiState.mStep);
      gtk_widget_set_size_request(slider, SliderWidth, 1);
      gtk_range_set_value(GTK_RANGE(slider), device->mValue);
      gtk_widget_set_sensitive(slider, uiState.mValueButtonEnabled);
      g_signal_connect(slider, "value-changed", G_CALLBACK(device_setvalue), gpointer(deviceID));
      gtk_grid_attach(GTK_GRID(grid), slider, 1, row, 1, 1);
      enabledDevice.mSlider = slider;
    }

    row++;
  }
#else
  // hue lights
  std::vector<Hue::Light> lights;
  Hue::PopulateLights(gCurl, lights);

  int row = 0;
  for(const Hue::Light& light : lights)
  {
    Sensor sensor;

    {
      GtkWidget* button = gtk_toggle_button_new_with_label(light.mName);
      gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(button), light.mIsOn);
      g_signal_connect(button, "clicked", G_CALLBACK(light_toggle), gpointer(light.mID));
      gtk_grid_attach(GTK_GRID(grid), button, 0, row, 1, 1);
      sensor.mButton = button;
    }

    {
      GtkWidget* slider = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0, 1.0f, 0.1f);
      gtk_widget_set_size_request(slider, SliderWidth, 1);
      gtk_range_set_value(GTK_RANGE(slider), light.mBrightness);
      gtk_widget_set_sensitive(slider, light.mIsOn);
      g_signal_connect(slider, "value-changed", G_CALLBACK(light_setvalue), gpointer(light.mID));
      gtk_grid_attach(GTK_GRID(grid), slider, 1, row, 1, 1);
      sensor.mSlider = slider;
    }

    gLightData[light.mID] = sensor;
    row++;
  }

  // nest thermostats
  std::vector<Nest::Thermostat> thermostats;
  Nest::PopulateState(gCurl, thermostats);

  for(const Nest::Thermostat& thermostat : thermostats)
  {
    const bool isOn = thermostat.mTarget > thermostat.mCurrent;
    NestSensor sensor;
    sensor.mCurrent = thermostat.mCurrent;
    sensor.mDeviceID = thermostat.mID;

    printf("%s [%s]: curr:%.02f target:%.02f on:%d\n", 
      thermostat.mID, thermostat.mName, thermostat.mCurrent, thermostat.mTarget, isOn);

    int id = crc32_bitwise(thermostat.mID, strlen(thermostat.mID));

    {
      char text[512];
      sprintf(text, "%s (%d)", thermostat.mName, (int)thermostat.mCurrent);

      GtkWidget* button = gtk_toggle_button_new_with_label(text);
      gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(button), isOn);
      g_signal_connect(button, "clicked", G_CALLBACK(nest_toggle), gpointer(id));
      gtk_grid_attach(GTK_GRID(grid), button, 0, row, 1, 1);
      sensor.mButton = button;
    }

    {
      GtkWidget* slider = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, TempMin, TempMax, TempStep);
      gtk_widget_set_size_request(slider, SliderWidth, 1);
      gtk_range_set_value(GTK_RANGE(slider), thermostat.mTarget);
      //gtk_widget_set_sensitive(slider, light.mIsOn);
      g_signal_connect(slider, "value-changed", G_CALLBACK(nest_setvalue), gpointer(id));
      gtk_grid_attach(GTK_GRID(grid), slider, 1, row, 1, 1);
      sensor.mSlider = slider;
    }

    gNestData[id] = sensor;
    row++;
  }
#endif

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
