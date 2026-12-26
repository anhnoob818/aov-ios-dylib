#pragma once

#include <cmath>
#include <cstdint>
#include <cstring>
#include <mach/mach.h>
#include <mach-o/dyld.h>
#include <string>
#include <unordered_map>
#include <vector>

// ============================================================================
// CẤU HÌNH OFFSET THUẦN BỘ NHỚ (iOS ARM64 — 0 LẦN GỌI HÀM UNITY/IL2CPP)
// Bản đích: Garena Liên Quân Mobile VN v1.64.11789525 (Build 1.64.1.1789525)
// Đã xác minh trực tiếp mã máy ARM64 từ UnityFramework + global-metadata-decrypted.dat
// Lưu ý: Bản Unity tùy biến của Garena dùng header Il2CppObject = 8 byte.
// ============================================================================

namespace AOVRva {
    // Tên binary Unity chính trong gói .ipa iOS
    static constexpr const char* TARGET_IMAGE = "UnityFramework";

    // --- 1. ĐỊA CHỈ TĨNH ĐỌC THUẦN BỘ NHỚ (0 LẦN GỌI HÀM GAME) ---
    // Cờ đã khởi tạo metadata của KyriosFramework.get_actorManager
    static constexpr uintptr_t KYRIOS_ACTORMGR_INIT_FLAG  = 0x0D593341;
    // MethodInfo* của MonoSingleton<KyriosFramework>.HasInstance (đọc trực tiếp _instance)
    static constexpr uintptr_t KYRIOS_HASINSTANCE_MI      = 0x0D10C2B0;
    // MethodInfo* của MonoSingleton<CameraSystem>.GetInstance (đọc trực tiếp CameraSystem::_instance)
    static constexpr uintptr_t CAMERASYSTEM_GETINST_MI    = 0x0D10C160;
    // Bảng băm TagManager (dự phòng tìm MainCamera Tag=5 khi CameraSystem chưa sẵn sàng)
    static constexpr uintptr_t TAG_MANAGER_MAP_PTR        = 0x0D709078;
    // Dải mã RTTI {min, range} của component native Unity::Camera (0x0A44B054)
    static constexpr uintptr_t CAMERA_RTTI_RANGE          = 0x0D553ED8;
}

namespace AOVFields {
    // --- Bố cục thực tế của List<T>, Array, String (Il2CppObject header = 8 byte) ---
    static constexpr uintptr_t IL2CPP_LIST_ITEMS          = 0x08; // T[] _items (0x01A9C394)
    static constexpr uintptr_t IL2CPP_LIST_SIZE           = 0x10; // int _size  (0x07007978)
    static constexpr uintptr_t IL2CPP_ARRAY_LENGTH        = 0x10; // uint32 max_length (0x01A9C39C)
    static constexpr uintptr_t IL2CPP_ARRAY_DATA          = 0x18; // Phần tử [0] (0x01A9C3AC)
    static constexpr uintptr_t IL2CPP_STRING_LENGTH       = 0x08; // int _stringLength
    static constexpr uintptr_t IL2CPP_STRING_CHARS        = 0x0C; // char16_t _firstChar
    static constexpr uintptr_t UNITY_OBJ_CACHED_PTR       = 0x08; // UnityEngine.Object.m_CachedPtr

    // --- Kyrios.KyriosFramework ---
    static constexpr uintptr_t KYRIOS_ACTOR_MANAGER       = 0x28; // KyriosFramework._actorManager
    static constexpr uintptr_t KYRIOS_FOW_MGR             = 0x38; // KyriosFramework._fowMgr (VFowMgr*)
    static constexpr uintptr_t KYRIOS_HOST_LOGIC          = 0x50; // KyriosFramework._hostLogic
    static constexpr uintptr_t VHOSTLOGIC_HOST_PLAYER     = 0x08; // Kyrios.VHostLogic.hostPlayer

    // --- Kyrios.VFowMgr & FogOfWar & FogOfWarSettings ---
    static constexpr uintptr_t VFOWMGR_FOW                = 0x08; // FogOfWar* fow
    static constexpr uintptr_t FOW_ENABLE_BOOL            = 0x08; // bool _enable
    static constexpr uintptr_t FOW_SETTINGS               = 0x40; // FogOfWarSettings* fowSettings
    static constexpr uintptr_t FOWSET_INTENSITY           = 0x30; // float intensity
    static constexpr uintptr_t FOWSET_FOW_INTENSITY       = 0x34; // float fowIntensity
    static constexpr uintptr_t FOWSET_FADE_FACTOR         = 0x40; // float fowFadeFactor

    // --- CameraSystem & Moba_Camera & CameraFog ---
    static constexpr uintptr_t CAMSYS_MOBA_CAMERA         = 0x18; // Moba_Camera* MobaCamera
    static constexpr uintptr_t CAMSYS_ZOOM_RATE_AGE       = 0x3C; // float zoomRateFromAge
    static constexpr uintptr_t CAMSYS_MOBA_CAMERA_FOG     = 0x60; // CameraFog* m_mobaCameraFog
    static constexpr uintptr_t CAMSYS_BASE_FOG_ENABLE     = 0x80; // bool m_baseFogEnable
    static constexpr uintptr_t CAMSYS_BASE_FOG_START      = 0x84; // float m_baseFogStartDistance
    static constexpr uintptr_t CAMSYS_BASE_FOG_END        = 0x88; // float m_baseFogEndDistance
    static constexpr uintptr_t CAMSYS_ACTIVE_CAMERA_FOG   = 0xB0; // CameraFog* m_activeCameraFog
    static constexpr uintptr_t CAMSYS_MAIN_CAMERA         = 0x108;// Camera* m_mainCamera

    static constexpr uintptr_t CAMFOG_ENABLE              = 0x18; // bool EnableFog
    static constexpr uintptr_t CAMFOG_DENSITY             = 0x30; // float FogDensity
    static constexpr uintptr_t CAMFOG_START_DIST          = 0x34; // float FogStartDistance
    static constexpr uintptr_t CAMFOG_END_DIST            = 0x38; // float FogEndDistance

    static constexpr uintptr_t MOBACAM_CUR_ZOOM_AMT       = 0x90; // float _currentZoomAmount
    static constexpr uintptr_t MOBACAM_ADD_ZOOM_AMT       = 0x94; // float _additionZoomAmount
    static constexpr uintptr_t MOBACAM_CUR_ZOOM_RATE      = 0x98; // float _currentZoomRate (0x0550F16C)
    static constexpr uintptr_t MOBACAM_UNIFORM_ZOOM_RATE  = 0x9C; // float _currentUniformZoomRate
    static constexpr uintptr_t MOBACAM_CHANGE_FLAG        = 0xDC; // bool changeInCamera (0x0550F174)

    // --- Native Unity::Camera (xác minh từ UnityFramework 1.64.11789525) ---
    static constexpr uintptr_t NATIVE_CAM_ACTIVE_ENABLED  = 0x39;  // bool Behaviour::isActiveAndEnabled (0x0A46E880)
    static constexpr uintptr_t NATIVE_CAM_VIEW_MATRIX     = 0x80;  // Matrix4x4 m_WorldToCameraMatrix (0x0AAC0B88)
    static constexpr uintptr_t NATIVE_CAM_PROJ_MATRIX     = 0xC0;  // Matrix4x4 m_ProjectionMatrix (0x0AABE2F4)
    static constexpr uintptr_t NATIVE_CAM_VP_MATRIX       = 0x100; // Matrix4x4 m_WorldToClipMatrix (0x0AAC2880)
    static constexpr uintptr_t NATIVE_CAM_FOV             = 0x180; // float m_FieldOfView (0x0AABE248)
    static constexpr uintptr_t NATIVE_CAM_DIRTY_PROJ      = 0x510; // uint8_t m_DirtyProjectionMatrix (0x0AABE148)

    // --- Native Unity::Transform (xác minh từ Transform::GetPosition 0x0A724164 & 0x0A71DBA0) ---
    static constexpr uintptr_t NATIVE_TRANS_HIERARCHY     = 0x38; // TransformHierarchy*
    static constexpr uintptr_t NATIVE_TRANS_INDEX         = 0x40; // int32_t index trong hierarchy
    static constexpr uintptr_t HIERARCHY_LOCAL_TRS_PTR    = 0x18; // trsX* (stride = 0x30: pos4, rot4, scale4)
    static constexpr uintptr_t HIERARCHY_PARENT_IDX_PTR   = 0x20; // int32_t* parentIndices

    // --- Kyrios.Actor.ActorManager ---
    static constexpr uintptr_t GAMEOBJMGR_HERO_ACTORS     = 0x20; // List<PoolObjHandle<ActorLinker>> HeroActors
    static constexpr bool HERO_LIST_USES_POOL_HANDLE      = true;
    static constexpr uintptr_t POOL_HANDLE_STRIDE         = 0x10;
    static constexpr uintptr_t POOL_HANDLE_PTR_OFFSET     = 0x08; // ActorLinker* _handleObj

    // --- Assets.Scripts.GameLogic.GameKernal.Player ---
    static constexpr uintptr_t PLAYER_CAPTAIN_ACTOR       = 0x1A0; // CaptainLinker (+0x198) -> _handleObj (+0x08)

    // --- Kyrios.Actor.ActorLinker ---
    static constexpr uintptr_t ACTOR_SKILL_CONTROL        = 0x18;  // SkillComponent*
    static constexpr uintptr_t ACTOR_VALUE_COMPONENT      = 0x28;  // ValueLinkerComponent*
    static constexpr uintptr_t ACTOR_CHAR_INFO            = 0x120; // CActorInfo* CharInfo
    static constexpr uintptr_t ACTOR_NAME_IL2CPP_STR      = 0x178; // System.String* name
    static constexpr uintptr_t ACTOR_LOCATION_VINT3       = 0x18C; // VInt3 _location (dự phòng nếu thiếu Transform)
    static constexpr uintptr_t ACTOR_VISIBLE_BOOL         = 0x1DD; // bool <bVisible>k__BackingField
    static constexpr uintptr_t ACTOR_THE_ACTOR_META       = 0x218; // Struct ActorMeta (unboxed)
    static constexpr uintptr_t ACTOR_META_CAMP_OFFSET     = 0x14;  // COM_PLAYERCAMP ActorCamp (0x218 + 0x14 = 0x22C)
    static constexpr uintptr_t ACTOR_STATIC_RES_NAME      = 0x438; // TheStaticData (+0x2A0) + ResInfo (+0x198) + Name (+0x00)
    static constexpr uintptr_t ACTOR_MY_TRANSFORM         = 0x480; // UnityEngine.Transform* myTransform (0x06FEBA6C)

    // --- Assets.Scripts.GameLogic.CActorInfo ---
    static constexpr uintptr_t CACTORINFO_NAME_STR        = 0x10;  // System.String* ActorName

    // --- Kyrios.Actor.ValueLinkerComponent ---
    static constexpr uintptr_t VALUE_HP_CURRENT           = 0x40;  // int actorHp (0x070279A4)
    static constexpr uintptr_t VALUE_HP_MAX               = 0x44;  // int actorHpTotal (0x070279B4)

    // --- Assets.Scripts.GameLogic.SkillComponent & SkillSlot ---
    static constexpr uintptr_t SKILL_SLOT_ARRAY           = 0x30;  // SkillSlot[] SkillSlotArray
    static constexpr uintptr_t SKILL_SLOT_CUR_CD_MS       = 0x50;  // int curSkillCD ms (0x065E1768)
    static constexpr uintptr_t SKILL_SLOT_MAX_CD_MS       = 0x54;  // int curSkillMaxCD ms (0x065E1AF4)
    static constexpr int SKILL_INDEX_S1                   = 1;
    static constexpr int SKILL_INDEX_S2                   = 2;
    static constexpr int SKILL_INDEX_ULT                  = 3;
    static constexpr int SKILL_INDEX_SPELL                = 5;
}

struct Vec2f {
    float x = 0.0f;
    float y = 0.0f;
};

struct Vec3f {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

struct Vec4f {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
    float w = 0.0f;
};

struct TrsX {
    Vec4f pos;
    Vec4f rot;
    Vec4f scale;
};

struct Mat4f {
    float m[16] = {0.0f};
};

struct VInt3 {
    int32_t x = 0;
    int32_t y = 0;
    int32_t z = 0;

    Vec3f toUnityVec3() const {
        return {
            static_cast<float>(x) * 0.001f,
            static_cast<float>(y) * 0.001f,
            static_cast<float>(z) * 0.001f
        };
    }
};

struct HeroSkillCD {
    float remainingSec = 0.0f; // 0 = Sẵn sàng (chấm xanh)
    float maxSec = 10.0f;
    bool isSpell = false;      // Ô thứ 4 = Phép bổ trợ
};

struct EnemyHeroEntity {
    uintptr_t actorPtr = 0;
    int slotIndex = 0;
    std::string heroName = "Enemy";
    std::string spellShort = "TB";
    bool isAlive = true;
    bool isVisible = true;
    float respawnSec = 0.0f;
    float hp = 1000.0f;
    float maxHp = 1000.0f;
    float hitboxRadius = 24.0f;
    Vec3f worldPos;
    Vec3f worldVel;
    HeroSkillCD skills[4];     // [0]=S1, [1]=S2, [2]=Ult, [3]=Phép bổ trợ
};

// ============================================================================
// BỘ ĐỌC / GHI BỘ NHỚ AN TOÀN (TRÁNH VĂNG GAME KHI CON TRỎ CHƯA KHỞI TẠO)
// ============================================================================

class SafeMemory {
public:
    static uintptr_t getImageBase(const char* imageName) {
        uint32_t count = _dyld_image_count();
        for (uint32_t i = 0; i < count; ++i) {
            const char* name = _dyld_get_image_name(i);
            if (name && std::strstr(name, imageName) != nullptr) {
                return reinterpret_cast<uintptr_t>(_dyld_get_image_header(i));
            }
        }
        return 0;
    }

    static bool isValidPtr(uintptr_t addr) {
        return addr >= 0x100000000ULL && addr < 0x0000800000000000ULL;
    }

    template <typename T>
    static bool read(uintptr_t address, T& outValue) {
        if (!isValidPtr(address)) {
            return false;
        }
        vm_size_t outSize = 0;
        kern_return_t kr = vm_read_overwrite(
            mach_task_self(),
            static_cast<vm_address_t>(address),
            sizeof(T),
            reinterpret_cast<vm_address_t>(&outValue),
            &outSize
        );
        return (kr == KERN_SUCCESS && outSize == sizeof(T));
    }

    template <typename T>
    static bool write(uintptr_t address, const T& value) {
        if (!isValidPtr(address)) {
            return false;
        }
        kern_return_t kr = vm_write(
            mach_task_self(),
            static_cast<vm_address_t>(address),
            reinterpret_cast<vm_offset_t>(&value),
            static_cast<mach_msg_type_number_t>(sizeof(T))
        );
        return (kr == KERN_SUCCESS);
    }

    // Đọc chuỗi UTF-16 IL2CPP (length ở +0x08, chars ở +0x0C) sang UTF-8 chuẩn (hỗ trợ cả tiếng Việt)
    static std::string readIl2CppString(uintptr_t strPtr, int maxChars = 24) {
        if (!isValidPtr(strPtr)) return "";
        int32_t len = 0;
        if (!read(strPtr + AOVFields::IL2CPP_STRING_LENGTH, len) || len <= 0 || len > 128) return "";
        int count = (len < maxChars) ? len : maxChars;
        std::string out;
        out.reserve(count * 2);
        for (int i = 0; i < count; ++i) {
            uint16_t ch = 0;
            if (!read(strPtr + AOVFields::IL2CPP_STRING_CHARS + i * 2, ch)) break;
            if (ch < 32) continue;
            if (ch < 0x80) {
                out.push_back(static_cast<char>(ch));
            } else if (ch < 0x800) {
                out.push_back(static_cast<char>(0xC0 | (ch >> 6)));
                out.push_back(static_cast<char>(0x80 | (ch & 0x3F)));
            } else {
                out.push_back(static_cast<char>(0xE0 | (ch >> 12)));
                out.push_back(static_cast<char>(0x80 | ((ch >> 6) & 0x3F)));
                out.push_back(static_cast<char>(0x80 | (ch & 0x3F)));
            }
        }
        return out;
    }
};

// ============================================================================
// CẦU NỐI ĐỌC / TINH CHỈNH THUẦN BỘ NHỚ (100% vm_read / vm_write, 0 LẦN GỌI HÀM)
// ============================================================================

class UnityRvaBridge {
public:
    uintptr_t imageBase = 0;

    // Lưu giá trị gốc để khôi phục sạch sẽ khi tắt Cam Xa hoặc tắt Xóa Sương Mù
    uintptr_t cachedMobaCam = 0;
    float baseZoomRate = 0.0f;
    uintptr_t cachedNativeCam = 0;
    float baseCamFov = 0.0f;

    uintptr_t cachedFowSettings = 0;
    float baseFowIntensity = 1.0f;
    float baseFowIntensity2 = 1.0f;
    float baseFowFade = 1.0f;

    bool init() {
        imageBase = SafeMemory::getImageBase(AOVRva::TARGET_IMAGE);
        return isReady();
    }

    bool isReady() const {
        return imageBase != 0 &&
               AOVRva::TAG_MANAGER_MAP_PTR != 0 &&
               AOVRva::KYRIOS_HASINSTANCE_MI != 0;
    }

    bool isRuntimeSafe() const {
        if (!isReady()) return false;
        uint8_t mgrInited = 0;
        if (!SafeMemory::read(imageBase + AOVRva::KYRIOS_ACTORMGR_INIT_FLAG, mgrInited) ||
            mgrInited == 0) {
            return false;
        }
        return true;
    }

    static bool isValidUnityObject(void* obj) {
        uintptr_t addr = reinterpret_cast<uintptr_t>(obj);
        if (!SafeMemory::isValidPtr(addr)) return false;
        uintptr_t cachedPtr = 0;
        if (!SafeMemory::read(addr + AOVFields::UNITY_OBJ_CACHED_PTR, cachedPtr)) return false;
        return SafeMemory::isValidPtr(cachedPtr);
    }

    static bool isMatrixValid(const Mat4f& mat) {
        float absSum = 0.0f;
        for (int i = 0; i < 16; ++i) {
            if (!std::isfinite(mat.m[i])) return false;
            absSum += std::fabs(mat.m[i]);
        }
        return absSum > 1e-3f;
    }

    // Đọc thuần bộ nhớ MonoSingleton<T>::_instance qua MethodInfo*
    uintptr_t readMonoSingletonFromMI(uintptr_t miRva) const {
        if (!isReady() || miRva == 0) return 0;
        uintptr_t mi = 0, klass = 0, rgctx = 0, monoKlass = 0, staticFields = 0, inst = 0;
        if (!SafeMemory::read(imageBase + miRva, mi) || !SafeMemory::isValidPtr(mi)) return 0;
        if (!SafeMemory::read(mi + 0x20, klass) || !SafeMemory::isValidPtr(klass)) return 0;
        if (!SafeMemory::read(klass + 0xC0, rgctx) || !SafeMemory::isValidPtr(rgctx)) return 0;
        if (!SafeMemory::read(rgctx + 0x10, monoKlass) || !SafeMemory::isValidPtr(monoKlass)) return 0;
        if (!SafeMemory::read(monoKlass + 0xB8, staticFields) || !SafeMemory::isValidPtr(staticFields)) return 0;
        if (!SafeMemory::read(staticFields + 0x00, inst) || !isValidUnityObject(reinterpret_cast<void*>(inst))) return 0;
        return inst;
    }

    uintptr_t getKyriosFrameworkPtr() const {
        if (!isRuntimeSafe()) return 0;
        return readMonoSingletonFromMI(AOVRva::KYRIOS_HASINSTANCE_MI);
    }

    uintptr_t getCameraSystemPtr() const {
        if (!isRuntimeSafe()) return 0;
        return readMonoSingletonFromMI(AOVRva::CAMERASYSTEM_GETINST_MI);
    }

    // Đọc tọa độ 3D thật từ UnityEngine.Transform* (khớp 100% Transform::GetPosition @ 0x0A724164)
    static bool readTransformWorldPos(uintptr_t managedTransform, Vec3f& outPos) {
        if (!SafeMemory::isValidPtr(managedTransform)) return false;
        uintptr_t nativeTrans = 0;
        if (!SafeMemory::read(managedTransform + AOVFields::UNITY_OBJ_CACHED_PTR, nativeTrans) ||
            !SafeMemory::isValidPtr(nativeTrans)) {
            return false;
        }

        uintptr_t hierarchy = 0;
        int32_t index = -1;
        if (!SafeMemory::read(nativeTrans + AOVFields::NATIVE_TRANS_HIERARCHY, hierarchy) ||
            !SafeMemory::read(nativeTrans + AOVFields::NATIVE_TRANS_INDEX, index) ||
            !SafeMemory::isValidPtr(hierarchy) || index < 0 || index > 65536) {
            return false;
        }

        uintptr_t trsArr = 0, parentArr = 0;
        if (!SafeMemory::read(hierarchy + AOVFields::HIERARCHY_LOCAL_TRS_PTR, trsArr) ||
            !SafeMemory::read(hierarchy + AOVFields::HIERARCHY_PARENT_IDX_PTR, parentArr) ||
            !SafeMemory::isValidPtr(trsArr) || !SafeMemory::isValidPtr(parentArr)) {
            return false;
        }

        TrsX cur;
        if (!SafeMemory::read(trsArr + static_cast<uintptr_t>(index) * sizeof(TrsX), cur)) {
            return false;
        }
        Vec3f result = {cur.pos.x, cur.pos.y, cur.pos.z};

        int32_t parentIdx = -1;
        if (!SafeMemory::read(parentArr + static_cast<uintptr_t>(index) * sizeof(int32_t), parentIdx)) {
            return false;
        }

        for (int depth = 0; depth < 32 && parentIdx >= 0 && parentIdx <= 65536; ++depth) {
            TrsX p;
            if (!SafeMemory::read(trsArr + static_cast<uintptr_t>(parentIdx) * sizeof(TrsX), p)) {
                return false;
            }
            // Scale -> Rotate by quaternion -> Translate (khớp chuẩn Unity Transform::GetPosition)
            float sx = result.x * p.scale.x;
            float sy = result.y * p.scale.y;
            float sz = result.z * p.scale.z;

            float qx = p.rot.x, qy = p.rot.y, qz = p.rot.z, qw = p.rot.w;
            float tx = 2.0f * (qy * sz - qz * sy);
            float ty = 2.0f * (qz * sx - qx * sz);
            float tz = 2.0f * (qx * sy - qy * sx);

            result.x = p.pos.x + sx + qw * tx + (qy * tz - qz * ty);
            result.y = p.pos.y + sy + qw * ty + (qz * tx - qx * tz);
            result.z = p.pos.z + sz + qw * tz + (qx * ty - qy * tx);

            int32_t nextParent = -1;
            if (!SafeMemory::read(parentArr + static_cast<uintptr_t>(parentIdx) * sizeof(int32_t), nextParent)) {
                break;
            }
            parentIdx = nextParent;
        }

        if (!std::isfinite(result.x) || !std::isfinite(result.y) || !std::isfinite(result.z)) {
            return false;
        }
        outPos = result;
        return true;
    }

    // Ưu tiên lấy Camera chính của trận đấu từ CameraSystem.m_mainCamera (+0x108), dự phòng TagManager
    uintptr_t findMainCameraNativePtr() const {
        if (!isReady()) return 0;

        uintptr_t camSys = getCameraSystemPtr();
        if (SafeMemory::isValidPtr(camSys)) {
            uintptr_t managedCam = 0;
            if (SafeMemory::read(camSys + AOVFields::CAMSYS_MAIN_CAMERA, managedCam) &&
                SafeMemory::isValidPtr(managedCam)) {
                uintptr_t nativeCam = 0;
                if (SafeMemory::read(managedCam + AOVFields::UNITY_OBJ_CACHED_PTR, nativeCam) &&
                    SafeMemory::isValidPtr(nativeCam)) {
                    uint8_t activeEnabled = 0;
                    if (SafeMemory::read(nativeCam + AOVFields::NATIVE_CAM_ACTIVE_ENABLED, activeEnabled) &&
                        activeEnabled != 0) {
                        return nativeCam;
                    }
                }
            }
        }

        // Dự phòng: quét TagManager (Tag 5 = MainCamera)
        uintptr_t tagMapPtr = 0;
        if (!SafeMemory::read(imageBase + AOVRva::TAG_MANAGER_MAP_PTR, tagMapPtr) ||
            !SafeMemory::isValidPtr(tagMapPtr)) {
            return 0;
        }

        uintptr_t buckets = 0;
        uint32_t bucketMask = 0;
        if (!SafeMemory::read(tagMapPtr + 0x00, buckets) ||
            !SafeMemory::read(tagMapPtr + 0x08, bucketMask) ||
            !SafeMemory::isValidPtr(buckets) ||
            (bucketMask & 7u) != 0) {
            return 0;
        }

        uint32_t numBuckets = (bucketMask >> 3) + 1;
        if (numBuckets == 0 || numBuckets > 4096) return 0;

        uint32_t camTypeMin = 0, camTypeRange = 0;
        if (!SafeMemory::read(imageBase + AOVRva::CAMERA_RTTI_RANGE, camTypeMin) ||
            !SafeMemory::read(imageBase + AOVRva::CAMERA_RTTI_RANGE + 4, camTypeRange) ||
            camTypeRange == 0) {
            return 0;
        }

        uintptr_t listHead = 0;
        for (uint32_t i = 0; i < numBuckets; ++i) {
            uintptr_t entryAddr = buckets + static_cast<uintptr_t>(i) * 0x18;
            uint32_t hash = 0xFFFFFFFFu;
            uint32_t tag = 0;
            if (!SafeMemory::read(entryAddr + 0x00, hash)) break;
            if (hash >= 0xFFFFFFFEu) continue;
            if (!SafeMemory::read(entryAddr + 0x08, tag)) continue;
            if (tag == 5u) {
                SafeMemory::read(entryAddr + 0x10, listHead);
                break;
            }
        }
        if (!SafeMemory::isValidPtr(listHead)) return 0;

        uintptr_t node = 0;
        if (!SafeMemory::read(listHead + 0x08, node)) return 0;

        for (int iter = 0; iter < 64 && SafeMemory::isValidPtr(node) && node != listHead; ++iter) {
            uintptr_t gameObj = 0;
            if (SafeMemory::read(node + 0x10, gameObj) && SafeMemory::isValidPtr(gameObj)) {
                uintptr_t compArr = 0;
                uint64_t compCnt = 0;
                if (SafeMemory::read(gameObj + 0x30, compArr) &&
                    SafeMemory::read(gameObj + 0x40, compCnt) &&
                    SafeMemory::isValidPtr(compArr) &&
                    compCnt > 0 && compCnt <= 128) {
                    for (uint64_t k = 0; k < compCnt; ++k) {
                        uint32_t compType = 0;
                        if (!SafeMemory::read(compArr + k * 0x10, compType)) break;
                        if (static_cast<uint32_t>(compType - camTypeMin) < camTypeRange) {
                            uintptr_t nativeCam = 0;
                            if (SafeMemory::read(compArr + k * 0x10 + 0x08, nativeCam) &&
                                SafeMemory::isValidPtr(nativeCam)) {
                                uint8_t activeEnabled = 0;
                                if (SafeMemory::read(nativeCam + AOVFields::NATIVE_CAM_ACTIVE_ENABLED, activeEnabled) &&
                                    activeEnabled != 0) {
                                    return nativeCam;
                                }
                            }
                        }
                    }
                }
            }
            uintptr_t nextNode = 0;
            if (!SafeMemory::read(node + 0x08, nextNode)) break;
            node = nextNode;
        }
        return 0;
    }

    // Luôn tự tính Projection (+0xC0) * View (+0x80) mỗi khung hình để KHÔNG bị dính ma trận +0x100 cũ/lệch!
    bool readCameraViewProj(uintptr_t nativeCam, Mat4f& outVP) const {
        if (!SafeMemory::isValidPtr(nativeCam)) return false;

        Mat4f view, proj;
        if (SafeMemory::read(nativeCam + AOVFields::NATIVE_CAM_VIEW_MATRIX, view) &&
            SafeMemory::read(nativeCam + AOVFields::NATIVE_CAM_PROJ_MATRIX, proj) &&
            isMatrixValid(view) && isMatrixValid(proj)) {
            Mat4f prod;
            for (int col = 0; col < 4; ++col) {
                for (int row = 0; row < 4; ++row) {
                    float sum = 0.0f;
                    for (int k = 0; k < 4; ++k) {
                        sum += proj.m[k * 4 + row] * view.m[col * 4 + k];
                    }
                    prod.m[col * 4 + row] = sum;
                }
            }
            if (isMatrixValid(prod)) {
                outVP = prod;
                return true;
            }
        }

        // Dự phòng cuối cùng nếu View hoặc Proj đang tạm bằng 0
        Mat4f vp;
        if (SafeMemory::read(nativeCam + AOVFields::NATIVE_CAM_VP_MATRIX, vp) && isMatrixValid(vp)) {
            outVP = vp;
            return true;
        }
        return false;
    }

    // Chiếu tọa độ 3D Unity -> tọa độ điểm (Point) UIKit iOS (column-major)
    static bool projectWorldToUI(
        const Mat4f& vp,
        const Vec3f& worldPos,
        float uiBoundsW,
        float uiBoundsH,
        Vec2f& outUI
    ) {
        float clipX = worldPos.x * vp.m[0] + worldPos.y * vp.m[4] + worldPos.z * vp.m[8]  + vp.m[12];
        float clipY = worldPos.x * vp.m[1] + worldPos.y * vp.m[5] + worldPos.z * vp.m[9]  + vp.m[13];
        float clipW = worldPos.x * vp.m[3] + worldPos.y * vp.m[7] + worldPos.z * vp.m[11] + vp.m[15];
        if (!std::isfinite(clipX) || !std::isfinite(clipY) || !std::isfinite(clipW)) return false;
        if (clipW <= 0.05f) return false;

        float invW = 1.0f / clipW;
        float ndcX = clipX * invW;
        float ndcY = clipY * invW;

        outUI.x = (ndcX + 1.0f) * 0.5f * uiBoundsW;
        outUI.y = (1.0f - ndcY) * 0.5f * uiBoundsH;
        return std::isfinite(outUI.x) && std::isfinite(outUI.y);
    }

    // Tăng tầm nhìn (Cam Xa) trực tiếp qua Moba_Camera._currentZoomRate (+0x98) + changeInCamera (+0xDC)
    void applyCameraZoom(uintptr_t nativeCam, float zoomMultiplier) {
        uintptr_t camSys = getCameraSystemPtr();
        bool appliedMoba = false;

        if (SafeMemory::isValidPtr(camSys)) {
            uintptr_t mobaCam = 0;
            if (SafeMemory::read(camSys + AOVFields::CAMSYS_MOBA_CAMERA, mobaCam) &&
                isValidUnityObject(reinterpret_cast<void*>(mobaCam))) {
                float curRate = 0.0f;
                if (SafeMemory::read(mobaCam + AOVFields::MOBACAM_CUR_ZOOM_RATE, curRate) &&
                    std::isfinite(curRate) && curRate > 0.2f && curRate < 10.0f) {
                    if (cachedMobaCam != mobaCam || baseZoomRate < 0.2f) {
                        cachedMobaCam = mobaCam;
                        baseZoomRate = curRate;
                    }
                    float targetRate = baseZoomRate * zoomMultiplier;
                    if (std::fabs(curRate - targetRate) > 0.01f) {
                        uint8_t dirty = 1;
                        SafeMemory::write(mobaCam + AOVFields::MOBACAM_CUR_ZOOM_RATE, targetRate);
                        SafeMemory::write(mobaCam + AOVFields::MOBACAM_UNIFORM_ZOOM_RATE, zoomMultiplier);
                        SafeMemory::write(mobaCam + AOVFields::MOBACAM_CHANGE_FLAG, dirty);
                    }
                    appliedMoba = true;
                }
            }
        }

        // Dự phòng qua góc rộng FOV của Unity::Camera nếu Moba_Camera chưa áp dụng được
        if (!appliedMoba && SafeMemory::isValidPtr(nativeCam)) {
            float curFov = 0.0f;
            if (SafeMemory::read(nativeCam + AOVFields::NATIVE_CAM_FOV, curFov) &&
                std::isfinite(curFov) && curFov >= 15.0f && curFov <= 110.0f) {
                if (cachedNativeCam != nativeCam || baseCamFov < 15.0f) {
                    cachedNativeCam = nativeCam;
                    baseCamFov = curFov;
                }
                float targetFov = baseCamFov * (1.0f + (zoomMultiplier - 1.0f) * 0.55f);
                if (targetFov > 88.0f) targetFov = 88.0f;
                if (std::fabs(curFov - targetFov) > 0.1f) {
                    uint8_t dirtyProj = 1;
                    SafeMemory::write(nativeCam + AOVFields::NATIVE_CAM_FOV, targetFov);
                    SafeMemory::write(nativeCam + AOVFields::NATIVE_CAM_DIRTY_PROJ, dirtyProj);
                }
            }
        }
    }

    // Xóa lớp phủ tối của hiệu ứng sương mù (FogOfWarSettings & CameraFog)
    void applyClearFogEffect(bool clearFog) {
        uintptr_t kf = getKyriosFrameworkPtr();
        if (SafeMemory::isValidPtr(kf)) {
            uintptr_t fowMgr = 0;
            if (SafeMemory::read(kf + AOVFields::KYRIOS_FOW_MGR, fowMgr) && SafeMemory::isValidPtr(fowMgr)) {
                uintptr_t fow = 0;
                if (SafeMemory::read(fowMgr + AOVFields::VFOWMGR_FOW, fow) && SafeMemory::isValidPtr(fow)) {
                    uintptr_t settings = 0;
                    if (SafeMemory::read(fow + AOVFields::FOW_SETTINGS, settings) &&
                        isValidUnityObject(reinterpret_cast<void*>(settings))) {
                        if (cachedFowSettings != settings) {
                            cachedFowSettings = settings;
                            SafeMemory::read(settings + AOVFields::FOWSET_INTENSITY, baseFowIntensity);
                            SafeMemory::read(settings + AOVFields::FOWSET_FOW_INTENSITY, baseFowIntensity2);
                            SafeMemory::read(settings + AOVFields::FOWSET_FADE_FACTOR, baseFowFade);
                        }
                        if (clearFog) {
                            float zero = 0.0f;
                            SafeMemory::write(settings + AOVFields::FOWSET_INTENSITY, zero);
                            SafeMemory::write(settings + AOVFields::FOWSET_FOW_INTENSITY, zero);
                            SafeMemory::write(settings + AOVFields::FOWSET_FADE_FACTOR, zero);
                        } else {
                            SafeMemory::write(settings + AOVFields::FOWSET_INTENSITY, baseFowIntensity);
                            SafeMemory::write(settings + AOVFields::FOWSET_FOW_INTENSITY, baseFowIntensity2);
                            SafeMemory::write(settings + AOVFields::FOWSET_FADE_FACTOR, baseFowFade);
                        }
                    }
                }
            }
        }

        uintptr_t camSys = getCameraSystemPtr();
        if (SafeMemory::isValidPtr(camSys) && clearFog) {
            uint8_t off = 0;
            float farDist = 9999.0f;
            float zero = 0.0f;
            SafeMemory::write(camSys + AOVFields::CAMSYS_BASE_FOG_ENABLE, off);
            SafeMemory::write(camSys + AOVFields::CAMSYS_BASE_FOG_START, farDist);
            SafeMemory::write(camSys + AOVFields::CAMSYS_BASE_FOG_END, farDist);

            uintptr_t fogPtrs[2] = {0, 0};
            SafeMemory::read(camSys + AOVFields::CAMSYS_MOBA_CAMERA_FOG, fogPtrs[0]);
            SafeMemory::read(camSys + AOVFields::CAMSYS_ACTIVE_CAMERA_FOG, fogPtrs[1]);
            for (uintptr_t fogObj : fogPtrs) {
                if (isValidUnityObject(reinterpret_cast<void*>(fogObj))) {
                    SafeMemory::write(fogObj + AOVFields::CAMFOG_ENABLE, off);
                    SafeMemory::write(fogObj + AOVFields::CAMFOG_DENSITY, zero);
                    SafeMemory::write(fogObj + AOVFields::CAMFOG_START_DIST, farDist);
                    SafeMemory::write(fogObj + AOVFields::CAMFOG_END_DIST, farDist);
                }
            }
        }
    }

    uintptr_t getGameObjMgr() const {
        uintptr_t kf = getKyriosFrameworkPtr();
        if (!SafeMemory::isValidPtr(kf)) return 0;
        uintptr_t mgr = 0;
        if (!SafeMemory::read(kf + AOVFields::KYRIOS_ACTOR_MANAGER, mgr) || !SafeMemory::isValidPtr(mgr)) {
            return 0;
        }
        return mgr;
    }

    uintptr_t getLocalActorPtr() const {
        uintptr_t kf = getKyriosFrameworkPtr();
        if (!SafeMemory::isValidPtr(kf)) return 0;

        uintptr_t centerAddr = 0;
        if (!SafeMemory::read(kf + AOVFields::KYRIOS_HOST_LOGIC, centerAddr) ||
            !SafeMemory::isValidPtr(centerAddr)) {
            return 0;
        }

        uintptr_t hostAddr = 0;
        if (!SafeMemory::read(centerAddr + AOVFields::VHOSTLOGIC_HOST_PLAYER, hostAddr) ||
            !SafeMemory::isValidPtr(hostAddr)) {
            return 0;
        }

        uintptr_t captainActor = 0;
        if (!SafeMemory::read(hostAddr + AOVFields::PLAYER_CAPTAIN_ACTOR, captainActor) ||
            !SafeMemory::isValidPtr(captainActor)) {
            return 0;
        }
        return captainActor;
    }

    // Đọc danh sách con trỏ ActorLinker* từ ActorManager.HeroActors
    std::vector<uintptr_t> readHeroActors() const {
        std::vector<uintptr_t> result;
        uintptr_t mgr = getGameObjMgr();
        if (!SafeMemory::isValidPtr(mgr)) return result;

        uintptr_t listPtr = 0;
        if (!SafeMemory::read(mgr + AOVFields::GAMEOBJMGR_HERO_ACTORS, listPtr) ||
            !SafeMemory::isValidPtr(listPtr)) {
            return result;
        }

        uintptr_t itemsArr = 0;
        int32_t listSize = 0;
        if (!SafeMemory::read(listPtr + AOVFields::IL2CPP_LIST_ITEMS, itemsArr) ||
            !SafeMemory::read(listPtr + AOVFields::IL2CPP_LIST_SIZE, listSize)) {
            return result;
        }
        if (!SafeMemory::isValidPtr(itemsArr) || listSize <= 0 || listSize > 20) {
            return result;
        }

        uintptr_t dataStart = itemsArr + AOVFields::IL2CPP_ARRAY_DATA;
        uintptr_t stride = AOVFields::HERO_LIST_USES_POOL_HANDLE ? AOVFields::POOL_HANDLE_STRIDE : sizeof(uintptr_t);
        uintptr_t ptrOff = AOVFields::HERO_LIST_USES_POOL_HANDLE ? AOVFields::POOL_HANDLE_PTR_OFFSET : 0;

        for (int32_t i = 0; i < listSize; ++i) {
            uintptr_t actorPtr = 0;
            if (SafeMemory::read(dataStart + i * stride + ptrOff, actorPtr) &&
                SafeMemory::isValidPtr(actorPtr)) {
                result.push_back(actorPtr);
            }
        }
        return result;
    }

    // Đọc thông số 1 tướng (phe, tọa độ 3D thật từ Transform, tên tướng thật, máu, tầm nhìn, 4 ô hồi chiêu)
    bool readActorState(uintptr_t actorPtr, int& outCamp, EnemyHeroEntity& outEntity) const {
        if (!SafeMemory::isValidPtr(actorPtr)) return false;
        outEntity.actorPtr = actorPtr;

        // 1. Phe (ActorCamp)
        int32_t camp = -1;
        SafeMemory::read(actorPtr + AOVFields::ACTOR_THE_ACTOR_META + AOVFields::ACTOR_META_CAMP_OFFSET, camp);
        outCamp = camp;

        // 2. Vị trí 3D: ưu tiên đọc trực tiếp từ myTransform (+0x480) để khớp 100% chân nhân vật trên màn hình
        bool gotPos = false;
        uintptr_t myTransform = 0;
        if (SafeMemory::read(actorPtr + AOVFields::ACTOR_MY_TRANSFORM, myTransform) &&
            SafeMemory::isValidPtr(myTransform)) {
            gotPos = readTransformWorldPos(myTransform, outEntity.worldPos);
        }
        if (!gotPos) {
            VInt3 loc;
            if (!SafeMemory::read(actorPtr + AOVFields::ACTOR_LOCATION_VINT3, loc)) {
                return false;
            }
            outEntity.worldPos = loc.toUnityVec3();
        }

        // 3. Tên tướng thật: ưu tiên TheStaticData.ResInfo.Name (+0x438) -> CharInfo.ActorName (+0x120->+0x10) -> name (+0x178)
        std::string parsedName;
        uintptr_t staticNamePtr = 0;
        if (SafeMemory::read(actorPtr + AOVFields::ACTOR_STATIC_RES_NAME, staticNamePtr)) {
            parsedName = SafeMemory::readIl2CppString(staticNamePtr);
        }
        if (parsedName.empty()) {
            uintptr_t charInfo = 0;
            if (SafeMemory::read(actorPtr + AOVFields::ACTOR_CHAR_INFO, charInfo) &&
                SafeMemory::isValidPtr(charInfo)) {
                uintptr_t infoNamePtr = 0;
                if (SafeMemory::read(charInfo + AOVFields::CACTORINFO_NAME_STR, infoNamePtr)) {
                    parsedName = SafeMemory::readIl2CppString(infoNamePtr);
                }
            }
        }
        if (parsedName.empty()) {
            uintptr_t nameStrPtr = 0;
            if (SafeMemory::read(actorPtr + AOVFields::ACTOR_NAME_IL2CPP_STR, nameStrPtr)) {
                parsedName = SafeMemory::readIl2CppString(nameStrPtr);
            }
        }
        if (!parsedName.empty()) {
            outEntity.heroName = parsedName;
        }

        // 4. Máu & trạng thái Sống/Chết
        uintptr_t valComp = 0;
        if (SafeMemory::read(actorPtr + AOVFields::ACTOR_VALUE_COMPONENT, valComp) &&
            SafeMemory::isValidPtr(valComp)) {
            int32_t hp = 0, maxHp = 0;
            if (SafeMemory::read(valComp + AOVFields::VALUE_HP_CURRENT, hp) &&
                SafeMemory::read(valComp + AOVFields::VALUE_HP_MAX, maxHp) &&
                maxHp > 0) {
                outEntity.hp = static_cast<float>(hp);
                outEntity.maxHp = static_cast<float>(maxHp);
                outEntity.isAlive = (hp > 0);
            }
        }

        // 5. Tầm nhìn trên ActorLinker (bool bVisible tại +0x1DD)
        uint8_t visFlag = 1;
        if (SafeMemory::read(actorPtr + AOVFields::ACTOR_VISIBLE_BOOL, visFlag)) {
            outEntity.isVisible = (visFlag != 0);
        }

        // 6. Hồi chiêu 4 ô: S1, S2, S3 (Ult), Phép bổ trợ (mili-giây -> giây)
        uintptr_t skillComp = 0;
        if (SafeMemory::read(actorPtr + AOVFields::ACTOR_SKILL_CONTROL, skillComp) &&
            SafeMemory::isValidPtr(skillComp)) {
            uintptr_t slotArr = 0;
            uint32_t arrLen = 0;
            if (SafeMemory::read(skillComp + AOVFields::SKILL_SLOT_ARRAY, slotArr) &&
                SafeMemory::isValidPtr(slotArr) &&
                SafeMemory::read(slotArr + AOVFields::IL2CPP_ARRAY_LENGTH, arrLen) &&
                arrLen > 0 && arrLen <= 32) {
                const int indices[4] = {
                    AOVFields::SKILL_INDEX_S1,
                    AOVFields::SKILL_INDEX_S2,
                    AOVFields::SKILL_INDEX_ULT,
                    AOVFields::SKILL_INDEX_SPELL
                };
                for (int k = 0; k < 4; ++k) {
                    if (static_cast<uint32_t>(indices[k]) >= arrLen) continue;
                    uintptr_t slotPtr = 0;
                    if (SafeMemory::read(slotArr + AOVFields::IL2CPP_ARRAY_DATA + indices[k] * sizeof(uintptr_t), slotPtr) &&
                        SafeMemory::isValidPtr(slotPtr)) {
                        int32_t curCdMs = 0, maxCdMs = 0;
                        SafeMemory::read(slotPtr + AOVFields::SKILL_SLOT_CUR_CD_MS, curCdMs);
                        SafeMemory::read(slotPtr + AOVFields::SKILL_SLOT_MAX_CD_MS, maxCdMs);
                        outEntity.skills[k].remainingSec = (curCdMs > 0) ? (curCdMs * 0.001f) : 0.0f;
                        outEntity.skills[k].maxSec = (maxCdMs > 0) ? (maxCdMs * 0.001f) : 10.0f;
                        outEntity.skills[k].isSpell = (k == 3);
                    }
                }
            }
        }
        return true;
    }
};

// ============================================================================
// TOÁN HỌC DỰ ĐOÁN CHẶN ĐẦU (AUTO-AIM INTERCEPT)
// ============================================================================

inline bool predictSkillshotIntercept(
    const Vec3f& caster,
    const EnemyHeroEntity& target,
    float projectileSpeed,
    float castDelay,
    float maxRange,
    Vec3f& outIntercept
) {
    if (!target.isAlive) {
        return false;
    }

    float tx = target.worldPos.x + target.worldVel.x * castDelay;
    float tz = target.worldPos.z + target.worldVel.z * castDelay;
    float dx = tx - caster.x;
    float dz = tz - caster.z;
    float vx = target.worldVel.x;
    float vz = target.worldVel.z;

    float a = (vx * vx + vz * vz) - (projectileSpeed * projectileSpeed);
    float b = 2.0f * (dx * vx + dz * vz);
    float c = dx * dx + dz * dz;

    float tHit = -1.0f;
    if (a > -1e-5f && a < 1e-5f) {
        if (b < -1e-5f || b > 1e-5f) {
            float cand = -c / b;
            if (cand > 0.0f) tHit = cand;
        }
    } else {
        float disc = b * b - 4.0f * a * c;
        if (disc >= 0.0f) {
            float s = __builtin_sqrtf(disc);
            float t1 = (-b - s) / (2.0f * a);
            float t2 = (-b + s) / (2.0f * a);
            if (t1 > 0.0f && t2 > 0.0f) tHit = (t1 < t2) ? t1 : t2;
            else if (t1 > 0.0f) tHit = t1;
            else if (t2 > 0.0f) tHit = t2;
        }
    }

    if (tHit < 0.0f) return false;

    outIntercept.x = tx + vx * tHit;
    outIntercept.y = target.worldPos.y;
    outIntercept.z = tz + vz * tHit;

    float dist = __builtin_hypotf(outIntercept.x - caster.x, outIntercept.z - caster.z);
    return dist <= (maxRange + 1.0f);
}
