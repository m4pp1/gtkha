#include "Property/PropertyBinding.h"
#include "Property/PropertyData.h"

// Should this be a static class with Static_ methods instead?
namespace PropertyBinding
{
    // Naively assume only one src->dst
    typedef std::map<PropertyData*, PropertyData*> TMap;
    TMap mMap;

    void Done()
    {
        assert(mMap.size() == 0);
    }

    void Bind(PropertyData* From, PropertyData* To, const bool biDirectional)
    {
        assert(From);
        assert(To);

        To->CopyDataFrom(*From, false);

        mMap[From] = To;

        if (biDirectional)
            mMap[To] = From;
    }

    void Remove(PropertyData* From)
    {
        assert(From);

        for(TMap::iterator iter = mMap.begin(); iter != mMap.end(); )
        {
            if (iter->first == From || iter->second == From)
                iter = mMap.erase(iter);
            else
                ++iter;
        }
    }

    // Note: this will also be called from worker threads (eg. Labels::Worker_UpdateState())
    // but since Readers/Sources all created cloned Properties, and none of them have been bound via a DeviceUI (as they have no UI)
    // it should just be (hopefully) harmless reads and no triggers
    void Updated(PropertyData* From)
    {
        assert(From);

        TMap::iterator iter = mMap.find(From);
        if (iter != mMap.end())
        {
            bool triggerUpdate = false; // Don't recurse!
            iter->second->CopyDataFrom(*From, triggerUpdate);
        }
    }
}
