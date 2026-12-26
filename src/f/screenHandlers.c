/* Handlers of the front-end screens (0x1A2850-0x1B2680): for each screen what happens when an item is chosen, what runs every tick while it has the
   focus, and what fills it. Most only open the next screen or pass the call on, so they look generated from the screen definitions (guess). */
#include "padbutton.h"
#include "front.h"
#include "sound.h"
#include "system.h"
#include "text.h"
#include "menu.h"
#include "menucalls.h"
#include "netcalls.h"

void sub_196160(void);

void sub_19AA00(Menu *menu);

void sub_19FEC0(Menu *menu);
void sub_19FF40(Menu *menu);
void sub_1CBB40(Menu *menu);
void sub_1CC2D0(Menu *menu);
void sub_1CCE60(Menu *menu);

void sub_1957D0(Menu *menu);
void sub_195AF0(Menu *menu);
void sub_195B20(Menu *menu);
void sub_195BA0(Menu *menu);
void sub_195C60(Menu *menu);
void sub_196030(Menu *menu);
void sub_196110(Menu *menu);
void sub_196170(Menu *menu);
void sub_1961A0(void);
void sub_1961C0(Menu *menu);
void sub_196450(Menu *menu);
void sub_196A00(Menu *menu);
void sub_196A90(Menu *menu);
void sub_196AB0(Menu *menu);
void sub_196AD0(Menu *menu);
void sub_196BA0(Menu *menu);
void sub_196BB0(Menu *menu);
void sub_196D80(Menu *menu);
void sub_196F50(Menu *menu);
void sub_197210(Menu *menu);
void sub_199C30(Menu *menu);
void sub_199C70(void);
void sub_199C80(Menu *menu);
void sub_199CC0(void);
void sub_199FD0(Menu *menu);
void sub_19A030(Menu *menu);
void sub_19A110(Menu *menu);
void sub_19A2D0(Menu *menu);
void sub_19A730(Menu *menu);
void sub_19A840(Menu *menu);
void sub_19A890(Menu *menu);
void sub_19A9B0(Menu *menu);
void sub_19ABB0(Menu *menu);
void sub_19ABE0(Menu *menu);
void sub_19C230(Menu *menu);
void sub_19C400(Menu *menu);
void sub_19C7F0(Menu *menu);
void sub_19C8C0(Menu *menu);
void sub_19D4E0(Menu *menu);
void sub_19D670(Menu *menu);
void sub_19D8C0(Menu *menu);
void sub_19DB60(Menu *menu);
void sub_19DAB0(Menu *menu);
void sub_19A280(Menu *menu);
void sub_19DB80(void);
void sub_19DDA0(Menu *menu);
void sub_19DE00(Menu *menu);
void sub_19DE40(Menu *menu);
void sub_19DE50(Menu *menu);
void sub_19DF70(Menu *menu);
void sub_19DF90(Menu *menu);
void sub_19DFF0(Menu *menu);
void sub_19E0C0(Menu *menu);
void sub_19E1A0(Menu *menu);
void sub_19E1C0(Menu *menu);
void sub_19E220(Menu *menu);
void sub_19E2C0(Menu *menu);
void sub_19E370(Menu *menu);
void sub_19E460(Menu *menu);
void sub_19E4F0(Menu *menu);
void sub_19E520(Menu *menu);
void sub_19E5E0(Menu *menu);
void sub_19E610(Menu *menu);
void sub_19E6A0(Menu *menu);
void sub_19E720(Menu *menu);
void sub_19E780(Menu *menu);
void sub_19F860(Menu *menu);
void sub_19F8B0(Menu *menu);
void sub_19FAA0(Menu *menu);
void sub_19FBA0(Menu *menu);
void sub_19FBC0(Menu *menu);
void sub_19FEB0(Menu *menu);
void sub_19FF20(Menu *menu);
void sub_19FF60(Menu *menu);
void sub_1A0630(Menu *menu);
void sub_1A0790(Menu *menu);
void sub_1A0A60(Menu *menu);
void sub_1A1000(Menu *menu);
void sub_1A1390(Menu *menu);
void sub_1A13B0(Menu *menu);
void sub_1A1420(Menu *menu);
void sub_1A1610(Menu *menu);
void sub_1A1690(Menu *menu);
void sub_1A16B0(Menu *menu);
void sub_1A16D0(Menu *menu);
void sub_1A17E0(Menu *menu);
void sub_1A1840(Menu *menu);
void sub_1A1860(Menu *menu);
void sub_1A19B0(Menu *menu);
void sub_1A1B10(Menu *menu);
void sub_1A1F50(Menu *menu);
void sub_1A1F70(Menu *menu);
void sub_1A1F90(Menu *menu);
void sub_1A2170(Menu *menu);
void sub_1A2270(Menu *menu);
void sub_1A23B0(Menu *menu);
void sub_1A2470(Menu *menu);
void sub_1A7AD0(Menu *menu);
void sub_1CB950(void *arg);
void sub_1CB960(Menu *menu);
void sub_1CB990(void *arg);
void sub_1CBA00(Menu *menu);
void sub_1CBA80(void);
void sub_1CBAB0(Menu *menu);
void sub_1CBBA0(Menu *menu);
void sub_1CC140(void);
void sub_1CC320(Menu *menu);
void sub_1CC360(Menu *menu);
void sub_1CC840(Menu *menu);
void sub_1CC9B0(Menu *menu);
void sub_1CC9C0(Menu *menu);
void sub_1CCAC0(Menu *menu);
void sub_1CCC10(Menu *menu);
void sub_1CCC90(Menu *menu);
void sub_1CCD10(Menu *menu);
void sub_2D0600(Menu *menu);
void sub_2D06E0(Menu *menu);
void sub_2D2100(Menu *menu);

/* screen definitions */
extern MenuDef off_4E8E18[1], off_4E9214[1], off_4E92C4[1], off_4E9334[1], off_4E9344[1], off_4E93B4[1];
extern MenuDef off_4E93F4[1], off_4E9404[1], off_4E9424[1], off_4E9454[1], off_4E94A4[1], off_4E94C4[1];
extern MenuDef off_4E95A4[1], off_4E95E4[1], off_4E9624[1], off_4E9634[1], off_4E9674[1], off_4E96D4[1];
extern MenuDef off_4E9704[1], off_4E9754[1], off_4E97B4[1], off_4E97C4[1], off_4E9804[1], off_4E9814[1];
extern MenuDef off_4E9884[1], off_4E9894[1], off_4E98A4[1], off_4E98C4[1], off_4E9974[1];
extern MenuDef off_4E9A44[1], off_4E9A54[1], off_4E9A64[1], off_4E9B04[1], off_4E9CA4[1], off_4E9D24[1], off_5245A8[1];
extern MenuDef off_52465C[1], off_52467C[1], off_52469C[1];
extern MenuDef off_4E8EA0[1], off_4E9234[1], off_4E92E4[1], off_4E9314[1], off_4E9324[1], off_4E9354[1], off_4E9364[1], off_4E9384[1];
extern MenuDef off_4E9394[1], off_4E93A4[1], off_4E93C4[1], off_4E93D4[1], off_4E93E4[1], off_4E9414[1], off_4E9434[1], off_4E9444[1];
extern MenuDef off_4E9474[1], off_4E9484[1], off_4E94B4[1], off_4E94F4[1], off_4E9524[1], off_4E9534[1], off_4E9544[1];
extern MenuDef off_4E9564[1], off_4E9574[1], off_4E9584[1], off_4E95B4[1], off_4E95C4[1], off_4E95D4[1], off_4E95F4[1];
extern MenuDef off_4E9604[1], off_4E9644[1], off_4E9654[1], off_4E9664[1], off_4E9684[1], off_4E9694[1], off_4E96A4[1];
extern MenuDef off_4E96B4[1], off_4E96C4[1], off_4E96E4[1], off_4E96F4[1], off_4E9714[1], off_4E9724[1], off_4E9734[1], off_4E9744[1];
extern MenuDef off_4E9764[1], off_4E9774[1], off_4E9784[1], off_4E9794[1], off_4E97A4[1], off_4E97D4[1], off_4E97E4[1];
extern MenuDef off_4E9834[1], off_4E9844[1], off_4E9854[1], off_4E9864[1], off_4E9874[1], off_4E98B4[1], off_4E98E4[1];
extern MenuDef off_4E98F4[1], off_4E9904[1], off_4E9914[1], off_4E9924[1], off_4E9934[1], off_4E9944[1], off_4E99A4[1], off_4E99C4[1];
extern MenuDef off_4E99D4[1], off_4E99F4[1], off_4E9A04[1], off_4E9A34[1], off_4E9A74[1];
extern MenuDef off_4E9A14[1], off_4E9A24[1];
extern MenuDef off_4E9A84[1], off_4E9A94[1], off_4E9AA4[1], off_4E9AB4[1], off_4E9AD4[1], off_4E9AE4[1], off_4E9AF4[1], off_4E9B14[1];
extern MenuDef off_4E9B24[1], off_4E9B34[1], off_4E9B44[1], off_4E9B54[1], off_4E9B64[1], off_4E9B74[1], off_4E9B84[1], off_4E9B94[1];
extern MenuDef off_4E9BA4[1], off_4E9BB4[1], off_4E9BC4[1], off_4E9BD4[1], off_4E9BE4[1], off_4E9BF4[1], off_4E9C04[1], off_4E9C14[1];
extern MenuDef off_4E9C24[1], off_4E9C34[1], off_4E9C44[1], off_4E9C54[1], off_4E9C74[1], off_4E9C94[1], off_4E9CB4[1], off_4E9CC4[1];
extern MenuDef off_4E9CE4[1], off_4E9CF4[1], off_4E9D04[1], off_4E9D14[1], off_4E9D54[1], off_4E9D64[1], off_4E9D74[1], off_4E9D84[1];
extern MenuDef off_4E9D94[1], off_4E9DA4[1], off_4E9DB4[1], off_4E9DC4[1], off_4E9DD4[1], off_4E9DE4[1], off_4E9DF4[1], off_4E9E04[1];
extern MenuDef off_4E9E14[1], off_4E9E24[1], off_4E9E34[1], off_4E9E44[1], off_4E9E54[1], off_4E9E64[1], off_4E9E74[1], off_4E9E84[1];
extern MenuDef off_4E9E94[1], off_4E9EA4[1], off_4E9EB4[1], off_4E9EC4[1], off_4E9EE4[1], off_4E9EF4[1], off_4E9F04[1], off_4E9F14[1];
extern MenuDef off_4E9F24[1], off_4E9F34[1], off_4E9F44[1], off_4E9F54[1], off_4E9F64[1], off_4E9F74[1], off_4E9F84[1], off_4E9F94[1];
extern MenuDef off_4E9FA4[1], off_4E9FB4[1], off_4E9FC4[1], off_4E9FD4[1], off_4E9FE4[1], off_4E9FF4[1], off_4EA004[1], off_4EA014[1];
extern MenuDef off_4EA024[1], off_4EA034[1], off_4EA044[1], off_5246AC[1];

void sub_1957F0(Menu *menu);
void sub_199F00(Menu *menu);
void sub_19D4B0(Menu *menu);
void sub_19D4D0(Menu *menu);
void sub_19D790(Menu *menu);
void sub_19D7D0(Menu *menu);
void sub_1A0610(Menu *menu);
void sub_1A0FD0(Menu *menu);
void sub_1A11B0(Menu *menu);
void sub_1A11F0(Menu *menu);
void sub_1A1630(Menu *menu);
void sub_1A1640(Menu *menu);
void sub_1A1650(Menu *menu);
void sub_1A16F0(Menu *menu);
void sub_1A1710(Menu *menu);
void sub_1A17D0(Menu *menu);
void sub_1A1800(Menu *menu);
void sub_1A2A20(Menu *menu);
void sub_1A2B80(Menu *menu);
void sub_1A32B0(Menu *menu);
void sub_1ABFA0(Menu *menu);
void sub_1CC5E0(Menu *menu);
void sub_196000(Menu *menu);
void sub_196380(Menu *menu);
void sub_197260(Menu *menu);
void sub_197890(Menu *menu, MenuItem *item, Rect *rect);
void sub_198E20(Menu *menu, MenuItem *item, Rect *rect);
void sub_199660(Menu *menu, MenuItem *item, Rect *rect);
void sub_199770(Menu *menu, MenuItem *item, Rect *rect);
void sub_19A8C0(Menu *menu);
void sub_19E8A0(Menu *menu);
void sub_19E920(Menu *menu);
void sub_19F900(Menu *menu);
void sub_19FEE0(Menu *menu);
void sub_1A0AB0(Menu *menu);
void sub_1A0D30(Menu *menu);
void sub_1A10A0(Menu *menu);
void sub_1A1660(Menu *menu);
void sub_1A1670(Menu *menu);
void sub_1A1730(Menu *menu);
void sub_1A1750(Menu *menu);
void sub_1A1770(Menu *menu);
void sub_1A1790(Menu *menu);
void sub_1A17B0(Menu *menu);
void sub_1A1980(Menu *menu);
void sub_1A3880(Menu *menu);
void sub_1A3930(Menu *menu);
void sub_1A4C10(Menu *menu);
void sub_1A4CC0(Menu *menu);
void sub_1A4CD0(Menu *menu);
void sub_1A4F30(Menu *menu);
void sub_1A4F60(Menu *menu);
void sub_1A5060(Menu *menu);
void sub_1A5080(Menu *menu);
void sub_1A5100(Menu *menu);
void sub_1A5220(Menu *menu);
void sub_1A5280(Menu *menu);
void sub_1A5290(Menu *menu);
void sub_1A54B0(Menu *menu);
void sub_1A5520(Menu *menu);
void sub_1A72B0(Menu *menu);
void sub_1A72D0(Menu *menu);
void sub_1A77D0(Menu *menu);
void sub_1A7840(Menu *menu);
void sub_1A7E00(Menu *menu);
void sub_1A7E10(Menu *menu);
void sub_1A7F00(Menu *menu);
void sub_1A8650(Menu *menu);
void sub_1A8680(Menu *menu);
void sub_1A86C0(Menu *menu);
void sub_1A8B20(Menu *menu);
void sub_1A8B80(Menu *menu);
void sub_1A8BD0(Menu *menu);
void sub_1A8CD0(Menu *menu);
void sub_1A8CE0(Menu *menu);
void sub_1A8DA0(Menu *menu);
void sub_1A8ED0(Menu *menu);
void sub_1A8EE0(Menu *menu);
void sub_1A8FA0(Menu *menu);
void sub_1A92E0(Menu *menu);
void sub_1A9340(Menu *menu);
void sub_1A9420(Menu *menu);
void sub_1A94D0(Menu *menu);
void sub_1A96D0(Menu *menu);
void sub_1A9780(Menu *menu);
void sub_1A98A0(Menu *menu);
void sub_1A99D0(Menu *menu);
void sub_1A9B90(Menu *menu);
void sub_1A9BF0(Menu *menu);
void sub_1A9CD0(Menu *menu);
void sub_1A9D30(Menu *menu);
void sub_1A9E10(Menu *menu);
void sub_1A9E70(Menu *menu);
void sub_1AA0A0(Menu *menu);
void sub_1AA0C0(Menu *menu);
void sub_1AA430(Menu *menu);
void sub_1AA460(Menu *menu);
void sub_1AA620(Menu *menu);
void sub_1AA6B0(Menu *menu);
void sub_1AA840(Menu *menu);
void sub_1AA8A0(Menu *menu);
void sub_1AAA30(Menu *menu);
void sub_1AAA90(Menu *menu);
void sub_1AAB80(Menu *menu);
void sub_1AABF0(Menu *menu);
void sub_1AAD10(Menu *menu);
void sub_1AAD80(Menu *menu);
void sub_1AAEA0(Menu *menu);
void sub_1AAF10(Menu *menu);
void sub_1AB030(Menu *menu);
void sub_1AB060(Menu *menu);
void sub_1AB160(Menu *menu);
void sub_1AB180(Menu *menu);
void sub_1AB260(Menu *menu);
void sub_1AB2B0(Menu *menu);
void sub_1AB3A0(Menu *menu);
void sub_1AB400(Menu *menu);
void sub_1AB4E0(Menu *menu);
void sub_1AB540(Menu *menu);
void sub_1AB860(Menu *menu);
void sub_1AB8C0(Menu *menu);
void sub_1AB980(Menu *menu);
void sub_1AB9F0(Menu *menu);
void sub_1ABD10(Menu *menu);
void sub_1ABD30(Menu *menu);
void sub_1ABEA0(Menu *menu);
void sub_1ABEC0(Menu *menu);
void sub_1AC180(Menu *menu);
void sub_1AC1B0(Menu *menu);
void sub_1AC2B0(Menu *menu);
void sub_1AC310(Menu *menu);
void sub_1AC3F0(Menu *menu);
void sub_1AC420(Menu *menu);
void sub_1AC510(Menu *menu);
void sub_1AC530(Menu *menu);
void sub_1AC610(Menu *menu);
void sub_1AC670(Menu *menu);
void sub_1AC750(Menu *menu);
void sub_1AC7B0(Menu *menu);
void sub_1AC890(Menu *menu);
void sub_1AC8B0(Menu *menu);
void sub_1ACB80(Menu *menu);
void sub_1ACBE0(Menu *menu);
void sub_1ACC90(Menu *menu);
void sub_1ACD40(Menu *menu);
void sub_1ACE10(Menu *menu);
void sub_1ACE70(Menu *menu);
void sub_1ACF50(Menu *menu);
void sub_1ACFB0(Menu *menu);
void sub_1AD090(Menu *menu);
void sub_1AD0B0(Menu *menu);
void sub_1AD190(Menu *menu);
void sub_1AD200(Menu *menu);
void sub_1AD320(Menu *menu);
void sub_1AD390(Menu *menu);
void sub_1AD4B0(Menu *menu);
void sub_1AD560(Menu *menu);
void sub_1AD680(Menu *menu);
void sub_1AD6E0(Menu *menu);
void sub_1AD7C0(Menu *menu);
void sub_1AD830(Menu *menu);
void sub_1AD8E0(Menu *menu);
void sub_1AD990(Menu *menu);
void sub_1AD9C0(Menu *menu);
void sub_1ADA70(Menu *menu);
void sub_1ADB20(Menu *menu);
void sub_1ADB60(Menu *menu);
void sub_1ADC30(Menu *menu);
void sub_1ADCA0(Menu *menu);
void sub_1ADD50(Menu *menu);
void sub_1ADE00(Menu *menu);
void sub_1ADEB0(Menu *menu);
void sub_1ADF60(Menu *menu);
void sub_1ADFD0(Menu *menu);
void sub_1AE080(Menu *menu);
void sub_1AE0C0(Menu *menu);
void sub_1AE160(Menu *menu);
void sub_1AE1D0(Menu *menu);
void sub_1AE2A0(Menu *menu);
void sub_1AE340(Menu *menu);
void sub_1AE3F0(Menu *menu);
void sub_1AE4A0(Menu *menu);
void sub_1AE540(Menu *menu);
void sub_1AE5B0(Menu *menu);
void sub_1AE660(Menu *menu);
void sub_1AE6D0(Menu *menu);
void sub_1AE700(Menu *menu);
void sub_1AE7D0(Menu *menu);
void sub_1AE880(Menu *menu);
void sub_1AE8B0(Menu *menu);
void sub_1AE960(Menu *menu);
void sub_1AE990(Menu *menu);
void sub_1AEA00(Menu *menu);
void sub_1AEA70(Menu *menu);
void sub_1AEB60(Menu *menu);
void sub_1AEB90(Menu *menu);
void sub_1AEC40(Menu *menu);
void sub_1AECB0(Menu *menu);
void sub_1AED60(Menu *menu);
void sub_1AEE10(Menu *menu);
void sub_1AEEC0(Menu *menu);
void sub_1AEF70(Menu *menu);
void sub_1AEFE0(Menu *menu);
void sub_1AF090(Menu *menu);
void sub_1AF140(Menu *menu);
void sub_1AF170(Menu *menu);
void sub_1AF220(Menu *menu);
void sub_1AF2D0(Menu *menu);
void sub_1AF380(Menu *menu);
void sub_1AF430(Menu *menu);
void sub_1AF4E0(Menu *menu);
void sub_1AF590(Menu *menu);
void sub_1AF640(Menu *menu);
void sub_1AF6F0(Menu *menu);
void sub_1AF7A0(Menu *menu);
void sub_1AF810(Menu *menu);
void sub_1AF880(Menu *menu);
void sub_1B2680(Menu *menu);
void sub_1B26E0(Menu *menu);
void sub_1CBC00(Menu *menu);
void sub_1CCA40(Menu *menu);
void sub_1CCBE0(Menu *menu);
void sub_1CCDB0(Menu *menu);
void sub_361720(Menu *menu);
void sub_1967B0(Menu *menu, MenuItem *item, Rect *rect);
void sub_19A000(Menu *menu);
void sub_19A070(Menu *menu);
void sub_19A2A0(Menu *menu);
void sub_19AA70(Menu *menu);
void sub_19D510(Menu *menu);
void sub_19D890(Menu *menu);
void sub_19DCB0(Menu *menu);
void sub_19DDE0(Menu *menu);
void sub_1A1B50(Menu *menu);
void sub_1A2880(Menu *menu);
void sub_1A3130(Menu *menu);
void sub_1A3460(Menu *menu);
void sub_1A3570(Menu *menu);
void sub_1A3640(Menu *menu);
void sub_1A3710(Menu *menu);
void sub_1A37E0(Menu *menu);
void sub_1A3FC0(Menu *menu);
void sub_1A40A0(Menu *menu);
void sub_1A4150(Menu *menu);
void sub_1A4160(Menu *menu);
void sub_1A4350(Menu *menu);
void sub_1A43E0(Menu *menu);
void sub_1A4650(Menu *menu);
void sub_1A4780(Menu *menu);
void sub_1A5390(Menu *menu);
void sub_1A5410(Menu *menu);
void sub_1A8100(Menu *menu);
void sub_1A85B0(Menu *menu);
void sub_1B1F00(Menu *menu);
void sub_1B1FE0(Menu *menu);
void sub_1B2030(Menu *menu);
void sub_1B22B0(Menu *menu);
void sub_1B2580(Menu *menu);
void sub_1CC0B0(Menu *menu);
void debugNull();
void sub_1A2700(Menu *menu);
void sub_1A2720(Menu *menu);
void sub_1CC080(Menu *menu);
void sub_1B2260(Menu *menu);
void sub_196050(Menu *menu);
void sub_196190(Menu *menu);
void sub_196360(Menu *menu);
void sub_196570(Menu *menu);
void sub_196770(Menu *menu);
void sub_196F60(Menu *menu);
void sub_196FB0(Menu *menu);
void sub_1970A0(Menu *menu);
void sub_1970B0(Menu *menu);
void sub_197150(Menu *menu);
void sub_197190(Menu *menu);
void sub_1971B0(Menu *menu);
void sub_1971E0(Menu *menu);
void sub_197270(Menu *menu);
void sub_199EB0(Menu *menu);
void sub_199F20(Menu *menu);
void sub_199F40(Menu *menu);
void sub_199F80(Menu *menu);
void sub_199FB0(Menu *menu);
void sub_19A130(Menu *menu);
void sub_19A910(Menu *menu);
void sub_19C7C0(Menu *menu);
void sub_19D870(Menu *menu);
void sub_19DBB0(Menu *menu);
void sub_19FB60(Menu *menu);
void sub_19FB80(Menu *menu);
void sub_1A08B0(Menu *menu);
void sub_1A08C0(Menu *menu);
void sub_1A13E0(Menu *menu);
void sub_1A1490(Menu *menu);
void sub_1A1870(Menu *menu);
void sub_1A2370(Menu *menu);
void sub_1A84B0(Menu *menu);
void sub_1B2430(void);
void sub_1CB9A0(Menu *menu);
void sub_1CB9D0(Menu *menu);
void sub_1CBA30(Menu *menu);
void sub_1CBAC0(Menu *menu);
void sub_1CBB80(Menu *menu);
void sub_1CBBB0(Menu *menu);
void sub_1CBC10(Menu *menu);
void sub_1CC340(Menu *menu);
void sub_1CC380(Menu *menu);
void sub_1CC3C0(Menu *menu);
void sub_1CC5A0(Menu *menu);
void sub_1CC5C0(Menu *menu);
void sub_1CC820(Menu *menu);
void sub_1CCBA0(Menu *menu);
void sub_1CCE30(Menu *menu);
void sub_2D05D0(Menu *menu);
void sub_2D2120(Menu *menu);
void sub_2EC3D0(Menu *menu);
void sub_389B0(Menu *menu);
void sub_195940(Menu *menu);
void sub_196A20(Menu *menu);
void sub_1958B0(Menu *menu);
void sub_19C220(Menu *menu);
void sub_19D430(Menu *menu);
void sub_19DF20(Menu *menu);
void sub_196060(Menu *menu);
void sub_19E580(Menu *menu);
void sub_19E7C0(Menu *menu);
void sub_19E6E0(Menu *menu);
void sub_1A0650(Menu *menu);


static __forceinline void playMenuSound(int id)
{
    SoundRequest sound;
    sub_45390(&sound);
    sound.id = id;
    sub_45820(&sound);
}

/* go on to a screen, with the sound of a choice */
static __forceinline void openScreen(MenuDef *screen)
{
    if (dword_7BA16C)
        playMenuSound(dword_7BA178->select);
    sub_79B70(dword_7613E4, screen);
}

/* the same with the sound played by a call */
static __forceinline void goScreen(MenuDef *screen)
{
    if (dword_7BA16C)
        sub_21780(dword_7BA178->select);
    sub_79B70(dword_7613E4, screen);
}

/* open a screen on top of the menu that asks for it */
static __forceinline void openPopup(Menu *menu, MenuDef *screen)
{
    Menu *page = sub_78E50(menu, screen, 2);
    dword_756F0C = 1;
    sub_773B0(menu, page);
}

void sub_1A2700(Menu *menu)
{
    if (menu->item == 8)
        sub_1A0A60(menu);
}

void sub_1A2720(Menu *menu)
{
    sub_2C8900();
}

void sub_1A2730(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(92), 60.0f, sub_1A2700, sub_1A2720);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(6898), 2, 0x33006, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    debugNull(menu);
    sub_1CC5E0(menu);
    debugNull(menu);
    sub_1CC080(menu);
    sub_79D60(sub_3D7B0(6767), 8, 0x33200, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    debugNull(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    sub_75E70();
}

void sub_1A2850(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_199F20(menu);
}

void sub_1A2880(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(6904), 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(6906), 16, 0x33006, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1A2930(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(6845), 60.0f, sub_389B0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_2EC3D0(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    sub_75E70();
}

void sub_1A29D0(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C) {
        if (padGetButtons(menu->player) & dword_4C8478[3].mask)
            sub_389B0(menu);
        sub_389B0(menu);
    }
}

void sub_1A2A20(Menu *menu)
{
    switch (menu->item) {
    case 58:
        sub_7A7A0(menu);
        break;
    case 57:
        sub_1CBB40(menu);
        break;
    }
}

/* the screens themselves: title, items, buttons */
void sub_1A2A50(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(6781), 60.0f, sub_1A2A20, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(6781), 55, 0x33006, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(6820), 57, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(6789), 58, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_1A1630(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    sub_75E70();
}

void sub_1A2B80(Menu *menu)
{
    switch (menu->item) {
    case 65:
        sub_7A7A0(menu);
        break;
    case 64:
        sub_1CBB40(menu);
        break;
    }
}

void sub_1A2BB0(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(6061), 60.0f, sub_1A2B80, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(6781), 60, 0x33006, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(6782), 62, 0x33C04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(6820), 64, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(6789), 65, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_1A17D0(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    sub_75E70();
}

void sub_1A2D20(Menu *menu)
{
    switch (menu->item) {
    case 71:
        openScreen(off_4E94C4);
        break;
    case 70:
        sub_389B0(menu);
        break;
    }
}

void sub_1A2D90(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(677), 60.0f, sub_1A2D20, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(676), 67, 0x27C04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    debugNull(menu);
    sub_78540();
    sub_79D60(sub_3D7B0(6820), 70, 0x2B000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(6789), 71, 0x2B000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_1A1640(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    sub_75E70();
}

void sub_1A2ED0(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(7087), 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    debugNull(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A2F40(Menu *menu)
{
    switch (menu->item) {
    case 79:
        openScreen(off_4E9344);
        break;
    case 78:
        openScreen(off_4E9424);
        break;
    }
}

void sub_1A2FF0(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(7086), 60.0f, sub_1A2F40, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(7088), 75, 0x27C04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    debugNull(menu);
    sub_78540();
    sub_79D60(sub_3D7B0(6820), 78, 0x2B000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(6789), 79, 0x2B000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_1A1650(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    sub_75E70();
}

void sub_1A3130(Menu *menu)
{
    sub_75B70(0x22000, sub_3D7B0(7089), 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(7090), 81, 0x33006, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    sub_19DCB0(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    sub_75E70();
}

void sub_1A3210(Menu *menu)
{
    switch (menu->item) {
    case 86:
        sub_19D870(menu);
        break;
    case 88:
        sub_19DBB0(menu);
        break;
    case 89:
        openScreen(off_4E9884);
        break;
    case 90:
        sub_2D05D0(menu);
        break;
    }
}

void sub_1A32B0(Menu *menu)
{
    sub_2D0600(menu);
}

void sub_1A32C0(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(633), 60.0f, sub_1A3210, sub_1A32B0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(634), 84, 0x33006, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(635), 86, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_19D790(menu);
    sub_79D60(sub_3D7B0(637), 88, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(7304), 89, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(306), 90, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_19D7D0(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    sub_75E70();
}

void sub_1A3460(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(638), 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(638), 92, 0x33006, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    sub_1A1B50(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    sub_75E70();
}

void sub_1A3540(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_19DDA0(menu);
}

void sub_1A3570(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(639), 60.0f, debugNull, sub_1B2430);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(639), 95, 0x33006, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A3610(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_19D8C0(menu);
}

void sub_1A3640(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(640), 60.0f, debugNull, sub_1B2430);
    sub_71B10(1, 2.5f, 1, 1);
    sub_19D890(menu);
    sub_79D60(sub_3D7B0(640), 98, 0x33006, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A36E0(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_19D670(menu);
}

void sub_1A3710(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(641), 60.0f, debugNull, sub_1B2430);
    sub_71B10(1, 2.5f, 1, 1);
    sub_19D510(menu);
    sub_79D60(sub_3D7B0(641), 101, 0x33006, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A37B0(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_19DE00(menu);
}

void sub_1A37E0(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(642), 60.0f, debugNull, sub_1B2430);
    sub_71B10(1, 2.5f, 1, 1);
    sub_19DDE0(menu);
    sub_79D60(sub_3D7B0(642), 104, 0x33006, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A3880(Menu *menu)
{
    switch (menu->item) {
    case 109:
        openScreen(off_4E9454);
        break;
    case 108:
        openScreen(off_4E94A4);
        break;
    }
}

void sub_1A3930(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(302), 60.0f, sub_1A3880, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(303), 106, 0x33C04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(6820), 108, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(6789), 109, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_1A1660(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A3A30(Menu *menu)
{
    switch (menu->item) {
    case 117:
        sub_199FB0(menu);
        break;
    case 116:
        openScreen(off_52467C);
        break;
    }
}

void sub_1A3AA0(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C) {
        if (padGetButtons(menu->player) & dword_4C8478[3].mask)
            sub_199F80(menu);
        sub_199F40(menu);
    }
}

void sub_1A3AF0(Menu *menu)
{
    sub_75B70(0x22000, sub_3D7B0(6910), 60.0f, sub_1A3A30, sub_1B2260);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(6911), 111, 0x33006, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    menu->flags |= 0x100;
    sub_780E0(30.0f, 0);
    debugNull(menu);
    sub_781A0();
    sub_78540();
    sub_79D60(sub_3D7B0(7091), 116, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(6763), 117, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(14), 119, 0x31904, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6807), 0, 0);
    sub_74A00(3, sub_3D7B0(7092), 0, 0);
    sub_75E70();
}

void sub_1A3CA0(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(7093), 60.0f, debugNull, sub_1B2430);
    sub_71B10(1, 2.5f, 1, 1);
    debugNull(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A3D10(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(6912), 60.0f, debugNull, sub_1B2430);
    sub_71B10(1, 2.5f, 1, 1);
    debugNull(menu);
    sub_1A1000(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A3D80(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(664), 60.0f, debugNull, sub_1B2430);
    sub_71B10(1, 2.5f, 1, 1);
    sub_196170(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A3DF0(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_1CB9D0(menu);
}

void sub_1A3E20(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(6902), 60.0f, sub_389B0, sub_1B2430);
    sub_71B10(1, 2.5f, 1, 1);
    sub_389B0(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A3E90(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_1CB9A0(menu);
}

void sub_1A3EC0(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(6913), 60.0f, sub_389B0, sub_1B2430);
    sub_71B10(1, 2.5f, 1, 1);
    sub_389B0(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A3F30(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(6867), 80.0f, debugNull, 0);
    sub_71B10(1, 10.0f, 1, 1);
    sub_19FF20(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    sub_75E70();
}

void sub_1A3FC0(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(6869), 80.0f, debugNull, 0);
    menu->flags |= 0x100;
    sub_78050(57.0f, 3);
    sub_19A070(menu);
    sub_781A0();
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    sub_75E70();
}

void sub_1A4070(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_19A030(menu);
}

void sub_1A40A0(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(305), 80.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_197260(menu);
    sub_19A000(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    sub_75E70();
}

void sub_1A4150(Menu *menu)
{
    sub_19A110(menu);
}

void sub_1A4160(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(6870), 80.0f, debugNull, sub_1A4150);
    menu->flags |= 0x100;
    sub_78050(57.0f, 0);
    sub_19A2A0(menu);
    sub_781A0();
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    sub_75E70();
}

void sub_1A4210(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_1CBA00(menu);
}

void sub_1A4240(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(6779), 60.0f, debugNull, sub_1B2430);
    sub_71B10(1, 2.5f, 1, 1);
    sub_1CB990(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A42B0(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_1CB960(menu);
}

void sub_1A42E0(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(665), 60.0f, debugNull, sub_1B2430);
    sub_71B10(1, 2.5f, 1, 1);
    sub_1CB950(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A4350(Menu *menu)
{
    openScreen(off_4E9974);
}

void sub_1A43A0(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C) {
        if (padGetButtons(menu->player) & dword_4C8478[2].mask)
            sub_1CC820(menu);
    }
}

void sub_1A43E0(Menu *menu)
{
    sub_75B70(0x20000, sub_3D7B0(6778), 80.0f, debugNull, sub_1A4350);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(6871), 141, 0x33006, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    menu->flags |= 0x100;
    sub_780E0(70.0f, 0);
    sub_1CC0B0(menu);
    sub_781A0();
    sub_197260(menu);
    sub_75400(menu);
    menu->unk68 = 75.0f;
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    sub_74A00(2, sub_3D7B0(6804), 0, 0);
    sub_75E70();
}

void sub_1A4510(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_1CBA30(menu);
}

void sub_1A4540(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(7094), 60.0f, sub_389B0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A45B0(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_1CBAC0(menu);
}

void sub_1A45E0(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(6809), 60.0f, debugNull, sub_1A4350);
    sub_71B10(1, 2.5f, 1, 1);
    sub_1CBAB0(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A4650(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(6790), 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_795F0();
    sub_79D60(sub_3D7B0(6791), 150, 0x33002, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    menu->unk68 = 50.0f;
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A4700(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C) {
        if ((padGetButtons(menu->player) & dword_4C8478[3].mask) && dword_7BA16C)
            playMenuSound(dword_7BA178->select);
        sub_79B70(dword_7613E4, off_4E95A4);
    }
}

void sub_1A4780(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(6771), 60.0f, debugNull, sub_1A4350);
    sub_71B10(1, 2.5f, 1, 1);
    sub_795F0();
    menu->flags |= 0x100;
    sub_780E0(35.0f, 0);
    sub_1CC0B0(menu);
    sub_781A0();
    sub_75400(menu);
    menu->unk68 = 35.0f;
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(92), 0, 0);
    sub_74A00(3, sub_3D7B0(6804), 0, 0);
    sub_75E70();
}

void sub_1A4870(Menu *menu)
{
    sub_1CBB80(menu);
    openScreen(off_4E92C4);
}

void sub_1A48D0(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_1CBBB0(menu);
}

void sub_1A4900(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(6777), 60.0f, debugNull, sub_1A4870);
    sub_71B10(1, 2.5f, 1, 1);
    sub_1CBBA0(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A4970(Menu *menu)
{
    sub_195B20(menu);
}

void sub_1A4980(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C) {
        sub_195BA0(menu);
        sub_1CC440(menu);
    }
}

void sub_1A49B0(Menu *menu)
{
    sub_75B70(0x1000000, sub_3D7B0(6896), 80.0f, debugNull, sub_1A4970);
    sub_71B10(1, 2.5f, 1, 1);
    sub_195CD0(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    sub_75E70();
}

void sub_1A4A50(Menu *menu)
{
    openScreen(off_4E9614);
}

void sub_1A4AA0(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_1A2370(menu);
}

void sub_1A4AD0(Menu *menu)
{
    sub_75B70(0x20000, sub_3D7B0(7095), 60.0f, debugNull, sub_1A4A50);
    sub_71B10(1, 2.5f, 1, 1);
    sub_1A2270(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    sub_75E70();
}

void sub_1A4B70(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_19DF20(menu);
}

void sub_1A4BA0(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(7098), 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A4C10(Menu *menu)
{
    switch (menu->item) {
    case 163:
        openScreen(off_4E95E4);
        break;
    case 162:
        openScreen(off_4E9894);
        break;
    }
}

void sub_1A4CC0(Menu *menu)
{
    sub_19A2D0(menu);
}

void sub_1A4CD0(Menu *menu)
{
    sub_75B70(0x1002000, sub_3D7B0(6895), 60.0f, sub_1A4C10, sub_1A4CC0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_196000(menu);
    sub_78540();
    sub_1A0D30(menu);
    sub_79D60(sub_3D7B0(6876), 162, 0x833200, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(6896), 163, 0x833200, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_1A10A0(menu);
    sub_1A0AB0(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    sub_75E70();
}

void sub_1A4DF0(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(6793), 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_795F0();
    sub_79D60(sub_3D7B0(6793), 167, 0x33002, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    menu->unk68 = 50.0f;
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A4E90(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_196060(menu);
}

void sub_1A4EC0(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(6756), 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_196030(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A4F30(Menu *menu)
{
    switch (menu->item) {
    case 173:
        sub_7A7A0(menu);
        break;
    case 172:
        sub_196450(menu);
        break;
    }
}

void sub_1A4F60(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(48), 60.0f, sub_1A4F30, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(50), 170, 0x27804, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(6820), 172, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(6789), 173, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_1A1670(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A5060(Menu *menu)
{
    if (menu->item == 178)
        sub_1A1860(menu);
}

void sub_1A5080(Menu *menu)
{
    openScreen(off_4E98A4);
}

void sub_1A50D0(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_196360(menu);
}

void sub_1A5100(Menu *menu)
{
    sub_75B70(0x20000, sub_3D7B0(6760), 60.0f, sub_1A5060, sub_1A5080);
    sub_71B10(1, 2.5f, 1, 1);
    sub_780E0(0.0f, 6);
    sub_196380(menu);
    sub_781A0();
    sub_78540();
    sub_79D60(sub_3D7B0(6763), 178, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(14), 180, 0x31904, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    sub_75E70();
}

void sub_1A5220(Menu *menu)
{
    if (menu->item == 182)
        openScreen(off_52469C);
}

void sub_1A5280(Menu *menu)
{
    sub_2D2100(menu);
}

void sub_1A5290(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(7170), 55.0f, sub_1A5220, sub_1A5280);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(7170), 181, 0x33C04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_79D60(sub_3D7B0(1180), 182, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    sub_75E70();
}

void sub_1A5390(Menu *menu)
{
    openScreen(off_4E9624);
}

void sub_1A53E0(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_196570(menu);
}

void sub_1A5410(Menu *menu)
{
    sub_75B70(0x20000, sub_3D7B0(6796), 80.0f, debugNull, sub_1A5390);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(0, 183, 4100, 30.0f, 0, sub_1967B0);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    sub_75E70();
}

void sub_1A54B0(Menu *menu)
{
    switch (menu->item) {
    case 186:
        sub_196770(menu);
        break;
    case 185:
        openScreen(off_4E9674);
        break;
    }
}

void sub_1A5520(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(6776), 60.0f, sub_1A54B0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(6813), 184, 0x33C04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_79D60(sub_3D7B0(6816), 185, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(6761), 186, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A5620(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_1961C0(menu);
}

void sub_1A5650(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(6783), 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_196170(menu);
    sub_1A1000(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A56C0(Menu *menu)
{
    sub_1A1B10(menu);
}

void sub_1A56D0(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_19A730(menu);
}

void sub_1A5700(Menu *menu)
{
    sub_75B70(0x20000, sub_3D7B0(6915), 80.0f, debugNull, sub_1A56C0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_1A19B0(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    sub_75E70();
}

void sub_1A5790(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C) {
        sub_19C8C0(menu);
        sub_1CC440(menu);
    }
}

void sub_1A57C0(Menu *menu) { sub_19D430(menu); }

void sub_1A57D0(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(7100), 90.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_19C7F0(menu);
    sub_197260(menu);
    sub_75400(menu);
    menu->unk68 = 75.0f;
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    sub_75E70();
}

void sub_1A5870(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_19DF90(menu);
}

void sub_1A58A0(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(7101), 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_19DF70(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A5910(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_19E520(menu);
}

void sub_1A5940(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(7102), 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_19E4F0(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A59B0(Menu *menu)
{
    sub_1A13B0(menu);
}

void sub_1A59C0(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C) {
        sub_1A1DE0(menu);
        sub_1CC440(menu);
    }
}

void sub_1A59F0(Menu *menu)
{
    sub_75B70(0x20000, sub_3D7B0(7103), 60.0f, debugNull, sub_1A59B0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_1A2470(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    sub_75E70();
}

void sub_1A5A90(Menu *menu)
{
    openScreen(off_4E97C4);
}

void sub_1A5AE0(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_1A1DE0(menu);
}

void sub_1A5B10(Menu *menu)
{
    sub_75B70(0x20000, sub_3D7B0(7104), 60.0f, debugNull, sub_1A5A90);
    sub_71B10(1, 2.5f, 1, 1);
    sub_1A23B0(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    sub_75E70();
}

void sub_1A5BB0(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_19E580(menu);
}

void sub_1A5BE0(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(7131), 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_19E1A0(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A5C50(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_19E0C0(menu);
}

void sub_1A5C80(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(7109), 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_19DFF0(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A5CF0(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_19E780(menu);
}

void sub_1A5D20(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(7114), 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_19E720(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A5D90(Menu *menu)
{
    switch (menu->item) {
    case 207:
        openScreen(off_4E96D4);
        break;
    case 206:
        openScreen(off_4E9754);
        break;
    }
}

void sub_1A5E40(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(7116), 60.0f, sub_1A5D90, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(7117), 204, 0x27804, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(6820), 206, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(6789), 207, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_1A1690(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A5F40(Menu *menu)
{
    switch (menu->item) {
    case 212:
        openScreen(off_4E96D4);
        break;
    case 211:
        openScreen(off_4E9754);
        break;
    }
}

void sub_1A5FF0(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(7118), 60.0f, sub_1A5F40, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(7119), 209, 0x27804, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(6820), 211, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(6789), 212, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_1A16B0(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A60F0(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_19E7C0(menu);
}

void sub_1A6120(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(7120), 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_1A1F90(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A6190(Menu *menu)
{
    switch (menu->item) {
    case 219:
        openScreen(off_4E96D4);
        break;
    case 218:
        sub_1A08C0(menu);
        break;
    }
}

void sub_1A6200(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(7121), 60.0f, sub_1A6190, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(7122), 216, 0x27804, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(6820), 218, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(6789), 219, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_1A16D0(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A6300(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_19E6E0(menu);
}

void sub_1A6330(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(7123), 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_1A1F70(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A63A0(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_19E6A0(menu);
}

void sub_1A63D0(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(7124), 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_1A1F50(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A6440(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_19E610(menu);
}

void sub_1A6470(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(7125), 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_19E5E0(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A64E0(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_19E1C0(menu);
}

void sub_1A6510(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(60), 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_19E1A0(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A6570(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_19E220(menu);
}

void sub_1A65A0(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(7128), 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_19E1A0(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A6610(Menu *menu)
{
    switch (menu->item) {
    case 233:
        openScreen(off_4E9704);
        break;
    case 232:
        openScreen(off_4E9214);
        break;
    case 231:
        openScreen(off_4E97B4);
        break;
    }
}

void sub_1A6700(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(7115), 60.0f, sub_1A6610, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(7115), 229, 0x33206, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(7129), 231, 0x33200, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(7130), 232, 0x33200, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(7131), 233, 0x33200, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_1A0610(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    sub_75E70();
}

void sub_1A6870(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_19ABE0(menu);
}

void sub_1A68A0(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(7295), 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_19ABB0(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A6910(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_19C400(menu);
}

void sub_1A6940(Menu *menu) { sub_19C220(menu); }

void sub_1A6950(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(7296), 75.0f, debugNull, sub_1A56C0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_19C230(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A69C0(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_19FF60(menu);
}

void sub_1A69F0(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(7297), 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_19FEB0(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A6A60(Menu *menu)
{
    switch (menu->item) {
    case 245:
        sub_7A7A0(menu);
        break;
    case 244:
        openScreen(off_4E98A4);
        break;
    }
}

void sub_1A6AD0(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(7309), 80.0f, sub_1A6A60, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(7311), 240, 0x27C04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_1A1800(menu);
    sub_79D60(sub_3D7B0(4), 242, 0x27C04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(6820), 244, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(6789), 245, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_1A16F0(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    sub_75E70();
}

void sub_1A6C40(Menu *menu)
{
    switch (menu->item) {
    case 250:
        sub_7A7A0(menu);
        break;
    case 249:
        openScreen(off_4E98A4);
        break;
    }
}

void sub_1A6CB0(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(7312), 60.0f, sub_1A6C40, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(7315), 247, 0x27C04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(6820), 249, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(6789), 250, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_1A1710(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    sub_75E70();
}

void sub_1A6DF0(Menu *menu)
{
    switch (menu->item) {
    case 255:
        openScreen(off_4E98D4);
        break;
    case 256:
        openScreen(off_4E9554);
        break;
    case 257:
        openScreen(off_4E99E4);
        break;
    case 258:
        openScreen(off_4E98C4);
        break;
    case 259:
        openScreen(off_4E99E4);
        break;
    case 260:
        sub_19C7C0(menu);
        break;
    case 263:
        sub_1A13E0(menu);
        break;
    case 266:
        openScreen(off_4E9804);
        break;
    }
}

void sub_1A7000(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_1957D0(menu);
}

void sub_1A7030(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(6819), 60.0f, sub_1A6DF0, 0);
    sub_71B10(1, 2.0f, 1, 1);
    sub_1CC5E0(menu);
    sub_19D4B0(menu);
    sub_19D4D0(menu);
    sub_79D60(sub_3D7B0(6799), 255, 0x833200, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(6795), 256, 0x833200, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(6765), 257, 0x833200, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(6812), 260, 0x833200, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_1A0FD0(menu);
    sub_1A11F0(menu);
    sub_79D60(sub_3D7B0(6924), 263, 0x833200, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_1A11B0(menu);
    sub_795F0();
    sub_79D60(sub_3D7B0(6785), 266, 0x833200, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_199F00(menu);
    sub_1957F0(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1A7210(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_199FD0(menu);
}

void sub_1A7240(Menu *menu)
{
    sub_75B70(0x1002000, sub_3D7B0(6874), 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A72B0(Menu *menu)
{
    if (menu->item == 273)
        sub_7A7A0(menu);
}

void sub_1A72D0(Menu *menu)
{
    sub_75B70(0x1002000, sub_3D7B0(6875), 60.0f, sub_1A72B0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_780E0(45.0f, 0);
    sub_361870(menu);
    sub_781A0();
    sub_78540();
    sub_79D60(sub_3D7B0(7041), 273, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    sub_75E70();
}

void sub_1A73C0(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_19E370(menu);
}

void sub_1A73F0(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(7134), 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_19E2C0(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A7460(Menu *menu)
{
    openScreen(off_4E96D4);
}

void sub_1A74B0(Menu *menu)
{
    sub_75B70(0x1000000, sub_3D7B0(7133), 60.0f, debugNull, sub_1A7460);
    sub_71B10(1, 2.5f, 1, 1);
    sub_19E460(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    sub_75E70();
}

void sub_1A7550(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_1A0650(menu);
}

void sub_1A7580(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(7306), 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_1A0630(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A75F0(Menu *menu)
{
    sub_75B70(0x1002000, sub_3D7B0(7304), 80.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_1A0790(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A7660(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C) {
        sub_361A20(menu);
        sub_1CC440(menu);
    }
}

void sub_1A7690(Menu *menu)
{
    sub_75B70(0x1022000, sub_3D7B0(6876), 80.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    menu->flags |= 0x100;
    sub_780E0(58.0f, 0);
    sub_361D40(menu);
    sub_781A0();
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A7720(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_196110(menu);
}

void sub_1A7750(Menu *menu) { sub_1958B0(menu); }

void sub_1A7760(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(6837), 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_196080(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A77D0(Menu *menu)
{
    if (menu->item == 286)
        openScreen(off_4E9824);
}

int sub_1A7830(Menu *menu) { return sub_74760(menu); }

void sub_1A7840(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(84), 80.0f, sub_1A77D0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_795F0();
    sub_79D60(sub_3D7B0(85), 283, 0x27804, 30.0f, 0, 0);
    sub_7D480(0x20000, 30.0f);
    sub_795F0();
    sub_78540();
    sub_79D60(sub_3D7B0(6843), 286, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    menu->unk68 = 50.0f;
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A7920(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_196BB0(menu);
}

void sub_1A7950(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(7070), 60.0f, debugNull, sub_1A7AD0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_196BA0(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A79C0(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(6800), 60.0f, debugNull, sub_1A7AD0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_196BA0(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A7A30(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_196D80(menu);
}

void sub_1A7A60(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(42), 60.0f, debugNull, sub_1A7AD0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_197260(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A7AD0(Menu *menu)
{
    sub_1970B0(menu);
    openScreen(off_4E9824);
}

void sub_1A7B30(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_196F60(menu);
}

void sub_1A7B60(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(1155), 60.0f, debugNull, sub_1A7AD0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_196F50(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A7BD0(Menu *menu)
{
    switch (menu->item) {
    case 297:
        openScreen(off_4E9824);
        break;
    case 296:
        openScreen(off_4E99E4);
        break;
    }
}

void sub_1A7C80(Menu *menu)
{
    openScreen(off_4E9824);
}

void sub_1A7CD0(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(6839), 80.0f, sub_1A7BD0, sub_1A7C80);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(6841), 295, 0x33C04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_79D60(sub_3D7B0(6842), 296, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(6843), 297, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    sub_75E70();
}

void sub_1A7E00(Menu *menu)
{
    sub_197210(menu);
}

void sub_1A7E10(Menu *menu)
{
    sub_1970A0(menu);
    openScreen(off_4E9824);
}

void sub_1A7E70(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C) {
        if (padGetButtons(menu->player) & dword_4C8478[2].mask)
            sub_197150(menu);
        if (padGetButtons(menu->player) & dword_4C8478[3].mask)
            sub_197190(menu);
        if (padGetButtons(menu->player) & 2)
            sub_1971B0(menu);
        if (padGetButtons(menu->player) & 1)
            sub_1971E0(menu);
    }
}

void sub_1A7F00(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(7201), 94.0f, sub_1A7E00, sub_1A7E10);
    sub_71B10(1, 2.5f, 1, 1);
    sub_197260(menu);
    sub_79D60(0, 299, 4100, 16.0f, 0, sub_199660);
    sub_78540();
    sub_79D60(0, 301, 4100, 52.0f, 0, sub_199770);
    sub_1A1980(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    menu->unk64 = 8.0f;
    sub_74A00(0, sub_3D7B0(6872), 0, 0);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    sub_74A00(2, sub_3D7B0(6804), 0, 0);
    sub_74A00(3, sub_3D7B0(6805), 0, 0);
    sub_75E70();
}

void sub_1A8020(Menu *menu)
{
    sub_199C70();
}

void sub_1A8030(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_199C30(menu);
}

void sub_1A8060(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(7135), 60.0f, debugNull, sub_1A8020);
    sub_71B10(1, 2.5f, 1, 1);
    sub_197260(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A80D0(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_199C80(menu);
}

void sub_1A8100(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(6787), 90.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_197260(menu);
    sub_75400(menu);
    menu->unk68 = 80.0f;
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6807), 0, 0);
    sub_74A00(2, sub_3D7B0(7136), 0, 0);
    sub_75E70();
}

void sub_1A81D0(Menu *menu)
{
    sub_1CBB80(menu);
    openScreen(off_4E9824);
}

void sub_1A8230(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_196FB0(menu);
}

void sub_1A8260(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(6780), 60.0f, debugNull, sub_1A81D0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A82D0(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_1CC320(menu);
}

void sub_1A8300(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(6770), 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    debugNull(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A8370(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_1CC380(menu);
}

void sub_1A83A0(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(6769), 60.0f, sub_389B0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_1CC340(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A8410(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_1CC3C0(menu);
}

void sub_1A8440(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(6768), 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_1CC360(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A84B0(Menu *menu)
{
    switch (menu->item) {
    case 314:
        sub_1CC5C0(menu);
        break;
    case 313:
        sub_1CC5A0(menu);
        break;
    }
}

void sub_1A84E0(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(6897), 60.0f, sub_1A84B0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(2861), 313, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(2861), 314, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A85B0(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(6043), 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_19AA70(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    sub_75E70();
}

void sub_1A8650(Menu *menu)
{
    switch (menu->item) {
    case 321:
        sub_1CC9B0(menu);
        break;
    case 320:
        sub_1CC840(menu);
        break;
    }
}

void sub_1A8680(Menu *menu)
{
    sub_1CC9C0(menu);
}

void sub_1A8690(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_1CCAC0(menu);
}

void sub_1A86C0(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(7137), 60.0f, sub_1A8650, sub_1A8680);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(7138), 316, 0x27000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    menuAddOptionValue((int)sub_3D7B0(7224), 0);
    menuAddOptionValue((int)sub_3D7B0(7225), 1);
    menuAddOptionValue((int)sub_3D7B0(7226), 2);
    menuAddOptionValue((int)sub_3D7B0(7227), 3);
    menuAddOptionValue((int)sub_3D7B0(7228), 4);
    menuAddOptionValue((int)sub_3D7B0(7229), 5);
    menuAddOptionValue((int)sub_3D7B0(7230), 6);
    menuAddOptionValue((int)sub_3D7B0(7231), 7);
    menuAddOptionValue((int)sub_3D7B0(7232), 8);
    menuAddOptionValue((int)sub_3D7B0(7233), 9);
    menuAddOptionValue((int)sub_3D7B0(7234), 10);
    menuAddOptionValue((int)sub_3D7B0(7235), 11);
    menuAddOptionValue((int)sub_3D7B0(7236), 12);
    menuAddOptionValue((int)sub_3D7B0(7237), 13);
    menuAddOptionValue((int)sub_3D7B0(7238), 14);
    sub_79D60(sub_3D7B0(7139), 317, 0x27000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    menuAddOptionValue((int)sub_3D7B0(7239), 15);
    menuAddOptionValue((int)sub_3D7B0(7240), 16);
    menuAddOptionValue((int)sub_3D7B0(7241), 17);
    menuAddOptionValue((int)sub_3D7B0(7242), 18);
    menuAddOptionValue((int)sub_3D7B0(7243), 19);
    menuAddOptionValue((int)sub_3D7B0(7244), 20);
    menuAddOptionValue((int)sub_3D7B0(7245), 21);
    menuAddOptionValue((int)sub_3D7B0(7246), 22);
    menuAddOptionValue((int)sub_3D7B0(7247), 23);
    menuAddOptionValue((int)sub_3D7B0(7248), 24);
    menuAddOptionValue((int)sub_3D7B0(7249), 25);
    menuAddOptionValue((int)sub_3D7B0(7250), 26);
    menuAddOptionValue((int)sub_3D7B0(7251), 27);
    menuAddOptionValue((int)sub_3D7B0(7252), 28);
    menuAddOptionValue((int)sub_3D7B0(7253), 29);
    menuAddOptionValue((int)sub_3D7B0(7254), 30);
    sub_1CCA40(menu);
    sub_78540();
    sub_79D60(sub_3D7B0(7084), 320, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(6923), 321, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6694), 0, 0);
    sub_74A00(1, sub_3D7B0(6695), 0, 0);
    sub_75E70();
}

void sub_1A8B20(Menu *menu)
{
    if (menu->item == 323)
        openScreen(off_4E93B4);
}

void sub_1A8B80(Menu *menu)
{
    openScreen(off_4E9334);
}

void sub_1A8BD0(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(136), 60.0f, sub_1A8B20, sub_1A8B80);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(7301), 322, 0x33C04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_79D60(sub_3D7B0(7084), 323, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6923), 0, 0);
    sub_75E70();
}

void sub_1A8CD0(Menu *menu)
{
    sub_1CC2D0(menu);
}

void sub_1A8CE0(Menu *menu)
{
    openScreen(off_4E9404);
}

void sub_1A8D30(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C) {
        sub_199EB0(menu);
        if (padGetButtons(menu->player) & dword_4C8478[2].mask)
            sub_2D5F10(menu);
        if (padGetButtons(menu->player) & dword_4C8478[3].mask)
            sub_1CCBA0(menu);
    }
}

void sub_1A8DA0(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(6797), 94.0f, sub_1A8CD0, sub_1A8CE0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_197260(menu);
    sub_79D60(0, 325, 4100, 12.0f, 0, sub_197890);
    sub_78540();
    sub_79D60(0, 327, 4100, 56.0f, 0, sub_198E20);
    sub_1A1980(menu);
    sub_1CCBE0(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    menu->unk64 = 8.0f;
    sub_74A00(0, sub_3D7B0(6774), 0, 0);
    sub_74A00(1, sub_3D7B0(6061), 0, 0);
    sub_74A00(2, sub_3D7B0(878), 0, 0);
    sub_74A00(3, sub_3D7B0(305), 0, 0);
    sub_75E70();
}

void sub_1A8ED0(Menu *menu)
{
    sub_1CC140();
}

void sub_1A8EE0(Menu *menu)
{
    openScreen(off_4E93F4);
}

void sub_1A8F30(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C) {
        if (padGetButtons(menu->player) & dword_4C8478[2].mask)
            sub_2D5F10(menu);
        if (padGetButtons(menu->player) & dword_4C8478[3].mask)
            sub_1CCBA0(menu);
        sub_1CC440(menu);
        sub_197270(menu);
    }
}

void sub_1A8FA0(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(6798), 94.0f, sub_1A8ED0, sub_1A8EE0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_197260(menu);
    sub_79D60(0, 331, 4100, 12.0f, 0, sub_197890);
    sub_78540();
    sub_79D60(0, 333, 4100, 56.0f, 0, sub_198E20);
    sub_1A1980(menu);
    sub_1CCBE0(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    menu->unk64 = 8.0f;
    sub_74A00(0, sub_3D7B0(6844), 0, 0);
    sub_74A00(1, sub_3D7B0(6781), 0, 0);
    sub_74A00(2, sub_3D7B0(878), 0, 0);
    sub_75E70();
}

void sub_1A90B0(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_196AD0(menu);
}

void sub_1A90E0(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(6766), 0.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_196AB0(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A9150(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_19DE50(menu);
}

void sub_1A9180(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(7141), 0.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_19DE40(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A91F0(Menu *menu)
{
    sub_196A90(menu);
}

void sub_1A9200(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C) {
        sub_361410(menu);
        sub_1CC440(menu);
    }
}

void sub_1A9230(Menu *menu) { sub_196A20(menu); }

void sub_1A9240(Menu *menu)
{
    sub_75B70(0x20000, sub_3D7B0(6773), 80.0f, debugNull, sub_1A91F0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_196A00(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    sub_75E70();
}

void sub_1A92E0(Menu *menu)
{
    if (menu->item == 342)
        openScreen(off_4E98A4);
}

void sub_1A9340(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(6836), 60.0f, sub_1A92E0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(6826), 341, 0x33C04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_79D60(sub_3D7B0(6762), 342, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(7084), 0, 0);
    sub_75E70();
}

void sub_1A9420(Menu *menu)
{
    switch (menu->item) {
    case 346:
        openScreen(off_4E8E18);
        break;
    case 345:
        openScreen(off_4E98A4);
        break;
    }
}

void sub_1A94D0(Menu *menu)
{
    sub_75B70(0x20000, sub_3D7B0(6834), 70.0f, sub_1A9420, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(6824), 343, 0x33C04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(6762), 345, 0x33C00, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_79D60(sub_3D7B0(6811), 346, 0x33C00, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1A95F0(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(6922), 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_19A890(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A9660(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(7142), 0.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    debugNull(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A96D0(Menu *menu)
{
    switch (menu->item) {
    case 355:
        openScreen(off_4E9A64);
        break;
    case 354:
        openScreen(off_4E98A4);
        break;
    }
}

void sub_1A9780(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(307), 80.0f, sub_1A96D0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(53), 352, 0x33C04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(6820), 354, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(6789), 355, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_1A1730(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(7084), 0, 0);
    sub_75E70();
}

void sub_1A98A0(Menu *menu)
{
    switch (menu->item) {
    case 365:
        openScreen(off_4E9A54);
        break;
    case 364:
        openScreen(off_4E9A44);
        break;
    case 363:
        openScreen(off_4E9CA4);
        break;
    }
}

void sub_1A9990(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_19A910(menu);
}

void sub_1A99C0(Menu *menu) { sub_195940(menu); }

void sub_1A99D0(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(6918), 95.0f, sub_1A98A0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_197260(menu);
    sub_79D60(sub_3D7B0(7143), 358, 0x33006, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    sub_780E0(50.0f, 0);
    sub_19A8C0(menu);
    sub_781A0();
    sub_78540();
    sub_79D60(sub_3D7B0(6920), 363, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(6921), 365, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A9AF0(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_19A9B0(menu);
}

void sub_1A9B20(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(6919), 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_19AA00(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1A9B90(Menu *menu)
{
    if (menu->item == 369)
        openScreen(off_4E9974);
}

void sub_1A9BF0(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(6879), 60.0f, sub_1A9B90, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(6878), 368, 0x33C04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_79D60(sub_3D7B0(6807), 369, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1A9CD0(Menu *menu)
{
    if (menu->item == 371)
        openScreen(off_4E9824);
}

void sub_1A9D30(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(6877), 60.0f, sub_1A9CD0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(6878), 370, 0x33C04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_79D60(sub_3D7B0(7084), 371, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1A9E10(Menu *menu)
{
    if (menu->item == 374)
        openScreen(off_4E9824);
}

void sub_1A9E70(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(7317), 60.0f, sub_1A9E10, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(7318), 372, 0x33C04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(7084), 374, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1A9F60(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_19FBC0(menu);
}

void sub_1A9F90(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(7292), 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_19FBA0(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1AA000(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_19FB80(menu);
}

void sub_1AA030(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(7294), 60.0f, sub_389B0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_19FB60(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1AA0A0(Menu *menu)
{
    if (menu->item == 385)
        sub_19D4E0(menu);
}

void sub_1AA0C0(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(7144), 90.0f, sub_1AA0A0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(7145), 379, 0x27C04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_78540();
    sub_795F0();
    debugNull(menu);
    sub_795F0();
    sub_78540();
    sub_79D60(sub_3D7B0(7084), 385, 0x2B000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1AA1C0(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(7146), 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    debugNull(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1AA230(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(7147), 80.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_19FAA0(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(1, sub_3D7B0(6695), 0, 0);
    sub_75E70();
}

void sub_1AA2C0(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(7148), 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_19F860(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1AA330(Menu *menu)
{
    if (menu->item == 393)
        sub_19DB60(menu);
}

void sub_1AA350(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(297), 60.0f, sub_1AA330, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(297), 391, 0x33C04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(7084), 393, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1AA430(Menu *menu)
{
    switch (menu->item) {
    case 396:
        sub_19DAB0(menu);
        break;
    case 397:
        sub_19DB60(menu);
        break;
    }
}

void sub_1AA460(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(298), 60.0f, sub_1AA430, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(301), 394, 0x33C04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(6816), 396, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(7084), 397, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1AA580(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_19F8B0(menu);
}

void sub_1AA5B0(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(7030), 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1AA620(Menu *menu)
{
    if (menu->item == 404)
        openScreen(off_4E9B04);
}

void sub_1AA680(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_1CC440(menu);
}

void sub_1AA6B0(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(7149), 80.0f, sub_1AA620, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(7150), 399, 0x33004, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    sub_19F900(menu);
    debugNull(menu);
    sub_78540();
    sub_79D60(sub_3D7B0(7153), 404, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6694), 0, 0);
    sub_74A00(1, sub_3D7B0(6695), 0, 0);
    sub_75E70();
}

void sub_1AA7D0(Menu *menu)
{
    sub_75B70(0x22000, sub_3D7B0(7154), 80.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_1A1390(menu);
    sub_78540();
    sub_1A2170(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1AA840(Menu *menu)
{
    if (menu->item == 412)
        openScreen(off_52465C);
}

void sub_1AA8A0(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(7156), 60.0f, sub_1AA840, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(7157), 408, 0x27C04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_78540();
    sub_19E8A0(menu);
    sub_78540();
    sub_79D60(sub_3D7B0(6816), 412, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1AA990(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_389B0(menu);
}

void sub_1AA9C0(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(7158), 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    debugNull(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1AAA30(Menu *menu)
{
    if (menu->item == 419)
        openScreen(off_4E9344);
}

void sub_1AAA90(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(7159), 60.0f, sub_1AAA30, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(7160), 415, 0x27C04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_78540();
    sub_19E920(menu);
    sub_78540();
    sub_79D60(sub_3D7B0(6816), 419, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1AAB80(Menu *menu)
{
    switch (menu->item) {
    case 423:
        sub_1A1870(menu);
        break;
    case 422:
        openScreen(off_4E98A4);
        break;
    }
}

void sub_1AABF0(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(6835), 80.0f, sub_1AAB80, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(6823), 420, 0x27C04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(6762), 422, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(6811), 423, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1AAD10(Menu *menu)
{
    switch (menu->item) {
    case 427:
        sub_196190(menu);
        break;
    case 426:
        openScreen(off_4E98A4);
        break;
    }
}

void sub_1AAD80(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(6833), 60.0f, sub_1AAD10, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(6815), 424, 0x27C04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(6762), 426, 0x27000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(6775), 427, 0x27800, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1AAEA0(Menu *menu)
{
    switch (menu->item) {
    case 431:
        sub_196190(menu);
        break;
    case 430:
        openScreen(off_4E98A4);
        break;
    }
}

void sub_1AAF10(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(6829), 60.0f, sub_1AAEA0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(6822), 428, 0x27C04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(6762), 430, 0x27000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(6802), 431, 0x27800, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1AB030(Menu *menu)
{
    switch (menu->item) {
    case 435:
        sub_1A17E0(menu);
        break;
    case 434:
        sub_196190(menu);
        break;
    }
}

void sub_1AB060(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(6830), 60.0f, sub_1AB030, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(6821), 432, 0x27804, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(6820), 434, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(6789), 435, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1AB160(Menu *menu)
{
    if (menu->item == 437)
        sub_1CCE60(menu);
}

void sub_1AB180(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(293), 60.0f, sub_1AB160, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(294), 436, 0x33C04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_79D60(sub_3D7B0(6807), 437, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1AB260(Menu *menu)
{
    if (menu->item == 440)
        sub_1CCE60(menu);
}

void sub_1AB280(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_1CBC10(menu);
}

void sub_1AB2B0(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(6880), 60.0f, sub_1AB260, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_1CBC00(menu);
    sub_79D60(sub_3D7B0(6174), 439, 0x33C04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_79D60(sub_3D7B0(6807), 440, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1AB3A0(Menu *menu)
{
    if (menu->item == 442)
        openScreen(off_4E92C4);
}

void sub_1AB400(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(169), 60.0f, sub_1AB3A0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(671), 441, 0x33C04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_79D60(sub_3D7B0(6807), 442, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1AB4E0(Menu *menu)
{
    if (menu->item == 445)
        openScreen(off_4E98A4);
}

void sub_1AB540(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(6881), 60.0f, sub_1AB4E0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(6884), 443, 0x33C04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(6762), 445, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1AB610(Menu *menu)
{
    if (menu->item == 447)
        openScreen(off_4E92C4);
}

void sub_1AB670(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(6891), 60.0f, sub_1AB610, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_1CCC10(menu);
    sub_79D60(sub_3D7B0(6807), 447, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1AB720(Menu *menu)
{
    if (menu->item == 450)
        openScreen(off_4E92C4);
}

void sub_1AB780(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(6882), 60.0f, sub_1AB720, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(6883), 448, 0x25C04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(6807), 450, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1AB860(Menu *menu)
{
    if (menu->item == 453)
        openScreen(off_4E92C4);
}

void sub_1AB8C0(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(6846), 60.0f, sub_1AB860, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_1CCDB0(menu);
    sub_78540();
    sub_79D60(sub_3D7B0(6807), 453, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1AB980(Menu *menu)
{
    switch (menu->item) {
    case 457:
        sub_1CCE30(menu);
        break;
    case 456:
        openScreen(off_4E98A4);
        break;
    }
}

void sub_1AB9F0(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(6893), 60.0f, sub_1AB980, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(6894), 454, 0x33C04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(6762), 456, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(6817), 457, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1ABAF0(Menu *menu)
{
    if (menu->item == 459)
        openScreen(off_4E92C4);
}

void sub_1ABB50(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(299), 60.0f, sub_1ABAF0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_1CCC90(menu);
    sub_79D60(sub_3D7B0(6807), 459, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1ABC00(Menu *menu)
{
    if (menu->item == 461)
        openScreen(off_4E92C4);
}

void sub_1ABC60(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(3689), 60.0f, sub_1ABC00, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_1CCD10(menu);
    sub_79D60(sub_3D7B0(6807), 461, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1ABD10(Menu *menu)
{
    if (menu->item == 464)
        sub_19A280(menu);
}

void sub_1ABD30(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(88), 60.0f, sub_1ABD10, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(89), 462, 0x27C04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(7084), 464, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1ABE10(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_19A130(menu);
}

void sub_1ABE40(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(2601), 0.0f, sub_389B0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1ABEA0(Menu *menu)
{
    if (menu->item == 467)
        sub_1A1B10(menu);
}

void sub_1ABEC0(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(64), 60.0f, sub_1ABEA0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(65), 465, 0x27C04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(7084), 467, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1ABFA0(Menu *menu)
{
    if (menu->item == 471)
        sub_19A840(menu);
}

void sub_1ABFC0(Menu *menu)
{
    if (sub_74760(menu) && !dword_756F0C)
        sub_2D2120(menu);
}

void sub_1ABFF0(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(63), 80.0f, sub_1ABFA0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(1185), 468, 0x27900, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    menuAddOptionValue((int)sub_3D7B0(6789), 31);
    menuAddOptionValue((int)sub_3D7B0(6820), 32);
    sub_79D60(sub_3D7B0(1186), 469, 0x27900, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    menuAddOptionValue((int)sub_3D7B0(6789), 33);
    menuAddOptionValue((int)sub_3D7B0(6820), 34);
    sub_78540();
    sub_79D60(sub_3D7B0(1187), 471, 0x2B000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6759), 0, 0);
    sub_75E70();
}

void sub_1AC180(Menu *menu)
{
    switch (menu->item) {
    case 475:
        sub_195C60(menu);
        break;
    case 474:
        sub_195AF0(menu);
        break;
    }
}

void sub_1AC1B0(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(51), 60.0f, sub_1AC180, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(52), 472, 0x27804, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(6820), 474, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(6789), 475, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_1A1750(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1AC2B0(Menu *menu)
{
    if (menu->item == 479)
        openScreen(off_4E9824);
}

void sub_1AC310(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(37), 60.0f, sub_1AC2B0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(38), 477, 0x27804, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(7084), 479, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1AC3F0(Menu *menu)
{
    switch (menu->item) {
    case 483:
        sub_19FEC0(menu);
        break;
    case 482:
        sub_19FF40(menu);
        break;
    }
}

void sub_1AC420(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(45), 60.0f, sub_1AC3F0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_19FEE0(menu);
    sub_78540();
    sub_79D60(sub_3D7B0(6816), 482, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(7084), 483, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1AC510(Menu *menu)
{
    if (menu->item == 486)
        sub_1A1840(menu);
}

void sub_1AC530(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(35), 60.0f, sub_1AC510, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(36), 484, 0x27804, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(7084), 486, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1AC610(Menu *menu)
{
    if (menu->item == 489)
        openScreen(off_4E97C4);
}

void sub_1AC670(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(33), 60.0f, sub_1AC610, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(34), 487, 0x27804, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(7084), 489, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1AC750(Menu *menu)
{
    if (menu->item == 492)
        openScreen(off_4E97C4);
}

void sub_1AC7B0(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(31), 60.0f, sub_1AC750, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(32), 490, 0x27804, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(7084), 492, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1AC890(Menu *menu)
{
    if (menu->item == 495)
        sub_361710(menu);
}

void sub_1AC8B0(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(29), 60.0f, sub_1AC890, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(30), 493, 0x27804, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(7084), 495, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_361720(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1AC9A0(Menu *menu)
{
    sub_75B70(0, "Download Patch", 60.0f, debugNull, sub_1B2430);
    sub_71B10(1, 2.5f, 1, 1);
    sub_1A1420(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1ACA00(Menu *menu)
{
    sub_75B70(0x2000, "Applying Patch", 60.0f, sub_389B0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60("Applying Patch", 498, 0x33004, 20.0f, 0, 0);
    sub_7D480(0x20000, 20.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1ACA90(Menu *menu)
{
    sub_75B70(0x2000, "Downloading Patch", 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    debugNull(menu);
    sub_1A1610(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1ACB00(Menu *menu)
{
    sub_75B70(0x2000, "Patch Downloaded Successfully", 60.0f, debugNull, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60("The patch has been downloaded successfully.  Please reboot to apply the patch.", 501, 0x27804, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1ACB80(Menu *menu)
{
    if (menu->item == 504)
        openScreen(off_4E98A4);
}

void sub_1ACBE0(Menu *menu)
{
    sub_75B70(0x2000, "Patch Downloaded Failed", 60.0f, sub_1ACB80, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60("The patch downloaded has failed.", 502, 161796, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    sub_79D60("Disconnect and Continue Offline", 504, 208896, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1ACC90(Menu *menu)
{
    switch (menu->item) {
    case 508:
        openScreen(off_4E98A4);
        break;
    case 507:
        openScreen(off_4E9D24);
        break;
    }
}

void sub_1ACD40(Menu *menu)
{
    sub_75B70(0, "Update Required", 60.0f, sub_1ACC90, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60("An update is required before you can play TimeSplitters Future Perfect online.", 505, 161796, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    sub_79D60("Update Now", 507, 208896, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60("Disconnect and Continue Offline", 508, 208896, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1ACE10(Menu *menu)
{
    if (menu->item == 511)
        openScreen(off_4E97C4);
}

void sub_1ACE70(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(27), 60.0f, sub_1ACE10, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(28), 509, 0x27804, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(7084), 511, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1ACF50(Menu *menu)
{
    if (menu->item == 514)
        openScreen(off_4E9824);
}

void sub_1ACFB0(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(22), 60.0f, sub_1ACF50, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(23), 512, 0x27804, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(7084), 514, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1AD090(Menu *menu)
{
    if (menu->item == 517)
        sub_2D06E0(menu);
}

void sub_1AD0B0(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(17), 60.0f, sub_1AD090, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(18), 515, 0x27804, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(7084), 517, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1AD190(Menu *menu)
{
    switch (menu->item) {
    case 521:
        sub_7A7A0(menu);
        break;
    case 520:
        openScreen(off_4E9804);
        break;
    }
}

void sub_1AD200(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(4), 60.0f, sub_1AD190, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(5), 518, 0x27804, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(6820), 520, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(6789), 521, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_1A1770(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1AD320(Menu *menu)
{
    switch (menu->item) {
    case 526:
        sub_7A7A0(menu);
        break;
    case 525:
        openScreen(off_4E8E18);
        break;
    }
}

void sub_1AD390(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(6763), 60.0f, sub_1AD320, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(3), 523, 0x27804, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(6820), 525, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(6789), 526, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_1A1790(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1AD4B0(Menu *menu)
{
    switch (menu->item) {
    case 531:
        openScreen(off_4E9634);
        break;
    case 530:
        openScreen(off_4E8E18);
        break;
    }
}

void sub_1AD560(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(2), 60.0f, sub_1AD4B0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(3), 528, 0x27804, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(6820), 530, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(sub_3D7B0(6789), 531, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_1A17B0(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1AD680(Menu *menu)
{
    if (menu->item == 535)
        openScreen(off_4E9824);
}

void sub_1AD6E0(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(166), 60.0f, sub_1AD680, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(26), 533, 0x27804, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    sub_79D60(sub_3D7B0(7084), 535, 0x33000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_75E70();
}

void sub_1AD7C0(Menu *menu)
{
    sub_75980(menu, 4);
    sub_773B0(menu->parent->parent, menu->parent);
    openScreen(off_4E9344);
    dword_756F0C = 0;
}

void sub_1AD830(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(7085), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(7084), -1, 0x20400, 0.0f, sub_1AD7C0, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1AD8E0(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(643), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(7084), -1, 0x20400, 0.0f, sub_1AD990, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1AD990(Menu *menu)
{
    sub_75980(menu, 4);
    sub_773B0(menu->parent->parent, menu->parent);
    sub_19DB80();
    dword_756F0C = 0;
}

void sub_1AD9C0(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(644), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(7084), -1, 0x20400, 0.0f, sub_1AD990, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1ADA70(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(645), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(6807), -1, 0x20400, 0.0f, sub_1ADC30, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1ADB20(Menu *menu)
{
    sub_75980(menu, 4);
    sub_773B0(menu->parent->parent, menu->parent);
    sub_78980(sub_79B70(dword_7613E4, off_4E9484));
    dword_756F0C = 0;
}

void sub_1ADB60(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(646), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(6047), -1, 0x20400, 0.0f, sub_1ADB20, 0);
    sub_79D60(sub_3D7B0(6158), -1, 0x20400, 0.0f, sub_1ADC30, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1ADC30(Menu *menu)
{
    sub_75980(menu, 4);
    sub_773B0(menu->parent->parent, menu->parent);
    openScreen(off_4E9824);
    dword_756F0C = 0;
}

void sub_1ADCA0(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(647), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(6807), -1, 0x20400, 0.0f, sub_1ADC30, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1ADD50(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(648), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(7084), -1, 0x20400, 0.0f, sub_1ADC30, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1ADE00(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(649), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(7084), -1, 0x20400, 0.0f, sub_1ADC30, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1ADEB0(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(655), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(7084), -1, 0x20400, 0.0f, sub_1ADC30, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1ADF60(Menu *menu)
{
    sub_75980(menu, 4);
    sub_773B0(menu->parent->parent, menu->parent);
    openScreen(off_4E9614);
    dword_756F0C = 0;
}

void sub_1ADFD0(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(7097), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(7084), -1, 0x20400, 0.0f, sub_1ADF60, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1AE080(Menu *menu)
{
    sub_75980(menu, 4);
    sub_773B0(menu->parent->parent, menu->parent);
    sub_79C00(dword_7613E4);
    dword_756F0C = 0;
}

void sub_1AE0C0(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(62), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(7084), -1, 0x20400, 0.0f, sub_1AE080, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1AE160(Menu *menu)
{
    sub_75980(menu, 4);
    sub_773B0(menu->parent->parent, menu->parent);
    openScreen(off_4E9214);
    dword_756F0C = 0;
}

void sub_1AE1D0(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(7106), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(7084), -1, 0x20400, 0.0f, sub_1AE540, 0);
    sub_79D60(sub_3D7B0(7107), -1, 0x20400, 0.0f, sub_1AE160, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1AE2A0(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(57), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(7084), -1, 0x20400, 0.0f, sub_1AE540, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1AE340(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(7111), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(7084), -1, 0x20400, 0.0f, sub_1AE540, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1AE3F0(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(7110), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(7084), -1, 0x20400, 0.0f, sub_1AE540, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1AE4A0(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(59), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(7084), -1, 0x20400, 0.0f, sub_1AE540, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1AE540(Menu *menu)
{
    sub_75980(menu, 4);
    sub_773B0(menu->parent->parent, menu->parent);
    openScreen(off_4E97C4);
    dword_756F0C = 0;
}

void sub_1AE5B0(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(7127), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(7084), -1, 0x20400, 0.0f, sub_1AE540, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1AE660(Menu *menu)
{
    sub_75980(menu, 4);
    sub_773B0(menu->parent->parent, menu->parent);
    openScreen(off_4E98A4);
    dword_756F0C = 0;
}

void sub_1AE6D0(Menu *menu)
{
    sub_75980(menu, 4);
    sub_773B0(menu->parent->parent, menu->parent);
    sub_196160();
    dword_756F0C = 0;
}

void sub_1AE700(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(6757), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(6762), -1, 0x20400, 0.0f, sub_1AE660, 0);
    sub_79D60(sub_3D7B0(6803), -1, 0x20400, 0.0f, sub_1AE6D0, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1AE7D0(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(6814), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(6762), -1, 0x20400, 0.0f, sub_1AE660, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1AE880(Menu *menu)
{
    sub_75980(menu, 4);
    sub_773B0(menu->parent->parent, menu->parent);
    sub_199CC0();
    dword_756F0C = 0;
}

void sub_1AE8B0(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(6758), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(6820), -1, 0x20400, 0.0f, sub_1AE880, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1AE960(Menu *menu)
{
    sub_75980(menu, 4);
    sub_773B0(menu->parent->parent, menu->parent);
    sub_1CBA80();
    dword_756F0C = 0;
}

void sub_1AE990(Menu *menu)
{
    sub_75980(menu, 4);
    sub_773B0(menu->parent->parent, menu->parent);
    openScreen(off_4E95A4);
    dword_756F0C = 0;
}

void sub_1AEA00(Menu *menu)
{
    sub_75980(menu, 4);
    sub_773B0(menu->parent->parent, menu->parent);
    openScreen(off_4E9974);
    dword_756F0C = 0;
}

void sub_1AEA70(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(6792), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(6764), -1, 0x20400, 0.0f, sub_1AE960, 0);
    sub_79D60(sub_3D7B0(6808), -1, 0x20400, 0.0f, sub_1AE990, 0);
    sub_79D60(sub_3D7B0(6759), -1, 0x20400, 0.0f, sub_1AEA00, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1AEB60(Menu *menu)
{
    sub_75980(menu, 4);
    sub_773B0(menu->parent->parent, menu->parent);
    sub_1CBC30();
    dword_756F0C = 0;
}

void sub_1AEB90(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(310), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(6807), -1, 0x20400, 0.0f, sub_1AEB60, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1AEC40(Menu *menu)
{
    sub_75980(menu, 4);
    sub_773B0(menu->parent->parent, menu->parent);
    openScreen(off_4E92C4);
    dword_756F0C = 0;
}

void sub_1AECB0(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(6886), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(6807), -1, 0x20400, 0.0f, sub_1AEC40, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1AED60(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(6888), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(6807), -1, 0x20400, 0.0f, sub_1AEC40, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1AEE10(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(6890), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(6807), -1, 0x20400, 0.0f, sub_1AEC40, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1AEEC0(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(7162), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(6807), -1, 0x20400, 0.0f, sub_1AEC40, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1AEF70(Menu *menu)
{
    sub_75980(menu, 4);
    sub_773B0(menu->parent->parent, menu->parent);
    openScreen(off_4E94C4);
    dword_756F0C = 0;
}

void sub_1AEFE0(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(7164), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(7084), -1, 0x20400, 0.0f, sub_1AEF70, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1AF090(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(7166), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(7084), -1, 0x20400, 0.0f, sub_1AEF70, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1AF140(Menu *menu)
{
    sub_75980(menu, 4);
    sub_773B0(menu->parent->parent, menu->parent);
    sub_1961A0();
    dword_756F0C = 0;
}

void sub_1AF170(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(7168), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(7084), -1, 0x20400, 0.0f, sub_1AF140, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1AF220(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(7169), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(7084), -1, 0x20400, 0.0f, sub_1AEF70, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1AF2D0(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(7172), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(7084), -1, 0x20400, 0.0f, sub_1AEF70, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1AF380(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(7174), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(7084), -1, 0x20400, 0.0f, sub_1AEF70, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1AF430(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(7156), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(7084), -1, 0x20400, 0.0f, sub_1AEF70, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1AF4E0(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(7177), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(7084), -1, 0x20400, 0.0f, sub_1AEF70, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1AF590(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(7179), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(7084), -1, 0x20400, 0.0f, sub_1AD7C0, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1AF640(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(7181), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(7084), -1, 0x20400, 0.0f, sub_1AD7C0, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1AF6F0(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(7183), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(7084), -1, 0x20400, 0.0f, sub_1AD7C0, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

void sub_1AF7A0(Menu *menu)
{
    sub_75980(menu, 4);
    sub_773B0(menu->parent->parent, menu->parent);
    openScreen(off_52465C);
    dword_756F0C = 0;
}

void sub_1AF810(Menu *menu)
{
    sub_75980(menu, 4);
    sub_773B0(menu->parent->parent, menu->parent);
    openScreen(off_5245A8);
    dword_756F0C = 0;
}

/* go to a screen by its number: opens the screen, or the popup, that belongs to it */
void frontGoto(Menu *menu, int transition)
{
    switch (transition) {
    case 0: goScreen(off_4E92C4); break;
    case 1: goScreen(off_4E9634); break;
    case 2: goScreen(off_4E9564); break;
    case 3: goScreen(off_4E9D74); break;
    case 4: goScreen(off_4E9C54); break;
    case 5: goScreen(off_4E92E4); break;
    case 6: goScreen(off_4E9324); break;
    case 7: goScreen(off_4E9314); break;
    case 8: goScreen(off_4E9334); break;
    case 9: goScreen(off_4E9314); break;
    case 10: goScreen(off_4E93A4); break;
    case 11: goScreen(off_4E93B4); break;
    case 12: goScreen(off_4E9384); break;
    case 13: goScreen(off_4E94F4); break;
    case 14: goScreen(off_4E9234); break;
    case 15: goScreen(off_4E9354); break;
    case 16: goScreen(off_4E9364); break;
    case 17: goScreen(off_4E9344); break;
    case 18: goScreen(off_4E9574); break;
    case 19: goScreen(off_4E93C4); break;
    case 20: goScreen(dword_4E94E4); break;
    case 21: goScreen(off_4E93D4); break;
    case 22: goScreen(off_4E94C4); break;
    case 23: goScreen(off_4E9414); break;
    case 24: openPopup(menu, off_4E9DF4); break;
    case 25: goScreen(off_4E9434); break;
    case 26: goScreen(off_4E9444); break;
    case 27: goScreen(off_4E9454); break;
    case 28: goScreen(off_4E9474); break;
    case 29: goScreen(off_4E9484); break;
    case 30: goScreen(off_4E94B4); break;
    case 31: openPopup(menu, off_4E9E04); break;
    case 32: openPopup(menu, off_4E9E14); break;
    case 33: openPopup(menu, off_4E9E24); break;
    case 34: openPopup(menu, off_4E9E34); break;
    case 35: openPopup(menu, off_4E9E44); break;
    case 36: openPopup(menu, off_4E9E54); break;
    case 37: openPopup(menu, off_4E9E64); break;
    case 38: openPopup(menu, off_4E9E74); break;
    case 39: goScreen(off_4E9394); break;
    case 40: goScreen(off_4E94C4); break;
    case 41: goScreen(off_4E93E4); break;
    case 42: goScreen(off_4E9824); break;
    case 43: goScreen(off_4E9584); break;
    case 44: goScreen(off_4E9584); break;
    case 45: goScreen(off_4E9524); break;
    case 46: goScreen(off_4E9544); break;
    case 47: goScreen(off_4E98F4); break;
    case 48: goScreen(off_4E9534); break;
    case 49: goScreen(off_4E9824); break;
    case 50: goScreen(off_4E9554); break;
    case 51: goScreen(off_4E9584); break;
    case 52: goScreen(off_4E9584); break;
    case 53: goScreen(off_4E95C4); break;
    case 54: goScreen(off_4E95B4); break;
    case 55: goScreen(off_4E95D4); break;
    case 56: goScreen(off_4E99D4); break;
    case 57: goScreen(off_4E9614); break;
    case 58: goScreen(off_4E95F4); break;
    case 59: openPopup(menu, off_4E9E84); break;
    case 60: goScreen(off_4E9614); break;
    case 61: goScreen(off_4E9604); break;
    case 62: goScreen(off_4E9824); break;
    case 63: goScreen(off_4E99C4); break;
    case 64: goScreen(off_4E99D4); break;
    case 65: goScreen(off_4E9B54); break;
    case 66: goScreen(off_4E9704); break;
    case 67: sub_196050(menu); break;
    case 68: goScreen(off_4E9654); break;
    case 69: goScreen(off_4E9644); break;
    case 70: goScreen(off_4E9694); break;
    case 71: goScreen(off_4E9664); break;
    case 72: goScreen(off_4E9674); break;
    case 73: goScreen(off_4E9824); break;
    case 74: goScreen(off_4E9684); break;
    case 75: goScreen(off_4E9824); break;
    case 76: goScreen(off_4E9634); break;
    case 77: goScreen(off_4E96A4); break;
    case 78: goScreen(off_4E97E4); break;
    case 79: goScreen(off_4E96B4); break;
    case 80: goScreen(off_4E96D4); break;
    case 81: goScreen(off_4E96C4); break;
    case 82: goScreen(off_4E96E4); break;
    case 83: goScreen(off_4E97C4); break;
    case 84: goScreen(off_4E9614); break;
    case 85: goScreen(off_4E96D4); break;
    case 86: goScreen(off_4E96D4); break;
    case 87: openPopup(menu, off_4E9E94); break;
    case 88: openPopup(menu, off_4E9EA4); break;
    case 89: goScreen(off_4E96F4); break;
    case 90: goScreen(off_4E9714); break;
    case 91: openPopup(menu, off_4E9EB4); break;
    case 92: openPopup(menu, off_4E9EC4); break;
    case 93: openPopup(menu, off_4E9EC4); break;
    case 94: goScreen(off_4E97C4); break;
    case 95: goScreen(off_4E9724); break;
    case 96: goScreen(off_4E9734); break;
    case 97: goScreen(off_4E9744); break;
    case 98: goScreen(off_4E96D4); break;
    case 99: goScreen(off_4E9764); break;
    case 100: goScreen(off_4E96D4); break;
    case 101: goScreen(off_4E9774); break;
    case 102: goScreen(off_4E96D4); break;
    case 103: goScreen(off_4E9784); break;
    case 104: goScreen(off_4E96D4); break;
    case 105: openPopup(menu, off_4E9EE4); break;
    case 106: goScreen(off_4E97A4); break;
    case 107: goScreen(off_4E9794); break;
    case 108: openPopup(menu, off_4E9EF4); break;
    case 109: goScreen(off_5246AC); break;
    case 110: goScreen(off_4E97C4); break;
    case 111: goScreen(off_4E97D4); break;
    case 112: goScreen(off_4E8EA0); break;
    case 113: goScreen(off_4E97E4); break;
    case 114: goScreen(off_4E9A04); break;
    case 115: goScreen(off_4E99E4); break;
    case 116: goScreen(off_4E9894); break;
    case 117: goScreen(off_4E9834); break;
    case 118: goScreen(off_4E9844); break;
    case 119: goScreen(off_4E9854); break;
    case 120: goScreen(off_4E97C4); break;
    case 121: goScreen(off_4E9864); break;
    case 122: goScreen(off_4E9874); break;
    case 123: goScreen(off_4E9454); break;
    case 124: goScreen(off_4E9454); break;
    case 125: goScreen(off_4E92C4); break;
    case 126: goScreen(off_4E98A4); break;
    case 127: goScreen(off_4E98B4); break;
    case 128: goScreen(off_4E9934); break;
    case 129: goScreen(off_4E98E4); break;
    case 130: goScreen(off_4E9934); break;
    case 131: goScreen(off_4E9904); break;
    case 132: goScreen(off_4E9914); break;
    case 133: goScreen(off_4E9934); break;
    case 134: goScreen(off_4E98D4); break;
    case 135: goScreen(off_4E9924); break;
    case 136: goScreen(off_4E9944); break;
    case 137: goScreen(off_4E99D4); break;
    case 138: goScreen(off_4E9974); break;
    case 139: goScreen(off_4E9584); break;
    case 140: goScreen(off_4E92C4); break;
    case 141: goScreen(off_4E92C4); break;
    case 142: goScreen(off_4E9824); break;
    case 143: goScreen(off_4E9CC4); break;
    case 144: sub_79C00(dword_7613E4); break;
    case 145: goScreen(off_4E99A4); break;
    case 146: goScreen(off_4E99C4); break;
    case 147: goScreen(off_4E99F4); break;
    case 148: goScreen(off_4E9614); break;
    case 149: goScreen(off_4E9A14); break;
    case 150: goScreen(off_4E9A24); break;
    case 151: goScreen(off_4E92C4); break;
    case 152: goScreen(off_4E92C4); break;
    case 153: sub_389B0(menu); break;
    case 154: goScreen(off_4E9A64); break;
    case 155: goScreen(off_4E9A74); break;
    case 156: goScreen(off_4E9A74); break;
    case 157: goScreen(off_4E9A84); break;
    case 158: goScreen(off_4E9A94); break;
    case 159: goScreen(off_4E9AA4); break;
    case 160: goScreen(off_4E9AB4); break;
    case 161: goScreen(off_52465C); break;
    case 162: goScreen(off_4E9344); break;
    case 163: goScreen(off_4E9AD4); break;
    case 164: goScreen(off_4E9AE4); break;
    case 165: goScreen(off_4E9AF4); break;
    case 166: goScreen(off_4E95F4); break;
    case 167: goScreen(off_4E9B04); break;
    case 168: goScreen(off_4E9B14); break;
    case 169: goScreen(off_4E9B24); break;
    case 170: goScreen(off_4E9B34); break;
    case 171: goScreen(off_4E9B44); break;
    case 172: sub_1A08B0(menu); break;
    case 173: goScreen(off_4E9B54); break;
    case 174: goScreen(off_4E9B64); break;
    case 175: goScreen(off_4E9B74); break;
    case 176: goScreen(off_4E9B84); break;
    case 177: goScreen(off_4E9B94); break;
    case 178: goScreen(off_4E9BA4); break;
    case 179: goScreen(off_4E9BB4); break;
    case 180: openPopup(menu, off_4E9F04); break;
    case 181: openPopup(menu, off_4E9F14); break;
    case 182: goScreen(off_4E9BC4); break;
    case 183: openPopup(menu, off_4E9F24); break;
    case 184: openPopup(menu, off_4E9F34); break;
    case 185: openPopup(menu, off_4E9F44); break;
    case 186: goScreen(off_4E9BD4); break;
    case 187: goScreen(off_4E9BE4); break;
    case 188: goScreen(off_4E9BE4); break;
    case 189: goScreen(off_4E9BF4); break;
    case 190: goScreen(off_4E9C04); break;
    case 191: openPopup(menu, off_4E9F54); break;
    case 192: openPopup(menu, off_4E9F64); break;
    case 193: openPopup(menu, off_4E9F74); break;
    case 194: openPopup(menu, off_4E9F84); break;
    case 195: goScreen(off_4E9C14); break;
    case 196: goScreen(off_4E9C24); break;
    case 197: goScreen(off_4E9C34); break;
    case 198: goScreen(off_4E9C44); break;
    case 199: openPopup(menu, off_4E9F94); break;
    case 200: openPopup(menu, off_4E9FA4); break;
    case 201: openPopup(menu, off_4E9FB4); break;
    case 202: openPopup(menu, off_4E9FC4); break;
    case 203: openPopup(menu, off_4E9FD4); break;
    case 204: openPopup(menu, off_4E9FE4); break;
    case 205: openPopup(menu, off_4E9FF4); break;
    case 206: openPopup(menu, off_4EA004); break;
    case 207: openPopup(menu, off_4EA014); break;
    case 208: openPopup(menu, off_4EA024); break;
    case 209: openPopup(menu, off_4EA034); break;
    case 210: openPopup(menu, off_4EA044); break;
    case 211: goScreen(off_4E9C74); break;
    case 212: goScreen(off_4E9C94); break;
    case 213: goScreen(off_4E9A34); break;
    case 214: goScreen(off_4E9CB4); break;
    case 215: goScreen(off_4E9CC4); break;
    case 216: goScreen(off_4E9CE4); break;
    case 217: goScreen(off_4E9CF4); break;
    case 218: goScreen(off_4E9D04); break;
    case 219: goScreen(off_4E9D14); break;
    case 220: goScreen(off_4E9D54); break;
    case 221: sub_1A1490(menu); break;
    case 222: goScreen(off_4E9D64); break;
    case 223: goScreen(off_4E9D84); break;
    case 224: goScreen(off_4E9D94); break;
    case 225: goScreen(off_4E9DA4); break;
    case 226: goScreen(off_4E9DB4); break;
    case 227: goScreen(off_4E9DC4); break;
    case 228: goScreen(off_4E9DD4); break;
    case 229: goScreen(off_4E9DE4); break;
    }
}

void sub_1AF880(Menu *menu)
{
    sub_75B70(0, 0, 60.0f, 0, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(668), -1, 0x20C04, 2.0f, 0, 0);
    sub_79D60(sub_3D7B0(6923), -1, 0x20400, 0.0f, sub_1AF7A0, 0);
    sub_79D60(sub_3D7B0(7084), -1, 0x20400, 0.0f, sub_1AF810, 0);
    sub_795F0();
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_771D0(dword_7BB1E8);
    sub_75E70();
}

/* like sub_1B1D50 with another heading. Only the menu at 0x4E92D4 has it, and nothing names that one */
void sub_1B1CE0(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(3745), 45.0f, debugNull, sub_1B2430);
    sub_71B10(1, 2.5f, 1, 1);
    debugNull(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1B1D50(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(3742), 45.0f, debugNull, sub_1B2430);
    sub_71B10(1, 2.5f, 1, 1);
    debugNull(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1B1DC0(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(6901), 60.0f, sub_389B0, sub_1B2430);
    sub_71B10(1, 2.5f, 1, 1);
    sub_389B0(menu);
    sub_79D60(sub_3D7B0(3749), 13, 0x33E04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1B1E60(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(6899), 60.0f, sub_389B0, sub_1B2430);
    sub_71B10(1, 2.5f, 1, 1);
    sub_389B0(menu);
    sub_79D60(sub_3D7B0(3749), 15, 0x33E04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1B1F00(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(6903), 80.0f, debugNull, sub_1B1FE0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(6907), 17, 0x33C06, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    debugNull(menu);
    sub_78540();
    debugNull(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6807), 0, 0);
    sub_75E70();
}

void sub_1B1FE0(Menu *menu)
{
    openScreen(off_4E92C4);
}

void sub_1B2030(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(6905), 80.0f, debugNull, sub_1B1FE0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(6908), 21, 0x33C06, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    debugNull(menu);
    sub_78540();
    debugNull(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6807), 0, 0);
    sub_75E70();
}

void sub_1B2110(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(7077), 60.0f, debugNull, sub_1B2430);
    sub_71B10(1, 2.5f, 1, 1);
    debugNull(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1B2180(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(7079), 60.0f, debugNull, sub_1B2430);
    sub_71B10(1, 2.5f, 1, 1);
    debugNull(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1B21F0(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(7080), 60.0f, debugNull, sub_1B2430);
    sub_71B10(1, 2.5f, 1, 1);
    debugNull(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1B2260(Menu *menu)
{
    openScreen(off_4E9814);
}

void sub_1B22B0(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(7078), 60.0f, debugNull, sub_1B2260);
    sub_71B10(1, 2.5f, 1, 1);
    sub_79D60(sub_3D7B0(7081), 32, 0x33004, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_78540();
    menu->flags |= 0x100;
    sub_780E0(40.0f, 0);
    debugNull(menu);
    sub_781A0();
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(6810), 0, 0);
    sub_74A00(1, sub_3D7B0(6807), 0, 0);
    sub_74A00(3, sub_3D7B0(7082), 0, 0);
    sub_75E70();
}

void sub_1B23C0(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(663), 60.0f, debugNull, sub_1B2430);
    sub_71B10(1, 2.5f, 1, 1);
    debugNull(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

/* no sound: a request with number -1 (guess: placeholder of the screen definitions) */
void sub_1B2430(void)
{
    SoundRequest sound;
    sub_45390(&sound);
    sound.id = -1;
    sub_45820(&sound);
}

void sub_1B2460(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(662), 60.0f, debugNull, sub_1B2430);
    sub_71B10(1, 2.5f, 1, 1);
    debugNull(menu);
    sub_79D60(0, 39, 0x1004, 20.0f, 0, debugNull);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1B24F0(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(678), 60.0f, debugNull, sub_1B2430);
    sub_71B10(1, 2.5f, 1, 1);
    debugNull(menu);
    sub_79D60(0, 41, 0x1004, 20.0f, 0, debugNull);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1B2580(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(673), 80.0f, debugNull, sub_1B2430);
    sub_71B10(1, 2.5f, 1, 1);
    sub_197260(menu);
    debugNull(menu);
    sub_79D60(sub_3D7B0(666), 44, 0x33006, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_79D60(0, 45, 4100, 50.0f, 0, debugNull);
    sub_79D60(sub_3D7B0(675), 46, 0x33C04, 0.0f, 0, 0);
    sub_7D480(0x20400, 0.0f);
    sub_75400(menu);
    menu->unk68 = 75.0f;
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}

void sub_1B2680(Menu *menu)
{
    if (menu->item == 52)
        openScreen(off_4E92C4);
}

void sub_1B26E0(Menu *menu)
{
    sub_75B70(0, sub_3D7B0(667), 80.0f, sub_1B2680, 0);
    sub_71B10(1, 2.5f, 1, 1);
    sub_197260(menu);
    sub_795F0();
    debugNull(menu);
    sub_795F0();
    sub_78540();
    sub_79D60(sub_3D7B0(674), 52, 0x2B000, 0.0f, 0, 0);
    sub_7D480(0x20000, 0.0f);
    sub_75400(menu);
    menu->unk68 = 60.0f;
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_74A00(0, sub_3D7B0(7084), 0, 0);
    sub_75E70();
}

void sub_1B27B0(Menu *menu)
{
    sub_75B70(0x2000, sub_3D7B0(6909), 60.0f, debugNull, sub_1B2430);
    sub_71B10(1, 2.5f, 1, 1);
    debugNull(menu);
    sub_70F30(menu);
    sub_75400(menu);
    sub_77140(dword_7BB1E8);
    sub_77190(dword_7BB1E8);
    sub_75E70();
}
