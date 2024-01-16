#pragma once
#include "common.h"
#include "device/device.h"
#include "util/ConfigFile.h"
#include <gtk/gtk.h>

struct Toggle : public Device
{
	std::string mCheck;
	std::string mEnable;
	std::string mDisable;
	std::string mPage;

	bool Read(const ConfigFile::Section& section);

	virtual void GetUIState(UIState& uiState) const override;
	virtual void EnabledClicked(UIState& uiState, DeviceMessage& message) override;
	virtual void ValueChanged(UIState& uiState, DeviceMessage& message) override;

	void Worker_Execute(bool enabled);
};

class Toggles : public MessageHandler
{
public:
	Toggles() {}
	Toggle* CreateDevice(const ConfigFile::Section& section);

private:
	virtual bool Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData) override;
};
