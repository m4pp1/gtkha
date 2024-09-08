//
// Testbed for property refactoring
// - PropertyData used to have to have a pointer to its PropertyDef (wasteful)
// - I hated that the property data wasn't held linearly in memory
// - UIControl needed macro hell to expose properties
// - Property design moved Device away from using simple structs
//   into maintaining fiddly property ids accross the classes.
//   That design was really only necessary for script driven Sources,
//   which I didn't end up using much anyway.
// - Establishing defaults in property definitions had to be done externally,
//   where we'd previously just used member initializers in the constructor
// canned ideas during development of this
// - Using 4CCs in the properties instead of a straight enum,
//   that is less faff to expand, but isn't significantly better
// - Retaining the 'defaults', by copying/storing/freeing the default data
//   in the PropertyDef. We can use initializers anyway
// - Avoiding having a base 'reflectable' type we derive from,
//   all the syntax is faffy, it's not worth it

#include "Property2.h"
#include <cstddef> // for offsetof()

#if 0
// some fun in this file; intially i declared PropertyData in here, and despite not including (external) PropertyData.h
// it called random methods from there (eg. the dtor) instead of mine.
typedef unsigned char TByte;

// keep it simple
enum class PropertyType
{
    Int,
    Float,
    Bool,
    FixedString,
};

// binding hooks
typedef void (*TCopyFunc)(const struct PropBase& from, struct PropBase& to);
void PropertyRegisterCopy(const PropertyType type, TCopyFunc copyFunc);
void PropertyDeleted(struct PropBase* propBase);
void PropertyUpdated(struct PropBase* propBase);

// we want to avoid having virtual methods in PropBase as it bloats them with a vtable pointer
// derived implementations expose Set()ters, really only so they can trigger binding updates
struct PropBase // fka PropertyData
{
    ~PropBase()
    {
        PropertyDeleted(this);
    }

    void Updated()
    {
        PropertyUpdated(this);
    }
};

struct PropInt : PropBase
{
    PropInt() = default;
    PropInt(int value) { Set(value); }
    void Set(int value) { mValue = value; Updated(); }

    int mValue;
};

struct PropFloat : PropBase
{
    PropFloat() = default;
    PropFloat(float value) { Set(value); }
    void Set(float value) { mValue = value; Updated(); }

    float mValue;
};

struct PropBool : PropBase
{
    PropBool() = default;
    PropBool(bool value) { Set(value); }
    void Set(bool value) { mValue = value; Updated(); }

    bool mValue;
};

struct PropFixedString : PropBase
{
    PropFixedString() = default;
    PropFixedString(const char* text) { Set(text); }
    void Set(const char* text)
    {
        // TODO: restore original safe code
        strcpy(mText, text);
        Updated();
    }

    static void Copy(const PropBase& from, PropBase& to)
    {
        const PropFixedString& afrom = (const PropFixedString&)from;
        PropFixedString& ato = (PropFixedString&)to;

        ato.Set(afrom.mText); // TODO: something needs to handle not recursing indefinitely on bidirectional links
    }

    char mText[256];
};

// (untested)
// eg. UIListBox or half of a UISelect (it needs names and ids, probably ids are secondary)
// this uses a fixed size array, but we can use std::vector<> now it's possible to implement copy functions (rather than relying on memcpy)
struct PropStringArray : PropBase
{
    //std::vector<PropFixedString> mStrings;
    PropStringArray(const size_t num)
        : mNum(num)
    {
        mBuf = new PropFixedString[num];
    }
    ~PropStringArray()
    {
        delete[] mBuf;
    }
    PropFixedString* mBuf;
    size_t mNum;
};

// cpp method: call me at startup
void RegisterPropertyCopyFuncs()
{
    PropertyRegisterCopy(PropertyType::FixedString, PropFixedString::Copy);
}

// definition of a single property, to be held in PropReflectData
struct PropDef
{
    PropDef(const char* name, PropertyType type, int offset, size_t size, int flags = 0/*, PropBase* defaultValue = nullptr*/)
        : mName(name)
        , mType(type)
        , mOffset(offset)
        , mSize(size)
        , mFlags(flags)
        /*, mDefaultValue(nullptr)*/
    {
        //printf("ctor\n");
        /*if (defaultValue)
            memcpy(mDefaultValue = new TByte[size], defaultValue, size);*/
    }

    PropDef(const PropDef& other)
    {
        //printf("copy\n");
        memcpy(this, &other, sizeof(other));
        /*if (mDefaultValue)
            memcpy(mDefaultValue = new TByte[mSize], other.mDefaultValue, mSize);*/
    }

    ~PropDef()
    {
        //printf("dtor\n");
        /*delete mDefaultValue;*/
    }

    const char* mName;
    PropertyType mType;
    int mOffset;
    size_t mSize;
    int mFlags;
    /*TByte* mDefaultValue;*/
};

// reflection data for a Reflectable
struct PropReflectData
{
    typedef std::vector<PropDef> TDefArray;
    TDefArray mDefs;

    //size_t mSize = 0; // can also be set externally

    /*~PropReflectData()
    {
        printf("reflect dtor\n");
        mDefs.clear();
    }*/

    void Add(const PropDef& def)
    {
        mDefs.push_back(def);
        //mSize = std::max(mSize, def.mOffset + def.mSize);
    }

    void Log() const
    {
        for(const PropDef& def : mDefs)
            printf("%s %d\n", def.mName, def.mOffset);
    }

    // not required, was exploring being able to copy the whole class
    //size_t GetSize() const { return mSize; }
};

// class which can be reflected
// container for properties, this does implement virtual methods (so has a vtable overhead), there are fewer of these than there are properties.
// while this could be accomplished without the requirement that reflectable things derive this, it's not that restrictive and is convenient to use.
typedef unsigned int THash;
struct Reflectable
{
    // derived classes implement these
    virtual THash GetType() const = 0; // return a unique FourCCs (will trigger -Wmultichar)
    virtual void Reflect(PropReflectData& reflect) const = 0; // call reflect.Add() for members you want reflected

    // reflection data accessor
    // caches data using a static map with 'type' as the key
    const PropReflectData& GetReflectionData() const
    {
        THash type = GetType();
        TReflectionMap::const_iterator iter = gReflectionMap.find(type);
        if (iter == gReflectionMap.end())
        {
            PropReflectData* data = new PropReflectData;
            Reflect(*data);
            gReflectionMap.emplace(type, data);
        }
        return *gReflectionMap[type];
    }

    // property definition lookup
    // required for bindings
    // propBase should be a member inside 'this'
    const PropDef* GetPropDefFor(const PropBase* propBase) const
    {
        const PropReflectData& data = GetReflectionData();
        int propOffset = (TByte*)propBase - (TByte*)this;
        for(const PropDef& def : data.mDefs)
            if (def.mOffset == propOffset)
                return &def;
        assert(false);
        return nullptr;
    }

    // internal data
    typedef std::map<THash, PropReflectData*> TReflectionMap;
    static TReflectionMap gReflectionMap;
};
Reflectable::TReflectionMap Reflectable::gReflectionMap;

// UIControl and an example derived class
// note: using offsetof() on members of a struct which is inherited, or has virtual functions, will trigger -Winvalid-offsetof
// also note: no point mucking about trying to store defaults into the defs, just use standard c++ mechanisms (ctors, member initialisers etc)

struct UIControl : Reflectable
{
    UIControl()
    : mFlag2(false)
    {
    }

    virtual THash GetType() const override { return 'UBAS'; }
    virtual void Reflect(PropReflectData& data) const override
    {
        // we could use macros here, but i'm a bit macro'd out after the last implementation
        data.Add(PropDef("flag1", PropertyType::Bool, offsetof(UIControl, mFlag1), sizeof(mFlag1)));
        data.Add(PropDef("flag2", PropertyType::Bool, offsetof(UIControl, mFlag2), sizeof(mFlag2)));
        data.Add(PropDef("int1",  PropertyType::Int,  offsetof(UIControl, mInt1 ), sizeof(mInt1)));
    }

    PropBool mFlag1 = PropBool(false);
    PropBool mFlag2;
    PropInt  mInt1;
};

struct UILabel : UIControl
{
    virtual THash GetType() const override { return 'ULAB'; }
    virtual void Reflect(PropReflectData& data) const override
    {
        UIControl::Reflect(data);
        data.Add(PropDef("label", PropertyType::FixedString, offsetof(UILabel, mLabel), sizeof(mLabel)));
    }

    PropFixedString mLabel;
};

// an example device

struct MyDevice : Reflectable
{
    virtual THash GetType() const override { return 'DBAS'; }
    virtual void Reflect(PropReflectData& data) const override
    {
        data.Add(PropDef("name", PropertyType::FixedString, offsetof(MyDevice, mName), sizeof(mName)));
    }

    PropFixedString mName;
};

// (single direction) property binding and associated hooks
// by retaining the namespace design of the original we could avoid the intermediate functions
struct Bindings
{
    void RegisterTypeCopy(const PropertyType type, TCopyFunc copyFunc)
    {
        mTypeCopy.emplace(type, copyFunc);
    }

    void Bind(
        Reflectable* srcContainer,
        PropBase*    srcProperty,
        Reflectable* dstContainer,
        PropBase*    dstProperty)
    {
        const PropDef* srcDef = srcContainer->GetPropDefFor(srcProperty);
        const PropDef* dstDef = dstContainer->GetPropDefFor(dstProperty);
        assert(srcDef->mType == dstDef->mType);

        Binding bind;
        bind.mSrcProp = srcProperty;
        bind.mSrcDef  = srcDef;
        bind.mDstProp = dstProperty;
        bind.mDstDef  = dstDef;
        mBindings.emplace(srcProperty, bind);
    }

    void Updated(PropBase* propBase)
    {
        TBindingMap::iterator iter = mBindings.find(propBase);
        if (iter != mBindings.end())
        {
            const Binding& binding = iter->second;
            const PropertyType type = binding.mSrcDef->mType;
            assert(mTypeCopy.find(type) != mTypeCopy.end());
            TCopyFunc func = mTypeCopy[type];
            (*func)(*binding.mSrcProp, *binding.mDstProp);

            printf("updated\n");
        }
    }

    void Deleted(PropBase* propBase)
    {
        printf("%x: deleted\n", propBase);

        TBindingMap::iterator iter = mBindings.find(propBase);
        if (iter != mBindings.end())
        {
            printf("released binding\n");
            mBindings.erase(iter);
        }
    }

    struct Binding
    {
        PropBase*      mSrcProp;
        const PropDef* mSrcDef;
        PropBase*      mDstProp;
        const PropDef* mDstDef;
    };

    typedef std::map<PropBase*,Binding> TBindingMap;
    TBindingMap mBindings;

    typedef std::map<PropertyType, TCopyFunc> TCopyMap;
    TCopyMap mTypeCopy;

} gBindings;
void PropertyRegisterCopy(const PropertyType type, TCopyFunc copyFunc)
{
    gBindings.RegisterTypeCopy(type, copyFunc);
}
void PropertyDeleted(PropBase* propBase)
{
    gBindings.Deleted(propBase);
}
void PropertyUpdated(PropBase* propBase)
{
    gBindings.Updated(propBase);
}
#endif

void PropertyMain()
{
    #if 0
    RegisterPropertyCopyFuncs();

    {
        MyDevice device;
        device.GetReflectionData().Log();

        UILabel label;
        label.GetReflectionData().Log();

        gBindings.Bind(
            &device,
            &device.mName,
            &label,
            &label.mLabel);

        device.mName.Set("hello");

        printf("%s\n", label.mLabel.mText);
    }

    exit(0);
    #endif
}
