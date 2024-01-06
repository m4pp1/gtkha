#pragma once
#include "common.h"
#include "worker.h"
#include "page.h"
#include <gtk/gtk.h>

struct UIState;
class Device;

struct UIDevice
{
  UIDevice(Device* device, const std::string& friendlyName)
    : mDevice(device)
    , mFriendlyName(friendlyName)
  {
  }
  ~UIDevice()
  {
    //delete mDevice; << can't do this here due to copy ctor use during add
  }

  void CreateUI(GtkWidget* grid, int row); // original
  void AttachUI(GtkWidget* button, GtkWidget* slider); // newui
  void ReadStateFromUI(UIState& uiState);
  void WriteStateToUI(const UIState& uiState, bool isRefresh = false);
  void SetRefreshing(bool refreshing);

  Device* mDevice;
  std::string mFriendlyName;

  // TODO: store these as the derived types
  GtkWidget* mButton = nullptr;
  GtkWidget* mSlider = nullptr;

  bool mRefreshing = false;
  bool mChangedSinceRefresh = false;

  // conceptually private
	enum class Event
	{
	  EnableClicked,
	  ValueChanged,
	};

  static void Static_AddUninitDevice(Device* device, const std::string& label);
  static void Static_CreateUIForPage(GtkWidget* grid, GtkCssProvider* provider, const Page page);
  static void Static_RefreshStarted();
  static void Static_RefreshCompleted(std::vector<Device*> newDevices, bool isValid);
  static void Static_CleanUp();

	static void device_toggle(GtkWidget *widget, gpointer data);
	static void device_setvalue(GtkWidget* widget, gpointer data);
	static void device_common(GtkWidget *widget, gpointer data, Event event);

	static bool gInCallback;
};
