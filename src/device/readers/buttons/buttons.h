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
    virtual void Worker_UpdateState() override {} // no state to update

	void Worker_Execute(bool enabled);
};

class Buttons : public Reader
{
public:
	Buttons();

	virtual Device* CreateDevice() override { return new Button; }

private:
	bool Worker_HandleMessage(std::shared_ptr<Message> message, WorkerData& workerData) override;
};
