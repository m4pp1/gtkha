#pragma once
#include "common.h"
#include "device/readers/reader.h"
#include "util/ConfigFile.h"
#include <gtk/gtk.h>

struct Button : public ReaderDevice
{
	std::string mClick;

	// virtuals from Device
	virtual void GetUIState(UIState& uiState) const override;
	virtual void EnabledClicked(UIState& uiState, DeviceMessage& message) override;
	virtual void ValueChanged(UIState& uiState, DeviceMessage& message) override;

	// virtuals from ReaderDevice
	virtual bool Read(const ConfigFile::Section& section) override;
};

class Buttons : public Reader
{
public:
	Buttons();

	virtual Device* CreateDevice() override { return new Button; }
    virtual void Worker_UpdateState(ReaderDevice* device) override;

private:
	bool Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData) override;
};
