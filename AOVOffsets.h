#pragma once

#include <cstdint>
#include <cstring>
#include <mach/mach.h>
#include <mach-o/dyld.h>
#include <string>
#include <unordered_map>
#include <vector>

// ============================================================================
// CẤU HÌNH RVA HÀM UNITY IL2CPP & OFFSET TRƯỜNG DỮ LIỆU TỪ DUMP.CS (iOS ARM64)
// Cách dùng:
//   1. Mở dump.cs lấy trực tiếp // RVA: 0x... điền vào namespace AOVRva.
//   2. Kiểm tra lại offset biến thành phần (// 0x...) trong namespace AOVFields.
//   3. Không cần dò ma trận Camera 4x4 thủ công trong IDA Pro.
// ============================================================================

namespace AOVRva {
    // Tên binary Unity chính trong gói .ipa iOS
    static constexpr const char* TARGET_IMAGE = "UnityFramework";

    // --- 1. CAMERA (UnityEngine.Camera) ---
    // public static Camera get_main() { }
    static constexpr uintptr_t CAMERA_GET_MAIN            = 0x0;
    // public Vector3 WorldToScreenPoint(Vector3 position) { }
    static constexpr uintptr_t CAMERA_WORLD_TO_SCREEN     = 0x0;

    // --- 2. QUẢN LÝ TƯỚNG (Assets.Scripts.GameLogic.GameObjMgr) ---
    // Singleton<GameObjMgr>.GetInstance() hoặc GameObjMgr.get_instance()
    static constexpr uintptr_t GAMEOBJMGR_GET_INSTANCE    = 0x0;

    // --- 3. NGƯỜI CHƠI BẢN THÂN (Assets.Scripts.GameLogic.GameKernal.GamePlayerCenter) ---
    // Singleton<GamePlayerCenter>.GetInstance()
    static constexpr uintptr_t PLAYERCENTER_GET_INSTANCE  = 0x0;
    // public Player GetHostPlayer() { }
    static constexpr uintptr_t PLAYERCENTER_GET_HOST      = 0x0;
}

namespace AOVFields {
    // --- Bố cục chuẩn của System.Collections.Generic.List<T> trên IL2CPP ARM64 ---
    static constexpr uintptr_t IL2CPP_LIST_ITEMS          = 0x10; // T[] _items
    static constexpr uintptr_t IL2CPP_LIST_SIZE           = 0x18; // int _size
    static constexpr uintptr_t IL2CPP_ARRAY_DATA          = 0x20; // Phần tử [0] bắt đầu từ 0x20

    // --- GameObjMgr ---
    // public List<PoolObjHandle<ActorRoot>> HeroActors; (hoặc List<ActorRoot>)
    static constexpr uintptr_t GAMEOBJMGR_HERO_ACTORS     = 0x58;
    // Nếu HeroActors là List<PoolObjHandle<ActorRoot>> (struct 16 byte: ptr + handleId) -> đặt true
    // Nếu là List<ActorRoot> (con trỏ 8 byte) -> đặt false
    static constexpr bool HERO_LIST_USES_POOL_HANDLE      = true;
    static constexpr uintptr_t POOL_HANDLE_STRIDE         = 0x10; // Kích thước struct PoolObjHandle<ActorRoot>
    static constexpr uintptr_t POOL_HANDLE_PTR_OFFSET     = 0x00; // Con trỏ ActorRoot* nằm đầu struct

    // --- Player (từ GetHostPlayer) ---
    // public PoolObjHandle<ActorRoot> Captain;
    static constexpr uintptr_t PLAYER_CAPTAIN_ACTOR       = 0x18;

    // --- ActorRoot (Assets.Scripts.GameLogic.ActorRoot) ---
    static constexpr uintptr_t ACTOR_THE_ACTOR_META       = 0x38; // Struct ActorMeta (chứa ActorCamp)
    static constexpr uintptr_t ACTOR_META_CAMP_OFFSET     = 0x04; // int ActorCamp bên trong ActorMeta
    static constexpr uintptr_t ACTOR_LOCATION_VINT3       = 0x60; // VInt3 location (3 int32, chia 1000.0f ra Vector3)
    static constexpr uintptr_t ACTOR_VALUE_COMPONENT      = 0x90; // ValuePropertyComponent* ValueComponent
    static constexpr uintptr_t ACTOR_SKILL_CONTROL        = 0xA8; // SkillComponent* SkillControl
    static constexpr uintptr_t ACTOR_HORIZON_MARKER       = 0xB8; // HorizonMarker* HorizonMarker
    static constexpr uintptr_t ACTOR_NAME_IL2CPP_STR      = 0x20; // System.String* Name (tùy chọn)

    // --- ValuePropertyComponent ---
    static constexpr uintptr_t VALUE_HP_CURRENT           = 0x38; // int actorHp (hoặc CrypticInt32)
    static constexpr uintptr_t VALUE_HP_MAX               = 0x3C; // int actorHpTotal

    // --- HorizonMarker ---
    static constexpr uintptr_t HORIZON_VISIBLE_MASK       = 0x28; // int / bool trạng thái lộ tầm nhìn

    // --- SkillComponent & SkillSlot ---
    static constexpr uintptr_t SKILL_SLOT_ARRAY           = 0x28; // SkillSlot[] SkillSlotArray
    static constexpr uintptr_t SKILL_SLOT_CUR_CD_MS       = 0x48; // int CurSkillCD (đơn vị mili-giây)
    static constexpr uintptr_t SKILL_SLOT_MAX_CD_MS       = 0x4C; // int MaxSkillCD (đơn vị mili-giây)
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

    // Đọc chuỗi UTF-16 IL2CPP (System.String: length ở 0x10, chars ở 0x14) sang ASCII/UTF-8 gọn
    static std::string readIl2CppString(uintptr_t strPtr, int maxChars = 24) {
        if (!isValidPtr(strPtr)) return "";
        int32_t len = 0;
        if (!read(strPtr + 0x10, len) || len <= 0 || len > 128) return "";
        int count = (len < maxChars) ? len : maxChars;
        std::string out;
        out.reserve(count);
        for (int i = 0; i < count; ++i) {
            uint16_t ch = 0;
            if (!read(strPtr + 0x14 + i * 2, ch)) break;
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

        // 5. Tầm nhìn (HorizonMarker)
        uintptr_t horizon = 0;
        if (SafeMemory::read(actorPtr + AOVFields::ACTOR_HORIZON_MARKER, horizon) &&
            SafeMemory::isValidPtr(horizon)) {
            int32_t visMask = 1;
            if (SafeMemory::read(horizon + AOVFields::HORIZON_VISIBLE_MASK, visMask)) {
                outEntity.isVisible = (visMask != 0);
            }
        }

        // 6. Hồi chiêu 4 ô: S1, S2, S3 (Ult), Phép bổ trợ (mili-giây -> giây)
        uintptr_t skillComp = 0;
        if (SafeMemory::read(actorPtr + AOVFields::ACTOR_SKILL_CONTROL, skillComp) &&
            SafeMemory::isValidPtr(skillComp)) {
            uintptr_t slotArr = 0;
            if (SafeMemory::read(skillComp + AOVFields::SKILL_SLOT_ARRAY, slotArr) &&
                SafeMemory::isValidPtr(slotArr)) {
                const int indices[4] = {
                    AOVFields::SKILL_INDEX_S1,
                    AOVFields::SKILL_INDEX_S2,
                    AOVFields::SKILL_INDEX_ULT,
                    AOVFields::SKILL_INDEX_SPELL
                };
                for (int k = 0; k < 4; ++k) {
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
