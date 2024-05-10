#include "Property/PropertyData.h"
#include "Property/PropertyBinding.h"

void PropertyData::Updated()
{
    PropertyBinding::Updated(this);
}

void PropertyData::Deleted()
{
    PropertyBinding::Remove(this);
}
