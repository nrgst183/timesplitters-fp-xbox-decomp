/* which animations each archive holds, 0x1C97F0 to 0x1CB23D */

#include "model.h"

extern int dword_75A02C;
extern AnimEntry dword_47E758[20], dword_47E938[41], dword_47ED10[4], dword_47ED70[18], dword_47EF20[21], dword_47F118[18],
    dword_47F2C8[23], dword_47F4F0[34], dword_47F820[24], dword_47FA60[20], dword_47FC40[18], dword_47FDF0[27],
    dword_480078[2], dword_4800A8[10], dword_480198[15], dword_480300[15], dword_480468[1], dword_480480[10],
    dword_480570[5], dword_4805E8[51], dword_480AB0[18], dword_480C60[73], dword_481338[34], dword_481668[19],
    dword_481830[45], dword_481C68[26], dword_481ED8[3], dword_481F20[19], dword_4820E8[25], dword_482340[30],
    dword_482610[70], dword_482CA0[17], dword_482E38[63], dword_483420[28], dword_4836C0[22], dword_4838D0[22],
    dword_483AE0[19], dword_483CA8[76], dword_4843C8[3], dword_484410[33], dword_484728[18], dword_4848D8[70],
    dword_484F68[20], dword_485148[51], dword_485610[45], dword_485A48[18], dword_485BF8[363], dword_487E00[10],
    dword_487EF0[55], dword_488418[45], dword_488850[42], dword_488C40[37], dword_488FB8[109], dword_4899F0[5],
    dword_489A68[63], dword_48A050[23], dword_48A278[6], dword_48A308[16], dword_48A488[20], dword_48A668[18],
    dword_48A818[1], dword_48A830[18], dword_48A9E0[1], dword_48A9F8[58], dword_48AF68[20], dword_48B148[11],
    dword_48B250[102], dword_48BBE0[11], dword_48BCE8[7], dword_48BD90[13], dword_48BEC8[30], dword_48C198[1],
    dword_48C1B0[16], dword_48C330[2], dword_48C360[7], dword_48C408[20], dword_48C5E8[14], dword_48C738[18],
    dword_48C8E8[44], dword_48CD08[1], dword_48CD20[27], dword_48CFA8[10], dword_48D098[15], dword_48D200[39],
    dword_48D5A8[30], dword_48D878[10], dword_48D968[20], dword_48DB48[24], dword_48DD88[17], dword_48DF20[18],
    dword_48E0D0[19], dword_48E298[38], dword_48E628[51], dword_48EAF0[2], dword_48EB20[18], dword_48ECD0[58],
    dword_48F240[21], dword_48F438[16], dword_48F5B8[16], dword_48F738[16], dword_48F8B8[1], dword_48F8D0[110],
    dword_490320[35];

int  sub_62260(char *name);

/* load the animations of a group, from its table */
void sub_1C93D0(void) { sub_5B980("anim/data/ts3/", dword_480198, 15); }
void sub_1C93F0(void) { sub_5B980("anim/data/ts3/", dword_480300, 15); }
void sub_1C9410(void) { sub_5B980("anim/data/ts3/", dword_480480, 10); }
void sub_1C9430(void) { sub_5B980("anim/data/ts3/", dword_480570, 5); }
void sub_1C9450(void) { sub_5B980("anim/data/ts3/", dword_4805E8, 51); }
void sub_1C9470(void) { sub_5B980("anim/data/ts3/", dword_481338, 34); }
void sub_1C9490(void) { sub_5B980("anim/data/ts3/", dword_481668, 19); }
void sub_1C94B0(void) { sub_5B980("anim/data/ts3/", dword_482340, 30); }
void sub_1C94D0(void) { sub_5B980("anim/data/ts3/", dword_482CA0, 17); }
void sub_1C94F0(void) { sub_5B980("anim/data/ts3/", dword_483420, 28); }
void sub_1C9510(void) { sub_5B980("anim/data/ts3/", dword_488C40, 37); }
void sub_1C9530(void) { sub_5B980("anim/data/ts3/", dword_4899F0, 5); }
void sub_1C9550(void) { sub_5B980("anim/data/ts3/", dword_48A050, 23); }
void sub_1C9570(void) { sub_5B980("anim/data/ts3/", dword_48A278, 6); }
void sub_1C9590(void) { sub_5B980("anim/data/ts3/", dword_48BBE0, 11); }
void sub_1C95B0(void) { sub_5B980("anim/data/ts3/", dword_48BCE8, 7); }
void sub_1C95D0(void) { sub_5B980("anim/data/ts3/", dword_48BD90, 13); }
void sub_1C95F0(void) { sub_5B980("anim/data/ts3/", dword_48BEC8, 30); }
void sub_1C9610(void) { sub_5B980("anim/data/ts3/", dword_48C198, 1); }
void sub_1C9630(void) { sub_5B980("anim/data/ts3/", dword_48C1B0, 16); }
void sub_1C9650(void) { sub_5B980("anim/data/ts3/", dword_48C360, 7); }
void sub_1C9670(void) { sub_5B980("anim/data/ts3/", dword_48C5E8, 14); }
void sub_1C9690(void) { sub_5B980("anim/data/ts3/", dword_48C738, 18); }
void sub_1C96B0(void) { sub_5B980("anim/data/ts3/", dword_48CD20, 27); }
void sub_1C96D0(void) { sub_5B980("anim/data/ts3/", dword_48D098, 15); }
void sub_1C96F0(void) { sub_5B980("anim/data/ts3/", dword_48D200, 39); }
void sub_1C9710(void) { sub_5B980("anim/data/ts3/", dword_48D5A8, 30); }
void sub_1C9730(void) { sub_5B980("anim/data/ts3/", dword_48D878, 10); }
void sub_1C9750(void) { sub_5B980("anim/data/ts3/", dword_48D968, 20); }
void sub_1C9770(void) { sub_5B980("anim/data/ts3/", dword_48DB48, 24); }
void sub_1C9790(void) { sub_5B980("anim/data/ts3/", dword_48DD88, 17); }
void sub_1C97B0(void) { sub_5B980("anim/data/ts3/", dword_48E0D0, 19); }
void sub_1C97D0(void) { sub_5B980("anim/data/ts3/", dword_48E298, 38); }

/* the skeletons */
void sub_1C97F0(void)
{
    sub_5A0E0(0, 35, "anim/data/ts3/human_19_bindpose.raw", 19, dword_75A02C);
    sub_5A0E0(124, 36, "anim/data/ts3/human_talking_bindpose.raw", 20, dword_75A02C);
    sub_5A0E0(5, 154, "anim/data/ts3/gun_bindpose.raw", 9, dword_75A02C);
    sub_5A0E0(6, 155, "anim/data/ts3/luger_arm_new_bind.raw", 19, dword_75A02C);
    sub_5A0E0(6, 156, "anim/data/ts3/luger_arm_new_bind.raw", 19, dword_75A02C);
    sub_5A0E0(6, 157, "anim/data/ts3/arms_bindpose.raw", 19, dword_75A02C);
    sub_5A0E0(36, 158, "anim/data/ts3/cortfirspershandnouplink_texboned_b.raw", 20, dword_75A02C);
    sub_5A0E0(13, 159, "anim/data/ts3/byplanesegbindpose.raw", 18, dword_75A02C);
    sub_5A0E0(35, 160, "anim/data/ts3/csmaindoorblast_b.raw", 11, dword_75A02C);
    sub_5A0E0(38, 161, "anim/data/ts3/junglecelldoors_b.raw", 16, dword_75A02C);
    sub_5A0E0(34, 162, "anim/data/ts3/castletankdoor_b.raw", 17, dword_75A02C);
    sub_5A0E0(69, 163, "anim/data/ts3/mansionboss_scaled_texboned_b.raw", 30, dword_75A02C);
    sub_5A0E0(128, 164, "anim/data/ts3/ragbug_texboned_scaled_b.raw", 6, dword_75A02C);
    sub_5A0E0(83, 165, "anim/data/ts3/giantrobot_texboned_scaled_b.raw", 18, dword_75A02C);
    sub_5A0E0(76, 166, "anim/data/ts3/sentrydroid_texboned_b.raw", 17, dword_75A02C);
    sub_5A0E0(75, 167, "anim/data/ts3/medicaldroid_boned_b.raw", 15, dword_75A02C);
    sub_5A0E0(77, 168, "anim/data/ts3/tankcrowingame_boned_b.raw", 34, dword_75A02C);
    sub_5A0E0(16, 169, "anim/data/ts3/housecolapsebindpose.raw", 18, dword_75A02C);
    sub_5A0E0(17, 170, "anim/data/ts3/frontwallfallbindpose.raw", 6, dword_75A02C);
    sub_5A0E0(18, 171, "anim/data/ts3/truckbindpose.raw", 9, dword_75A02C);
    sub_5A0E0(46, 172, "anim/data/ts3/jetpack_scaled_boned_b.raw", 20, dword_75A02C);
    sub_5A0E0(7, 173, "anim/data/ts3/luger_b.raw", 8, dword_75A02C);
    sub_5A0E0(37, 174, "anim/data/ts3/nemosmg_b.raw", 10, dword_75A02C);
    sub_5A0E0(12, 175, "anim/data/ts3/rifle_b.raw", 12, dword_75A02C);
    sub_5A0E0(11, 176, "anim/data/ts3/millsgrenade_b.raw", 7, dword_75A02C);
    sub_5A0E0(41, 177, "anim/data/ts3/flaregun_b.raw", 8, dword_75A02C);
    sub_5A0E0(42, 178, "anim/data/ts3/bomb_b.raw", 5, dword_75A02C);
    sub_5A0E0(43, 179, "anim/data/ts3/uplinkhighpol_b.raw", 18, dword_75A02C);
    sub_5A0E0(47, 180, "anim/data/ts3/Assaultrifle_b.raw", 6, dword_75A02C);
    sub_5A0E0(48, 181, "anim/data/ts3/machinepistol_b.raw", 5, dword_75A02C);
    sub_5A0E0(49, 182, "anim/data/ts3/pumpaction_b.raw", 9, dword_75A02C);
    sub_5A0E0(92, 183, "anim/data/ts3/future_shotgun_b.raw", 7, dword_75A02C);
    sub_5A0E0(50, 184, "anim/data/ts3/9mmauto_b.raw", 8, dword_75A02C);
    sub_5A0E0(54, 185, "anim/data/ts3/futuresniper_bindpose_b.raw", 8, dword_75A02C);
    sub_5A0E0(55, 186, "anim/data/ts3/heatseeker_b.raw", 7, dword_75A02C);
    sub_5A0E0(57, 187, "anim/data/ts3/plasmaauto_b.raw", 10, dword_75A02C);
    sub_5A0E0(58, 188, "anim/data/ts3/homing_launcher_b.raw", 9, dword_75A02C);
    sub_5A0E0(61, 189, "anim/data/ts3/doubleshotgun_b.raw", 8, dword_75A02C);
    sub_5A0E0(63, 190, "anim/data/ts3/baseballbat_b.raw", 1, dword_75A02C);
    sub_5A0E0(66, 191, "anim/data/ts3/ghostgun_b.raw", 14, dword_75A02C);
    sub_5A0E0(67, 192, "anim/data/ts3/flamethrower_b.raw", 4, dword_75A02C);
    sub_5A0E0(68, 193, "anim/data/ts3/gun_magnum_b.raw", 12, dword_75A02C);
    sub_5A0E0(79, 194, "anim/data/ts3/plasma_pistol_b.raw", 7, dword_75A02C);
    sub_5A0E0(80, 195, "anim/data/ts3/minigun_b.raw", 13, dword_75A02C);
    sub_5A0E0(82, 196, "anim/data/ts3/electrotool_b.raw", 6, dword_75A02C);
    sub_5A0E0(15, 197, "anim/data/ts3/dartgun_offset_b.raw", 6, dword_75A02C);
    sub_5A0E0(90, 198, "anim/data/ts3/magcharger_b.raw", 13, dword_75A02C);
    sub_5A0E0(91, 199, "anim/data/ts3/sbp500_b.raw", 6, dword_75A02C);
    sub_5A0E0(121, 200, "anim/data/ts3/harpoongun_b.raw", 11, dword_75A02C);
    sub_5A0E0(125, 201, "anim/data/ts3/remotemine_b.raw", 2, dword_75A02C);
    sub_5A0E0(126, 202, "anim/data/ts3/detonator_b.raw", 3, dword_75A02C);
    sub_5A0E0(127, 203, "anim/data/ts3/brick_boned_b.raw", 2, dword_75A02C);
    sub_5A0E0(39, 204, "anim/data/ts3/cortezwithmouth_texboned_b.raw", 25, dword_75A02C);
    sub_5A0E0(51, 205, "anim/data/ts3/cat_texboned_b.raw", 4, dword_75A02C);
    sub_5A0E0(52, 206, "anim/data/ts3/khallos_ingamecs_scaled_texboned_b.raw", 25, dword_75A02C);
    sub_5A0E0(53, 207, "anim/data/ts3/tipperingamecs_texboned_scaled_b.raw", 25, dword_75A02C);
    sub_5A0E0(40, 208, "anim/data/ts3/key_b.raw", 1, dword_75A02C);
    sub_5A0E0(56, 209, "anim/data/ts3/armourcrane_b.raw", 4, dword_75A02C);
    sub_5A0E0(59, 210, "anim/data/ts3/chandelier_b.raw", 9, dword_75A02C);
    sub_5A0E0(60, 211, "anim/data/ts3/zombiewall_b.raw", 7, dword_75A02C);
    sub_5A0E0(62, 212, "anim/data/ts3/moosepanel_b.raw", 16, dword_75A02C);
    sub_5A0E0(64, 213, "anim/data/ts3/rope_b.raw", 8, dword_75A02C);
    sub_5A0E0(70, 214, "anim/data/ts3/first_cables_b.raw", 7, dword_75A02C);
    sub_5A0E0(65, 215, "anim/data/ts3/minecart_b.raw", 1, dword_75A02C);
    sub_5A0E0(74, 216, "anim/data/ts3/torturerack_b.raw", 8, dword_75A02C);
    sub_5A0E0(72, 217, "anim/data/ts3/mansiontable_b.raw", 15, dword_75A02C);
    sub_5A0E0(87, 218, "anim/data/ts3/rappelrope_b.raw", 6, dword_75A02C);
    sub_5A0E0(89, 219, "anim/data/ts3/pincerblade_b.raw", 10, dword_75A02C);
    sub_5A0E0(123, 220, "anim/data/ts3/courtyard_porchframe_b.raw", 12, dword_75A02C);
    sub_5A0E0(71, 240, "anim/data/ts3/worm_texboned_scaled_b.raw", 10, dword_75A02C);
    sub_5A0E0(73, 241, "anim/data/ts3/wraith_b.raw", 6, dword_75A02C);
    sub_5A0E0(78, 242, "anim/data/ts3/robotarm_tschamber_b.raw", 3, dword_75A02C);
    sub_5A0E0(81, 243, "anim/data/ts3/exploding_chamber_GC_b.raw", 21, dword_75A02C);
    sub_5A0E0(88, 244, "anim/data/ts3/bridge_collapse_b.raw", 16, dword_75A02C);
    sub_5A0E0(94, 245, "anim/data/ts3/cleaningrobot_texboned_scaled_b.raw", 5, dword_75A02C);
    sub_5A0E0(84, 246, "anim/data/ts3/minibindpose2.raw", 5, dword_75A02C);
    sub_5A0E0(85, 247, "anim/data/ts3/newrailbot_texboned_b.raw", 3, dword_75A02C);
    sub_5A0E0(86, 248, "anim/data/ts3/newrailspider_texboned_b.raw", 15, dword_75A02C);
    sub_5A0E0(93, 249, "anim/data/ts3/strapflap_b.raw", 12, dword_75A02C);
    sub_5A0E0(95, 250, "anim/data/ts3/smallflyer_boned_scaled_b.raw", 12, dword_75A02C);
    sub_5A0E0(96, 251, "anim/data/ts3/beamengine1a_b.raw", 7, dword_75A02C);
    sub_5A0E0(97, 252, "anim/data/ts3/beamengine1amirror_b.raw", 7, dword_75A02C);
    sub_5A0E0(120, 253, "anim/data/ts3/nem_wareho_metalcrate_b.raw", 10, dword_75A02C);
    sub_5A0E0(122, 254, "anim/data/ts3/walkercrowingame_texboned_scaled_b.raw", 25, dword_75A02C);
    sub_5A0E0(98, 2437, "anim/data/ts3/anchor_b.raw", 1, dword_75A02C);
    sub_5A0E0(99, 2438, "anim/data/ts3/banana_prop2_b.raw", 1, dword_75A02C);
    sub_5A0E0(100, 2439, "anim/data/ts3/barrel_b.raw", 1, dword_75A02C);
    sub_5A0E0(101, 2440, "anim/data/ts3/bat_b.raw", 1, dword_75A02C);
    sub_5A0E0(102, 2441, "anim/data/ts3/bigsword_b.raw", 1, dword_75A02C);
    sub_5A0E0(103, 2442, "anim/data/ts3/blister_b.raw", 1, dword_75A02C);
    sub_5A0E0(104, 2443, "anim/data/ts3/blistermonkey_b.raw", 1, dword_75A02C);
    sub_5A0E0(105, 2444, "anim/data/ts3/board_b.raw", 1, dword_75A02C);
    sub_5A0E0(107, 2445, "anim/data/ts3/cat_b.raw", 1, dword_75A02C);
    sub_5A0E0(106, 2446, "anim/data/ts3/coffin_b.raw", 1, dword_75A02C);
    sub_5A0E0(108, 2447, "anim/data/ts3/foot_b.raw", 1, dword_75A02C);
    sub_5A0E0(109, 2448, "anim/data/ts3/guardpis_b.raw", 1, dword_75A02C);
    sub_5A0E0(110, 2449, "anim/data/ts3/laserpistol_b.raw", 1, dword_75A02C);
    sub_5A0E0(111, 2450, "anim/data/ts3/fe_magnum_b.raw", 1, dword_75A02C);
    sub_5A0E0(112, 2451, "anim/data/ts3/nemosmg_prop_b.raw", 1, dword_75A02C);
    sub_5A0E0(113, 2452, "anim/data/ts3/plasmagun_b.raw", 1, dword_75A02C);
    sub_5A0E0(114, 2453, "anim/data/ts3/shotgun_b.raw", 1, dword_75A02C);
    sub_5A0E0(115, 2454, "anim/data/ts3/small_sword_b.raw", 1, dword_75A02C);
    sub_5A0E0(116, 2455, "anim/data/ts3/standee_b.raw", 1, dword_75A02C);
    sub_5A0E0(117, 2456, "anim/data/ts3/sword_b.raw", 1, dword_75A02C);
    sub_5A0E0(118, 2457, "anim/data/ts3/timedevice_b.raw", 1, dword_75A02C);
    sub_5A0E0(119, 2458, "anim/data/ts3/zomhead_b.raw", 1, dword_75A02C);
    dword_75A02C = 1;
}

/* the animations of every archive that is loaded */
void sub_1CA2F0(void)
{
    if (sub_62260("pak/anim/gun/minigun.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_47E758, 20);
    if (sub_62260("pak/stream/lv14/anim/lv14.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_47E938, 41);
    if (sub_62260("pak/stream/lv75/anim/lv75.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_47ED10, 4);
    if (sub_62260("pak/anim/gun/fshotgun.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_47ED70, 18);
    if (sub_62260("pak/anim/anim_z.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_47EF20, 21);
    if (sub_62260("pak/anim/gun/baseball.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_47F118, 18);
    if (sub_62260("pak/anim/anim_ts.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_47F2C8, 23);
    if (sub_62260("pak/anim/gun/mines.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_47F4F0, 34);
    if (sub_62260("pak/anim/gun/assaultr.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_47F820, 24);
    if (sub_62260("pak/anim/gun/assaults.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_47FA60, 20);
    if (sub_62260("pak/anim/gun/plasma.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_47FC40, 18);
    if (sub_62260("pak/anim/animcar.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_47FDF0, 27);
    if (sub_62260("pak/anim/anim_mg.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_480078, 2);
    if (sub_62260("pak/stream/lv56/anim/lv56.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_4800A8, 10);
    if (sub_62260("pak/stream/lv5/anim/lv5_1.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_480198, 15);
    if (sub_62260("pak/stream/lv5/anim/lv5_2.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_480300, 15);
    if (sub_62260("pak/stream/lv74/anim/lv74.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_480468, 1);
    if (sub_62260("pak/stream/lv5/anim/lv5_3.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_480480, 10);
    if (sub_62260("pak/stream/lv5/anim/lv5_4.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_480570, 5);
    if (sub_62260("pak/stream/lv18/anim/lv18_1.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_4805E8, 51);
    if (sub_62260("pak/anim/gun/electro.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_480AB0, 18);
    if (sub_62260("pak/stream/lv22/anim/lv22.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_480C60, 73);
    if (sub_62260("pak/stream/lv18/anim/lv18_2.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_481338, 34);
    if (sub_62260("pak/stream/lv18/anim/lv18_3.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_481668, 19);
    if (sub_62260("pak/anim/gun/flare.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_481830, 45);
    if (sub_62260("pak/anim/gun/frocketl.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_481C68, 26);
    if (sub_62260("pak/stream/lv46/anim/lv46.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_481ED8, 3);
    if (sub_62260("pak/stream/lv64/anim/lv64.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_481F20, 19);
    if (sub_62260("pak/anim/ts2_amb.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_4820E8, 25);
    if (sub_62260("pak/stream/lv22/anim/lv22_1.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_482340, 30);
    if (sub_62260("pak/stream/lv6/anim/lv6.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_482610, 70);
    if (sub_62260("pak/stream/lv22/anim/lv22_2.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_482CA0, 17);
    if (sub_62260("pak/stream/lv9/anim/lv9.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_482E38, 63);
    if (sub_62260("pak/stream/lv22/anim/lv22_3.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_483420, 28);
    if (sub_62260("pak/anim/gun/magnum.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_4836C0, 22);
    if (sub_62260("pak/anim/gun/rifle.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_4838D0, 22);
    if (sub_62260("pak/stream/lv18/anim/lv18.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_483AE0, 19);
    if (sub_62260("pak/anim/anim.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_483CA8, 76);
    if (sub_62260("pak/stream/lv63/anim/lv63.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_4843C8, 3);
    if (sub_62260("pak/stream/lv11/anim/lv11.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_484410, 33);
    if (sub_62260("pak/anim/gun/brick.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_484728, 18);
    if (sub_62260("pak/anim/anim_prt.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_4848D8, 70);
    if (sub_62260("pak/stream/lv81/anim/lv81.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_484F68, 20);
    if (sub_62260("pak/anim/gun/luger.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_485148, 51);
    if (sub_62260("pak/anim/gun/fpistol.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_485610, 45);
    if (sub_62260("pak/anim/gun/sbp500.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_485A48, 18);
    if (sub_62260("pak/anim/feanims.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_485BF8, 363);
    if (sub_62260("pak/stream/lv69/anim/lv69.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_487E00, 10);
    if (sub_62260("pak/anim/gun/machinep.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_487EF0, 55);
    if (sub_62260("pak/anim/arc_b.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_488418, 45);
    if (sub_62260("pak/stream/lv17/anim/lv17.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_488850, 42);
    if (sub_62260("pak/stream/lv11/anim/lv11_1.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_488C40, 37);
    if (sub_62260("pak/anim/animts3.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_488FB8, 109);
    if (sub_62260("pak/stream/lv11/anim/lv11_2.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_4899F0, 5);
    if (sub_62260("pak/stream/lv26/anim/lv26.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_489A68, 63);
    if (sub_62260("pak/stream/lv11/anim/lv11_3.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48A050, 23);
    if (sub_62260("pak/stream/lv11/anim/lv11_4.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48A278, 6);
    if (sub_62260("pak/anim/gun/harpoon.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48A308, 16);
    if (sub_62260("pak/anim/gun/fsniper.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48A488, 20);
    if (sub_62260("pak/anim/gun/rocketl.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48A668, 18);
    if (sub_62260("pak/stream/lv71/anim/lv71.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48A818, 1);
    if (sub_62260("pak/anim/gun/doublesg.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48A830, 18);
    if (sub_62260("pak/anim/bpose.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48A9E0, 1);
    if (sub_62260("pak/stream/lv1/anim/lv1.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48A9F8, 58);
    if (sub_62260("pak/stream/lv4/anim/lv4.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48AF68, 20);
    if (sub_62260("pak/stream/lv80/anim/lv80.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48B148, 11);
    if (sub_62260("pak/anim/anim_cov.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48B250, 102);
    if (sub_62260("pak/stream/lv14/anim/lv14_1.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48BBE0, 11);
    if (sub_62260("pak/stream/lv1/anim/lv1_1.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48BCE8, 7);
    if (sub_62260("pak/stream/lv14/anim/lv14_2.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48BD90, 13);
    if (sub_62260("pak/stream/lv1/anim/lv1_2.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48BEC8, 30);
    if (sub_62260("pak/stream/lv14/anim/lv14_3.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48C198, 1);
    if (sub_62260("pak/stream/lv1/anim/lv1_3.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48C1B0, 16);
    if (sub_62260("pak/stream/lv77/anim/lv77.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48C330, 2);
    if (sub_62260("pak/stream/lv1/anim/lv1_4.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48C360, 7);
    if (sub_62260("pak/anim/gun/charger.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48C408, 20);
    if (sub_62260("pak/stream/lv1/anim/lv1_5.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48C5E8, 14);
    if (sub_62260("pak/stream/lv1/anim/lv1_6.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48C738, 18);
    if (sub_62260("pak/anim/gun/uplink.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48C8E8, 44);
    if (sub_62260("pak/stream/lv61/anim/lv61.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48CD08, 1);
    if (sub_62260("pak/stream/lv4/anim/lv4_1.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48CD20, 27);
    if (sub_62260("pak/anim/animgren.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48CFA8, 10);
    if (sub_62260("pak/stream/lv4/anim/lv4_2.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48D098, 15);
    if (sub_62260("pak/stream/lv4/anim/lv4_3.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48D200, 39);
    if (sub_62260("pak/stream/lv17/anim/lv17_1.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48D5A8, 30);
    if (sub_62260("pak/stream/lv4/anim/lv4_4.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48D878, 10);
    if (sub_62260("pak/stream/lv17/anim/lv17_2.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48D968, 20);
    if (sub_62260("pak/stream/lv4/anim/lv4_5.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48DB48, 24);
    if (sub_62260("pak/stream/lv17/anim/lv17_3.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48DD88, 17);
    if (sub_62260("pak/anim/gun/ghost.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48DF20, 18);
    if (sub_62260("pak/stream/lv4/anim/lv4_6.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48E0D0, 19);
    if (sub_62260("pak/stream/lv17/anim/lv17_4.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48E298, 38);
    if (sub_62260("pak/anim/gun/pistol9.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48E628, 51);
    if (sub_62260("pak/stream/lv76/anim/lv76.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48EAF0, 2);
    if (sub_62260("pak/anim/gun/flame.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48EB20, 18);
    if (sub_62260("pak/anim/gun/nemosmg.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48ECD0, 58);
    if (sub_62260("pak/anim/animrb.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48F240, 21);
    if (sub_62260("pak/anim/gun/dartgun.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48F438, 16);
    if (sub_62260("pak/anim/gun/tnt.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48F5B8, 16);
    if (sub_62260("pak/anim/gun/grenade.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48F738, 16);
    if (sub_62260("pak/stream/lv60/anim/lv60.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48F8B8, 1);
    if (sub_62260("pak/stream/lv2/anim/lv2.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_48F8D0, 110);
    if (sub_62260("pak/stream/lv5/anim/lv5.pak") != -1)
        sub_5B980("anim/data/ts3/", dword_490320, 35);
}
