#include "battle.h"
#include "constants/file.h"
#include "sprite.h"

enum { TYPE_PALETTE = 22100, TYPE_CELL, TYPE_CHAR };
typedef void (*ReadEnemyTypes)(HealthBox *, u8 *);

struct EnemyTypeDisplay {
    SysTask *task;
    HealthBox *box;
    ReadEnemyTypes readTypes;
    void *icons[2];
    u8 types[2];
};

static struct EnemyTypeDisplay displays[2];

int LONG_CALL BattleTypeIconFile(int type);
void LONG_CALL LoadBattleTypePalette(void *, int, void *, void *, int, int);
void LONG_CALL LoadBattleTypeCells(void *, void *, int, int);
void *LONG_CALL CreateBattleTypeIcon(void *, void *, int, const OAMSpriteTemplate *);
void LONG_CALL TypeSprite_GetPosition(void *, s16 *, s16 *);
void LONG_CALL TypeSprite_SetPosition(void *, s16, s16);

static void UpdateTypes(SysTask *task, void *data)
{
    struct EnemyTypeDisplay *display = data;
    void *boxSprite = *(void **)display->box->mainSprite;
    void *system = BattleWorkCATS_SYS_PTRGet(display->box->battleSys);
    void *resources = BattleWorkCATS_RES_PTRGet(display->box->battleSys);
    u8 types[2];
    s16 x, y;
    if (task) display->readTypes(display->box, types);
    else memset(types, TYPE_NONE, sizeof(types));
    TypeSprite_GetPosition(boxSprite, &x, &y);

    for (int i = 0; i < 2; i++) {
        int tag = TYPE_CHAR + (display - displays) * 2 + i;
        if (types[i] != display->types[i]) {
            if (display->icons[i]) {
                CATS_ActorPointerDelete_S(display->icons[i]);
                OAM_FreeResourceChar(resources, tag);
                display->icons[i] = NULL;
            }
            display->types[i] = types[i];
            if (types[i] <= TYPE_DARK && SpriteSystem_LoadCharResObjAtEndWithHardwareMappingType(system, resources, ARC_BATTLE_GFX, BattleTypeIconFile(types[i]), TRUE, NNS_G2D_VRAM_TYPE_2DMAIN, tag)) {
                static const OAMSpriteTemplate base = {
                    .pri = 100,
                    .d_area = NNS_G2D_VRAM_TYPE_2DMAIN,
                    .id = {0, TYPE_PALETTE, TYPE_CELL, TYPE_CELL, -1, -1},
                };
                OAMSpriteTemplate icon = base;
                icon.id[0] = tag;
                display->icons[i] = CreateBattleTypeIcon(system, resources, types[i], &icon);
                if (!display->icons[i]) OAM_FreeResourceChar(resources, tag);
            }
        }
        if (display->icons[i]) {
            void *sprite = *(void **)display->icons[i];
            TypeSprite_SetPosition(sprite, x + 80 + i * 34, y);
            Sprite_SetDrawFlag(sprite, *((u8 *)boxSprite + 0x34));
        }
    }
}

void EnemyTypes_Start(HealthBox *box, ReadEnemyTypes readTypes)
{
    struct EnemyTypeDisplay *display = &displays[box->battler >> 1];
    if (display->task) return;
    BOOL first = !displays[0].task && !displays[1].task;
    display->task = CreateSysTask(UpdateTypes, display, 1200);
    if (!display->task) return;
    display->box = box;
    display->readTypes = readTypes;
    memset(display->types, TYPE_NONE, sizeof(display->types));
    if (first) {
        void *system = BattleWorkCATS_SYS_PTRGet(box->battleSys);
        void *resources = BattleWorkCATS_RES_PTRGet(box->battleSys);
        LoadBattleTypePalette(BattleWorkPfdGet(box->battleSys), FADE_MAIN_OBJ, system, resources, NNS_G2D_VRAM_TYPE_2DMAIN, TYPE_PALETTE);
        LoadBattleTypeCells(system, resources, TYPE_CELL, TYPE_CELL);
    }
}

void EnemyTypes_Stop(HealthBox *box)
{
    if (box->battler >= CLIENT_MAX) return;
    struct EnemyTypeDisplay *display = &displays[box->battler >> 1];
    if (!display->task || display->box != box) return;
    DestroySysTask(display->task);
    display->task = NULL;
    void *resources = BattleWorkCATS_RES_PTRGet(box->battleSys);
    UpdateTypes(NULL, display);
    if (!displays[0].task && !displays[1].task) {
        OAM_FreeResourcePltt(resources, TYPE_PALETTE);
        OAM_FreeResourceCell(resources, TYPE_CELL);
        OAM_FreeResourceCellAnm(resources, TYPE_CELL);
    }
}
