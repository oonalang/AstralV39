#pragma once

#define m_UNITYLIB "libunity.so"
#define m_ANOGSLIB "libanogs.so"

#define SLEEP_TIME 1000LL / 60LL
uintptr_t m_unity;

uintptr_t libs;
uintptr_t Class_Pawn_get_AimRotation;
uintptr_t Class_Component_get_gameObject;
uintptr_t Class_Transform_get_position;
uintptr_t Class_Transform_set_position;
uintptr_t Class_Transform_set_localPosition;
uintptr_t Class_Transform_get_eulerAngles;
uintptr_t Class_Gameplay_get_MatchGame;
uintptr_t Class_Gameplay_get_LocalPawn;
uintptr_t Class_Pawn_get_IsFiring;
uintptr_t Class_Pawn_IsAiming;
uintptr_t Class_Pawn_get_TriggerQuickKnife;
uintptr_t Class_Pawn_set_AimRotation;
uintptr_t Class_Pawn_get_MapShowRotation;
uintptr_t Class_MatchGame_get_DroppedPickUpMgr;

uintptr_t Class_Pawn_get_LastPawnPos;
uintptr_t Class_Pawn_get_HeadPosition;
uintptr_t Class_Pawn_get_PlayerName;
uintptr_t Class_Pawn_get_TeamSeatId;
uintptr_t Class_Pawn_get_TeamId;
uintptr_t PlayerVisibleC;

uintptr_t Class_Input_GetTouch;
uintptr_t Class_Input_get_touchSupported;
uintptr_t Class_Input_get_touchCount;
uintptr_t Class_Input_get_mousePosition;
uintptr_t Screen_get_width;
uintptr_t Screen_get_height;
uintptr_t Screen_get_dpi;

uintptr_t Class_Pawn_m_PlayerInfo;
uintptr_t Class_PlayerInfo_m_IsPlayerDead;
uintptr_t Class_PlayerInfo_m_NickName;
uintptr_t Class_PlayerInfo_m_VestValue;
uintptr_t Class_PlayerInfo_m_VestMaxValue;
uintptr_t Class_AttackableTarget_m_AttackableInfo;
uintptr_t Class_AttackableTarget_m_Health;
uintptr_t Class_AttackableTarget_m_MaxHealth;
uintptr_t Class_AttackableTarget_m_ExtraHealth;
uintptr_t Class_AttackableTarget_m_MaxExtraHealth;
uintptr_t Class_Pawn_m_IsBot;
uintptr_t Class_Pawn_m_IsAlive;
uintptr_t Class_Pawn_IsFadeOut;
uintptr_t Class_Pawn_m_Mesh;
uintptr_t Class_Pawn_m_HeadBone;
uintptr_t Class_BaseGame_EnemyPawns;
uintptr_t Class_Pawn_bDiedRespawn;
uintptr_t Class_Pawn_m_LastFireWeaponName;
uintptr_t Class_Transform_set_localScale;

uintptr_t Class_LethalAndTacticalConfConfig_MarkOfName;
uintptr_t Class_BRDroppedPickUpNormal_mThrowConf;
uintptr_t Class_OpenWorldDroppedPickUpMgr_mNormalItemEntityDic;

uintptr_t api1 = 0x5307FDC;
uintptr_t api2 = 0x5307FEC;
uintptr_t api3 = 0x5307994;
uintptr_t api4 = 0x530005C;
uintptr_t api5 = 0x53000C0;
uintptr_t api6 = 0x5339A00;
uintptr_t api7 = 0x52D5CDC;
uintptr_t api8 = 0x52D5820;
uintptr_t api9 = 0x52DAEC4;
uintptr_t api10 = 0x532DF40;
uintptr_t api11 = 0x801191C;
uintptr_t api12 = 0x8012814;
uintptr_t api13 = 0x5379778;
uintptr_t api14 = 0x5386048;
uintptr_t api15 = 0x536BAE0;
uintptr_t api16 = 0x5385F80;
uintptr_t api17 = 0x538AABC;
uintptr_t api18 = 0x538A478;
uintptr_t api19 = 0x538A968;
uintptr_t api20 = 0x538A780;
uintptr_t api31 = 0x538A758;
uintptr_t api21 = 0x53080D4;
uintptr_t api22 = 0x535BE4C;
uintptr_t api23 = 0x54A25F8;

void UpdateAllOffset(){
#define Class_Input_get_touchCount (m_unity + api1)
#define Class_Input_GetTouch (m_unity + api2)
#define Class_Input_get_mousePosition (m_unity + api3)
#define Class_Screen_get_width (m_unity + api4)
#define Class_Screen_get_height (m_unity + api5)
#define Class_Screen_get_dpi (m_unity + api6)
#define Class_Camera_get_main (m_unity + api7)
#define Class_Camera_WorldToScreenPoint (m_unity + api8)
#define Class_Component_get_transform (m_unity + api9)
#define Class_Transform_get_position (m_unity + api10)
#define Class_Gameplay_get_MatchGame (m_unity + api11)
#define Class_Gameplay_get_LocalPawn (m_unity + api12)
#define Class_Pawn_get_IsFiring (m_unity + api13)
#define Class_Pawn_set_AimRotation (m_unity + api14)
#define Class_Pawn_IsAiming (m_unity + api15)
#define Class_Pawn_get_LastPawnPos (m_unity + api17)
#define Class_Pawn_get_HeadPosition (m_unity + api18)
#define Class_Pawn_get_PlayerName (m_unity + api19)
#define Class_Pawn_get_TeamSeatId (m_unity + api20)
#define Class_Pawn_get_TeamId (m_unity + api31)
#define Class_Input_get_touchSupported (m_unity + api21)

#define Class_Pawn_m_PlayerInfo (0x5C8)
#define Class_Pawn_m_IsBot (0x5C1)
#define Class_Pawn_m_IsAlive (0x550)
#define Class_Pawn_IsFadeOut (0x5C0)
#define Class_Pawn_m_Mesh (0x630)
#define Class_Pawn_m_HeadBone (0x310)
#define Class_PlayerInfo_m_NickName (0x170)
#define Class_PlayerInfo_m_ProfessionChipID (0x208)
#define Class_PlayerInfo_m_VestValue (0x608)
#define Class_PlayerInfo_m_VestMaxValue (0x60C)
#define Class_AttackableTarget_m_AttackableInfo (0x78)
#define Class_AttackableTarget_m_Health (0x34)
#define Class_AttackableTarget_m_MaxHealth (0x38)
#define Class_AttackableTarget_m_ExtraHealth (0x40)
#define Class_AttackableTarget_m_MaxExtraHealth (0x44)
#define Class_Pawn_m_LastFireWeaponName (0x578)
#define Class_LethalAndTacticalConfConfig_MarkOfName (0x58)

#define Class_MatchGame_get_DroppedPickUpMgr (m_unity + 0x5BDC4C8)
#define Pawn_get_CurrentWeapon (m_unity + api22)
#define Weapon_GetWeaponId (m_unity + api23)

#define Class_Transform_set_localScale (m_unity + 0x534EF70)
#define Class_Transform_set_position (m_unity + 0x52D22E4)
#define Class_Transform_set_localPosition (m_unity + 0x532CAA8)
#define Class_Time_set_timeScale (m_unity + 0x534D984)
#define Class_Time_get_timeScale (m_unity + 0x52D2370)

#define Class_BaseGame_EnemyPawns (0x178)

#define Class_BaseGame_m_World (0x150)
#define Class_BaseWorld_m_ActorList (0x40)

#define Class_BRDroppedPickUpNormal_mThrowConf (0xE8)
#define Class_OpenWorldDroppedPickUpMgr_mNormalItemEntityDic (0x118)
#define Class_LethalAndTacticalConfConfig_MarkOfName (0x50)

}

bool get_touchSupported(void *instance) {
    return reinterpret_cast<bool(__fastcall *)(void *)>(Class_Input_get_touchSupported)(instance);
}

int get_touchCount() {
    return reinterpret_cast<int(__fastcall *)()>(Class_Input_get_touchCount)();
}

Vector3 get_mousePosition(void *instance) {
    return reinterpret_cast<Vector3(__fastcall *)(void *)>(Class_Input_get_mousePosition)(instance);
}

int get_width() {
    return reinterpret_cast<int(__fastcall *)()>(Class_Screen_get_width)();
}

int get_height() {
    return reinterpret_cast<int(__fastcall *)()>(Class_Screen_get_height)();
}

int get_dpi() {
    return reinterpret_cast<int(__fastcall *)()>(Class_Screen_get_dpi)();
}