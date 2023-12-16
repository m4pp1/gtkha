// needs apt package: libgtk-3-dev libcurl4-openssl-dev (since i use openssl)
//
// gtk
// - https://docs.gtk.org/gtk3/getting_started.html
// - ToggleButton: https://python-gtk-3-tutorial.readthedocs.io/en/latest/button_widgets.html

#include <gtk/gtk.h>
#include <assert.h>
//#include <string.h>
#include <string>
#include "curl.h"
#include "json.h"
#include "hue.h"
#include "ConfigFile.h"

Curl gCurl;

void DecodeLights()
{
  std::vector<Hue::Light> lights;
  Hue::PopulateLights(gCurl, lights);

  for(const Hue::Light& light : lights)
  {
    const char* type = (light.mType == Hue::LightData::Type_LightGroup) ? "group" : "light";
    printf("%s %s state %d brightness %.02f\n", type, light.mName, light.mIsOn, light.mBrightness);
  }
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

static void
activate (GtkApplication* app,
          gpointer        user_data)
{
  GtkWidget *window;

  window = gtk_application_window_new (app);
  gtk_window_set_title (GTK_WINDOW (window), "Window");
  gtk_window_set_default_size (GTK_WINDOW (window), 200, 200);

#if 0
  GtkWidget *button_box = gtk_button_box_new (GTK_ORIENTATION_HORIZONTAL);
  gtk_container_add (GTK_CONTAINER (window), button_box);

  {
    GtkWidget *button = gtk_button_new_with_label ("Hello World");
    g_signal_connect (button, "clicked", G_CALLBACK (print_hello), NULL);
    g_signal_connect_swapped (button, "clicked", G_CALLBACK (gtk_widget_destroy), window);
    gtk_container_add (GTK_CONTAINER (button_box), button);
  }

  {
    GtkWidget *button = gtk_button_new_with_label ("Hello Again");
    g_signal_connect (button, "clicked", G_CALLBACK (print_hello), NULL);
    g_signal_connect_swapped (button, "clicked", G_CALLBACK (gtk_widget_destroy), window);
    gtk_container_add (GTK_CONTAINER (button_box), button);
  }
#elif 0
  GtkWidget *grid = gtk_grid_new();
  gtk_container_add(GTK_CONTAINER(window), grid);

  for(int i = 0; i < 3; i++)
  {
    GtkWidget* button;
    char text[256];

    sprintf(text,"%d on", i);
    button = gtk_button_new_with_label(text);
    g_signal_connect(button, "clicked", G_CALLBACK(print_hello), gpointer(i * 256 + 1));
    gtk_grid_attach(GTK_GRID(grid), button, 0, i, 1, 1);

    sprintf(text,"%d off", i);
    button = gtk_button_new_with_label(text);
    g_signal_connect(button, "clicked", G_CALLBACK(print_hello), gpointer(i * 256 + 0));
    gtk_grid_attach(GTK_GRID(grid), button, 1, i, 1, 1);
  }
#else
  std::vector<Hue::Light> lights;
  Hue::PopulateLights(gCurl, lights);

  GtkWidget *grid = gtk_grid_new();
  gtk_container_add(GTK_CONTAINER(window), grid);

  int row = 0;
  for(const Hue::Light& light : lights)
  {
    GtkWidget* button;
    char text[256];

    sprintf(text,"%s on", light.mName);
    button = gtk_button_new_with_label(text);
    g_signal_connect(button, "clicked", G_CALLBACK(print_hello), gpointer(light.mID * 256 + 1));
    gtk_grid_attach(GTK_GRID(grid), button, 0, row, 1, 1);

    sprintf(text,"%s off", light.mName);
    button = gtk_button_new_with_label(text);
    g_signal_connect(button, "clicked", G_CALLBACK(print_hello), gpointer(light.mID * 256 + 0));
    gtk_grid_attach(GTK_GRID(grid), button, 1, row, 1, 1);

    row++;
  }
#endif

  gtk_widget_show_all (window);
}

int
main (int    argc,
      char **argv)
{
#if 0
  //CurlDemo();
  DecodeLights();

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

