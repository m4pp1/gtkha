#pragma once
#include "common.h"
#include "device/device.h"
#include "util/ConfigFile.h"
#include <gtk/gtk.h>

struct Button : public Device
{
	std::string mClick;
	std::string mPage;

	bool Read(const ConfigFile::Section& section);

	virtual void GetUIState(UIState& uiState) const override;
	virtual void EnabledClicked(UIState& uiState, DeviceMessage& message) override;
	virtual void ValueChanged(UIState& uiState, DeviceMessage& message) override;

	void Worker_Execute(bool enabled);
};

class Buttons : public MessageHandler
{
public:
	Buttons() {}
	Button* CreateDevice(const ConfigFile::Section& section);

private:
	bool Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData) override;
};
