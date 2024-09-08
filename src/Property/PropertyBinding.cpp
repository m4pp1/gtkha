#include "Property/PropertyBinding.h"
#include "Property/PropertyData.h"
#include "Property/PropertyDef.h"

// Should this be a static class with Static_ methods instead?
namespace PropertyBinding
{
    struct Binding
    {
        PropertyData*      mSrcProp;
        const PropertyDef* mSrcDef;
        PropertyData*      mDstProp;
        const PropertyDef* mDstDef;
    };

	// Naively assume only one src->dst
	typedef std::map<PropertyData*, Binding> TBindingMap;
	TBindingMap mBindings;

	void Done()
	{
		assert(mBindings.size() == 0);
	}

	void Copy(PropertyData* srcProperty, bool triggerUpdate)
	{
        TBindingMap::iterator iter = mBindings.find(srcProperty);
        if (iter != mBindings.end())
        {
            const Binding& binding = iter->second;

			PropertyData_Copy(
				binding.mSrcDef->mType, 
				binding.mSrcProp, 
				binding.mDstProp,
				triggerUpdate);

            printf("updated\n");
        }
	}

    void Bind(
        Reflectable* srcContainer, PropertyData* srcProperty,
        Reflectable* dstContainer, PropertyData* dstProperty,
		const bool biDirectional)
    {
        const PropertyDef* srcDef = srcContainer->GetPropDefFor(srcProperty);
        const PropertyDef* dstDef = dstContainer->GetPropDefFor(dstProperty);
        assert(srcDef->mType == dstDef->mType);

        Binding bind;
        bind.mSrcProp = srcProperty;
        bind.mSrcDef  = srcDef;
        bind.mDstProp = dstProperty;
        bind.mDstDef  = dstDef;
        mBindings.emplace(srcProperty, bind);

		if (biDirectional)
		{
			std::swap(bind.mSrcProp, bind.mDstProp);
			std::swap(bind.mSrcDef,  bind.mDstDef);
        	mBindings.emplace(dstProperty, bind);
		}

		Copy(srcProperty, false); // i can't see the point of passing true here either
    }

	void Deleted(PropertyData* from)
	{
		assert(from);

		for(TBindingMap::iterator iter = mBindings.begin(); iter != mBindings.end(); )
		{
			const Binding& binding = iter->second;

			if (binding.mSrcProp == from || binding.mDstProp == from)
				iter = mBindings.erase(iter);
			else
				++iter;
		}
	}

	// Note: this will also be called from worker threads (eg. Labels::Worker_UpdateState())
	// but since Readers/Sources all created cloned Properties, and none of them have been bound via a DeviceUI (as they have no UI)
	// it should just be (hopefully) harmless reads and no triggers
	void Updated(PropertyData* from)
	{
		assert(from);
		Copy(from, false); // don't recurse
	}
}
