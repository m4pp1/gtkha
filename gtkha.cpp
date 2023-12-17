// needs apt package: libgtk-3-dev libcurl4-openssl-dev (since i use openssl)
//
// gtk
// - https://docs.gtk.org/gtk3/getting_started.html
// - ToggleButton: https://python-gtk-3-tutorial.readthedocs.io/en/latest/button_widgets.html

#include <gtk/gtk.h>
#include <assert.h>
#include <string>
#include <map>
#include "curl.h"
#include "json.h"
#include "hue.h"
#include "nest.h"
#include "ConfigFile.h"

ConfigFile gConfig("gtkha.ini");
Curl gCurl;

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
  Nest::PopulateState(gConfig, gCurl, nests);
}

static void
print_hello (GtkWidget *widget,
             gpointer   data)
{
  g_print ("Hello World %d\n", data);

  int i = (int)data;
  int light = i / 256;
  int state = i % 256;

  Hue::SetLightState(gCurl, light, state);
}

std::map<int, GtkWidget*> gLightIDToButton;
std::map<int, GtkWidget*> gLightIDToSlider;
static void light_toggle(GtkWidget *widget, gpointer data)
{
  int lightID = (int)data;
  GtkWidget* button = gLightIDToButton[lightID];

  bool newState = gtk_toggle_button_get_active(GTK_TOGGLE_BUTTON(button));
  //printf("toggle light id %d button %p state %d -> %d\n", lightID, button, oldState, newState);
  Hue::SetLightState(gCurl, lightID, newState);

  GtkWidget* slider = gLightIDToSlider[lightID];
  gtk_widget_set_sensitive(slider, newState);
}

static void light_setvalue(GtkRange* widget, gpointer data)
{
  int lightID = (int)data;
  GtkWidget* slider = gLightIDToSlider[lightID];
  float value = gtk_range_get_value(GTK_RANGE(slider));

  //printf("light %d level %.02f\n", lightID, value);
  Hue::SetLightBrightness(gCurl, lightID, value);
}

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

  // hue lights
  std::vector<Hue::Light> lights;
  Hue::PopulateLights(gCurl, lights);

  int row = 0;
  for(const Hue::Light& light : lights)
  {
    {
      GtkWidget* button = gtk_toggle_button_new_with_label(light.mName);
      gLightIDToButton[light.mID] = button;
      gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(button), light.mIsOn);
      g_signal_connect(button, "clicked", G_CALLBACK(light_toggle), gpointer(light.mID));
      gtk_grid_attach(GTK_GRID(grid), button, 0, row, 1, 1);
    }

    {
      GtkWidget* slider = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, 0, 1.0f, 0.1f);
      gLightIDToSlider[light.mID] = slider;
      gtk_widget_set_size_request(slider, SliderWidth, 1);
      gtk_range_set_value(GTK_RANGE(slider), light.mBrightness);
      gtk_widget_set_sensitive(slider, light.mIsOn);
      g_signal_connect(slider, "value-changed", G_CALLBACK(light_setvalue), gpointer(light.mID));
      gtk_grid_attach(GTK_GRID(grid), slider, 1, row, 1, 1);
    }

    row++;
  }

  // nest thermostats
  const float TempMin = 9.0f;
  const float TempMax = 20.0f;
  const float TempStep = 1.0f;

  std::vector<Nest::Thermostat> thermostats;
  Nest::PopulateState(gConfig, gCurl, thermostats);

  for(const Nest::Thermostat& thermostat : thermostats)
  {
    const bool isOn = thermostat.mTarget > thermostat.mCurrent;

    printf("%s [%s]: curr:%.02f target:%.02f\n", 
      thermostat.mID, thermostat.mName, thermostat.mCurrent, thermostat.mTarget);

    {
      GtkWidget* button = gtk_toggle_button_new_with_label(thermostat.mName);
      //gLightIDToButton[light.mID] = button;
      gtk_toggle_button_set_active(GTK_TOGGLE_BUTTON(button), isOn);
      //g_signal_connect(button, "clicked", G_CALLBACK(light_toggle), gpointer(light.mID));
      gtk_grid_attach(GTK_GRID(grid), button, 0, row, 1, 1);
    }

    {
      GtkWidget* slider = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, TempMin, TempMax, TempStep);
      //gLightIDToSlider[light.mID] = slider;
      gtk_widget_set_size_request(slider, SliderWidth, 1);
      gtk_range_set_value(GTK_RANGE(slider), thermostat.mCurrent);
      //gtk_widget_set_sensitive(slider, light.mIsOn);
      //g_signal_connect(slider, "value-changed", G_CALLBACK(light_setvalue), gpointer(light.mID));
      gtk_grid_attach(GTK_GRID(grid), slider, 1, row, 1, 1);
    }

    row++;
  }

  gtk_widget_show_all (window);
}

int
main (int    argc,
      char **argv)
{
  Hue::Init(gConfig);

#if 0
  //CurlDemo();
  //DecodeLights();
  DecodeNests();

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
