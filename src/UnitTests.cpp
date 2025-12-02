#include "UnitTests.h"
//#include "Modules/Alsa/Sources/Alsa.h"
#include "Modules/Hue/Sources/Hue.h"
#include "Device/Message/DeviceMessageWorkerData.h"

void UnitTests::Run()
{
	printf("UnitTest()\n");
	//Source* source = new AlsaSource(mSecretsConfig); // see AddSources() for list
	Source* source = new HueSource(mSecretsConfig); // see AddSources() for list
	TestSource(source);
	delete source;
	printf("UnitTest() complete\n");
}

// the main code is written to queue work through a MessageWorker
// but we can do everything on the main thread with some 'friend' abuse
void UnitTests::TestSource(Source* source)
{
	printf("Source: %s populating\n", source->GetName());

	DeviceMessageWorkerData workerData;
	std::vector<Device*> devices;
	source->Worker_Populate(workerData, devices);
	printf("Populate complete\n");
	
	for(Device* _device : devices)
	{
		BasicDevice* device = (BasicDevice*)_device;

		const char* id = device->mIniID.c_str(); // same as 'name' below'

		const char* name = device->mName.mText;
		bool enabled = device->mEnabled.mValue;
		float value = device->mValue.mValue;

		printf("- Device name=%s enabled=%d value=%.02f\n", name, enabled, value);

		// see DeviceLayoutNode::ProcessEvent()
		// when the handler is called it'll just find the property, use its current value, then we'll set that on the device
		MessageHandler* handler = device->mOwner;
		DeviceMessage message(handler);
		message.mDevice = device;
		float dummyOut;

		// enabled
		{
			message.mChangedProperty = &device->mEnabled;

			// toggle
			device->mEnabled.Set(!enabled);
			source->Worker_HandleDeviceMessage(message, workerData, dummyOut);

			// undo toggle
			device->mEnabled.Set(enabled);
			source->Worker_HandleDeviceMessage(message, workerData, dummyOut);
		}

		// value
		{
			message.mChangedProperty = &device->mValue;

			// set value to max
			device->mValue.Set(1.0f);
			source->Worker_HandleDeviceMessage(message, workerData, dummyOut);

			// restore value
			device->mValue.Set(value);
			source->Worker_HandleDeviceMessage(message, workerData, dummyOut);
		}

		delete device;
	}
}
