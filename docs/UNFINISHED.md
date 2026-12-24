# Unfinished functions

Generated from the accepted records. Do not edit by hand.

317 functions have source that does not compile to the original's bytes, and 64 have no source yet. In `src/`, the comment above an unfinished function starts with `NONMATCHING` and usually says what is left.

**Status** is `tested` when the function passed the differential tests recorded in `config/equivalent.csv`, and `written` when its behaviour has not been verified.
Size is the size of the original function in bytes. Smaller is usually easier, but a small function that is still open has often been tried many times.

Before you start on one, look for an open issue or pull request that names its address. [CONTRIBUTING.md](../CONTRIBUTING.md) explains how to claim it.

## Written, not matching

### `src/a`: 19

| Address | Function | File | Size | Status |
|---|---|---|---:|---|
| 0x3d18c8 | `ehhandler$?sub_313D0@NetSocket@@QAEHXZ` | [src/a/netsocket.cpp](../src/a/netsocket.cpp) | 10 | written (end uncertain) |
| 0x3d18e8 | `ehhandler$?sub_31560@@YGXPAVNetJoin@@H@Z` | [src/a/netsocket.cpp](../src/a/netsocket.cpp) | 10 | written (end uncertain) |
| 0x3d1908 | `ehhandler$?sub_36010@@YGXPAVNetJoin@@H@Z` | [src/a/netsocket.cpp](../src/a/netsocket.cpp) | 10 | written (end uncertain) |
| 0x3d192b | `ehhandler$?sub_39760@@YAXPAVOnlineResult@@H@Z` | [src/a/friendlist.cpp](../src/a/friendlist.cpp) | 10 | written (end uncertain) |
| 0x02fde0 | `sub_2FDE0` | [src/a/voice.cpp](../src/a/voice.cpp) | 165 | written |
| 0x022040 | `sub_22040` | [src/a/state.c](../src/a/state.c) | 205 | written |
| 0x030890 | `?receive@NetSocket@@QAEXPAVFeslAddress@@PAEH@Z` | [src/a/netsocket.cpp](../src/a/netsocket.cpp) | 223 | written |
| 0x022560 | `sub_22560` | [src/a/flush.c](../src/a/flush.c) | 379 | written |
| 0x036010 | `?sub_36010@@YGXPAVNetJoin@@H@Z` | [src/a/netsocket.cpp](../src/a/netsocket.cpp) | 558 | written |
| 0x028d50 | `fileRead` | [src/a/file.c](../src/a/file.c) | 727 | written |
| 0x013eb0 | `sub_13EB0` | [src/a/fxdraw.c](../src/a/fxdraw.c) | 746 | written |
| 0x03f050 | `sub_3F050` | [src/a/block.c](../src/a/block.c) | 750 | written |
| 0x03acb0 | `sub_3ACB0` | [src/a/friendlist.cpp](../src/a/friendlist.cpp) | 763 | written |
| 0x013a50 | `sub_13A50` | [src/a/fxdraw.c](../src/a/fxdraw.c) | 1,112 | written |
| 0x015c90 | `sub_15C90` | [src/a/fxdraw.c](../src/a/fxdraw.c) | 1,350 | written |
| 0x03fcf0 | `sub_3FCF0` | [src/a/text.c](../src/a/text.c) | 1,378 | written (end uncertain) |
| 0x0161e0 | `sub_161E0` | [src/a/fxdraw.c](../src/a/fxdraw.c) | 1,476 | written |
| 0x013450 | `sub_13450` | [src/a/fxdraw.c](../src/a/fxdraw.c) | 1,529 | written |
| 0x039760 | `?sub_39760@@YAXPAVOnlineResult@@H@Z` | [src/a/friendlist.cpp](../src/a/friendlist.cpp) | 3,600 | written |

### `src/b`: 28

| Address | Function | File | Size | Status |
|---|---|---|---:|---|
| 0x0606e0 | `sub_606E0` | [src/b/csanim.c](../src/b/csanim.c) | 87 | tested |
| 0x0604d0 | `sub_604D0` | [src/b/csanim.c](../src/b/csanim.c) | 97 | written |
| 0x071be0 | `sub_71BE0` | [src/b/menu.c](../src/b/menu.c) | 101 | tested |
| 0x0744f0 | `sub_744F0` | [src/b/menu.c](../src/b/menu.c) | 132 | written |
| 0x0583e0 | `sub_583E0` | [src/b/anim.c](../src/b/anim.c) | 186 | written |
| 0x0783d0 | `sub_783D0` | [src/b/menu.c](../src/b/menu.c) | 208 | written |
| 0x055f50 | `sub_55F50` | [src/b/anim.c](../src/b/anim.c) | 230 | tested |
| 0x0781a0 | `sub_781A0` | [src/b/menu.c](../src/b/menu.c) | 276 | written |
| 0x073e40 | `sub_73E40` | [src/b/menu.c](../src/b/menu.c) | 384 | written |
| 0x048fe0 | `sub_48FE0` | [src/b/cylinder.c](../src/b/cylinder.c) | 534 | written |
| 0x070410 | `sub_70410` | [src/b/menu.c](../src/b/menu.c) | 534 | written |
| 0x07e800 | `sub_7E800` | [src/b/menuitem.c](../src/b/menuitem.c) | 559 | written |
| 0x04b7e0 | `sub_4B7E0` | [src/b/geometry.c](../src/b/geometry.c) | 560 | written |
| 0x057f30 | `sub_57F30` | [src/b/anim.c](../src/b/anim.c) | 721 | written |
| 0x063390 | `sub_63390` | [src/b/loadlist.c](../src/b/loadlist.c) | 903 | written |
| 0x072b70 | `sub_72B70` | [src/b/menu.c](../src/b/menu.c) | 1,430 | written |
| 0x0668f0 | `sub_668F0` | [src/b/game.c](../src/b/game.c) | 1,439 | written |
| 0x0777e0 | `sub_777E0` | [src/b/menu.c](../src/b/menu.c) | 1,917 | written |
| 0x04bbd0 | `sub_4BBD0` | [src/b/geometry.c](../src/b/geometry.c) | 2,053 | written |
| 0x0674c0 | `sub_674C0` | [src/b/game.c](../src/b/game.c) | 2,054 | written |
| 0x0486c0 | `sub_486C0` | [src/b/cylinder.c](../src/b/cylinder.c) | 2,324 | written |
| 0x054730 | `sub_54730` | [src/b/capsule.c](../src/b/capsule.c) | 3,471 | written |
| 0x06d7a0 | `sub_6D7A0` | [src/b/stage.c](../src/b/stage.c) | 4,912 | written |
| 0x052de0 | `sub_52DE0` | [src/b/capsule.c](../src/b/capsule.c) | 5,915 | tested |
| 0x04e2f0 | `sub_4E2F0` | [src/b/geometry.c](../src/b/geometry.c) | 6,918 | written |
| 0x04c560 | `sub_4C560` | [src/b/geometry.c](../src/b/geometry.c) | 7,558 | written |
| 0x050630 | `sub_50630` | [src/b/capsule.c](../src/b/capsule.c) | 7,867 | written |
| 0x05cef0 | `sub_5CEF0` | [src/b/anim.c](../src/b/anim.c) | 8,403 | written |

### `src/c`: 44

| Address | Function | File | Size | Status |
|---|---|---|---:|---|
| 0x0b7630 | `orderNextTarget` | [src/c/objective.c](../src/c/objective.c) | 59 | written |
| 0x0aeda0 | `sub_AEDA0` | [src/c/lift.c](../src/c/lift.c) | 118 | written |
| 0x082f20 | `streamHeapAlloc` | [src/c/bg.c](../src/c/bg.c) | 205 | written |
| 0x0d73b0 | `sub_D73B0` | [src/c/chr.c](../src/c/chr.c) | 251 | written |
| 0x0a92f0 | `sub_A92F0` | [src/c/breakable.c](../src/c/breakable.c) | 252 | written |
| 0x0c45f0 | `sub_C45F0` | [src/c/chrmove.c](../src/c/chrmove.c) | 266 | written |
| 0x09bbe0 | `sub_9BBE0` | [src/c/pathnode.c](../src/c/pathnode.c) | 270 | written |
| 0x0a46a0 | `sub_A46A0` | [src/c/propsys.c](../src/c/propsys.c) | 389 | written |
| 0x0a5820 | `sub_A5820` | [src/c/prop.c](../src/c/prop.c) | 464 | written |
| 0x09b900 | `sub_9B900` | [src/c/pathnode.c](../src/c/pathnode.c) | 468 | written |
| 0x0c38f0 | `sub_C38F0` | [src/c/chrmove.c](../src/c/chrmove.c) | 534 | written |
| 0x08dd10 | `sub_8DD10` | [src/c/objinst.c](../src/c/objinst.c) | 578 | written |
| 0x08d040 | `sub_8D040` | [src/c/proplight.c](../src/c/proplight.c) | 630 | written |
| 0x0bcb00 | `sub_BCB00` | [src/c/damage.c](../src/c/damage.c) | 636 | written |
| 0x0a8c40 | `sub_A8C40` | [src/c/prop.c](../src/c/prop.c) | 685 | written |
| 0x08c300 | `sub_8C300` | [src/c/occlude.c](../src/c/occlude.c) | 696 | written |
| 0x088ea0 | `sub_88EA0` | [src/c/bg.c](../src/c/bg.c) | 719 | written |
| 0x0a3ae0 | `sub_A3AE0` | [src/c/prop.c](../src/c/prop.c) | 805 | written |
| 0x0a4330 | `sub_A4330` | [src/c/prop.c](../src/c/prop.c) | 868 | written |
| 0x089280 | `sub_89280` | [src/c/bg.c](../src/c/bg.c) | 874 | written |
| 0x0b2fd0 | `sub_B2FD0` | [src/c/corpse.c](../src/c/corpse.c) | 878 | written |
| 0x0a3500 | `sub_A3500` | [src/c/propcreate.c](../src/c/propcreate.c) | 902 | written |
| 0x097c00 | `sub_97C00` | [src/c/objinst.c](../src/c/objinst.c) | 930 | written |
| 0x09deb0 | `sub_9DEB0` | [src/c/pathnode.c](../src/c/pathnode.c) | 931 | written |
| 0x087bb0 | `sub_87BB0` | [src/c/bg.c](../src/c/bg.c) | 969 | tested |
| 0x0abf70 | `sub_ABF70` | [src/c/breakable.c](../src/c/breakable.c) | 1,017 | written |
| 0x088430 | `sub_88430` | [src/c/bg.c](../src/c/bg.c) | 1,127 | written |
| 0x0a0130 | `sub_A0130` | [src/c/propsys.c](../src/c/propsys.c) | 1,165 | written |
| 0x0814b0 | `sub_814B0` | [src/c/texture.c](../src/c/texture.c) | 1,228 | written |
| 0x0b4680 | `sub_B4680` | [src/c/unittick.c](../src/c/unittick.c) | 1,233 | written |
| 0x0a3e40 | `sub_A3E40` | [src/c/prop.c](../src/c/prop.c) | 1,261 | written |
| 0x0c54a0 | `sub_C54A0` | [src/c/chrmove.c](../src/c/chrmove.c) | 1,450 | written |
| 0x094a00 | `sub_94A00` | [src/c/proplight.c](../src/c/proplight.c) | 1,500 | written |
| 0x0aff10 | `sub_AFF10` | [src/c/lift.c](../src/c/lift.c) | 1,592 | written |
| 0x085030 | `sub_85030` | [src/c/bg.c](../src/c/bg.c) | 1,756 | written |
| 0x0d2470 | `sub_D2470` | [src/c/playerstate.c](../src/c/playerstate.c) | 1,806 | written |
| 0x0c79c0 | `sub_C79C0` | [src/c/view.c](../src/c/view.c) | 1,876 | written |
| 0x0bb850 | `sub_BB850` | [src/c/damage.c](../src/c/damage.c) | 2,274 | written |
| 0x0c66f0 | `sub_C66F0` | [src/c/view.c](../src/c/view.c) | 3,036 | written |
| 0x0c2090 | `sub_C2090` | [src/c/pickup.c](../src/c/pickup.c) | 3,237 | written |
| 0x0ca040 | `sub_CA040` | [src/c/view.c](../src/c/view.c) | 3,939 | written |
| 0x0903d0 | `sub_903D0` | [src/c/objinst.c](../src/c/objinst.c) | 3,995 | written |
| 0x08a780 | `sub_8A780` | [src/c/bg.c](../src/c/bg.c) | 5,247 | written |
| 0x0ccab0 | `sub_CCAB0` | [src/c/view.c](../src/c/view.c) | 8,878 | written |

### `src/d`: 41

| Address | Function | File | Size | Status |
|---|---|---|---:|---|
| 0x0f89e0 | `sub_F89E0` | [src/d/puff.c](../src/d/puff.c) | 80 | written |
| 0x0fa3b0 | `sub_FA3B0` | [src/d/hud_overlay.c](../src/d/hud_overlay.c) | 190 | written |
| 0x12ed10 | `sub_12ED10` | [src/d/hud.c](../src/d/hud.c) | 194 | written |
| 0x114880 | `sub_114880` | [src/d/tracked.c](../src/d/tracked.c) | 400 | written |
| 0x12f060 | `sub_12F060` | [src/d/hud.c](../src/d/hud.c) | 461 | written |
| 0x148ee0 | `sub_148EE0` | [src/d/hud.c](../src/d/hud.c) | 508 | written |
| 0x129f50 | `sub_129F50` | [src/d/glass.c](../src/d/glass.c) | 531 | written |
| 0x112a40 | `sub_112A40` | [src/d/tracked.c](../src/d/tracked.c) | 575 | written |
| 0x1053d0 | `sub_1053D0` | [src/d/fx.c](../src/d/fx.c) | 581 | written |
| 0x131c60 | `sub_131C60` | [src/d/hud.c](../src/d/hud.c) | 606 | written |
| 0x10d5e0 | `sub_10D5E0` | [src/d/emitter_update.c](../src/d/emitter_update.c) | 681 | written |
| 0x0e8490 | `sub_E8490` | [src/d/projmove.cpp](../src/d/projmove.cpp) | 687 | written |
| 0x0e81b0 | `sub_E81B0` | [src/d/projmove.cpp](../src/d/projmove.cpp) | 724 | written |
| 0x0fba60 | `sub_FBA60` | [src/d/hud_overlay.c](../src/d/hud_overlay.c) | 780 | written |
| 0x104870 | `sub_104870` | [src/d/fx.c](../src/d/fx.c) | 856 | written |
| 0x11bcd0 | `sub_11BCD0` | [src/d/clouds.c](../src/d/clouds.c) | 863 | written |
| 0x12bdc0 | `sub_12BDC0` | [src/d/streak.c](../src/d/streak.c) | 875 | written |
| 0x13e090 | `sub_13E090` | [src/d/hud.c](../src/d/hud.c) | 919 | written |
| 0x108780 | `sub_108780` | [src/d/fx.c](../src/d/fx.c) | 993 | written |
| 0x126de0 | `sub_126DE0` | [src/d/misc12.c](../src/d/misc12.c) | 1,008 | written |
| 0x115070 | `sub_115070` | [src/d/tracked.c](../src/d/tracked.c) | 1,133 | written |
| 0x104f30 | `sub_104F30` | [src/d/fx.c](../src/d/fx.c) | 1,178 | written |
| 0x116ec0 | `sub_116EC0` | [src/d/weather.c](../src/d/weather.c) | 1,221 | written |
| 0x10f880 | `sub_10F880` | [src/d/emitter.c](../src/d/emitter.c) | 1,263 | written |
| 0x12a590 | `sub_12A590` | [src/d/glass.c](../src/d/glass.c) | 1,279 | written |
| 0x106bd0 | `sub_106BD0` | [src/d/fx.c](../src/d/fx.c) | 1,291 | written |
| 0x10c660 | `sub_10C660` | [src/d/emitter_update.c](../src/d/emitter_update.c) | 1,431 | tested |
| 0x101b80 | `sub_101B80` | [src/d/fx.c](../src/d/fx.c) | 1,946 | written |
| 0x127830 | `sub_127830` | [src/d/misc12.c](../src/d/misc12.c) | 2,196 | written |
| 0x141e30 | `sub_141E30` | [src/d/hud.c](../src/d/hud.c) | 2,456 | written |
| 0x10ee10 | `sub_10EE10` | [src/d/emitter.c](../src/d/emitter.c) | 2,558 | written |
| 0x1134d0 | `sub_1134D0` | [src/d/tracked.c](../src/d/tracked.c) | 2,910 | written |
| 0x0e5e60 | `sub_E5E60` | [src/d/projmove.cpp](../src/d/projmove.cpp) | 3,280 | written |
| 0x0e6b30 | `sub_E6B30` | [src/d/projmove.cpp](../src/d/projmove.cpp) | 3,518 | written |
| 0x0f2b80 | `sub_F2B80` | [src/d/projmove.cpp](../src/d/projmove.cpp) | 3,520 | written |
| 0x103a00 | `sub_103A00` | [src/d/fx.c](../src/d/fx.c) | 3,690 | written |
| 0x0e4ea0 | `sub_E4EA0` | [src/d/projmove.cpp](../src/d/projmove.cpp) | 4,023 | written |
| 0x1028e0 | `sub_1028E0` | [src/d/fx.c](../src/d/fx.c) | 4,370 | written |
| 0x133ab0 | `sub_133AB0` | [src/d/hud.c](../src/d/hud.c) | 4,644 | written |
| 0x13ab60 | `sub_13AB60` | [src/d/hud.c](../src/d/hud.c) | 4,769 | written |
| 0x0edd40 | `sub_EDD40` | [src/d/explosion.c](../src/d/explosion.c) | 7,637 | written |

### `src/e`: 26

| Address | Function | File | Size | Status |
|---|---|---|---:|---|
| 0x162710 | `sub_162710` | [src/e/objective.c](../src/e/objective.c) | 130 | written |
| 0x1536e0 | `sub_1536E0` | [src/e/matcopy.c](../src/e/matcopy.c) | 432 | tested |
| 0x168500 | `sub_168500` | [src/e/physbody.cpp](../src/e/physbody.cpp) | 534 | written |
| 0x16a0d0 | `sub_16A0D0` | [src/e/physbody.cpp](../src/e/physbody.cpp) | 543 | tested |
| 0x167540 | `sub_167540` | [src/e/physbody.cpp](../src/e/physbody.cpp) | 571 | written |
| 0x178eb0 | `sub_178EB0` | [src/e/vehicle.c](../src/e/vehicle.c) | 635 | tested |
| 0x15e4f0 | `sub_15E4F0` | [src/e/chrstate.c](../src/e/chrstate.c) | 715 | written |
| 0x15e120 | `sub_15E120` | [src/e/chrstate.c](../src/e/chrstate.c) | 807 | written |
| 0x150960 | `sub_150960` | [src/e/quat.c](../src/e/quat.c) | 861 | tested |
| 0x157600 | `sub_157600` | [src/e/misc15.c](../src/e/misc15.c) | 872 | written |
| 0x145890 | `sub_145890` | [src/e/lockView.c](../src/e/lockView.c) | 1,092 | written |
| 0x160f80 | `sub_160F80` | [src/e/objective.c](../src/e/objective.c) | 1,188 | written |
| 0x16da90 | `sub_16DA90` | [src/e/physbody.cpp](../src/e/physbody.cpp) | 1,227 | written |
| 0x15f8c0 | `sub_15F8C0` | [src/e/chrstate.c](../src/e/chrstate.c) | 1,342 | written |
| 0x17e010 | `sub_17E010` | [src/e/vehicle.c](../src/e/vehicle.c) | 1,395 | written |
| 0x16b990 | `sub_16B990` | [src/e/physbody.cpp](../src/e/physbody.cpp) | 1,417 | written |
| 0x1719e0 | `sub_1719E0` | [src/e/physbody.cpp](../src/e/physbody.cpp) | 1,485 | written |
| 0x174120 | `sub_174120` | [src/e/vehicle.c](../src/e/vehicle.c) | 1,702 | written |
| 0x170690 | `sub_170690` | [src/e/physbody.cpp](../src/e/physbody.cpp) | 1,910 | written |
| 0x16df60 | `sub_16DF60` | [src/e/physbody.cpp](../src/e/physbody.cpp) | 2,066 | written |
| 0x175910 | `sub_175910` | [src/e/vehicle.c](../src/e/vehicle.c) | 2,101 | written |
| 0x173790 | `sub_173790` | [src/e/vehicle.c](../src/e/vehicle.c) | 2,442 | written |
| 0x16eab0 | `sub_16EAB0` | [src/e/physbody.cpp](../src/e/physbody.cpp) | 2,496 | written |
| 0x17aee0 | `sub_17AEE0` | [src/e/vehicle.c](../src/e/vehicle.c) | 3,114 | written |
| 0x181d40 | `sub_181D40` | [src/e/vehicleMake.c](../src/e/vehicleMake.c) | 3,209 | written |
| 0x145e40 | `sub_145E40` | [src/e/lockView.c](../src/e/lockView.c) | 4,663 | written |

### `src/f`: 17

| Address | Function | File | Size | Status |
|---|---|---|---:|---|
| 0x19a130 | `sub_19A130` | [src/f/frontOnline.c](../src/f/frontOnline.c) | 329 | written |
| 0x1b7ed0 | `sub_1B7ED0` | [src/f/gun.c](../src/f/gun.c) | 656 | written |
| 0x1b5300 | `sub_1B5300` | [src/f/launch.c](../src/f/launch.c) | 805 | written |
| 0x1bd020 | `sub_1BD020` | [src/f/gun.c](../src/f/gun.c) | 877 | written |
| 0x18ff70 | `sub_18FF70` | [src/f/padState.c](../src/f/padState.c) | 964 | written |
| 0x189040 | `sub_189040` | [src/f/flyer.c](../src/f/flyer.c) | 1,631 | written |
| 0x19cdc0 | `sub_19CDC0` | [src/f/onlineLobby.c](../src/f/onlineLobby.c) | 1,645 | written |
| 0x192770 | `sub_192770` | [src/f/saveData.c](../src/f/saveData.c) | 1,703 | written |
| 0x1be870 | `sub_1BE870` | [src/f/gun.c](../src/f/gun.c) | 1,930 | written |
| 0x186990 | `sub_186990` | [src/f/pools.c](../src/f/pools.c) | 3,049 | written |
| 0x189aa0 | `sub_189AA0` | [src/f/flyer.c](../src/f/flyer.c) | 3,181 | written |
| 0x1b2ff0 | `sub_1B2FF0` | [src/f/sharedMaps.c](../src/f/sharedMaps.c) | 3,204 | written |
| 0x18ea90 | `sub_18EA90` | [src/f/objDraw.c](../src/f/objDraw.c) | 3,653 | written |
| 0x18d030 | `sub_18D030` | [src/f/flyer.c](../src/f/flyer.c) | 3,837 | written |
| 0x1bb5c0 | `sub_1BB5C0` | [src/f/gun.c](../src/f/gun.c) | 4,239 | written |
| 0x184850 | `sub_184850` | [src/f/pools.c](../src/f/pools.c) | 5,515 | written |
| 0x18b790 | `sub_18B790` | [src/f/flyer.c](../src/f/flyer.c) | 6,230 | written |

### `src/g`: 14

| Address | Function | File | Size | Status |
|---|---|---|---:|---|
| 0x1f2380 | `sub_1F2380` | [src/g/scripts1EA.c](../src/g/scripts1EA.c) | 329 | written |
| 0x1de100 | `sub_1DE100` | [src/g/scripts1DD.c](../src/g/scripts1DD.c) | 331 | written |
| 0x1ecc70 | `sub_1ECC70` | [src/g/scripts1EA.c](../src/g/scripts1EA.c) | 363 | written |
| 0x1f9330 | `sub_1F9330` | [src/g/scripts1F8.c](../src/g/scripts1F8.c) | 524 | written |
| 0x1d1bd0 | `sub_1D1BD0` | [src/g/scripts1D5.c](../src/g/scripts1D5.c) | 675 | tested |
| 0x1fe500 | `sub_1FE500` | [src/g/scripts1F8.c](../src/g/scripts1F8.c) | 1,051 | written |
| 0x1d7200 | `sub_1D7200` | [src/g/scripts1D5.c](../src/g/scripts1D5.c) | 1,356 | written |
| 0x1dd510 | `sub_1DD510` | [src/g/scripts1D5.c](../src/g/scripts1D5.c) | 1,587 | written |
| 0x1e77e0 | `sub_1E77E0` | [src/g/scripts1DE.c](../src/g/scripts1DE.c) | 2,278 | written |
| 0x1f3400 | `sub_1F3400` | [src/g/scripts1EA.c](../src/g/scripts1EA.c) | 2,846 | written |
| 0x1e2b80 | `sub_1E2B80` | [src/g/scripts1DE.c](../src/g/scripts1DE.c) | 2,946 | written |
| 0x1fd950 | `sub_1FD950` | [src/g/scripts1F8.c](../src/g/scripts1F8.c) | 2,987 | written |
| 0x1eebd0 | `sub_1EEBD0` | [src/g/scripts1EA.c](../src/g/scripts1EA.c) | 3,169 | written |
| 0x1daab0 | `sub_1DAAB0` | [src/g/scripts1D5.c](../src/g/scripts1D5.c) | 10,576 | written |

### `src/h`: 39

| Address | Function | File | Size | Status |
|---|---|---|---:|---|
| 0x377830 | `sub_377830` | [src/h/powerScreen.c](../src/h/powerScreen.c) | 90 | written |
| 0x379730 | `sub_379730` | [src/h/flyer.c](../src/h/flyer.c) | 125 | written |
| 0x3445e0 | `sub_3445E0` | [src/h/screenText.c](../src/h/screenText.c) | 127 | tested |
| 0x353160 | `sub_353160` | [src/h/network.c](../src/h/network.c) | 151 | tested |
| 0x33f7d0 | `sub_33F7D0` | [src/h/mapScript.c](../src/h/mapScript.c) | 157 | written |
| 0x33af40 | `sub_33AF40` | [src/h/mapScript.c](../src/h/mapScript.c) | 183 | written |
| 0x332490 | `sub_332490` | [src/h/tileCells.c](../src/h/tileCells.c) | 197 | written |
| 0x377b30 | `sub_377B30` | [src/h/powerScreen.c](../src/h/powerScreen.c) | 227 | written |
| 0x33db60 | `sub_33DB60` | [src/h/mapScript.c](../src/h/mapScript.c) | 231 | written |
| 0x33ae50 | `sub_33AE50` | [src/h/mapScript.c](../src/h/mapScript.c) | 238 | written |
| 0x37acf0 | `sub_37ACF0` | [src/h/flyer.c](../src/h/flyer.c) | 302 | tested |
| 0x33dfc0 | `sub_33DFC0` | [src/h/mapScript.c](../src/h/mapScript.c) | 335 | written |
| 0x333590 | `sub_333590` | [src/h/tileCells.c](../src/h/tileCells.c) | 353 | written |
| 0x35fa30 | `sub_35FA30` | [src/h/onlineStats.c](../src/h/onlineStats.c) | 354 | written |
| 0x33e110 | `sub_33E110` | [src/h/mapScript.c](../src/h/mapScript.c) | 405 | written |
| 0x356620 | `sub_356620` | [src/h/netClients.c](../src/h/netClients.c) | 415 | tested |
| 0x3675e0 | `sub_3675E0` | [src/h/pieces.c](../src/h/pieces.c) | 567 | tested |
| 0x36dda0 | `sub_36DDA0` | [src/h/widget.c](../src/h/widget.c) | 629 | written |
| 0x333780 | `sub_333780` | [src/h/tileCells.c](../src/h/tileCells.c) | 717 | written |
| 0x33b940 | `sub_33B940` | [src/h/mapScript.c](../src/h/mapScript.c) | 771 | written |
| 0x3644c0 | `sub_3644C0` | [src/h/lightBoard.c](../src/h/lightBoard.c) | 824 | written |
| 0x35b190 | `sub_35B190` | [src/h/networkGame.c](../src/h/networkGame.c) | 938 | written |
| 0x341280 | `sub_341280` | [src/h/screenText.c](../src/h/screenText.c) | 939 | written |
| 0x3385d0 | `sub_3385D0` | [src/h/mapScript.c](../src/h/mapScript.c) | 1,020 | written |
| 0x343110 | `sub_343110` | [src/h/screenText.c](../src/h/screenText.c) | 1,077 | written |
| 0x367820 | `sub_367820` | [src/h/pieces.c](../src/h/pieces.c) | 1,209 | written |
| 0x341a40 | `sub_341A40` | [src/h/screenText.c](../src/h/screenText.c) | 1,261 | written |
| 0x35f300 | `sub_35F300` | [src/h/onlineStats.c](../src/h/onlineStats.c) | 1,303 | written |
| 0x363d90 | `sub_363D90` | [src/h/lightBoard.c](../src/h/lightBoard.c) | 1,828 | written |
| 0x34f5b0 | `sub_34F5B0` | [src/h/pull.c](../src/h/pull.c) | 2,046 | written |
| 0x34c0f0 | `sub_34C0F0` | [src/h/gunScreen.c](../src/h/gunScreen.c) | 2,395 | written |
| 0x36bab0 | `sub_36BAB0` | [src/h/pieces.c](../src/h/pieces.c) | 2,444 | written |
| 0x343550 | `sub_343550` | [src/h/screenText.c](../src/h/screenText.c) | 3,068 | written |
| 0x360710 | `sub_360710` | [src/h/onlineMenu.c](../src/h/onlineMenu.c) | 3,322 | written |
| 0x368a10 | `sub_368A10` | [src/h/pieces.c](../src/h/pieces.c) | 3,495 | written |
| 0x341f30 | `sub_341F30` | [src/h/screenText.c](../src/h/screenText.c) | 4,136 | written |
| 0x34caa0 | `sub_34CAA0` | [src/h/gunScreen.c](../src/h/gunScreen.c) | 4,710 | written |
| 0x347fe0 | `sub_347FE0` | [src/h/flare.c](../src/h/flare.c) | 4,834 | written |
| 0x369940 | `sub_369940` | [src/h/pieces.c](../src/h/pieces.c) | 7,364 | written |

### `src/i`: 19

| Address | Function | File | Size | Status |
|---|---|---|---:|---|
| 0x21bca0 | `sub_21BCA0` | [src/i/props21.c](../src/i/props21.c) | 392 | written |
| 0x21c580 | `sub_21C580` | [src/i/props21.c](../src/i/props21.c) | 454 | written |
| 0x22f400 | `sub_22F400` | [src/i/gamemode.c](../src/i/gamemode.c) | 772 | written |
| 0x2249e0 | `sub_2249E0` | [src/i/scripts223.c](../src/i/scripts223.c) | 946 | written |
| 0x22a580 | `sub_22A580` | [src/i/gamemode.c](../src/i/gamemode.c) | 959 | written |
| 0x209680 | `sub_209680` | [src/i/scripts207.c](../src/i/scripts207.c) | 1,074 | written |
| 0x219ca0 | `sub_219CA0` | [src/i/scripts218.c](../src/i/scripts218.c) | 1,129 | written |
| 0x2113e0 | `sub_2113E0` | [src/i/scripts210.c](../src/i/scripts210.c) | 1,193 | written |
| 0x237920 | `sub_237920` | [src/i/action.c](../src/i/action.c) | 1,202 | written |
| 0x204e20 | `sub_204E20` | [src/i/scripts203.c](../src/i/scripts203.c) | 1,230 | written |
| 0x1ff580 | `sub_1FF580` | [src/i/scripts203.c](../src/i/scripts203.c) | 1,254 | written |
| 0x21dca0 | `sub_21DCA0` | [src/i/props21.c](../src/i/props21.c) | 1,294 | written |
| 0x21c900 | `sub_21C900` | [src/i/props21.c](../src/i/props21.c) | 1,401 | written |
| 0x2196b0 | `sub_2196B0` | [src/i/scripts218.c](../src/i/scripts218.c) | 1,511 | written |
| 0x21a120 | `sub_21A120` | [src/i/props21.c](../src/i/props21.c) | 1,512 | written |
| 0x2007d0 | `sub_2007D0` | [src/i/scripts200.c](../src/i/scripts200.c) | 2,843 | written |
| 0x232270 | `sub_232270` | [src/i/zone.c](../src/i/zone.c) | 2,926 | written |
| 0x217050 | `sub_217050` | [src/i/props21.c](../src/i/props21.c) | 5,599 | written |
| 0x21e6d0 | `sub_21E6D0` | [src/i/props21.c](../src/i/props21.c) | 7,198 | written |

### `src/j`: 21

| Address | Function | File | Size | Status |
|---|---|---|---:|---|
| 0x2743a0 | `sub_2743A0` | [src/j/players2.c](../src/j/players2.c) | 33 | tested |
| 0x23fb90 | `sub_23FB90` | [src/j/mapSetup.c](../src/j/mapSetup.c) | 382 | written |
| 0x24cf60 | `sub_24CF60` | [src/j/boss.c](../src/j/boss.c) | 549 | tested |
| 0x252620 | `sub_252620` | [src/j/walker53.c](../src/j/walker53.c) | 653 | written |
| 0x244b20 | `sub_244B20` | [src/j/kind1b2.c](../src/j/kind1b2.c) | 865 | written |
| 0x251450 | `sub_251450` | [src/j/boss.c](../src/j/boss.c) | 931 | written |
| 0x242780 | `sub_242780` | [src/j/kind1b2.c](../src/j/kind1b2.c) | 1,049 | written |
| 0x259930 | `sub_259930` | [src/j/level25.c](../src/j/level25.c) | 1,109 | written |
| 0x27ea10 | `sub_27EA10` | [src/j/chrupdate.c](../src/j/chrupdate.c) | 1,115 | written |
| 0x248020 | `sub_248020` | [src/j/turret3.c](../src/j/turret3.c) | 1,230 | written |
| 0x2540b0 | `sub_2540B0` | [src/j/walker53.c](../src/j/walker53.c) | 1,498 | written |
| 0x25fb70 | `sub_25FB70` | [src/j/chrsight.c](../src/j/chrsight.c) | 2,102 | written |
| 0x25d520 | `sub_25D520` | [src/j/level25.c](../src/j/level25.c) | 2,116 | written |
| 0x272800 | `sub_272800` | [src/j/assault27.c](../src/j/assault27.c) | 2,558 | written |
| 0x24fee0 | `sub_24FEE0` | [src/j/boss.c](../src/j/boss.c) | 2,672 | written |
| 0x2682a0 | `sub_2682A0` | [src/j/chrscript26.c](../src/j/chrscript26.c) | 3,727 | written |
| 0x269240 | `sub_269240` | [src/j/chrscript26.c](../src/j/chrscript26.c) | 4,775 | written |
| 0x240c50 | `sub_240C50` | [src/j/mapSetup.c](../src/j/mapSetup.c) | 6,363 | written |
| 0x24aba0 | `sub_24ABA0` | [src/j/turret2.c](../src/j/turret2.c) | 6,507 | written |
| 0x26efc0 | `sub_26EFC0` | [src/j/patrol26.c](../src/j/patrol26.c) | 10,528 | written |
| 0x2784d0 | `sub_2784D0` | [src/j/hostage2.c](../src/j/hostage2.c) | 13,007 | written |

### `src/k`: 20

| Address | Function | File | Size | Status |
|---|---|---|---:|---|
| 0x28e650 | `sub_28E650` | [src/k/arena28E.c](../src/k/arena28E.c) | 156 | tested |
| 0x289120 | `sub_289120` | [src/k/boss1.c](../src/k/boss1.c) | 361 | written |
| 0x2bae00 | `sub_2BAE00` | [src/k/rings2BA.cpp](../src/k/rings2BA.cpp) | 532 | tested |
| 0x28da10 | `sub_28DA10` | [src/k/arena28E.c](../src/k/arena28E.c) | 821 | written |
| 0x2a8fc0 | `sub_2A8FC0` | [src/k/smoke.c](../src/k/smoke.c) | 868 | written |
| 0x2a7f30 | `sub_2A7F30` | [src/k/embers.c](../src/k/embers.c) | 972 | written |
| 0x2b4870 | `sub_2B4870` | [src/k/chrscript2B.c](../src/k/chrscript2B.c) | 976 | written |
| 0x2b9990 | `sub_2B9990` | [src/k/chrscript2B.c](../src/k/chrscript2B.c) | 1,077 | written |
| 0x295530 | `sub_295530` | [src/k/boss81.cpp](../src/k/boss81.cpp) | 1,275 | written |
| 0x2b55d0 | `sub_2B55D0` | [src/k/chrscript2B.c](../src/k/chrscript2B.c) | 1,437 | written |
| 0x29ff40 | `sub_29FF40` | [src/k/chrscript29.c](../src/k/chrscript29.c) | 1,443 | written |
| 0x28ca40 | `sub_28CA40` | [src/k/boss1.c](../src/k/boss1.c) | 1,632 | written |
| 0x28e9e0 | `sub_28E9E0` | [src/k/arena28E.c](../src/k/arena28E.c) | 2,656 | written |
| 0x2aa6a0 | `sub_2AA6A0` | [src/k/pillars.c](../src/k/pillars.c) | 2,803 | written |
| 0x28aaa0 | `sub_28AAA0` | [src/k/boss1.c](../src/k/boss1.c) | 2,893 | written |
| 0x2ae400 | `sub_2AE400` | [src/k/pillars.c](../src/k/pillars.c) | 2,979 | written |
| 0x2b2750 | `sub_2B2750` | [src/k/chrscript2B.c](../src/k/chrscript2B.c) | 5,825 | written |
| 0x284a00 | `sub_284A00` | [src/k/bossreact.c](../src/k/bossreact.c) | 6,003 | written |
| 0x2ab550 | `sub_2AB550` | [src/k/pillars.c](../src/k/pillars.c) | 7,567 | written |
| 0x28fe30 | `sub_28FE30` | [src/k/arena28E.c](../src/k/arena28E.c) | 9,641 | written |

### `src/l`: 14

| Address | Function | File | Size | Status |
|---|---|---|---:|---|
| 0x303350 | `sub_303350` | [src/l/mapFind.c](../src/l/mapFind.c) | 152 | written |
| 0x2edce0 | `sub_2EDCE0` | [src/l/pauseMenu.c](../src/l/pauseMenu.c) | 167 | tested |
| 0x2d6190 | `sub_2D6190` | [src/l/botSetup.c](../src/l/botSetup.c) | 188 | written |
| 0x2e5480 | `sub_2E5480` | [src/l/pauseMenu.c](../src/l/pauseMenu.c) | 367 | written |
| 0x2dad90 | `sub_2DAD90` | [src/l/spinner.c](../src/l/spinner.c) | 497 | written |
| 0x2d5f40 | `sub_2D5F40` | [src/l/setupMenu.c](../src/l/setupMenu.c) | 579 | written |
| 0x2ca3b0 | `sub_2CA3B0` | [src/l/setupMenu.c](../src/l/setupMenu.c) | 657 | written |
| 0x2e0500 | `sub_2E0500` | [src/l/padPicture.c](../src/l/padPicture.c) | 945 | written |
| 0x2e5f20 | `sub_2E5F20` | [src/l/pauseMenu.c](../src/l/pauseMenu.c) | 1,284 | written |
| 0x2c2000 | `sub_2C2000` | [src/l/setupMenu.c](../src/l/setupMenu.c) | 1,600 | written |
| 0x2d2c70 | `sub_2D2C70` | [src/l/setupMenu.c](../src/l/setupMenu.c) | 3,066 | written |
| 0x301a90 | `sub_301A90` | [src/l/mapFind.c](../src/l/mapFind.c) | 3,914 | written |
| 0x2dcfd0 | `sub_2DCFD0` | [src/l/padPicture.c](../src/l/padPicture.c) | 7,656 | written |
| 0x2e0a20 | `sub_2E0A20` | [src/l/padPicture.c](../src/l/padPicture.c) | 7,794 | written |

### `src/m`: 15

| Address | Function | File | Size | Status |
|---|---|---|---:|---|
| 0x308340 | `mapCountItemsOf` | [src/m/mapTiles.c](../src/m/mapTiles.c) | 114 | written |
| 0x31e490 | `sub_31E490` | [src/m/mission.c](../src/m/mission.c) | 124 | written |
| 0x31a130 | `sub_31A130` | [src/m/tileLight.c](../src/m/tileLight.c) | 127 | written |
| 0x31f950 | `sub_31F950` | [src/m/mission.c](../src/m/mission.c) | 161 | written |
| 0x32ef60 | `sub_32EF60` | [src/m/preview.c](../src/m/preview.c) | 369 | written |
| 0x316b50 | `sub_316B50` | [src/m/itemMenus.c](../src/m/itemMenus.c) | 444 | written |
| 0x326280 | `sub_326280` | [src/m/mission.c](../src/m/mission.c) | 455 | written |
| 0x32e8e0 | `sub_32E8E0` | [src/m/preview.c](../src/m/preview.c) | 531 | written |
| 0x30b560 | `sub_30B560` | [src/m/mapDraw.c](../src/m/mapDraw.c) | 593 | written |
| 0x308730 | `tileShapeRotate` | [src/m/tileShapes.c](../src/m/tileShapes.c) | 644 | written |
| 0x30aea0 | `sub_30AEA0` | [src/m/mapDraw.c](../src/m/mapDraw.c) | 664 | written |
| 0x32eb00 | `sub_32EB00` | [src/m/preview.c](../src/m/preview.c) | 667 | tested |
| 0x327a70 | `sub_327A70` | [src/m/mission.c](../src/m/mission.c) | 852 | written |
| 0x3133e0 | `sub_3133E0` | [src/m/editorSets.c](../src/m/editorSets.c) | 1,690 | written |
| 0x30de40 | `sub_30DE40` | [src/m/mapDraw.c](../src/m/mapDraw.c) | 8,824 | written |

## No source yet

| Address | Size |
|---|---:|
| 0x01a000 | 1 |
| 0x0245c0 | 434 |
| 0x032830 | 48 |
| 0x069780 | 1 |
| 0x07d000 | 16 |
| 0x0c17b0 | 1 |
| 0x0c181c | 1 |
| 0x1c527c | 6 |
| 0x1ce67e | 5 |
| 0x1ce68d | 1 |
| 0x1ce888 | 5 |
| 0x266000 | 1 |
| 0x37e656 | 5 |
| 0x382097 | 6 |
| 0x3847cf | 3 |
| 0x384830 | 4 |
| 0x384859 | 8 |
| 0x384861 | 8 |
| 0x38486a | 6 |
| 0x384870 | 6 |
| 0x384876 | 6 |
| 0x38487c | 6 |
| 0x384882 | 6 |
| 0x384888 | 6 |
| 0x3855ea | 5 |
| 0x385b7d | 5 |
| 0x385b91 | 5 |
| 0x385b96 | 5 |
| 0x385b9b | 5 |
| 0x385c60 | 5 |
| 0x385ccb | 5 |
| 0x385e9c | 5 |
| 0x385ea1 | 8 |
| 0x385ea9 | 3 |
| 0x385eac | 3 |
| 0x385eb4 | 8 |
| 0x385ecc | 8 |
| 0x385ed4 | 9 |
| 0x386940 | 4 |
| 0x386e1a | 4 |
| 0x38720e | 58 |
| 0x3875b3 | 121 |
| 0x38762c | 72 |
| 0x387987 | 161 |
| 0x387ab9 | 1 |
| 0x38fde0 | 5 |
| 0x3c837d | 5 |
| 0x3c8fd0 | 5 |
| 0x3c907e | 7 |
| 0x3cafc2 | 14 |
| 0x3ccb71 | 52 |
| 0x3ccba5 | 50 |
| 0x3d188c | 6 |
| 0x3d1892 | 6 |
| 0x3d1898 | 6 |
| 0x3d189e | 6 |
| 0x3d18a4 | 6 |
| 0x3d18aa | 6 |
| 0x3d18b0 | 6 |
| 0x3d18b6 | 6 |
| 0x3d3340 | 11 |
| 0x3d3350 | 11 |
| 0x3d3360 | 11 |
| 0x3d3370 | 11 |
