#pragma once

#include <string>
#include <vector>
#include <map>
#include <optional>

#include "common/pmg_types.h"
#include "common/pmg_physics.h"

enum class EAbilityTargetType {
    UNIT,
    POINT
};

enum class EAbilityTargetRelation {
    SELF,
    ALLY,
    ENEMY,
    NEUTRAL
};

enum class EImpactEffectAffects {
    SELF,
    TARGET_UNIT,
};

typedef struct {
    std::string strId;
} ImpactEffectFX_t;

typedef struct {
    EImpactEffectAffects eAffects;
    std::vector<float> vecDamage;
} ImpactEffectDamage_t;

typedef struct {
    EImpactEffectAffects eAffects;
    std::vector<float> vecHeal;
} ImpactEffectHeal_t;

typedef struct { 
    std::string strTemplateId;
} ImpactEffectSpawn_t;

typedef struct {
    std::string strMissileId;
} AbilityMissile_t;

typedef struct {
    std::vector<ImpactEffectDamage_t> vecDamageEffects;
    std::vector<ImpactEffectHeal_t> vecHealEffects;
    std::vector<ImpactEffectFX_t> vecFXEffects;
    std::vector<ImpactEffectSpawn_t> vecSpawnEffects;
} ImpactEffect_t;

class CAbilityData {
public:
    std::string strId;
    std::string strName;
    EAbilityTargetType eTargetType;
    std::vector<EAbilityTargetRelation> eTargetRelations;
    float fCastRange;
    float fCastTime;
    float fCastPoint;
    float fCooldown;
    std::optional<AbilityMissile_t> optMissile;
    ImpactEffect_t effect;
    std::string iconId;
};

class CAnimationData {
public:
    std::string name;
    float fDuration;
};

class CModelData {
public:
    std::string id;
    std::map<std::string, CAnimationData> mapAnimations;
};

class CIconData {
public:
    std::string id;
};

class CAudioAssetData {
public:
    std::string id;
};

class CTransformData {
public:
    int nCollisionRadius;
};

class CNetworkData {
public:
    bool bSyncMovement;
};

class CMovementData {
public:
    int nSpeed;
};

class CHealthData {
public:
    int nMaxHealth;
};

class CNavigationData {
public:
    int nCollisionRadius;
};

class CIntentData {

};

class CTargetableData {
};

class CAudioData {
public:
    std::map<std::string, std::string> mapAudioIds;
};

class CEffectData {
public:
    std::string strId;
    std::string audioId;
};

class CPickupableData {
public:
};

class CUseableData {
public:
    std::string strAbilityId;
    int nUses = -1;
};

class CInventoryData {
public:
};

class CAIData {
public:
    std::string idType;
};

class CMissileData {
public:
    Vector3 vec3Target;
    int nMaxDistance;
};

class CCharacterData {
public:
    std::string strId;
    std::string strName;
    std::map<int, std::string> mapAbilityIds;
    std::string modelId;
    std::optional<CTransformData> optTransformData;
    std::optional<CNetworkData> optNetworkData;
    std::optional<CMovementData> optMovementData;
    std::optional<CHealthData> optHealthData;
    std::optional<CNavigationData> optNavigationData;
    std::optional<CIntentData> optIntentData;
    std::optional<CTargetableData> optTargetableData;
    std::optional<CAudioData> optAudioData;
    std::optional<CPickupableData> optPickupableData;
    std::optional<CUseableData> optUseableData;
    std::optional<CInventoryData> optInventoryData;
    std::optional<CAIData> optAIData;
    std::optional<CMissileData> optMissileData;
};

class CMapCameraVolume {
public:
    float fLeft;
    float fRight;
    float fBottom;
    float fTop;
    float fFront;
    float fBack;
};

class CMapData {
public:
    std::string strId;
    std::string navMeshDataFile;
    CMapCameraVolume camVolume;
};

class CTriggerSpawnUnitData {
public:
    std::string idUnitType;
    Team eTeam;
    int nCount;
    int nTime;
    Vector2 vec2Position;
};

class CTriggerData {
public:
    std::string id;
    std::vector<CTriggerSpawnUnitData> vecSpawnUnitTriggers;
};

class CGameData {
public:
    std::map<std::string, CCharacterData> mapCharacterData;
    std::map<std::string, CModelData> mapModelData;
    std::map<std::string, CAbilityData> mapAbilityData;
    std::map<std::string, CIconData> mapIconData;
    std::map<std::string, CAudioAssetData> mapAudioData;
    std::map<std::string, CEffectData> mapEffectData;
    std::map<std::string, CMapData> mapMapData;
    std::map<std::string, CTriggerData> mapTriggerData;
};