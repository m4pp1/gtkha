// needs apt package: libgtk-3-dev libcurl4-openssl-dev (since i use openssl)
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
#include "ConfigFile.h"
#include "uidevice.h"
#include "worker.h"

ConfigFile gConfig("gtkha.ini");
Curl gCurl;
std::vector<Source*> gSources;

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
        gEnabledDevices.push_back(UIDevice(device));
      else
        delete device;
    }
  }
}

#if 1
struct RefreshMessage : Message
{
  virtual MessageHandler* GetHandler() override;
  virtual bool ContentsCompatible(const Message& other) const override { return true; }
};

class RefreshHandler : public MessageHandler
{
public:
  void Queue()
  {
    printf("refresh queued\n");
    Worker::QueueMessage(new RefreshMessage);
  }

  struct RefreshData
  {
    std::vector<Device*> mNewDevices;
  } *mRefreshData = nullptr;
  std::mutex mRefreshMutex;

  virtual bool HandleMessage(std::shared_ptr<Message> message)
  {
    printf("refresh started\n");
    std::lock_guard<std::mutex> lock(mRefreshMutex);

    RefreshData* refreshData = new RefreshData;

    for(Source* source : gSources)
    {
      // populate the device list for this source
      source->Populate(refreshData->mNewDevices);

      mRefreshData = refreshData; // TODO: lock
    }  
    printf("refresh finished\n");

    return true;
  }

  void Tick()
  {
    std::lock_guard<std::mutex> lock(mRefreshMutex);
    if (mRefreshData) // TODO: lock
    {
      printf("refresh applying\n");

      for(Device* newDevice : mRefreshData->mNewDevices)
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

      delete mRefreshData;
      mRefreshData = nullptr;
      printf("refresh applied\n");
    }
  }
} gRefreshHandler;

MessageHandler* RefreshMessage::GetHandler()
{
  return &gRefreshHandler;
}
#else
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
  }  
}
#endif

void FreeEnabledDevices()
{
  for(UIDevice& enabledDevice : gEnabledDevices)
    delete enabledDevice.mDevice;

  gEnabledDevices.clear();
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
  printf("timer\n");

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

  GtkWidget *grid = gtk_grid_new();
  gtk_container_add(GTK_CONTAINER(window), grid);

  int row = 0;
  for(UIDevice& enabledDevice : gEnabledDevices)
  {
    enabledDevice.CreateUI(grid, row);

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
