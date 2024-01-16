// to build, needs apt packages:
// - build-essential: for gcc etc
// - gtk:  libgtk-3-dev 
// - curl: libcurl4-openssl-dev (since i use openssl)
// - alsa: libasound2-dev
// - mpd:  libmpdclient-dev
// 
// gtk
// - https://docs.gtk.org/gtk3/getting_started.html
// - ToggleButton: https://python-gtk-3-tutorial.readthedocs.io/en/latest/button_widgets.html
//
// wsl
// - install wsl2
// - gwsl (from Store) will give you x. it also has pulseaudio integrated - sound works in some apps, but i can't get mpd to use it
// - install vscode (from .deb file)
// - to debug: install gdb from apt and ensure .vscode/settings.json exists to set the cwd

#include "common.h"
#include <gtk/gtk.h>
#include <gdk/gdk.h> // for GTK_CHECK_CAST?
#include "util/jsonbuf.h"
#include "util/ConfigFile.h"
#include "sources/hue.h"
#include "sources/nest.h"
#include "sources/alsa.h"
#include "uidevice.h"
#include "worker.h"
#include "mpd/mpd.h"
#include "mpd/chooser.h"
#include "toggles.h"
#include "buttons.h"
#include "refresh.h"

//#define NEW_UI
#define MULTI_PAGE

//#define DEBUG_NARROW_WINDOW

const char* WindowTitle = "Another Home Assistant";

ConfigFile gConfig("gtkha.ini");
Curl gCurl;
std::vector<Source*> gSources;
MPD gMPD;
Chooser gChooser(gMPD);
Toggles gToggles;
Buttons gButtons;
GtkWidget* gClockLabel;

//
//
//

void AddSources()
{
  JsonBuf jsonBuf;

  gSources.push_back(new HueSource(gConfig));
  gSources.push_back(new NestSource(gConfig));
  gSources.push_back(new AlsaSource(gConfig));
  gSources.push_back(new MPDSource(gConfig, gMPD));

  gRefreshHandler.mSources = &gSources;
}

void ListDevices()
{
  JsonBuf jsonBuf;
  WorkerData workerData(jsonBuf, gCurl);

  for(Source* source : gSources)
  {
    std::vector<Device*> devices;
    source->Worker_Populate(workerData, devices);

    for(Device* device : devices)
    {
      printf("%d iniID:%s/sourceID:%s/pretty:%s: %d %.02f\n", 
        device->mIDInt, device->mIniID.c_str(), device->mSourceID.c_str(), device->mPrettyName.c_str(), 
        device->mEnabled, device->mValue);
    }
  }
  return;
}

#if !defined(NEW_UI)
void CraeteUIDeviceFromDevice(
  Device* device, MessageHandler* handler,  const bool manualTick,
  const std::string& id, const std::string& label, const Page page, const int col, 
  int& badID);

void InitEnabledDevices() // TODO: "enabled devices" are now referred to as "ui devices"
{
  int badID = 100;

  // Source-based uidevices
  for(Source* source : gSources)
  {
    // assumes LAZY_START
    const char* sectionName = source->GetName();
    if (const ConfigFile::Section* section = gConfig.GetSection(sectionName))
    {
      for(const ConfigFile::KeyValue& keyValue : section->m_keys)
      {
        const char* cKey = keyValue.m_key.c_str();
        assert(cKey);
        if (*cKey == '+')
        {
          int numChars = strlen(cKey);
          int col = 0;
          if (char* colStr = (char*)strrchr(cKey, ':'))
          {
            col = atoi(colStr + 1);
            numChars = (colStr - cKey);
          }

          std::string id(cKey + 1, numChars - 1);
          const std::string& label = 
            keyValue.m_value.size() ?
            keyValue.m_value :
            id;

          Device* device = source->CreateDevice();
          CraeteUIDeviceFromDevice(
            device, source, false, 
            id, label, source->GetPage(), col, 
            badID);
        }
      }
    }
  }

  // TODO: hopefully we can abstract this
  // code is really only here so we can call UIDevice::Static_AddUninitDevice()
	for(const ConfigFile::Section& section : gConfig.GetSections())
	{
		if (section.m_name == "toggle")
		{
			if (Toggle* toggle = gToggles.CreateDevice(section))
      {
        const Page page = GetPageByName(toggle->mPage.c_str());
        int col = 0; // TODO: resolve from section name or something similar

        CraeteUIDeviceFromDevice(
          toggle, &gToggles, true,
          toggle->mIniID, toggle->mIniID, 
          page, col, badID);
      }
		}
	}
}

void CraeteUIDeviceFromDevice(
  Device* device, MessageHandler* handler, const bool manualTick,
  const std::string& id, const std::string& label, const Page page, const int col, 
  int& badID)
{
    printf("adding device with id %s (%d)\n", id.c_str(), badID);
    device->mIDInt = badID++;
    device->mIniID = id;
    device->mColumn = col;
    device->mHandler = handler;

    UIDevice::Static_AddUninitDevice(device, manualTick, label, page);
}
#endif

//
//
//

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

  if (bool applyRefresh = gRefreshHandler.Tick())
  {
    // TODO: this really shouldn't be on the main thread
    UIDevice::Static_ManualTick(); // lolwut, how have i ended up with this on a low frequency tick anyway :P
  }

  gMPD.Tick();

  if (gClockLabel)
  {
    // alt, exec: date +"%a %d/%m/%Y %H:%M"
    time_t rawTime;
    time(&rawTime);
    struct tm* timeInfo = localtime(&rawTime);
    char* timeString = asctime(timeInfo);

    // https://docs.gtk.org/Pango/pango_markup.html
    char fmtTime[256];
    sprintf(fmtTime, "<big>%s</big>", timeString);

    gtk_label_set_markup(GTK_LABEL(gClockLabel), fmtTime);
  }

  bool continueTimer = true;
  return continueTimer;
}

//
//
//

static GtkCssProvider* activate_loadcss()
{
  const char* css = "scale slider { min-width: 40px; min-height: 40px; }";
  GtkCssProvider* provider = gtk_css_provider_new();//gtk_css_provider_load_from_path(provider, "gtktut01.css", NULL);
  gboolean ok = gtk_css_provider_load_from_data(provider, css, strlen(css), nullptr);
  return provider;
}

static void activate_sources(GtkWidget* box, GtkCssProvider* provider, Page page)
{
  GtkWidget* grid = gtk_grid_new();
  gtk_container_add(GTK_CONTAINER(box), grid);

  UIDevice::Static_CreateUIForPage(grid, provider, page);

  #if 0
  {
    GtkWidget* button = gtk_button_new_with_label("refresh");
    g_signal_connect(button, "clicked", G_CALLBACK(refresh_devices), nullptr);
    gtk_grid_attach(GTK_GRID(grid), button, 0, row, 1, 1);
  }
  #endif
}

gboolean key_pressed(GtkWidget* self, GdkEventKey* event, gpointer user_data)
{
  //printf("key pressed: %s %x (%d)\n", event->string, event->keyval, event->hardware_keycode);

  switch(event->keyval)
  {
  case GDK_KEY_AudioPause:
  case GDK_KEY_AudioPlay:
    gMPD.TogglePause();
    break;
  }

  return false;
}

static void activate_page(GtkWidget* window, GtkWidget* stack, GtkCssProvider* provider, Page page)
{
  const char* groupName = GetPageName(page);
  printf("add group %d\n", (int)page);

  // create a container
  GtkWidget* vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
  assert(vbox);

  // add contents
  activate_sources(vbox, provider, page); // TODO: rename activate_sources(), as it does more than that now
  gButtons.Attach(window, vbox, provider, groupName);

  if (page == Page::Play)
    gChooser.Attach(window, vbox, provider, true);

  // add vbox to stack
  gtk_stack_add_titled(GTK_STACK(stack), vbox, groupName, groupName);
}

static void activate(GtkApplication* app, gpointer user_data)
{
  printf("activate\n");

  // create window to fill workspace
  GdkRectangle workarea = {0};
  GdkMonitor* monitor = gdk_display_get_primary_monitor(gdk_display_get_default());
  if (monitor)
    gdk_monitor_get_workarea(monitor, &workarea);
  else
    workarea.width = 800, workarea.height = 444; // from pi
  #ifdef DEBUG_NARROW_WINDOW
  workarea.width -= 400;
  #endif

  GtkWidget *window = gtk_application_window_new(app);
  gtk_window_set_title (GTK_WINDOW(window), WindowTitle);
  gtk_window_set_default_size(GTK_WINDOW(window), workarea.width, workarea.height);

  g_signal_connect(G_OBJECT(window), "key_press_event", G_CALLBACK(key_pressed), NULL);

  // css
  GtkCssProvider* provider = activate_loadcss();

  // body
#ifdef MULTI_PAGE // sidebar: https://codebrowser.dev/gtk/gtk/demos/gtk-demo/sidebar.c.html
  // create outer vertical box
  GtkWidget* vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
  gtk_container_add(GTK_CONTAINER(window), vbox);

  // create upper area (page selection and page body)
  {
    // page selector
    GtkWidget* sidebar = gtk_stack_sidebar_new();
    assert(sidebar);

    #if 0
    gtk_widget_set_size_request(sidebar, 200, -1);
    #elif 0 // #bigbutton: feels like something like this should work
            // see also https://generatepress.com/forums/topic/change-size-of-buttons-in-sidebar/
    {
      const char* css = "label { min-width: 200px; min-height: 50px }";
      //const char* css = "button { min-width: 200px; min-height: 50px }";
      //const char* css = "button { padding: 5px 10px; }";
      GtkCssProvider* provider = gtk_css_provider_new();
      if (gtk_css_provider_load_from_data(provider, css, strlen(css), nullptr))
      {
        GtkStyleContext* context = gtk_widget_get_style_context(sidebar);
        gtk_style_context_add_provider(
          context, 
          GTK_STYLE_PROVIDER(provider), GTK_STYLE_PROVIDER_PRIORITY_USER);
      }
      else
      {
        printf("failed creating sidebar provider\n");
        assert(false);
      }
    }
    #endif

    // afaics one uber high page which the sidebar scrolls to individual pages of
    GtkWidget* stack = gtk_stack_new();
    assert(stack);
    gtk_stack_set_transition_type(GTK_STACK(stack), GTK_STACK_TRANSITION_TYPE_SLIDE_UP_DOWN);
    gtk_stack_sidebar_set_stack(GTK_STACK_SIDEBAR(sidebar), GTK_STACK(stack));

    for(int i = 0; i < (int)Page::Num; ++i)
    {
      activate_page(window, stack, provider, (Page)i);
    }

    if (GtkWidget* hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0))
    {
      // add things to hbox
      gtk_box_pack_start(GTK_BOX(hbox), sidebar, false, false, 0);
      gtk_box_pack_start(GTK_BOX(hbox), stack, true, true, 0); // consume all remaining space

      // add the hbox to the vbox (expanded to max remaining size and filling)
      gtk_box_pack_start(GTK_BOX(vbox), hbox, true, true, 0);
    }

    // walk: https://stackoverflow.com/questions/5401327/finding-children-of-a-gtkwidget
    #if 1 // #bigbutton: this is horrific, but it does work (set sidebar button size; wider and taller)
    struct Helper
    {
      static void Walk(int indent, GtkWidget* parent)
      {
        const char* name = gtk_widget_get_name(parent);
        for(int i = 0; i < indent; ++i)
          printf(" ");
        printf("walking %s\n", name);
        #if 0 // gtk4 :(
        for(
          GtkWidget* child = gtk_widget_get_first_child(parent);
          child;
          child = gtk_widget_get_next_sibling(child))
        {
          Walk(child);
        }
        #else
        if (GTK_IS_CONTAINER(parent))
        {
          GList* children = gtk_container_get_children(GTK_CONTAINER(parent));
          while(children)
          {
            Walk(indent + 1, GTK_WIDGET(children->data));

            children = children->next;
          }
        }
        if (!strcmp(name, "GtkLabel"))
        {
          gtk_widget_set_size_request(parent, 100, 50);
        }
        #endif
      }
    };
    Helper::Walk(0, sidebar);
    #endif
  }

  // add separator between areas
  GtkWidget* separator = gtk_separator_new(GTK_ORIENTATION_VERTICAL);
  gtk_box_pack_start(GTK_BOX(vbox), separator, false, false, 0);

  // add lower mp3 player
  gMPD.Attach(window, vbox, provider, true);
#else
  // container for left and right panels
  GtkWidget* hSplit = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);
  gtk_container_add(GTK_CONTAINER(window), hSplit);
  {
    // left panel
    GtkWidget* lBox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    {
      for(int i = 0; i < (int)Page::Num; ++i)
        activate_sources(lBox, provider, (Page)i);
    }

    // right panel
    GtkWidget* rBox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    {
      gtk_widget_set_size_request(rBox, 400, -1);
      gMPD.Attach(window, rBox, provider, false);
      gToggles.Attach(window, rBox, provider, nullptr);
      gButtons.Attach(window, rBox, provider, nullptr);

      if (GtkWidget* label = gtk_label_new(nullptr))
      {
        gtk_widget_set_halign(label, GTK_ALIGN_END);
        gtk_box_pack_end(GTK_BOX(rBox), label, false, false, 5);

        gClockLabel = label;
      }
    }

    // add two panels to main box
    gtk_box_pack_start(GTK_BOX(hSplit), lBox, true, true, 5);
    gtk_box_pack_start(GTK_BOX(hSplit), rBox, false, false, 5);
  }
#endif

  // show
  gtk_widget_show_all(window);

  // add tick
  g_timeout_add_seconds(1, timer_update, nullptr);

  printf("end of activate\n");
}


//

int main (int argc,char** argv)
{
  Worker gWorker;
  int status = 0;

  AddSources();
  #ifdef NEW_UI
  // do this later
  #else
  InitEnabledDevices();
  #endif

  for(int i = 1; i < argc; ++i)
    if (!strcmp(argv[i], "-list"))
    {
        ListDevices();
        return 0;
    }

  gButtons.Init(gConfig);

#ifdef NEW_UI
  // guesswork from https://docs.gtk.org/gobject/func.DEFINE_TYPE_EXTENDED.html
  GType type = example_widget_get_type();
  g_type_ensure(type);
  //gtk_widget_class_set_template_from_resource(ExampleWidget, "ui.xml");
#endif

#if 0
  //CurlDemo();
  //DecodeLights();
  //DecodeNests();
  //TestMPD();
#else
  GApplicationFlags flags;
  #if GLIB_CHECK_VERSION(2, 74, 0)
    flags = G_APPLICATION_DEFAULT_FLAGS;
  #else
    flags = G_APPLICATION_FLAGS_NONE;
  #endif

  GtkApplication *app = gtk_application_new ("org.gtk.example", flags);

  #ifdef NEW_UI
  g_signal_connect(app, "activate", G_CALLBACK (example_activate), NULL);
  #else
  g_signal_connect (app, "activate", G_CALLBACK (activate), NULL);
  #endif

  status = g_application_run (G_APPLICATION (app), argc, argv);
  printf("g_application_run() returned %d\n", status);
  g_object_unref (app);
#endif

  UIDevice::Static_CleanUp();
  return status;
}
