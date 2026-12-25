#pragma once

#include <cstdint>
#include <cstring>
#include <mach/mach.h>
#include <mach-o/dyld.h>
#include <string>
#include <unordered_map>
#include <vector>

// ============================================================================
// CẤU HÌNH RVA HÀM UNITY IL2CPP & OFFSET TRƯỜNG DỮ LIỆU (iOS ARM64)
// Bản đích: Garena Liên Quân Mobile VN v1.64.11789525 (Build 1.64.1.1789525)
// Đã xác minh trực tiếp từ UnityFramework + global-metadata-decrypted.dat
// Lưu ý: Bản Unity tùy biến của Garena dùng header Il2CppObject = 8 byte.
// ============================================================================

namespace AOVRva {
    // Tên binary Unity chính trong gói .ipa iOS
    static constexpr const char* TARGET_IMAGE = "UnityFramework";

    // --- 1. CAMERA (UnityEngine.Camera) ---
    // public static Camera get_main()
    static constexpr uintptr_t CAMERA_GET_MAIN            = 0x078A9200;
    // public Vector3 WorldToScreenPoint(Vector3 position)
    static constexpr uintptr_t CAMERA_WORLD_TO_SCREEN     = 0x078A88B8;

    // --- 2. QUẢN LÝ TƯỚNG (Kyrios.KyriosFramework -> Kyrios.Actor.ActorManager) ---
    // public static ActorManager get_actorManager()
    static constexpr uintptr_t GAMEOBJMGR_GET_INSTANCE    = 0x06E55BF4;

    // --- 3. NGƯỜI CHƠI BẢN THÂN (Kyrios.KyriosFramework -> Kyrios.VHostLogic) ---
    // public static VHostLogic get_hostLogic()
    static constexpr uintptr_t PLAYERCENTER_GET_INSTANCE  = 0x06E55B2C;
    // public Player get_hostPlayer()
    static constexpr uintptr_t PLAYERCENTER_GET_HOST      = 0x06E67D20;
}

namespace AOVFields {
    // --- Bố cục thực tế của List<T>, Array, String (Il2CppObject header = 8 byte) ---
    static constexpr uintptr_t IL2CPP_LIST_ITEMS          = 0x08; // T[] _items (đã xác minh tại 0x01A9C394)
    static constexpr uintptr_t IL2CPP_LIST_SIZE           = 0x10; // int _size  (đã xác minh tại 0x07007978)
    static constexpr uintptr_t IL2CPP_ARRAY_LENGTH        = 0x10; // uint32 max_length (đã xác minh tại 0x01A9C39C)
    static constexpr uintptr_t IL2CPP_ARRAY_DATA          = 0x18; // Phần tử [0] bắt đầu từ 0x18 (0x01A9C3AC)
    static constexpr uintptr_t IL2CPP_STRING_LENGTH       = 0x08; // int _stringLength
    static constexpr uintptr_t IL2CPP_STRING_CHARS        = 0x0C; // char16_t _firstChar

    // --- Kyrios.Actor.ActorManager ---
    // public List<PoolObjHandle<ActorLinker>> HeroActors;
    static constexpr uintptr_t GAMEOBJMGR_HERO_ACTORS     = 0x20;
    // PoolObjHandle<ActorLinker> dài 16 byte: +0x00 uint _handleSeq, +0x08 ActorLinker* _handleObj
    static constexpr bool HERO_LIST_USES_POOL_HANDLE      = true;
    static constexpr uintptr_t POOL_HANDLE_STRIDE         = 0x10;
    static constexpr uintptr_t POOL_HANDLE_PTR_OFFSET     = 0x08;

    // --- Assets.Scripts.GameLogic.GameKernal.Player (từ VHostLogic.get_hostPlayer) ---
    // PoolObjHandle<ActorLinker> CaptainLinker tại +0x198 -> _handleObj (ActorLinker*) tại +0x1A0
    static constexpr uintptr_t PLAYER_CAPTAIN_ACTOR       = 0x1A0;

    // --- Kyrios.Actor.ActorLinker ---
    static constexpr uintptr_t ACTOR_SKILL_CONTROL        = 0x18;  // Assets.Scripts.GameLogic.SkillComponent*
    static constexpr uintptr_t ACTOR_VALUE_COMPONENT      = 0x28;  // Kyrios.Actor.ValueLinkerComponent*
    static constexpr uintptr_t ACTOR_NAME_IL2CPP_STR      = 0x178; // System.String* name
    static constexpr uintptr_t ACTOR_LOCATION_VINT3       = 0x18C; // VInt3 _location (3 int32, chia 1000.0f)
    static constexpr uintptr_t ACTOR_VISIBLE_BOOL         = 0x1DD; // bool <bVisible>k__BackingField
    static constexpr uintptr_t ACTOR_THE_ACTOR_META       = 0x218; // Struct ActorMeta (unboxed)
    static constexpr uintptr_t ACTOR_META_CAMP_OFFSET     = 0x14;  // COM_PLAYERCAMP ActorCamp (0x218 + 0x14 = 0x22C)

    // --- Kyrios.Actor.ValueLinkerComponent ---
    static constexpr uintptr_t VALUE_HP_CURRENT           = 0x40; // int actorHp (đã xác minh tại 0x070279A4)
    static constexpr uintptr_t VALUE_HP_MAX               = 0x44; // int actorHpTotal (đã xác minh tại 0x070279B4)

    // --- Assets.Scripts.GameLogic.SkillComponent & SkillSlot ---
    static constexpr uintptr_t SKILL_SLOT_ARRAY           = 0x30; // SkillSlot[] SkillSlotArray
    static constexpr uintptr_t SKILL_SLOT_CUR_CD_MS       = 0x50; // int curSkillCD ms (đã xác minh tại 0x065E1768)
    static constexpr uintptr_t SKILL_SLOT_MAX_CD_MS       = 0x54; // int curSkillMaxCD ms (đã xác minh tại 0x065E1AF4)
    // Chỉ số các ô kỹ năng trong SkillSlotArray: [1]=Chiêu 1, [2]=Chiêu 2, [3]=Chiêu 3 (Ult), [5]=Phép bổ trợ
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
// BỘ ĐỌC BỘ NHỚ AN TOÀN (TRÁNH VĂNG GAME KHI CON TRỎ CHƯA KHỞI TẠO)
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

    // Đọc chuỗi UTF-16 IL2CPP (System.String: length ở 0x08, chars ở 0x0C trên bản 1.64)
    static std::string readIl2CppString(uintptr_t strPtr, int maxChars = 24) {
        if (!isValidPtr(strPtr)) return "";
        int32_t len = 0;
        if (!read(strPtr + AOVFields::IL2CPP_STRING_LENGTH, len) || len <= 0 || len > 128) return "";
        int count = (len < maxChars) ? len : maxChars;
        std::string out;
        out.reserve(count);
        for (int i = 0; i < count; ++i) {
            uint16_t ch = 0;
            if (!read(strPtr + AOVFields::IL2CPP_STRING_CHARS + i * 2, ch)) break;
            if (ch >= 32 && ch < 127) {
                out.push_back(static_cast<char>(ch));
            }
        }
        return out;
    }
};

// ============================================================================
// CẦU NỐI GỌI TRỰC TIẾP HÀM UNITY IL2CPP BẰNG RVA (KHÔNG CẦN DÒ MA TRẬN 4x4)
// ============================================================================

class UnityRvaBridge {
public:
    using CameraGetMainFn = void* (*)();
    using CameraWorldToScreenFn = Vec3f (*)(void* camera, Vec3f position);
    using SingletonGetInstanceFn = void* (*)();
    using PlayerCenterGetHostFn = void* (*)(void* playerCenter);

    uintptr_t imageBase = 0;

    bool init() {
        imageBase = SafeMemory::getImageBase(AOVRva::TARGET_IMAGE);
        return isReady();
    }

    bool isReady() const {
        return imageBase != 0 &&
               AOVRva::CAMERA_GET_MAIN != 0 &&
               AOVRva::CAMERA_WORLD_TO_SCREEN != 0 &&
               AOVRva::GAMEOBJMGR_GET_INSTANCE != 0;
    }

    void* getMainCamera() const {
        if (imageBase == 0 || AOVRva::CAMERA_GET_MAIN == 0) return nullptr;
        auto fn = reinterpret_cast<CameraGetMainFn>(imageBase + AOVRva::CAMERA_GET_MAIN);
        return fn();
    }

    // Chiếu tọa độ 3D Unity -> tọa độ điểm (Point) UIKit iOS (gốc trên-trái)
    bool worldToScreenUI(
        void* camera,
        const Vec3f& worldPos,
        float screenScale,
        float uiBoundsH,
        Vec2f& outUI
    ) const {
        if (!camera || imageBase == 0 || AOVRva::CAMERA_WORLD_TO_SCREEN == 0) return false;
        auto fn = reinterpret_cast<CameraWorldToScreenFn>(imageBase + AOVRva::CAMERA_WORLD_TO_SCREEN);
        Vec3f sp = fn(camera, worldPos);
        // sp.z <= 0 nghĩa là đối tượng nằm sau lưng camera
        if (sp.z <= 0.05f) return false;
        float invScale = (screenScale > 0.1f) ? (1.0f / screenScale) : 1.0f;
        outUI.x = sp.x * invScale;
        // Unity trả gốc (0,0) ở góc dưới-trái, UIKit có gốc (0,0) ở góc trên-trái
        outUI.y = uiBoundsH - (sp.y * invScale);
        return true;
    }

    uintptr_t getGameObjMgr() const {
        if (imageBase == 0 || AOVRva::GAMEOBJMGR_GET_INSTANCE == 0) return 0;
        auto fn = reinterpret_cast<SingletonGetInstanceFn>(imageBase + AOVRva::GAMEOBJMGR_GET_INSTANCE);
        return reinterpret_cast<uintptr_t>(fn());
    }

    uintptr_t getLocalActorPtr() const {
        if (imageBase == 0 ||
            AOVRva::PLAYERCENTER_GET_INSTANCE == 0 ||
            AOVRva::PLAYERCENTER_GET_HOST == 0) {
            return 0;
        }
        auto getCenter = reinterpret_cast<SingletonGetInstanceFn>(imageBase + AOVRva::PLAYERCENTER_GET_INSTANCE);
        void* center = getCenter();
        if (!SafeMemory::isValidPtr(reinterpret_cast<uintptr_t>(center))) return 0;

        auto getHost = reinterpret_cast<PlayerCenterGetHostFn>(imageBase + AOVRva::PLAYERCENTER_GET_HOST);
        void* hostPlayer = getHost(center);
        uintptr_t hostAddr = reinterpret_cast<uintptr_t>(hostPlayer);
        if (!SafeMemory::isValidPtr(hostAddr)) return 0;

        uintptr_t captainActor = 0;
        SafeMemory::read(hostAddr + AOVFields::PLAYER_CAPTAIN_ACTOR, captainActor);
        return captainActor;
    }

    // Đọc danh sách con trỏ ActorRoot* từ GameObjMgr.HeroActors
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

    // Đọc thông số 1 tướng (phe, vị trí, máu, tầm nhìn, 4 ô hồi chiêu)
    bool readActorState(uintptr_t actorPtr, int& outCamp, EnemyHeroEntity& outEntity) const {
        if (!SafeMemory::isValidPtr(actorPtr)) return false;
        outEntity.actorPtr = actorPtr;

        // 1. Phe (ActorCamp)
        int32_t camp = -1;
        SafeMemory::read(actorPtr + AOVFields::ACTOR_THE_ACTOR_META + AOVFields::ACTOR_META_CAMP_OFFSET, camp);
        outCamp = camp;

        // 2. Vị trí 3D (VInt3 chia 1000.0f)
        VInt3 loc;
        if (!SafeMemory::read(actorPtr + AOVFields::ACTOR_LOCATION_VINT3, loc)) {
            return false;
        }
        outEntity.worldPos = loc.toUnityVec3();

        // 3. Tên tướng (nếu đọc được chuỗi IL2CPP)
        uintptr_t nameStrPtr = 0;
        if (SafeMemory::read(actorPtr + AOVFields::ACTOR_NAME_IL2CPP_STR, nameStrPtr)) {
            std::string parsed = SafeMemory::readIl2CppString(nameStrPtr);
            if (!parsed.empty()) {
                outEntity.heroName = parsed;
            }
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

        // 5. Tầm nhìn trực tiếp trên ActorLinker (bool bVisible tại +0x1DD)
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
    // Khóa an toàn: không dự đoán mục tiêu trong sương mù hoặc đã hạ gục
    if (!target.isAlive || !target.isVisible) {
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
