# Original behaviour kept on purpose

| Where | What |
|---|---|
| packet type 25 (network game) | sends the x coordinate three times instead of x, y, z |
| 0x3080B0 `mapItemFree` | loops for ever if the item is already on the free list |
| 0x151DA0 `matOrtho` | m[14] is near / (far - near), although m[10] is 2 / (near - far): fits neither the Direct3D nor the OpenGL form. The code matches; that it was a mistake is our reading |
| 0x1E4A10 | saves the flag 0x100 into a byte (+0x0A of an objective), where it is lost: after a restore `sub_1E49C0` always gets 0 |
| 0x654E0 | recovering armour is capped at the maximum only when health, not armour, is above the maximum |
| 0x9EF60 | when an emitter cannot be created, the same definition is tried again, so the last definitions are never reached |
| 0x3367A0 | an undo step of the map maker keeps nearly the whole map, changed or not |
| 0x12B5D0 | resets the index of the next casing to 0; the script functions for the last casing then address entry 199. Whether a script ever asks at that moment is not known |
| 0x337410, 0x64F20 | without effect: clears only the first 4 bytes of a new undo step (all fields are set afterwards); writes the "no time" text twice |
| 0x2073C0 | tests `!g_gameFlags & 0x40`, which is never true (the negation gives 0 or 1), so the code behind it never runs |
| 0x209FD0 | passes a rotation that is never set to `propCreate` |
| 0x21B6D0 | x and z of a direction are the same product; that a sine and a cosine were meant is a guess |
| 0x1B68F0, 0x1BC650 | both loops of the first use one counter, so the outer one runs once; the second looks at 69 of the 70 items |
| 0xAEAE0 | one counter serves both the lifts and the nodes of a lift, so lifts are skipped and the loop might never end; whether any level triggers that is not known |
| 0x2964A0 | adds the distance from a plane along its normal instead of subtracting it; that a projection onto the plane was meant is a guess |
| 0x11A930 | does not start its texture index again, so the coordinates go to the wrong place from the fifth drop on; all callers pass 4 |
| 0x322060, 0x3220E0, 0x323220 | fill local lists that nothing reads |
| 0x1B9D30 | leaves out the last item group (0x75A024 is the number of the last one), so its entry is not set; whether that is ever seen is not known |
| 0x323330 | goes on after the action that moved into the place of one it removed, so that one is neither removed nor renumbered; the last loop of 0x322D40 is reported to do the same |
| 0x2740F0 `sub_2740F0` | clears 40 of the 80 bytes of a group's target list when it gets a new record; the other five targets keep their old values |
| 0x2B0320 `sub_2B0320` | when the character goes to a temporary path node in mode 1, it reads the index of `g_pathTempNodes[-1 - 8350]`, far before the table, instead of that of the node; not known whether a character ever has such a node there |
| 0x2B24E0 `sub_2B24E0` | asks twice in a row whether two characters are enemies |
| 0x1C7F0 | in the piece above the fade the colours of the upper and the lower edge are exchanged: the call at 0x1CCF9 passes `left, right, c0, c1`, every other call the two upper colours first |
| 0x1EDE0 | for the targets -3 and -4 the texture is never set: the stack slot of the parameter, so the target number itself, is passed as a pointer (jump table at 0x1EF98) |
| 0x35AFE0 | a pick-up rebuilt from the message keeps kind 0, so the test for kind 0x40 right after it always fails and it is never taken |
| 0xBB850 | for the character types 70 and 100 the direction of the hit is not set for the prop, and the loop over the props of the room ends there |
| 0xB9DC0 | compares the amount of the damage, not its type, with 23 |
| 0xB76B0 | a test without effect (`if (a == b) b = a;`) |
| 0x3163D0 | can return a tile that has no link of the requested kind |
| 0x65040 | the text for the time 0 is written and then cleared |
| 0x1296A0 | tests the flags of the new pane when it throws out the hole of an old one |
| 0x298BA0 | y of the thrown-back direction has the opposite sign to x and z; whether that was meant is not known |
| 0x1A08C0, 0x1A1E90 | overwrite the list of recipients on each pass, so only the last other member stays in it |
| 0x19F4A0 | for choice 9 the format "ss" gets one text only |
| 0x289410, 0x2895A0 | test the z of a vector whose z is never set (0x289290 leaves it out) |
| 0x294520 | shakes the view of the first player for every player in range |
| 0x27EFB0 | tests a flag and does the same in both branches |
| 0x240120 | uses a prop without testing it for 0 |
| 0xD8A00 | the count of the items is never set back between players (0xD8AD7-0xD8B01), although 0xD8B10 stores each player's list from 0 |
| 0x371ED0 | only the division of x is guarded against a tiny distance (0x371F2C) |
| 0x1C7340 and others | see the NONMATCHING comments; not yet confirmed quirks |
| 0x379730 | returns a path that was never set when no path has the name: at 0x37979F it loads two words of its own stack that nothing wrote |
| 0xB6430 | reads the pick-up definition at the end even when it is 0 |
| 0xC1950 | writes the default time into the rule that all pick-ups of the kind share |
| 0x59320 | track kind 2 without packing: the key is read at frame * 12 without skipping the place in front of the keys; with w the keys are 16 bytes and still 12 apart |
| 0x6D7A0 | both rooms of a door are looked up from the same path node, so the branch for two different rooms cannot run |
| 0x2B7750 | asks the same question twice, so request 4 is never made |
| 0x1B3DF0 | cases 12 and 13 use text 590, that of case 11, although their entries in the list are 591 and 592 |
| 0x1B2FF0 | heads the group opened by text 572 with text 567 |
| 0x17D1D0 | works out a reciprocal length and never uses it |
| 0x1CF640 | writes the entry in front of the first when the room is not in the list |
| 0x229C90 | looks at the kind of the prop, not at the pane it is given |
| 0x22DC60 | reads fields of the second player in the common part of the record |
| 0x11A600 | multiplies the alpha of a new drop by `snow` twice, as 0x11A100 does |
| 0xC4FB0 | copies an unset direction when nothing is near |
| 0xC8EC0 | the wrap of the angle runs until it is 360 or above |
| 0xCB450 | case 1 tests the prop for 0 and then uses it without a test |
| 0x2A2290, 0x2A2590 | set the weights with a memset of 1, so each starts at 0x01010101 and the adjustments hardly matter |
| 0x2A1010 | tests abs(angle) > -35, which is always true |
| 0x2BD620 | uses the two counts of the sphere the other way round than 0x2BD480; the only sphere is 8 by 8 |
| 0x2BB020 | divides the sum of 484 points by 576 |
| 0x2F8DE0 | adds the level to a running height, so levels above the second are tested too high |
| 0x17AEE0 | takes y of a point from another bone entry than x and z |
| 0x35D150 | compares a register with itself in a chain of state comparisons |
| 0x1F6660 | draws the props of 0x75BD90 twice |
| 0x1EB4F0 | overwrites the target that states 2 and 3 have just worked out |
| 0x777E0 | uses the rectangle of the upper scroll arrow for the lower one |
| 0x73870 | tests the dead zone of the stick without a sign, so the slow-down applies in every position |
| 0x7D1B0 | stores its third argument and then overwrites it with 0 |
| 0xF9B10 | calls 0x1ED50(-6) twice in a row |
| 0x5CEF0 | in the branch without blending an added turn is multiplied into a quaternion that is neither set nor used |
| 0x5BC20, 0x5A360 | an animation with flags 1 and 0x200 is silently not started while another one is blended in; 0x5BC20 has then already changed a speed of the object in one game mode |
| 0x57DB0 | writes through a null record when the count is 0 or the table is full |
| 0x19CA10 | converts the opacity before it multiplies, so the text is invisible until alpha reaches 1 |
| 0x19AF20 | sets the width of the place column from the last place shown, not from the row's own |
| 0x198E20 | ignores the result of 0x69640 |
| 0x108780 | damps a spin for every piece although there are 8 spins: from the ninth piece on it changes a speed |
| 0x28AAA0 | returns after a part that is gone, so the parts behind it stand still for a tick |
| 0x28DA10 | hides a part by writing 0.01 to elements 0, 1, 2, 4 and 8, not to the diagonal |
| 0x1DAAB0 | multiplies by a height difference of 0 in the collision of two worms |
| 0x9CE00 | a flagged pick-up node whose number is not found writes through null plus 4 |
| 0x82070 | limits only one coordinate for each call when both are outside the screen |
| 0x3006C0 | copies 192 bytes of a 180-byte action and 144 of a 140-byte group, so what lies behind them goes into the map file |
| 0x2FA150 | scales the y of a tile by 5 and the z by 6, 0x331E50 the reverse |
| 0x338B10 | asks for each unit whether the first unit of the level has a name, not the unit itself |
| 0x33B750 | the test and the use of a random neighbour draw a new random number each time, up to five for one node, so the node tested is not the one taken |
| 0x33B5D0, 0x33B040, 0x33A890 | a condition or result without a record, or an unknown verb, would be read through a null pointer |
| 0x237500 | reads 0xBC of a 180-byte ActionDef, which is the kind of the next one |
| 0x3092E0, 0x3096A0 | take the height of a mark on the map from the width of a cell |
| 0x317D70 | tests for item 67 twice in a row |
| 0x315E50 | works out a colour that nobody uses |
| 0x317780 | has !flags & 4, which is always 0 |
| 0xFA640 | turns its square by a fixed angle of 0, so products with 0 are still worked out |
| 0xF9450 | tests the address of an array element for null |
| 0x341F30 | an extra wave is only used when its part is below 0, which never happens |
| 0x338E90 | a prop of another kind means a call through a 0 next to the table |
| 0x339230, 0x33A280, 0x33A2D0, 0x33A350 | use the prop without a test for 0 |
| 0x7D6D0 | computes x - 1.0f + 1.0f |
| 0x8D2C0 | sets the light of a gun flash without a score; no effect, both callers work it out themselves |
| 0x94FE0 | marks a prop as done before it looks at the prop's own light |
| 0x236070 | loads a parameter in case 1 and never uses it |
| 0x216190 | ignores its third parameter |
| 0x167540 | removes a rejected contact only at the head of the list |
| 0x167540, at 0x1675C7 | behind the head the link of the rejected contact is loaded and stored back into itself (the same address), so nothing is taken out; that the link of the contact before was meant is a guess |
| 0x16F4B0 | adds the last number of a range of sounds instead of the first: asks for 3298 or 3299, never for 3297 |
| 0x16E880 | divides the old density by the new one, so a body that is given a denser material becomes lighter |
| 0x97C00 | asks for pages for one matrix for each part but uses three times that: from 22 parts on it can write past its page |
| 0x310A20 | uses 0xFE000001 for a colour whose lowest bit is shifted out at once |
| 0x3111F0 | subtracts a height and adds it again |
| 0x2C3500 | works out the same faded colour twice |
| 0x229000 | is given a second argument that it never reads |
| 0x18E9E0 | does not use its third argument |
| 0x179130 | ignores the result of getTypeDef |
| 0x19FF60 | sends 10 bytes more than the size it works out the checksum for |
| 0x2998E0 | lowers the reach of the arms by 0.02 and sets it back to 1 at once, so it never fades; state 4 leads to state 10 even when neither animation was started |
| 0x28B780 | tests state != 12 inside state < 12 |
| 0x52DE0 | writes each point and depth to its own place but the normal always to the first |
| 0x529D0, 0x554C0 | divide by 0 when the two lines are parallel |
| 0x68830 | calls netIsClient() in stage 8 and ignores the result |
| 0xFCCB0 | moves the y of a texture corner by the difference in x |
| 0xEDCB0 | normalises a vector and never uses it |
| 0xEDD40 | case 36 works out its limit (0 or 1) again in each pass, so a second synchronous random number is drawn |
| 0xFED20 | tests for types 1, 3 and 4 after it has tested for type 5 |
| 0x82950 | case 41 passes two values with the types "s", where the others use "ss" |
| 0xAB6C0 | passes the prop itself as the list of textures |
| 0x814B0 | the first piece of a bar shorter than 8 pixels ends at length, not at start + length |
| 0xE81B0 | takes fabs of a comparison (d < 1.5) and of the prop's own offset, so nearly everybody is hit by the wave, also behind it |
| 0x22E7E0 | MAX(0, x--) in one expression: 0 becomes -1 and then 0 again |
| 0x13D090 | shows a total with the raw bonus but stores the bonus clamped to 0 |
| 0x22FD30 | scales a direction after its last use |
| 0x2D4AB0 | subtracts elapsed * 0.0f from an angle each tick |
| 0x34ED70 | reads the owner of a ragdoll without a test; without one the place it passes on is never set |
| 0x2AD3D0 | divides 1 by 0 when the ray has no x |
| 0x2AB550 | three of eight puffs of smoke start at points that are not the ends of the strips |
| 0x24DCC0 | pulls the x speed of flying wreckage towards 180 |
| 0x18B530 | adds something times 0.0 to the third spin |
| 0x24D3A0 | leaves the target unchanged when 'CZS2' is missing |
| 0x24C6E0 | a switch whose cases all give the same value |
| 0x31CB90 | has a case -1 in a loop that starts at 0 |
| 0x3644C0 | clamps a side with x + 1 < 0; without effect |
| 0x18DF30 | sets a direction and overwrites it before it is used |
| 0x4C560, 0x4E2F0 | never read one of their parameters |
| 0x345780 | tests its argument for 0 and then reads it anyway |
| 0x349600 | for a round radar x becomes the width; the x that was asked for is only kept at +0x28 |
| 0x21C2E0 | takes the place of the hit from record 5 of the players, the counter of the loop before |
| 0x207270 | clears 4 bytes of a record with a memset whose size is that of a pointer |
| 0x340470 | for models 2231 to 2236 sets +0x1DC to 0.6 of the health and overwrites it with the whole; for 2232 the kind of body too (1, then 7) |
| 0x33E2E0, 0x120C50 | multiply by 0.0: a height, and the blue that is added to the picture |
| 0x2CE710 | the light of the fourth corner is worked out with the width of the picture where the height is meant |
| 0x2CD7D0 | one of its texts (0x2CDCA9) is drawn also when only the width is wanted |
| 0x2CA650 | compares a counter from 0 to 15 with -100, which is never true |
| 0xF2B80 | fetches the hit of one ray a second time, after a test of the kind that is already known |
| 0x1E9CC0 | makes the same test of mode and number of players twice, one in the other |
| 0x189040 | multiplies by 0.5 and then by 2.0 |
| 0x18B790 | state 7 stores 9.8 and overwrites it soon after; it is used only in between |
| 0x26C7E0 | tests its projectile for 0, but without one it still reads address 0 and compares a distance that was never set |
| 0x386E0 | clears the second list with the size of the muted list, 1,280 bytes too many, and never clears the muted list |
| 0x37FD0 | empties the group instead of the attribute when ATTR is missing |
| 0x37E80 | reads up to 256 characters into 128 |
| 0x24950 | passes the device name where the argument types belong |
| 0x2EA20 | copies the larger of packet size and buffer size |
| 0x249C00 | allows a sixth turret in an array of five |
| 0x1B6E20 | uses the first clip size for the second type of rounds |
| 0x284A00 | tests a sign (-1, 0, 1) against 15, so it never makes its turn of 45 degrees |
| 0x1C0200 | passes a direction that is never set |
| 0x243130 | stores the attacker where its sister 0x243370 stores the weapon |
| 0x2ED7F0 | compares the place of the newest running text with the width of the text numbered by its place in the queue, not its own |
| 0x1F88E0 | takes the height of the fan's tip from the z of the turned offset instead of its y |
| 0x1FACF0 | makes the side vector of a beam as long as 1 only when its y is above 0.01, but y is always 0, so the width grows with the length |
| 0x1EB240 | health other than 1 grows a little and is then cut to 0.01 |
| 0x147330 | for the third button of a line it looks up the number of buttons (3) instead of the button |
| 0x14A280 | ends every line at the first line break of the whole text, so from the second line on the rest is drawn in one piece |
| 0x15B580 | writes the neighbours from list[1] on and reads them from list[0] on, which is never set |
| 0x13BF40, 0x13BFC0 | move the list with a length of 0: when one number runs out, it and all behind it vanish |
| 0x11DA00 | moves a sound only when its handle is below 0 |
| 0x35F60 | after refusing a player because no place is free, accepts the same player |
| 0x3AB20 | sends with one buffer and reports on another |
| 0x98590 | makes the transposed matrix of each bone and never uses it |
| 0x261DE0 | reads the word behind its list of four before testing the counter; harmless |
| 0x2D1910, 0x1E40D0, 0x1F74B0, 0x163F10, 0x148210, 0x20DA50, 0x3BAC0, 0x31320, 0x31120, 0x98F60, 0xD50E0, 0x11D990 | work something out, store it twice or pass it on without effect |
| 0x258CE0 | takes the part of the way for the z of the wall's direction (0x0C instead of 0x08), so whether he climbs depends on the wrong number |
| 0x3D440 | prints only TF: the banner is an argument of printf("TF", ...) |
| 0x39760 | ends a text of 400 bytes at +0x1EA of a record of 0x1A0 bytes, in the next friend's record |
| 0x3D060 | marks teams in an array of 5 and reads 16 |
| 0x2F2200 | with three tables draws two |
| 0x1E2B80 | always aims at the first target, 0x75BC10 is never written |
| 0x1476F0 | passes the number of buttons as the third button |
| 0x131450 | does nothing for controller 0 |
| 0x1E77E0 | has a case 3 that cannot be reached |
| 0x26B7A0 | asks twice for animation 2603, then starts 2594 |
| 0x2EC940, 0x135620, 0x13D4C0, 0x1409C0, 0x1BB5C0, 0x26A7A0, 0x240C50, 0x219CA0, 0x258F50, 0xD5EB0, 0x3FCF0 | work something out, set it twice or pass it on without effect |
| 0x1879B0 | when it skips a tick it returns a value it never set: the slot of its third parameter, so the owner's number |
| 0x1B6050 | reads a third start item from an array of two (the word at 0x8C of the mode) when there are three or more players |
| 0x184500 | gives up a slot it has just found, and may have freed, when that is the slot it started from, and returns -1 |
| 0x186990 | makes the y of a blended slope normal from the slope's z |
| 0x130700 | compares the right edge of a text with the left limit, so nearly every text that is too wide is squeezed |
| 0x35B40 | takes one rank more than was read (i > got), and reads words of up to 100 characters into 25 bytes |
| 0x1D0B0 | for an unknown format sets neither value; the format itself goes out as vertex format and as state |
| 0x32CCB0 | loads the models of the fixed tiles again each time, those of the tile sets only when missing |
| 0x31AAE0 | reads the copy of the light after freeing it |
| 0x2784D0, 0x32F740, 0x2E0A20, 0x13FC50, 0x12E3F0, 0x837C0, 0x44AC0, 0x2DCFD0 | work something out, ask twice or store it without effect |
| 0x277E00, 0x2E2D00, 0x1596F0, 0x8C620, 0x19B10 | never read one or two of their parameters |
| 0x1584B0 | solves the rows of a joint in steps, but the flag "done" is already 1 when the loop begins: no step is made and the first guess is the result |
| 0x160020 | sets an attacker that is not a character to 0, then asks whether its kind is 0x200: never true |
| 0x141A0 | begins with strand 1, although the code treats strand 0 separately |
| 0x1FD950 | compares the smaller limit of a wall in x and z with the result of `x > x`, always 0, in two places and in a loop |
| 0x1FFA70 | tests for 1.75 after everything above 0.5 is gone, and turns two vectors nobody reads |
| 0x2BDA00 | the strips above and below the picture end at half its width without adding x, and one point of the glow lacks x as well |
| 0x40FA0 | after a picture for a letter the text moves on by its height, not by the width it is drawn with |
| 0x2A0500 | has no case for the seat -1, so the character stays in state 0 |
| 0x240B0 | does nothing with one view unless its second parameter is set |
| 0x184850 | draws some props of levels 4 and 11 twice in a row; the third of its three passes does nothing |
| 0x121F50 | sends the colour of the waves through a float, which loses the lowest bits |
| 0x287860, 0x25D520, 0x185EB0, 0x40740 | without effect: a state set twice, the same number in both branches, a node worked out and overwritten, a parameter never read |
| 0x142D10 | makes its three random numbers only on some ticks and prints them on every tick, so in between it prints what lies on the stack |
| 0x13A400 | compares the z of the viewer with `!z` of the character, 0 or 1 |
| 0xE0750 | shakes the player with number `sub_356800(i)` and sets the strength in the player with number i |
| 0x2B8F90 | tests `!flags & 0x200000`, which never holds |
| 0x32D9F0 | tests number < 80 or number < 45; the second adds nothing |
| 0x32F8E0 | for a high tile one floor below it sets the alpha of the entry behind the last instead of that of the tile |
| 0x34B050 | takes the width of the texture for its height |
| 0x36B7A0 | keeps the length of the last 30 pictures but compares only the present one, as often as there are pictures in a second |
| 0x350EC0 | gives back the second half of its page, not its start |
| 0x1B2B80 | cuts 32 or more entries to 30, but keeps 31 |
| 0x830D0 | does not test whether the heap had room |
| 0x2B55D0 | reads the pick-up of its prop before it tests the prop |
| 0x141E30 | above 64.4 the goal of the scrolling is always -78.125, because the comparison is with the negative limit |
| 0x23930 | stores 60.06 for NTSC, but 60.0 for PAL, where it counts 50 pictures; what 0x4D1994 is for is open |
| 0x18F8E0, 0x18FA20, 0x167B0, 0x1899B0, 0x88EA0, 0x133AB0 | parameters never read, a product with 0.0, a file name, a result nobody reads |
| 0x9A7A0 | when the opening of a tile leaves out links (1 or 4 nodes), the pickup nodes are read behind the smaller number of links, so not where they begin in the file; their count is read at the right place |
| 0x85030 | on a mirrored tile the second vector of the 44-byte records is moved like a place (0x852E2), on a plain one only turned (0x83F80) |
| 0x486C0 | a line that has met one end of a cylinder but misses its side: returns 0, though the point is already stored (0x48DF9) |
| 0x145E40 | the black square behind the map ends at its height + 30 without the upper edge of the view (0x146292), which every other edge of the map adds; the texture 297 is asked for a second time and the answer dropped |
| 0x1555E0 | the offset of the menu screen (0x7BA184) is taken off the upper edge of the loading bar twice, off the lower one once (0x156240 to 0x15627B) |
| 0x1169C0 | takes the arc tangent of half the angle of view where the tangent would give the width |
| 0x114880, 0x115070 | the last entry of each of the five groups of marks (3, 7, 12, 14 and 18 of `dword_4E6160`; the groups are concluded from the entries no code names) is never chosen; the picture of entry 14 is shown all the same, by the like entry 15; the random count is one too small; for the two groups of two the number is drawn and has no effect. That it was a mistake is a guess, `& 3` in 0x115070 may have been meant so |
| 0x34C0F0 | the lower edge of the picture is x + height, not y + height |
| 0xA84F0 | tests x twice, the second time where z is expected |
| 0xD7D10 | leaves out entries with flag 0x1000 always: a random number of at most 2 is compared with 10 |
| 0x189AA0 | reads the clock three times for one swing of the picture: the part of a second, the whole seconds taken off and the odd or even second |
| 0xE5E60 | the colour of the sparks is put together without the mask 0xFF that the one of the ball has; the pitch is brought into its range and not used |
| 0x25A7F0 | the height of the point looked at comes from 0xBB8 in one branch (0x25AE4F) and from 0xBC0 in the other (0x25B30F) |
| 0x34CAA0 | the first of its three parameters is never read |
| 0x25A490 | the change of the field of view while zooming is taken from the same value twice, so it is always 0: `Player.unkFB8` only runs down, the branch that raises it is never taken |
| 0x251EF0 | when the target has no character (0x7C is 0) it goes on to the branch for characters and reads through that 0 |
| 0x257FB0 | for a cut-scene other than 16, 17, 18 and 23 the name of the prop is not set and is used all the same |
| 0xA8C40 | the distance between a prop and one below it is worked out from the difference in x and from z of the one less **y** of the other |
| 0x340900, 0x340970 | for an item that is not in their lists the part is -1: they read the record in front of the first part of the model and show those parts |
| 0x142D10 | the three numbers beside the frame round a target are drawn afresh only when `dword_7DE318 % 5` is below `dword_4E7944` (0x143A81); in the other pictures the function reads them from its own stack frame without having set them, so it shows what is left there. In the original nothing else in the function uses that place; ours does not match and shares it with another variable, so it may show other digits |
| 0x13FF70 | the widths that the names and values of the challenge are to fit in are taken as the smaller of the room and 0, so they are never above 0, and `sub_40A40` ignores such a width: long texts are not narrowed |
| 0x3544B0 | reads the switch `dword_76B130` before it copies the name of a player (0x354691) and does nothing with it |
| 0x36A20, 0x36D20 | copy 24 bytes for the number of a player from a local of 8: bytes 8 to 23 in the row of the ranking are what lies behind it on the stack |
| 0x232270 | an objective of kind 7 (a group of pick-ups) that another machine reports as done: when the list is empty, no pick-up of it fits, or the one that fits has neither of the flags 3, the prop stays 0; the event is raised with it and its flags at address 0x28 are read and written all the same (0x232A51, 0x232A83, 0x232A8A). Read in the original, not seen in a run; whether the game ever gets there is open |
| 0x26740 | when the first signature of saved content cannot be made (`sub_24F40` fails), it goes on to the second one and copies -1 bytes to address 0 (0x269BA) |
| 0x25FB70 | looks for the next character of the computer that may look (0x260342 to 0x26039C): when a player is the present one and none may, the search never ends, in the original too. Whether the game ever comes to it is not shown |
| 0x24F010 | puts the boss on the third key of a list that has two (route 9 of `dword_51B778`, list 0x51B2C8): 0x24F2EC to 0x24F31B read the first four words of the route's own step at 0x51B2E8 as a place and a heading. They are the whole numbers 1, 0, 1, 0, as floats next to 0, so he stands beside the origin, moved in x by `dword_78B604`. A build has to keep the step right behind the list. Read in the original; not seen in a run |
| FESL: 0x3C4BB0 | asks for the details of a game among its settings (calls 0x3BE100, not 0x3BE140) |
| FESL: 0x3C5540 | goes on with a game that is 0 behind its answer |
| FESL: 0x3B0E00 | sends the lower half of a number of 64 bits |
| FESL: 0x3B11B0 | fills an array of 32 pieces with as many as the server names, without a look at the limit |
| FESL: 0x3AA8D0 | never gives back the feedback service |
| FESL: 0x3B52D0 | goes on to state 3 also when XNetConnect failed |
| FESL: 0x3C7B90 | numbers a new advert with what the memory held |
| FESL: 0x3C8170 | loses the list when no socket can be made |
| FESL: 0x3C7660, 0x3C15C0 | ask whether a pointer is 0 and use it all the same |
| FESL: 0x3C0FE0 | the thread's function takes no argument, so it gives back no 4 bytes at its end |
| FESL: 0x3AC700 | reads ownerType and updateDate without their place in the list, and up to 32 letters of a date into 12 bytes |
| FESL: 0x3AD6C0, 0x3AD770 | the list by rating is asked for as TopNBlobDownloads, the one by downloads as TopNBlobRatings |
| FESL: 0x3B70B0 | writes "Send Transaction Failed" when the sending went well |
| FESL: 0x3AC2C0 | takes the size of a pointer for the size of the memory (4, at 0x3AC328) and counts without a sign (0x3AC362, 0x3AC3B6): a name of up to three letters fails, from four letters on there is no limit at all. The memory is not given back without a value (0x3AC2F4) or without room (0x3AC3B8). Read in the original; our function does not match yet |
| FESL: 0x3C2410 | reads what stands behind the signed part of a certificate with the end of a field INSIDE that part (0x3C2B51, set at 0x3C2557): the end lies in front of the place it begins at, so nothing ends that read. Read in the original; our function does not match yet |
| FESL: 0x3C1DC0 | stirs its chance numbers with the sum of 32 words of the stack from its own counter on (0x3C1E00 to 0x3C1E0C), so with whatever its callers left there |
| FESL: 0x3B9660 | sends INT-IP as a number, where 0x3B8C90 sends it as text, and tests the address with a sign (0x3B96C1, 0x3B96C3): from 128.0.0.0 on nothing is sent |
