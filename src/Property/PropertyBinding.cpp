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
