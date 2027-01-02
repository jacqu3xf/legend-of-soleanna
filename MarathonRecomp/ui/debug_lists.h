#pragma once

#include <vector>

// What the debug menu offers. The names of files, enemies and animations are the game's and the mods' own.
namespace DebugLists
{
struct Model
{
    const char* pName;
    const char* pFile;
    const char* pAbout = "";
    bool IsSuper = false;
};

struct ModelList
{
    const char* pName;
    std::vector<Model> Models;
};

struct Enemy
{
    const char* pName;
    const char* pType;
    int Number;
    const char* pScript;
};

struct EnemyList
{
    const char* pName;
    std::vector<Enemy> Enemies;
};

struct Animation
{
    const char* pName;
    const char* pFile;
};

struct AnimationList
{
    const char* pName;
    std::vector<Animation> Animations;
};

struct Object
{
    const char* pName;
    const char* pType;
    const char* pValues;
};

inline const ModelList MODEL_LISTS[] =
{
    { "Playable Characters", {
        { "Sonic", "sonic_new" }, { "Tails", "tails" }, { "Knuckles", "knuckles" },
        { "Shadow", "shadow" }, { "Rouge", "rouge" }, { "Omega", "omega" },
        { "Silver", "silver" }, { "Amy", "amy" }, { "Blaze", "blaze" }
    } },
    { "Super Forms", {
        { "Super Sonic", "sonic_super", "", true }, { "Super Shadow", "shadow_super", "", true }, { "Super Silver", "silver_super", "", true }
    } },
    { "Guests", {
        { "Elise", "elise_playable" }, { "Adrianna", "adrianna_playable" },
        { "Townsman", "pope_man" }, { "Old Man", "pope_old" }, { "Boy", "pope_boy" }, { "Child", "pope_child" }, { "Sonic Man", "sonic_man" }
    } },
    { "Bosses", {
        { "Mephiles", "mephiles" }, { "Mephiles (Crystal)", "mephiles_crystal" }
    } }
};

inline const EnemyList ENEMY_LISTS[] =
{
    { "Eggman's Robots", {
        { "Egg Gunner", "eGunner", 0, "eGunner_Normal" }, { "Egg Gunner (Flying)", "eGunner(Fly)", 0, "eGunnerFly_Fix" },
        { "Egg Stinger", "eStinger", 1, "eStinger_Normal" }, { "Egg Lancer", "eLancer", 2, "eLancer_Normal" },
        { "Egg Buster", "eBuster", 3, "eBuster_Normal" }, { "Egg Flyer", "eFlyer", 0, "eFlyer_Fix" },
        { "Egg Bluster", "eBluster", 1, "eBluster_Fix" }, { "Egg Searcher", "eSearcher", 0, "eSearcher_Normal" },
        { "Egg Hunter", "eHunter", 1, "eHunter_Normal" }, { "Egg Rounder", "eRounder", 0, "eRounder_Normal" },
        { "Egg Commander", "eCommander", 1, "eCommander_Normal" }, { "Egg Liner", "eLiner", 0, "eLiner_Normal" },
        { "Egg Chaser", "eChaser", 1, "eChaser_Normal" }, { "Egg Bomber", "eBomber", 0, "eBomber_Normal" },
        { "Egg Sweeper", "eSweeper", 2, "eSweeper_Normal" }, { "Egg Cannon", "eCannon", 0, "eCannon_Fix" },
        { "Egg Walker", "eWalker", 1, "eWalker_Normal" }, { "Egg Guardian", "eGuardian", 0, "eGuardian_Normal" },
        { "Egg Keeper", "eKeeper", 1, "eKeeper_Normal" }, { "Egg Armor", "eArmor", 1, "eArmor_Normal" }
    } },
    { "Monsters", {
        { "Iblis Biter", "cBiter", 0, "cBiter_Normal" }, { "Iblis Taker", "cTaker", 0, "cTaker_Normal" },
        { "Iblis Worm", "cCrawler", 0, "cCrawler_Normal" }, { "Iblis Golem", "cGolem", 0, "cGolem_Normal" },
        { "Shadow Stalker", "cStalker", 1, "cStalker_Normal" }, { "Shadow Tricker", "cTricker", 1, "cTricker_Normal" },
        { "Shadow Gazer", "cGazer", 1, "cGazer_Normal" }, { "Shadow Titan", "cTitan", 1, "cTitan_Normal" }
    } }
};

inline const AnimationList ANIMATION_LISTS[] =
{
    { "Basics", {
        { "Stand", "wait" }, { "Idle 1", "wait2" }, { "Idle 2", "wait3" }, { "Idle 3", "wait4" }, { "Walk", "walk" }, { "Run", "run" }, { "Sprint", "dush" },
        { "Brake", "stop" }, { "Crouch", "down" }, { "Fall", "fall" }, { "Jump", "jump" }, { "Land", "landing" }, { "Teeter", "ottotto" }
    } },
    { "Moves", {
        { "Attack", "attack" }, { "Spin Dash", "spindash" }, { "Slide", "sliding" }, { "Homing Attack", "homing" }, { "Trick 1", "homing_after" }, { "Trick 2", "homing_after1" },
        { "Trick 3", "homing_after2" }, { "Grind", "grind_l" }, { "Light Dash", "lightdash" }, { "Spring", "spring" }, { "Dash Ring", "wide_spring" }, { "Water Slide", "water_slide" }
    } },
    { "Poses", {
        { "Goal", "goal" }, { "Goal Pose", "goal_l" }, { "Hurt", "damage1" }, { "Knocked Down", "damage3" }, { "Stand Up", "standup" }, { "Hang", "edge_hang" },
        { "Wind", "wind" }, { "Swing", "tarzan_l" }, { "Pole", "poll_l" }, { "T-Pose", "test_anim" }
    } }
};

inline const Object OBJECTS[] =
{
    { "Ring", "ring", "shadow = true, pathparam = 0, path = \"\"" },
    { "Spring", "spring", "velocity = 2500, time = 0.5, target = 0" },
    { "Dash Panel", "dashpanel", "velocity = 4000, time = 0.5" },
    { "Item Box (5 Rings)", "itemboxg", "content = 1" },
    { "Item Box (10 Rings)", "itemboxg", "content = 2" },
    { "Item Box (20 Rings)", "itemboxg", "content = 3" },
    { "Item Box (Extra Life)", "itemboxg", "content = 4" },
    { "Item Box (Gauge)", "itemboxg", "content = 5" },
    { "Item Box (Invincible)", "itemboxg", "content = 6" },
    { "Item Box (Barrier)", "itemboxg", "content = 7" },
    { "Item Box (Speed)", "itemboxg", "content = 8" }
};
}
