// needs apt package: 
// - libgtk-3-dev 
// - libcurl4-openssl-dev (since i use openssl)
// - libasound2-dev
//
// gtk
// - https://docs.gtk.org/gtk3/getting_started.html
// - ToggleButton: https://python-gtk-3-tutorial.readthedocs.io/en/latest/button_widgets.html

#include <gtk/gtk.h>
#include <assert.h>
#include <string>
#include <map>
#include "json.h"
#include "hue.h"
#include "nest.h"
#include "mixer.h"
#include "ConfigFile.h"
#include "uidevice.h"
#include "worker.h"

ConfigFile gConfig("gtkha.ini");
Curl gCurl;
std::vector<Source*> gSources;

//
//
//

void AddSources()
{
  gSources.push_back(new HueSource(gConfig, gCurl));
  //gSources.push_back(new NestSource(gConfig, gCurl));
  gSources.push_back(new MixerSource(gConfig, gCurl));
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
      bool isEnabled = 
        source->IsEnabled(device->mName) ||
        source->IsEnabled(device->mIDStr);

      printf("%d %s %s: %d %.02f %s\n", 
        device->mIDInt, device->mIDStr.c_str(), device->mName.c_str(), 
        device->mEnabled, device->mValue,
        isEnabled ? "[enabled]" : "");

      if (isEnabled)
        gEnabledDevices.push_back(UIDevice(device));
      else
        delete device;
    }
  }
}

void FreeEnabledDevices()
{
  for(UIDevice& enabledDevice : gEnabledDevices)
    delete enabledDevice.mDevice;

  gEnabledDevices.clear();
}

//
//
//

struct RefreshMessage : Message
{
  virtual MessageHandler* GetHandler() override;
  virtual bool ContentsCompatible(const Message& other) const override { return true; }
  virtual size_t GetSize() const override { return sizeof(*this); }
};

class RefreshHandler : public MessageHandler
{
public:
  void Queue()
  {
    #ifdef MESSAGE_DEBUG
    printf("refresh queued\n");
    #endif

    Worker::QueueMessage(new RefreshMessage);
  }

  struct Results
  {
    std::vector<Device*> mNewDevices;
  } *mResults = nullptr;
  std::mutex mResultsMutex;

  virtual bool HandleMessage(std::shared_ptr<Message> message)
  {
    #ifdef MESSAGE_DEBUG
    printf("refresh started\n");
    #endif

    Results* results = new Results;
    for(Source* source : gSources)
      source->Populate(results->mNewDevices);

    {
      std::lock_guard<std::mutex> lock(mResultsMutex);
      mResults = results;
    }

    #ifdef MESSAGE_DEBUG
    printf("refresh finished\n");
    #endif

    return true;
  }

  void Tick()
  {
    std::lock_guard<std::mutex> lock(mResultsMutex);
    if (mResults)
    {
      #ifdef MESSAGE_DEBUG
      printf("refresh applying\n");
      #endif

      for(Device* newDevice : mResults->mNewDevices)
      {
        // if this is a known device
        if (UIDevice* oldEnabledDevice = FindDeviceForID(newDevice->mIDInt))
        {
          // tell the source to update the devices state from the new state
          Device* oldDevice = oldEnabledDevice->mDevice;
          oldDevice->UpdateStateFrom(*newDevice);

          // re-fetch the ui state
          UIState uiState;
          uiState.mText = oldDevice->mName;
          oldDevice->GetState(uiState);

          // apply it
          oldEnabledDevice->WriteStateToUI(uiState);
        }

        // delete the temp device
        delete newDevice;
      }

      delete mResults;
      mResults = nullptr;

      #ifdef MESSAGE_DEBUG
      printf("refresh applied\n");
      #endif
    }
  }
} gRefreshHandler;

MessageHandler* RefreshMessage::GetHandler()
{
  return &gRefreshHandler;
}

static void refresh_devices(GtkWidget* widget, gpointer data)
{
#if 1
  gRefreshHandler.Queue();
#else
  RefreshEnabledDevices();
#endif
}

//
//
//

static gboolean timer_update(gpointer data)
{
  #ifdef MESSAGE_DEBUG
  printf("timer\n");
  #endif

  gRefreshHandler.Tick();

  bool continueTimer = true;
  return continueTimer;
}

static void activate (GtkApplication* app, gpointer user_data)
{
  printf("activate\n");

  GtkWidget *window = gtk_application_window_new (app);
  gtk_window_set_title (GTK_WINDOW (window), "Window");
  gtk_window_set_default_size (GTK_WINDOW (window), 400, 200);

  const char* css = "scale slider { min-width: 25px; }"; // min-height: 20px;
  GtkCssProvider* provider = gtk_css_provider_new();//gtk_css_provider_load_from_path(provider, "gtktut01.css", NULL);
  gboolean ok = gtk_css_provider_load_from_data(provider, css, strlen(css), nullptr);

  GtkWidget *grid = gtk_grid_new();
  gtk_container_add(GTK_CONTAINER(window), grid);

  int row = 0;
  for(UIDevice& enabledDevice : gEnabledDevices)
  {
    enabledDevice.CreateUI(grid, row);

    GtkStyleContext* context = gtk_widget_get_style_context(GTK_WIDGET(enabledDevice.mSlider));
    gtk_style_context_add_provider(context, GTK_STYLE_PROVIDER(provider), GTK_STYLE_PROVIDER_PRIORITY_USER);

    row++;
  }

  {
    GtkWidget* button = gtk_toggle_button_new_with_label("refresh");
    g_signal_connect(button, "clicked", G_CALLBACK(refresh_devices), nullptr);
    gtk_grid_attach(GTK_GRID(grid), button, 0, row, 1, 1);
  }


  gtk_widget_show_all (window);

  g_timeout_add_seconds(1, timer_update, nullptr);
}

int main (int argc,char** argv)
{
  Worker gWorker;

  //return AlsaTest();

  AddSources();
  InitEnabledDevices();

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
