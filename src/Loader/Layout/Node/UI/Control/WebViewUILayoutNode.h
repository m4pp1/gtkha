#pragma once
#include "Loader/Layout/Node/UI/UILayoutNode.h"

#ifdef USE_WEBKIT
class WebViewUILayoutNode : public UILayoutNode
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

protected:
	virtual void InternalCreateControls(UIFactory* uiFactory) override;
	//virtual void Worker_InternalRefresh() override;
	//virtual bool Worker_Message(const UINodeMessage& message) override;

private:
	// properties
	FixedStringPropertyData mURL;

	// controls
	UIWebView* mWebView;
};
#endif
