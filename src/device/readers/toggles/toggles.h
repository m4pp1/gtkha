#pragma once
#include "common.h"
#include "device/readers/reader.h"
#include "util/ConfigFile.h"
#include <gtk/gtk.h>

struct Toggle : public ReaderDevice
{
	std::string mCheck;
	std::string mEnable;
	std::string mDisable;

	// virtuals from Device
	virtual void RefreshFrom(const Device& srcDevice);
	virtual void GetUIState(UIState& uiState) const override;
	virtual void EnabledClicked(UIState& uiState, DeviceMessage& message) override;
	virtual void ValueChanged(UIState& uiState, DeviceMessage& message) override;

	// virtuals from ReaderDevice
	virtual bool Read(const ConfigFile::Section& section) override;
};

class Toggles : public Reader
{
public:
	Toggles();
	
	virtual Device* CreateDevice() override { return new Toggle; }
    virtual void Worker_UpdateState(ReaderDevice* device) override;

private:
	virtual bool Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData) override;
};
