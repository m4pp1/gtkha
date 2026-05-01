#pragma once
#include "Layout/Node/UI/UILayoutNode.h"

typedef struct _GdkPixbuf GdkPixbuf; // TODO: #pixbuf obviously not very portable
class BufferMJPEG;

class ImageUILayoutNode : public UILayoutNode
{
public:
	// static
	static const char* Static_GetNodeName() { return "image"; }

	// Reflectable
	virtual THash GetType() const override { return 'LIMG'; }
	virtual void Reflect(Reflectable::TypeInfo& data) const override
	{
		_Add(data, "url",    &mURL,    PropertyDef::Flag_ConfigMandatory);
		_Add(data, "width",  &mWidth);
		_Add(data, "height", &mHeight);
	}

	// UILLayoutNode
	ImageUILayoutNode();
	~ImageUILayoutNode();

protected:
	virtual void InternalCreateControls(UIFactory* uiFactory) override;
	virtual void Worker_InternalRefresh() override;
	virtual void ManuallyCopyNonPropertyDataToUIControls() override;

private:
	// properties
	static const int DefaultWidth  = 320;
	static const int DefaultHeight = 200;

	FixedStringPropertyData mURL;
	IntPropertyData         mWidth  = IntPropertyData(DefaultWidth);
	IntPropertyData         mHeight = IntPropertyData(DefaultHeight);

	// controls
	UIImage* mImage;

	// other
	BufferMJPEG* mStreamer = nullptr;
	GdkPixbuf* mPixBuf = nullptr; // TODO: #pixbuf obviously not very portable
	std::mutex mPixBufMutex;
	mutable bool mReportedDimensions = false;
	int mNumFramesWithoutImage = 0;
};
