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
// CẤU HÌNH OFFSET THUẦN BỘ NHỚ (iOS ARM64 — 0 LẦN GỌI HÀM GAME, TỐI ƯU CHỐNG VĂNG)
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
    // MethodInfo* của MonoSingleton<KyriosFramework>.HasInstance
    static constexpr uintptr_t KYRIOS_HASINSTANCE_MI      = 0x0D10C2B0;
    // MethodInfo* của MonoSingleton<CameraSystem>.GetInstance
    static constexpr uintptr_t CAMERASYSTEM_GETINST_MI    = 0x0D10C160;
    // MethodInfo* của Singleton<CBattleSystem>.GetInstance (Minimap Radar gốc)
    static constexpr uintptr_t CBATTLESYS_GETINST_MI      = 0x0D111528;
    // Độ phân giải render thật của Unity Screen.width / Screen.height (0x0A80B8D0 / 0x0A80B8DC)
    static constexpr uintptr_t UNITY_SCREEN_WIDTH         = 0x0D7A7E48;
    static constexpr uintptr_t UNITY_SCREEN_HEIGHT        = 0x0D7A7E4C;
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
    static constexpr uintptr_t KYRIOS_HOST_LOGIC          = 0x50; // KyriosFramework._hostLogic
    static constexpr uintptr_t VHOSTLOGIC_HOST_PLAYER     = 0x08; // Kyrios.VHostLogic.hostPlayer

    // --- CBattleSystem & MinimapSys & CMapTransferData (xác minh tại 0x05E9AD1C & 0x05F5FD90) ---
    static constexpr uintptr_t BATTLESYS_MINIMAP_SYS      = 0x30; // MinimapSys* <TheMinimapSys>
    static constexpr uintptr_t BATTLESYS_WORLD_UI_SMALL   = 0xC8; // Vector4 world_UI_Factor_Small
    static constexpr uintptr_t MINIMAP_TRANSFER_DATA      = 0x28; // CMapTransferData* mMapTransferData
    static constexpr uintptr_t TRANSFER_MM_SCREEN_SIZE    = 0x08; // Vector2 mmFinalScreenSize
    static constexpr uintptr_t TRANSFER_MM_SCREEN_POS     = 0x10; // Vector2 mmFinalScreenPos

    // --- CameraSystem (chỉ đọc Camera* chính của trận đấu, 100% không ghi bộ nhớ) ---
    static constexpr uintptr_t CAMSYS_MAIN_CAMERA         = 0x108;// Camera* m_mainCamera

    // --- Native Unity::Camera (xác minh từ UnityFramework 1.64.11789525) ---
    static constexpr uintptr_t NATIVE_CAM_ACTIVE_ENABLED  = 0x39;  // bool Behaviour::isActiveAndEnabled (0x0A46E880)
    static constexpr uintptr_t NATIVE_CAM_VIEW_MATRIX     = 0x80;  // Matrix4x4 m_WorldToCameraMatrix (0x0AAC0B88)
    static constexpr uintptr_t NATIVE_CAM_PROJ_MATRIX     = 0xC0;  // Matrix4x4 m_ProjectionMatrix (0x0AABE2F4)
    static constexpr uintptr_t NATIVE_CAM_VP_MATRIX       = 0x100; // Matrix4x4 m_WorldToClipMatrix (0x0AAC2880)

    // --- Native Unity::Transform (xác minh từ Transform::GetPosition 0x0A724164 & 0x0A71DBA0) ---
    static constexpr uintptr_t NATIVE_TRANS_HIERARCHY     = 0x38; // TransformHierarchy*
    static constexpr uintptr_t NATIVE_TRANS_INDEX         = 0x40; // int32_t index trong hierarchy
    static constexpr uintptr_t HIERARCHY_LOCAL_TRS_PTR    = 0x18; // trsX* (stride = 0x30)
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
    static constexpr uintptr_t ACTOR_LOCATION_VINT3       = 0x18C; // VInt3 _location (luôn cập nhật kể cả ngoài tầm nhìn)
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

struct MinimapTransformInfo {
    bool valid = false;
    Vec4f worldToUIFactor;
    Vec2f mmScreenPos;
    Vec2f mmScreenSize;
    float formScale = 1.0f;
    float unityScreenW = 1.0f;
    float unityScreenH = 1.0f;
};

struct HeroSkillCD {
    float remainingSec = 0.0f;
    float maxSec = 10.0f;
    bool isSpell = false;
};

struct EnemyHeroEntity {
    uintptr_t actorPtr = 0;
    int slotIndex = 0;
    std::string heroName = "Enemy";
    std::string spellShort = "TB";
    bool isAlive = true;
    bool isVisible = true;
    float hp = 1000.0f;
    float maxHp = 1000.0f;
    float hitboxRadius = 24.0f;
    float distToLocal = 0.0f;
    Vec3f worldPos;
    Vec3f worldVel;
    Vec2f screenPt;
    bool onScreen = false;
    bool inFront = false;
    Vec2f aimPt;
    bool hasAim = false;
    Vec2f minimapPt;
    bool hasMinimapPt = false;
    HeroSkillCD skills[4]; // [0]=S1, [1]=S2, [2]=Ult, [3]=Phép bổ trợ
};

// ============================================================================
// BỘ ĐỌC BỘ NHỚ AN TOÀN & GOM LỆNH (GIẢM SYSCALL ĐỂ KHÔNG TREO/LAG GAME)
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

    static bool readBytes(uintptr_t address, void* dst, size_t size) {
        if (!isValidPtr(address) || !dst || size == 0) {
            return false;
        }
        vm_size_t outSize = 0;
        kern_return_t kr = vm_read_overwrite(
            mach_task_self(),
            static_cast<vm_address_t>(address),
            static_cast<vm_size_t>(size),
            reinterpret_cast<vm_address_t>(dst),
            &outSize
        );
        return (kr == KERN_SUCCESS && outSize == size);
    }

    // Đọc 1 lần duy nhất toàn bộ chuỗi UTF-16 IL2CPP (chỉ 2 syscall thay vì 25 syscall)
    static std::string readIl2CppString(uintptr_t strPtr, int maxChars = 24) {
        if (!isValidPtr(strPtr)) return "";
        int32_t len = 0;
        if (!read(strPtr + AOVFields::IL2CPP_STRING_LENGTH, len) || len <= 0 || len > 128) return "";
        int count = (len < maxChars) ? len : maxChars;
        if (count > 32) count = 32;

        uint16_t buf[32] = {0};
        if (!readBytes(strPtr + AOVFields::IL2CPP_STRING_CHARS, buf, static_cast<size_t>(count) * sizeof(uint16_t))) {
            return "";
        }

        std::string out;
        out.reserve(count * 2);
        for (int i = 0; i < count; ++i) {
            uint16_t ch = buf[i];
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
// CẦU NỐI ĐỌC THUẦN BỘ NHỚ (CHẠY TRÊN LUỒNG NỀN, KHÔNG CHẶN MAIN THREAD)
// ============================================================================

class UnityRvaBridge {
public:
    uintptr_t imageBase = 0;

    // Cache chống văng / giảm syscall tối đa (100% chỉ đọc, không chứa vm_write)
    std::unordered_map<uintptr_t, std::string> nameCache;
    uintptr_t cachedTagCam = 0;
    double lastTagScanTs = 0.0;

    bool init() {
        imageBase = SafeMemory::getImageBase(AOVRva::TARGET_IMAGE);
        return isReady();
    }

    void resetMatchCaches() {
        nameCache.clear();
        cachedTagCam = 0;
        lastTagScanTs = 0.0;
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

    static bool isValidUnityObject(uintptr_t addr) {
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

    // Đọc Singleton<T> / MonoSingleton<T> qua MethodInfo*
    uintptr_t readSingletonFromMI(uintptr_t miRva, bool isUnityObject) const {
        if (!isReady() || miRva == 0) return 0;
        uintptr_t mi = 0, klass = 0, rgctx = 0, sKlass = 0, staticFields = 0, inst = 0;
        if (!SafeMemory::read(imageBase + miRva, mi) || !SafeMemory::isValidPtr(mi)) return 0;
        if (!SafeMemory::read(mi + 0x20, klass) || !SafeMemory::isValidPtr(klass)) return 0;
        if (!SafeMemory::read(klass + 0xC0, rgctx) || !SafeMemory::isValidPtr(rgctx)) return 0;
        if (!SafeMemory::read(rgctx + 0x10, sKlass) || !SafeMemory::isValidPtr(sKlass)) return 0;
        if (!SafeMemory::read(sKlass + 0xB8, staticFields) || !SafeMemory::isValidPtr(staticFields)) return 0;
        if (!SafeMemory::read(staticFields + 0x00, inst) || !SafeMemory::isValidPtr(inst)) return 0;
        if (isUnityObject && !isValidUnityObject(inst)) return 0;
        return inst;
    }

    uintptr_t getKyriosFrameworkPtr() const {
        if (!isRuntimeSafe()) return 0;
        return readSingletonFromMI(AOVRva::KYRIOS_HASINSTANCE_MI, true);
    }

    uintptr_t getCameraSystemPtr() const {
        if (!isRuntimeSafe()) return 0;
        return readSingletonFromMI(AOVRva::CAMERASYSTEM_GETINST_MI, true);
    }

    uintptr_t getBattleSystemPtr() const {
        if (!isRuntimeSafe()) return 0;
        return readSingletonFromMI(AOVRva::CBATTLESYS_GETINST_MI, false);
    }

    // Đọc thông số Minimap gốc của trận đấu (tự khớp mọi độ phân giải & cả phe Xanh/Đỏ)
    bool readMinimapTransform(MinimapTransformInfo& outInfo) const {
        outInfo.valid = false;
        uintptr_t battleSys = getBattleSystemPtr();
        if (!SafeMemory::isValidPtr(battleSys)) return false;

        Vec4f factor;
        uintptr_t minimapSys = 0;
        if (!SafeMemory::read(battleSys + AOVFields::BATTLESYS_WORLD_UI_SMALL, factor) ||
            !SafeMemory::read(battleSys + AOVFields::BATTLESYS_MINIMAP_SYS, minimapSys) ||
            !SafeMemory::isValidPtr(minimapSys)) {
            return false;
        }
        if (!std::isfinite(factor.x) || !std::isfinite(factor.y) ||
            !std::isfinite(factor.z) || !std::isfinite(factor.w)) {
            return false;
        }
        float factorMag = std::fabs(factor.x) + std::fabs(factor.y) + std::fabs(factor.z) + std::fabs(factor.w);
        if (factorMag < 1e-6f || factorMag > 100.0f) return false;

        uintptr_t transferData = 0;
        if (!SafeMemory::read(minimapSys + AOVFields::MINIMAP_TRANSFER_DATA, transferData) ||
            !SafeMemory::isValidPtr(transferData)) {
            return false;
        }

        Vec2f mmSize, mmPos;
        if (!SafeMemory::read(transferData + AOVFields::TRANSFER_MM_SCREEN_SIZE, mmSize) ||
            !SafeMemory::read(transferData + AOVFields::TRANSFER_MM_SCREEN_POS, mmPos)) {
            return false;
        }
        if (!std::isfinite(mmSize.x) || !std::isfinite(mmSize.y) ||
            !std::isfinite(mmPos.x) || !std::isfinite(mmPos.y) ||
            mmSize.x < 40.0f || mmSize.y < 40.0f) {
            return false;
        }

        int32_t dims[2] = {0, 0};
        if (!SafeMemory::readBytes(imageBase + AOVRva::UNITY_SCREEN_WIDTH, dims, sizeof(dims))) {
            return false;
        }
        if (dims[0] < 320 || dims[1] < 240 || dims[0] > 8192 || dims[1] > 8192) {
            return false;
        }

        float sw = static_cast<float>(dims[0]);
        float sh = static_cast<float>(dims[1]);
        float maxD = (sw > sh) ? sw : sh;
        float minD = (sw > sh) ? sh : sw;
        float formScale = std::fmin(maxD / 1136.0f, minD / 640.0f);
        if (!std::isfinite(formScale) || formScale <= 0.05f) return false;

        outInfo.worldToUIFactor = factor;
        outInfo.mmScreenSize = mmSize;
        outInfo.mmScreenPos = mmPos;
        outInfo.formScale = formScale;
        outInfo.unityScreenW = sw;
        outInfo.unityScreenH = sh;
        outInfo.valid = true;
        return true;
    }

    static bool projectWorldToMinimapUI(
        const MinimapTransformInfo& mm,
        const Vec3f& worldPos,
        float uiW,
        float uiH,
        Vec2f& outMMUI
    ) {
        if (!mm.valid) return false;
        float ux = worldPos.x * mm.worldToUIFactor.x + worldPos.z * mm.worldToUIFactor.y;
        float uy = worldPos.x * mm.worldToUIFactor.z + worldPos.z * mm.worldToUIFactor.w;
        float finalScreenX = ux * mm.formScale + mm.mmScreenPos.x;
        float finalScreenY = uy * mm.formScale + mm.mmScreenPos.y;

        // Kẹp nhẹ trong vùng minimap hợp lệ để tránh điểm rác khi tướng chưa khởi tạo xong
        float halfW = mm.mmScreenSize.x * 0.62f;
        float halfH = mm.mmScreenSize.y * 0.62f;
        if (std::fabs(finalScreenX - mm.mmScreenPos.x) > halfW ||
            std::fabs(finalScreenY - mm.mmScreenPos.y) > halfH) {
            return false;
        }

        outMMUI.x = (finalScreenX / mm.unityScreenW) * uiW;
        outMMUI.y = (1.0f - (finalScreenY / mm.unityScreenH)) * uiH;
        return std::isfinite(outMMUI.x) && std::isfinite(outMMUI.y);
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

        for (int depth = 0; depth < 16 && parentIdx >= 0 && parentIdx <= 65536; ++depth) {
            TrsX p;
            if (!SafeMemory::read(trsArr + static_cast<uintptr_t>(parentIdx) * sizeof(TrsX), p)) {
                return false;
            }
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

    // Lấy Camera chính trận đấu: ưu tiên CameraSystem.m_mainCamera (+0x108), TagManager chỉ quét tối đa 1 lần/giây
    uintptr_t findMainCameraNativePtr(double nowSec) {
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
                        cachedTagCam = nativeCam;
                        return nativeCam;
                    }
                }
            }
        }

        if (SafeMemory::isValidPtr(cachedTagCam)) {
            uint8_t activeEnabled = 0;
            if (SafeMemory::read(cachedTagCam + AOVFields::NATIVE_CAM_ACTIVE_ENABLED, activeEnabled) &&
                activeEnabled != 0) {
                return cachedTagCam;
            }
            cachedTagCam = 0;
        }

        // Giới hạn quét TagManager tối đa 1 lần/giây và tối đa 512 bucket để không bao giờ treo máy
        if ((nowSec - lastTagScanTs) < 1.0) {
            return 0;
        }
        lastTagScanTs = nowSec;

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
        if (numBuckets == 0 || numBuckets > 512) numBuckets = 512;

        uint32_t camTypeMin = 0, camTypeRange = 0;
        if (!SafeMemory::read(imageBase + AOVRva::CAMERA_RTTI_RANGE, camTypeMin) ||
            !SafeMemory::read(imageBase + AOVRva::CAMERA_RTTI_RANGE + 4, camTypeRange) ||
            camTypeRange == 0) {
            return 0;
        }

        uintptr_t listHead = 0;
        for (uint32_t i = 0; i < numBuckets; ++i) {
            uintptr_t entryAddr = buckets + static_cast<uintptr_t>(i) * 0x18;
            uint32_t header[3] = {0xFFFFFFFFu, 0, 0};
            if (!SafeMemory::readBytes(entryAddr, header, sizeof(header))) break;
            if (header[0] >= 0xFFFFFFFEu) continue;
            if (header[2] == 5u) {
                SafeMemory::read(entryAddr + 0x10, listHead);
                break;
            }
        }
        if (!SafeMemory::isValidPtr(listHead)) return 0;

        uintptr_t node = 0;
        if (!SafeMemory::read(listHead + 0x08, node)) return 0;

        for (int iter = 0; iter < 32 && SafeMemory::isValidPtr(node) && node != listHead; ++iter) {
            uintptr_t gameObj = 0;
            if (SafeMemory::read(node + 0x10, gameObj) && SafeMemory::isValidPtr(gameObj)) {
                uintptr_t compArr = 0;
                uint64_t compCnt = 0;
                if (SafeMemory::read(gameObj + 0x30, compArr) &&
                    SafeMemory::read(gameObj + 0x40, compCnt) &&
                    SafeMemory::isValidPtr(compArr) &&
                    compCnt > 0 && compCnt <= 64) {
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
                                    cachedTagCam = nativeCam;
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

    // Luôn tự nhân Projection (+0xC0) * View (+0x80) để không dính ma trận cũ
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

        Mat4f vp;
        if (SafeMemory::read(nativeCam + AOVFields::NATIVE_CAM_VP_MATRIX, vp) && isMatrixValid(vp)) {
            outVP = vp;
            return true;
        }
        return false;
    }

    // Chiếu tọa độ 3D -> UIKit Points (trả cả hướng cho địch ở sau lưng/ngoài màn hình để vẽ mũi tên)
    static bool projectWorldToUI(
        const Mat4f& vp,
        const Vec3f& worldPos,
        float uiBoundsW,
        float uiBoundsH,
        Vec2f& outUI,
        bool& outInFront
    ) {
        float clipX = worldPos.x * vp.m[0] + worldPos.y * vp.m[4] + worldPos.z * vp.m[8]  + vp.m[12];
        float clipY = worldPos.x * vp.m[1] + worldPos.y * vp.m[5] + worldPos.z * vp.m[9]  + vp.m[13];
        float clipW = worldPos.x * vp.m[3] + worldPos.y * vp.m[7] + worldPos.z * vp.m[11] + vp.m[15];
        if (!std::isfinite(clipX) || !std::isfinite(clipY) || !std::isfinite(clipW)) return false;

        outInFront = (clipW > 0.05f);
        float safeW = (std::fabs(clipW) < 0.05f) ? (clipW < 0.0f ? -0.05f : 0.05f) : clipW;
        float invW = 1.0f / safeW;
        float ndcX = clipX * invW;
        float ndcY = clipY * invW;

        if (!outInFront) {
            // Lật ngược hướng khi mục tiêu ở sau lưng camera để mũi tên viền chỉ đúng phía dưới/sau
            ndcX = -ndcX;
            ndcY = -ndcY;
        }

        outUI.x = (ndcX + 1.0f) * 0.5f * uiBoundsW;
        outUI.y = (1.0f - ndcY) * 0.5f * uiBoundsH;
        return std::isfinite(outUI.x) && std::isfinite(outUI.y);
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

        // Đọc gọn cả mảng PoolObjHandle trong 1 syscall duy nhất
        uint8_t rawBuf[20 * AOVFields::POOL_HANDLE_STRIDE];
        size_t bytesToRead = static_cast<size_t>(listSize) * AOVFields::POOL_HANDLE_STRIDE;
        if (!SafeMemory::readBytes(itemsArr + AOVFields::IL2CPP_ARRAY_DATA, rawBuf, bytesToRead)) {
            return result;
        }

        result.reserve(listSize);
        for (int32_t i = 0; i < listSize; ++i) {
            uintptr_t actorPtr = 0;
            std::memcpy(&actorPtr, rawBuf + i * AOVFields::POOL_HANDLE_STRIDE + AOVFields::POOL_HANDLE_PTR_OFFSET, sizeof(uintptr_t));
            if (SafeMemory::isValidPtr(actorPtr)) {
                result.push_back(actorPtr);
            }
        }
        return result;
    }

    // Đọc thông số 1 tướng (tối ưu cache tên, đọc tọa độ kể cả khi không có tầm nhìn)
    bool readActorState(uintptr_t actorPtr, int& outCamp, EnemyHeroEntity& outEntity) {
        if (!SafeMemory::isValidPtr(actorPtr)) return false;
        outEntity.actorPtr = actorPtr;

        // 1. Phe (ActorCamp)
        int32_t camp = -1;
        SafeMemory::read(actorPtr + AOVFields::ACTOR_THE_ACTOR_META + AOVFields::ACTOR_META_CAMP_OFFSET, camp);
        outCamp = camp;

        // 2. Tầm nhìn trên ActorLinker (+0x1DD)
        uint8_t visFlag = 1;
        if (SafeMemory::read(actorPtr + AOVFields::ACTOR_VISIBLE_BOOL, visFlag)) {
            outEntity.isVisible = (visFlag != 0);
        }

        // 3. Vị trí 3D: khi đang lộ diện ưu tiên myTransform (+0x480) để bám chân chính xác 100%;
        // khi mất tầm nhìn/trong bụi ưu tiên _location (+0x18C) vì model Transform có thể bị game đóng băng!
        bool gotPos = false;
        if (outEntity.isVisible) {
            uintptr_t myTransform = 0;
            if (SafeMemory::read(actorPtr + AOVFields::ACTOR_MY_TRANSFORM, myTransform) &&
                SafeMemory::isValidPtr(myTransform)) {
                gotPos = readTransformWorldPos(myTransform, outEntity.worldPos);
            }
        }
        if (!gotPos) {
            VInt3 loc;
            if (SafeMemory::read(actorPtr + AOVFields::ACTOR_LOCATION_VINT3, loc) &&
                (loc.x != 0 || loc.z != 0)) {
                outEntity.worldPos = loc.toUnityVec3();
                gotPos = true;
            }
        }
        if (!gotPos) {
            uintptr_t myTransform = 0;
            if (SafeMemory::read(actorPtr + AOVFields::ACTOR_MY_TRANSFORM, myTransform) &&
                SafeMemory::isValidPtr(myTransform)) {
                gotPos = readTransformWorldPos(myTransform, outEntity.worldPos);
            }
        }
        if (!gotPos) return false;

        // 4. Tên tướng (dùng cache để 0 syscall lặp lại trong suốt trận)
        auto nameIt = nameCache.find(actorPtr);
        if (nameIt != nameCache.end() && !nameIt->second.empty()) {
            outEntity.heroName = nameIt->second;
        } else {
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
                nameCache[actorPtr] = parsedName;
                outEntity.heroName = parsedName;
            }
        }

        // 5. Máu & trạng thái Sống/Chết (1 syscall đọc 8 byte liền kề)
        uintptr_t valComp = 0;
        if (SafeMemory::read(actorPtr + AOVFields::ACTOR_VALUE_COMPONENT, valComp) &&
            SafeMemory::isValidPtr(valComp)) {
            int32_t hpPair[2] = {0, 0};
            if (SafeMemory::readBytes(valComp + AOVFields::VALUE_HP_CURRENT, hpPair, sizeof(hpPair)) &&
                hpPair[1] > 0) {
                outEntity.hp = static_cast<float>(hpPair[0]);
                outEntity.maxHp = static_cast<float>(hpPair[1]);
                outEntity.isAlive = (hpPair[0] > 0);
            }
        }

        // 6. Hồi chiêu 4 ô: S1, S2, S3 (Ult), Phép bổ trợ (gom mảng con trỏ trong 1 syscall)
        uintptr_t skillComp = 0;
        if (SafeMemory::read(actorPtr + AOVFields::ACTOR_SKILL_CONTROL, skillComp) &&
            SafeMemory::isValidPtr(skillComp)) {
            uintptr_t slotArr = 0;
            uint32_t arrLen = 0;
            if (SafeMemory::read(skillComp + AOVFields::SKILL_SLOT_ARRAY, slotArr) &&
                SafeMemory::isValidPtr(slotArr) &&
                SafeMemory::read(slotArr + AOVFields::IL2CPP_ARRAY_LENGTH, arrLen) &&
                arrLen > 0 && arrLen <= 32) {
                uint32_t count = (arrLen > 8) ? 8 : arrLen;
                uintptr_t slots[8] = {0};
                if (SafeMemory::readBytes(slotArr + AOVFields::IL2CPP_ARRAY_DATA, slots, count * sizeof(uintptr_t))) {
                    const int indices[4] = {
                        AOVFields::SKILL_INDEX_S1,
                        AOVFields::SKILL_INDEX_S2,
                        AOVFields::SKILL_INDEX_ULT,
                        AOVFields::SKILL_INDEX_SPELL
                    };
                    for (int k = 0; k < 4; ++k) {
                        uint32_t idx = static_cast<uint32_t>(indices[k]);
                        if (idx >= count || !SafeMemory::isValidPtr(slots[idx])) continue;
                        int32_t cdPair[2] = {0, 0};
                        if (SafeMemory::readBytes(slots[idx] + AOVFields::SKILL_SLOT_CUR_CD_MS, cdPair, sizeof(cdPair))) {
                            outEntity.skills[k].remainingSec = (cdPair[0] > 0) ? (cdPair[0] * 0.001f) : 0.0f;
                            outEntity.skills[k].maxSec = (cdPair[1] > 0) ? (cdPair[1] * 0.001f) : 10.0f;
                            outEntity.skills[k].isSpell = (k == 3);
                        }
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
    if (!target.isAlive) return false;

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
