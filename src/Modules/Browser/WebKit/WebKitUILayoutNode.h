#pragma once
#include "Loader/Layout/Node/UI/UILayoutNode.h"
#include "Util/Exec.h"

class WebKitUILayoutNode : public UILayoutNode
{
public:
	// static
	static const char* Static_GetNodeName() { return "webview"; }

	// Reflectable
	virtual THash GetType() const override { return 'LWEB'; }
	virtual void Reflect(Reflectable::Data& data) const override
	{
		_Add(data, "url", &mURL, PropertyDef::Flag_ConfigMandatory | PropertyDef::Flag_ConfigParseText);
	}

	WebKitUILayoutNode();

	void LoadURL(const char* url);
	void Unload();
	void SendKey(uint keyval);

protected:
	virtual void InternalCreateControls(UIFactory* uiFactory) override;
	//virtual void Worker_InternalRefresh() override;
	//virtual bool Worker_Message(const UINodeMessage& message) override;

private:
	// properties
	FixedStringPropertyData mURL;

	// controls
	UIFrameContainer* mFrame;
	UIWebView* mWebView;
};
