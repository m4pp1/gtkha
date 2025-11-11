#pragma once
#include "UI/GTK/GTKUIControl.h"

class GtkUIContainer : public GtkUIControl
{
public:
	GtkUIContainer(const GtkUIFactoryState& globals, const UIContainer& uiState)
		: GtkUIControl(globals, uiState)
	{
	}

	virtual bool IsContainer() const override
	{
		return true;
	}

protected:
	template<typename T>
	class ChildIter
	{
	public:
		ChildIter(const UIContainer::Setup& setup)
			: mList(setup.mChildren)
			, mIter(mList.begin())
		{
		}
		bool Next()
		{
			if (mIter == mList.end())
				return false;

			const UIContainer::Setup::Child* child = &(*mIter);
			++mIter;

			UIControl* childControl = child->mControl;
			mControlNative = (GtkUIControl*)childControl->mImpl;

			mWidget = mControlNative->GetWidget();

			// check for 'child has already had a parent assigned'
			// - the child should not have already been parented
			// - search GetNeedsAdd(), eg. Chooser has a container hierarchy already, we only want to add the top-level widgets,
			//   deeper nodes have already been parented, so shouldn't have been added to mSetup->mChildren[]
			// - potentially we could catch that here (definitely simpler), 
			//   but it feels like they shouldn't have been added in the first place
			GtkWidget* childParent = gtk_widget_get_parent(mWidget);
			assert(!childParent);

			// this could be optional (from ctor flag), but everything seemed to need it
			mControlNative->SetNeedsAdd(false);

			mPacking = (T*)child->mPacking;

			return true;
		}

		GtkUIControl* mControlNative;
		GtkWidget* mWidget;
		T* mPacking;

	private:
		const std::vector<UIContainer::Setup::Child>& mList;
		std::vector<UIContainer::Setup::Child>::const_iterator mIter;
	};
};
