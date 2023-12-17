#include <string>
#include <vector>

class Curl;
class ConfigFile;

namespace Hue
{
  struct LightData
  {
    enum Type
    {
      // use 'light' api
      Type_Light,
      // use 'groups' api
      Type_LightGroup,
      Type_Room,

      NumType
    };

    bool operator==(const LightData& Other) const { return mType == Other.mType && mID == Other.mID; }

    // mEnabledLights[] only
    Type mType;
    int mID;
  };

  struct Light : LightData
  {
    char mName[256];
    bool mIsOn;
    float mBrightness;
  };

  void Init(ConfigFile& config);
  void PopulateGroups(Curl& curl, std::vector<Light>& lights);
  void PopulateLights(Curl& curl, std::vector<Light>& lights);
  void SetGroupState(Curl& curl, const int groupID, const bool enabled);
  void SetLightState(Curl& curl, const int lightID, const bool enabled);
  void SetLightBrightness(Curl& curl, const int lightID, const float brightness);
}
