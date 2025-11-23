#include "Modules/Input/InputModule.h"
#include "Loader/Layout/Node/UI/UILayoutNode.h"
#include "Util/Config/ConfigFile.h"
#include "Util/Exec.h"

REGISTER_MODULE_FACTORY(Input, InputModule, InputModule);

InputModule::InputModule(const InitParams& initParams)
	: Module(initParams)
{
	// alternatively we could store config as layout nodes, as SparkFunModule::CreateUINode() does
	// pro:
	// - previous approach had been that yaml focuses on what we want 
	//   and modules.ini focusses on how that is accomplished
	// - its also simpler to do .ifModule checks there
	// con:
	// - that involves creating largely redundant layout nodes
	// - we can't currently indicate 'yes i parsed it' but 'i didn't create a node'
	//   (ie. it'd return null)
	// i kinda like this being in modules.ini rn, we can review this later
	for(const ConfigFileKeyValue& keyValue : initParams.mModuleConfig.m_keys)
	{
		const std::string& key = keyValue.m_key;

		if (key.size() == 1)
		{
			Input i;
			i.mKeyVal = key[0];
			i.mEvent = keyValue.m_value;
			mInputs.push_back(i);
		}
	}
}

bool InputModule::KeyPressed(const KeyEvent& keyEvent)
{
	for(const Input& input : mInputs)
	{
		if (input.mKeyVal == keyEvent.mKeyVal)
		{
			// run this on the main thread for now, we may want to defer it to the worker thread later
			printf("[input] running: %s\n", input.mEvent.c_str());

			Exec::Run(input.mEvent.c_str(), false);

			return true;
		}
	}

	return false;
}
