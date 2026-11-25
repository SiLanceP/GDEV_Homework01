#pragma once

#include <raylib.h>
#include <array>
#include <cstddef>
#include <string>

enum class CharacterId : size_t {
    SWORDSMAN = 0,
    WIZARD,
    ARMORED_AXEMAN,
    ORC,
    SKELETON,
    SLIME,
    BLOOD_MONSTER,
    DEMON,
    ELITE_ORC,
    ORC_RIDER,
    WEREBEAR,
    WEREWOLF,
    NECROMANCER,
    SKELETON_ARCHER,
    LANCER,
    COUNT
};

enum class AnimState : size_t {
    IDLE = 0,
    WALK,
    WALK02,
    ATTACK01,
    ATTACK02,
    ATTACK03,
    BLOCK,
    SUMMON,
    HURT,
    DEATH,
    COUNT
};

struct AnimStrip {
    Texture2D tex{};
    int frameSize = 100;
    int frameCount = 0;
    float fps = 8.0f;
    bool loop = true;
    bool loaded = false;
};

struct CharacterAnimSet {
    const char* name = "";
    std::array<AnimStrip, static_cast<size_t>(AnimState::COUNT)> clips{};

    bool Has(AnimState state) const {
        return clips[static_cast<size_t>(state)].loaded;
    }

    const AnimStrip& Get(AnimState state) const {
        const AnimStrip& clip = clips[static_cast<size_t>(state)];
        if (clip.loaded) {
            return clip;
        }
        return clips[static_cast<size_t>(AnimState::IDLE)];
    }
};

enum class ProjectileId : size_t {
    NORMAL_ARROW = 0,
    BOUNCE_ARROW,
    PIERCING_ARROW,
    FIRE_MAGIC,
    ICE_MAGIC,
    WIZARD_EFFECT01,
    WIZARD_EFFECT02,
    NECRO_ATTACK_EFFECT,
    NECRO_SUMMON_EFFECT,
    SKELETON_ARROW,
    COUNT
};

struct ProjectileSprite {
    Texture2D tex{};
    int frameWidth = 32;
    int frameHeight = 32;
    int frameCount = 1;
    int flyStartFrame = 0;
    int flyEndFrame = 0;
    int impactStartFrame = 0;
    int impactEndFrame = 0;
    float fps = 12.0f;
    bool animated = false;
    bool loaded = false;
};

struct SpriteAssetBank {
    std::array<CharacterAnimSet, static_cast<size_t>(CharacterId::COUNT)> characters{};
    std::array<ProjectileSprite, static_cast<size_t>(ProjectileId::COUNT)> projectiles{};

    bool LoadAll(const std::string& assetsRoot = "Game Assets") {
        UnloadAll();

        struct CharacterDef {
            CharacterId id;
            const char* folderPath;
            const char* filePrefix;
        };

        const std::array<CharacterDef, static_cast<size_t>(CharacterId::COUNT)> characterDefs = {{
            { CharacterId::SWORDSMAN,       "Main Characters/Playable Character 1/Swordsman",      "Swordsman" },
            { CharacterId::WIZARD,          "Main Characters/Playable Character 2/Wizard",         "Wizard" },
            { CharacterId::ARMORED_AXEMAN,  "Main Characters/Playable Character 3/Armored Axeman", "Armored Axeman" },
            { CharacterId::ORC,             "Main Characters/Melee Enemy/Normal/Orc",              "Orc" },
            { CharacterId::SKELETON,        "Main Characters/Melee Enemy/Normal/Skeleton",         "Skeleton" },
            { CharacterId::SLIME,           "Main Characters/Melee Enemy/Normal/Slime",            "Slime" },
            { CharacterId::BLOOD_MONSTER,   "Main Characters/Melee Enemy/Special/Blood Monster_A", "Blood Monster_A" },
            { CharacterId::DEMON,           "Main Characters/Melee Enemy/Special/Demon_A",         "Demon_A" },
            { CharacterId::ELITE_ORC,       "Main Characters/Big Melee Enemy/Elite Orc",           "Elite Orc" },
            { CharacterId::ORC_RIDER,       "Main Characters/Big Melee Enemy/Orc rider",           "Orc rider" },
            { CharacterId::WEREBEAR,        "Main Characters/Big Melee Enemy/Werebear",            "Werebear" },
            { CharacterId::WEREWOLF,        "Main Characters/Big Melee Enemy/Werewolf",            "Werewolf" },
            { CharacterId::NECROMANCER,     "Main Characters/Range Enemy/Necromancer",             "Necromancer" },
            { CharacterId::SKELETON_ARCHER, "Main Characters/Range Enemy/Skeleton Archer",         "Skeleton Archer" },
            { CharacterId::LANCER,          "Main Characters/Mini Boss/Lancer",                    "Lancer" }
        }};

        struct AnimStateDef {
            AnimState state;
            const char* suffix;
            float fps;
            bool loop;
        };

        const std::array<AnimStateDef, static_cast<size_t>(AnimState::COUNT)> animDefs = {{
            { AnimState::IDLE,     "_Idle.png",     8.0f,  true },
            { AnimState::WALK,     "_Walk.png",     10.0f, true },
            { AnimState::WALK02,   "_Walk02.png",   10.0f, true },
            { AnimState::ATTACK01, "_Attack01.png", 12.0f, false },
            { AnimState::ATTACK02, "_Attack02.png", 12.0f, false },
            { AnimState::ATTACK03, "_Attack03.png", 12.0f, false },
            { AnimState::BLOCK,    "_Block.png",    10.0f, false },
            { AnimState::SUMMON,   "_Summon.png",   10.0f, false },
            { AnimState::HURT,     "_Hurt.png",     10.0f, false },
            { AnimState::DEATH,    "_Death.png",    8.0f,  false }
        }};

        bool allCoreLoaded = true;

        for (const auto& def : characterDefs) {
            CharacterAnimSet& set = characters[static_cast<size_t>(def.id)];
            set.name = def.filePrefix;

            for (const auto& animDef : animDefs) {
                std::string fullPath = assetsRoot + "/" + def.folderPath + "/" + def.filePrefix + animDef.suffix;
                if (!FileExists(fullPath.c_str())) {
                    continue;
                }

                Texture2D tex = LoadTexture(fullPath.c_str());
                if (tex.id == 0) {
                    continue;
                }

                SetTextureFilter(tex, TEXTURE_FILTER_POINT);

                AnimStrip& strip = set.clips[static_cast<size_t>(animDef.state)];
                strip.tex = tex;
                strip.frameSize = 100;
                strip.frameCount = tex.width / strip.frameSize;
                strip.fps = animDef.fps;
                strip.loop = animDef.loop;
                strip.loaded = (tex.id != 0 && strip.frameCount > 0);
            }

            if (!set.Has(AnimState::IDLE) ||
                !set.Has(AnimState::WALK) ||
                !set.Has(AnimState::ATTACK01) ||
                !set.Has(AnimState::HURT) ||
                !set.Has(AnimState::DEATH)) {
                allCoreLoaded = false;
            }
        }

        struct ProjectileDef {
            ProjectileId id;
            const char* relPath;
            int frameWidth;
            int frameHeight;
            int flyStart;
            int flyEnd;
            int impactStart;
            int impactEnd;
            float fps;
            bool animated;
        };

        const std::array<ProjectileDef, static_cast<size_t>(ProjectileId::COUNT)> projectileDefs = {{
            { ProjectileId::NORMAL_ARROW,        "Projectile/Normal.png",                                                             32,  32,  0, 0, 0, 0, 12.0f, false },
            { ProjectileId::BOUNCE_ARROW,        "Projectile/Bounce.png",                                                             32,  32,  0, 0, 0, 0, 12.0f, false },
            { ProjectileId::PIERCING_ARROW,      "Projectile/Piercing.png",                                                           32,  32,  0, 0, 0, 0, 12.0f, false },
            { ProjectileId::FIRE_MAGIC,          "Projectile/Fire_magic.png",                                                         100, 100, 0, 3, 4, 6, 12.0f, true },
            { ProjectileId::ICE_MAGIC,           "Projectile/Ice_magic.png",                                                          100, 100, 0, 5, 6, 9, 12.0f, true },
            { ProjectileId::WIZARD_EFFECT01,     "Main Characters/Playable Character 2/Wizard/Magic(projectile)/Wizard_Attack01_Effect.png",     100, 100, 0, 5, 6, 9, 12.0f, true },
            { ProjectileId::WIZARD_EFFECT02,     "Main Characters/Playable Character 2/Wizard/Magic(projectile)/Wizard_Attack02_Effect.png",     100, 100, 0, 3, 4, 6, 12.0f, true },
            { ProjectileId::NECRO_ATTACK_EFFECT, "Main Characters/Range Enemy/Necromancer/Magic(projectile)/Necromancer_Attack02_Effect.png",    100, 100, 0, 5, 5, 5, 12.0f, true },
            { ProjectileId::NECRO_SUMMON_EFFECT, "Main Characters/Range Enemy/Necromancer/Magic(projectile)/Necromancer_Summon_Effect.png",    100, 100, 0, 6, 6, 6, 12.0f, true },
            { ProjectileId::SKELETON_ARROW,      "Main Characters/Range Enemy/Skeleton Archer/Arrow(projectile)/Arrow03(32x32).png",  32,  32,  0, 0, 0, 0, 12.0f, false }
        }};

        for (const auto& def : projectileDefs) {
            std::string fullPath = assetsRoot + "/" + def.relPath;
            if (!FileExists(fullPath.c_str())) {
                allCoreLoaded = false;
                continue;
            }

            Texture2D tex = LoadTexture(fullPath.c_str());
            if (tex.id == 0) {
                allCoreLoaded = false;
                continue;
            }

            SetTextureFilter(tex, TEXTURE_FILTER_POINT);

            ProjectileSprite& proj = projectiles[static_cast<size_t>(def.id)];
            proj.tex = tex;
            proj.frameWidth = def.frameWidth;
            proj.frameHeight = def.frameHeight;
            proj.frameCount = tex.width / def.frameWidth;
            proj.flyStartFrame = def.flyStart;
            proj.flyEndFrame = def.flyEnd;
            proj.impactStartFrame = def.impactStart;
            proj.impactEndFrame = def.impactEnd;
            proj.fps = def.fps;
            proj.animated = def.animated;
            proj.loaded = (tex.id != 0 && proj.frameCount > 0);

            if (!proj.loaded) {
                allCoreLoaded = false;
            }
        }

        return allCoreLoaded;
    }

    void UnloadAll() {
        for (auto& set : characters) {
            for (auto& clip : set.clips) {
                if (clip.loaded && clip.tex.id != 0) {
                    UnloadTexture(clip.tex);
                }
                clip = AnimStrip{};
            }
            set.name = "";
        }

        for (auto& proj : projectiles) {
            if (proj.loaded && proj.tex.id != 0) {
                UnloadTexture(proj.tex);
            }
            proj = ProjectileSprite{};
        }
    }

    const CharacterAnimSet& GetCharacter(CharacterId id) const {
        return characters[static_cast<size_t>(id)];
    }

    const ProjectileSprite& GetProjectile(ProjectileId id) const {
        return projectiles[static_cast<size_t>(id)];
    }
};
