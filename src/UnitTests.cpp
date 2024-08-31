#include "UnitTests.h"
#include "Modules/Alsa/Sources/Alsa.h"
#include "Device/DeviceMessageWorkerData.h"

void UnitTests::Run()
{
	printf("UnitTest()\n");
	Source* source = new AlsaSource(mSecretsConfig); // see AddSources() for list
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
	
	for(Device* device : devices)
	{
        const char* id = device->mIniID.c_str(); // same as 'name' below'
        PropertyData& nameData = device->Property(BasicDeviceFactory::Prop_Name);
        PropertyData& enabledData = device->Property(BasicDeviceFactory::Prop_Enabled);
        PropertyData& valueData = device->Property(BasicDeviceFactory::Prop_Value);

        const char* name = nameData.GetString();
        bool enabled = enabledData.GetBool();
        float value = valueData.GetFloat();

    	printf("- Device name=%s enabled=%d value=%.02f\n", name, enabled, value);

        // see LiveDevice::ProcessEvent()
        // when the handler is called it'll just find the property, use its current value, then we'll set that on the device
        MessageHandler* handler = device->mOwner;
        DeviceMessage message(handler);
    	message.mDevice = device;
        float dummyOut;

        // enabled
        {
    	    message.mChangedPropID = BasicDeviceFactory::Prop_Enabled;

            // toggle
            enabledData.SetBool(!enabled);
		    source->Worker_HandleDeviceMessage(message, workerData, dummyOut);

            // undo toggle
            enabledData.SetBool(enabled);
            source->Worker_HandleDeviceMessage(message, workerData, dummyOut);
        }

        // value
        {
    	    message.mChangedPropID = BasicDeviceFactory::Prop_Value;

            // set value to max
            valueData.SetFloat(1.0f);
		    source->Worker_HandleDeviceMessage(message, workerData, dummyOut);

            // restore value
            valueData.SetFloat(value);
		    source->Worker_HandleDeviceMessage(message, workerData, dummyOut);
        }

		delete device;
	}
}
