# Bugs

Catalog of bugs in the Arcturus game and launcher source, with their status. **Fixed** bugs are corrected in `src/`; each fix site is marked in the source with the bug's identifier. **Open** bugs are not yet corrected. All paths are repo-relative; game asset paths are relative to `data/data/`.


## RSA cutscenes, tokenizer, dialogue text and diary

| ID | Bug | Status |
| --- | --- | --- |
| BUG-RSA-001 | record text longer than 1024 bytes overflows the stack | Fixed |
| BUG-RSA-002 | the loader does not NUL-terminate the record text | Fixed |
| BUG-RSA-003 | no read is checked | Fixed |
| BUG-RSA-004 | the `.jp` sidecar is used without checking it opened or has enough lines | Fixed |
| BUG-RSA-005 | a record whose key is below the current tick stops the whole schedule | Fixed |
| BUG-RSA-006 | records past the end tick are silently dropped | Open. Requires changing RSA cutscene scheduling/end-tick semantics; unverified against shipped cutscene timing. |
| BUG-RSA-007 | sidecar line pairs can fall out of step | Open. Depends on external .jp sidecar file alignment rather than a self-contained code bug. |
| BUG-RSA-008 | a sidecar substitution can change command words and ids | Open. Depends on external .jp sidecar content; changing substitution rules risks breaking existing translated lines. |
| BUG-RSA-009 | a bad channel id gives only error popups | Open. Requires deciding fallback channel behavior across cutscene scripts; deferred. |
| BUG-RSA-010 | a word longer than 1024 bytes overflows the tokenizer buffer | Fixed |
| BUG-RSA-011 | a `"` inside an unquoted word throws away the start of the word | Fixed |
| BUG-RSA-012 | `//` inside a word ends the line | Fixed |
| BUG-RSA-013 | `dirpad` with 5 or an out-of-range value uses an uninitialised angle | Fixed |
| BUG-RSA-014 | a `<%…%>` tag longer than 256 bytes overflows the stack | Fixed |
| BUG-RSA-015 | misspelled strings | Fixed |
| BUG-RSA-016 | a lone lead byte or `&` at the end of the text | Fixed |
| BUG-RSA-018 | `ear` is drawn like `monologue`, and style 3 can never be used | Fixed |
| BUG-RSA-019 | a record with zero words crashes | Fixed |
| BUG-RSA-020 | `CTokenizer::operator[]` returns a slot past the end after its error | Fixed |
| BUG-RSA-021 | `sysex crowd` with a bad position repeats its popup forever | Fixed |
| BUG-RSA-023 | `header` does not check its caption slot | Open. Unconfirmed in practice; no fix needed unless a conflicting caption case is reproduced. |
| BUG-RSA-024 | write-back does not check that the map actor exists | Fixed |
| BUG-RSA-025 | the `sysex effect` NULL popup names the wrong command | Fixed |
| BUG-RSA-026 | `shadow off` is read with `atoi` | Fixed |
| BUG-RSA-027 | `sysex headerflick` reads its own name as the count | Fixed |
| BUG-RSA-028 | `sysex header` does not check its slot number | Fixed |
| BUG-RSA-029 | `setactspeed 0` makes the animation divide by zero | Fixed |
| BUG-RSA-030 | `darkscreen` clamps its level after cutting it to a byte | Fixed |
| BUG-RSA-031 | `LoadMessages` does not check that the message file opened, and frees its buffer with scalar `delete` | Fixed |
| BUG-RSA-032 | `GetTag` returns a string built from an uninitialised buffer for an invalid tag index | Fixed |
| BUG-RSA-033 | the dialogue word-wrap lookahead tests a signed `char` for a DBCS lead byte, so the test never fires, and the skip can run past the end of the text | Fixed |
| BUG-RSA-034 | the field and cutscene message box draws a missing portrait through a NULL pointer (battle copy checks it) | Fixed. Claude NEW-RSA-001. 9 shipped cutscene records name a portrait that is not in the archives, and the BUG-RSA-011 fix makes three more played lines use a sentence as the portrait name. DirectDraw renderer only. |
| BUG-RSA-035 | the word-wrap lookahead at the end of the text leaves out the last character, so a last word one character too wide is not wrapped | Open. Claude NEW-RSA-002. Cosmetic. |
| BUG-DIARY-001 | an unknown `<%keyword%>` writes just before the diary scrap array | Fixed |

## Save system

| ID | Bug | Status |
| --- | --- | --- |
| BUG-SAVE-001 | 1000 bytes of uninitialised memory in every save | Fixed |
| BUG-SAVE-002 | fixed 0x28-byte name fields copy past the string | Fixed |
| BUG-SAVE-003 | script variables are saved as 16-bit unsigned | Open. Changing saved script variable width from 16-bit to 32-bit would break compatibility with existing save files. |
| BUG-SAVE-004 | item counts above 255 wrap, and stash counts above 127 load negative | Fixed |
| BUG-SAVE-005 | diary and flag bytes load sign-extended | Fixed |
| BUG-SAVE-006 | the loader trusts the variable count and the version | Fixed |
| BUG-SAVE-007 | the `index.sav` record copies the map name into a 20-byte buffer | Fixed |
| BUG-SAVE-008 | two saves in the same second share one pair of files | Fixed |
| BUG-SAVE-009 | a failed load is not reported to the caller | Fixed |
| BUG-SAVE-010 | the play-time clock treats every month as 31 days | Fixed |
| BUG-SAVE-011 | the `.sav` and `.srs` writers do not check that the file opened | Fixed |
| BUG-SAVE-012 | the save writer has two unchecked size limits | Fixed |
| BUG-SAVE-013 | a new game does not clear the storage | Fixed |
| BUG-SAVE-014 | the tactics buffer in the save writer is half the size it is filled to | Fixed |
| BUG-SAVE-015 | the save file path overflows an 80-byte stack buffer once the folder path is long enough, so a 6-digit save number can h | Fixed |
| BUG-SAVE-016 | `CSession::NewGame` clears the two 256-entry diary tables 1024 entries deep | Fixed |

## Audio, start-up and debug

| ID | Bug | Status |
| --- | --- | --- |
| BUG-AUD-001 | `CWave` leaks the file buffer on a malformed `.wav` | Fixed |
| BUG-AUD-002 | A failed sound buffer is recorded as loaded and played through a NULL pointer | Fixed |
| BUG-AUD-003 | playing a sound whose file is missing reads through a NULL pointer | Fixed |
| BUG-AUD-004 | `CWave::LoadFile` trusts the file size and the chunk lengths in the file, so a truncated or malformed `.wav` reads past the buffer | Open. Claude NEW-AUD-001. Malformed files only; no shipped file reaches it. |
| BUG-START-001 | the executable's folder is computed and then thrown away | Fixed |
| BUG-START-002 | the top-level registry key is closed before the open is checked | Fixed |
| BUG-START-003 | a quoted command line without a closing quote | Fixed |
| BUG-START-004 | 30 `CArcturusFrame` members are set by neither the constructor nor `Begin`, and `m_weather` and `m_fxMode` are read every frame before anything writes them | Fixed |
| BUG-DBG-001 | the assert dialog frees memory it gave to the clipboard | Fixed |

## Graphics and windowing

| ID | Bug | Status |
| --- | --- | --- |
| BUG-GFX-001 | surface `Lock` failures are not handled | Open. Requires pervasive DirectDraw surface-lock error handling across the renderer. |
| BUG-GFX-002 | `CDispBmp` blends in 565 on a 555 screen | Open. Needs a 555/565 pixel-format blending rewrite in the DirectDraw bitmap blitter. |
| BUG-GFX-003 | text width counts highlight markup | Open. Requires updating text measurement and wrapping across UI callers. |
| BUG-GFX-004 | `0042E9C0` returns 10 or 1000 for out-of-range depth | Open. Needs verification of depth-sorting callers that rely on the sentinel return values. |
| BUG-GFX-005 | `.spr` frames are read into a 64 KB stack buffer without a size check | Fixed |
| BUG-GFX-006 | texture formats depend on the driver listing DXT after RGB | Open. Requires reworking Direct3D texture format selection and driver enumeration. |
| BUG-GFX-007 | `WM_ACTIVATE` compares the whole `wParam` with 1 | Fixed |
| BUG-GFX-008 | lost surfaces are restored only in the intro movie | Open. Requires full DirectDraw lost-surface recovery across every frame and texture resource. |
| BUG-GFX-009 | windowed mode only works on a 16-bit desktop | Open. Requires a major DirectDraw/Direct3D renderer change to support 32-bit windowed mode. |
| BUG-GFX-010 | the message pump drops the message found by its loop test | Fixed |
| BUG-GFX-011 | a failed AVI open leaves the stream and buffers allocated | Fixed |
| BUG-GFX-012 | the AVI copy does not check the movie size | Fixed |
| BUG-GFX-013 | the base 2D-actor draw leaves two words of its sprite records unset | Open. Needs verification across 2D-actor sprite draw callers before altering record fields. |
| BUG-GFX-014 | a device without usable modes stays the driver's current device after it is freed | Open. Requires reworking Direct3D device enumeration fallback logic. |
| BUG-GFX-015 | the driver callback leaks DirectDraw and Direct3D when memory runs out | Open. Out-of-memory leak during DirectDraw/Direct3D driver enumeration; deferred. |
| BUG-GFX-016 | device set-up goes on with no device after most failures | Open. Requires restructuring graphics device initialization and error-exit paths. |
| BUG-GFX-017 | run type 3 of the picture decoder blends against a stale background | Open. Needs verification of run-type-3 picture assets before changing decoder blending. |
| BUG-GFX-018 | fog is set in W units without a projection matrix, so modern drivers draw none | Open. Requires adding a projection matrix or switching fog equations across the 3D renderer. |
| BUG-GFX-019 | the cursor square uses cell (0, 0) as "no cell" | Fixed |
| BUG-GFX-020 | the clipped bitmap path tests and clamps the wrong way | Open. Clipped bitmap blitter path needs testing against in-game clipped UI elements. |
| BUG-GFX-021 | destroying a texture from the second list erases with the first list's iterator | Fixed |
| BUG-GFX-022 | LoadTexture stores the file name in a leftover local | Fixed |
| BUG-GFX-023 | `CRC::DrawSky` does not fix up the vertical texture-wrap seam | Fixed |
| BUG-GFX-024 | `CVector::Normalize` divides by zero for a zero-length vector, so zero-area faces give smooth-shaded models NaN normals and darken their corners | Fixed. Claude NEW-GFX-001. Visible on shipped models; a fix changes their lighting. |

## User interface and input

| ID | Bug | Status |
| --- | --- | --- |
| BUG-UI-001 | the bench overflow check tests the party size | Fixed |
| BUG-UI-002 | the shop and library parsers read past the end of the file | Fixed |
| BUG-UI-003 | the menu row insert and replace do not check that the menu or row exists | Fixed |
| BUG-UI-004 | the battle-number advance after a minus sign is read out of the digit table | Fixed |
| BUG-UI-005 | the mouse cursor animation never advances | Fixed |
| BUG-UI-006 | the last field cursor leaves a depth hole in the field menu | Fixed |
| BUG-UI-007 | the scroll bar clamp tests the old position | Fixed |
| BUG-UI-008 | the vertical scroll bar thumb hover tests y against the bar's x | Fixed |
| BUG-UI-009 | the spin box's right arrow only answers on its upper half | Fixed |
| BUG-UI-010 | casting from the magic or skill page checks and pays the cost of the wrong spell | Fixed |
| BUG-UI-011 | a custom desktop skin with a long file name overflows a 40-byte name, and a saved skin number past the skins still in the folder indexes past the skin list | Fixed. Claude NEW-UI-001. Depends on the player's own skin files. |
| BUG-INPUT-001 | the game-pad button mask uses `i + 1` instead of `1 << i` | Fixed |
| BUG-INPUT-002 | mouse interaction range is measured on the screen, not in the world | Open. Reverted: world-distance reach check broke normal mouse click interactions; needs further tuning. |
| BUG-INPUT-003 | input recording and playback have no length check | Open. Affects only the unused/debug input-recording subsystem; deferred. |
| BUG-INPUT-004 | the recording frame index advances once per controller | Open. Affects only the unused/debug input-recording subsystem; deferred. |
| BUG-INPUT-005 | the recording file functions do not check their input | Open. Affects only the unused/debug input-recording subsystem; deferred. |
| BUG-INPUT-006 | a failed mouse set-up leads to a call through a null device | Fixed |

## Items

| ID | Bug | Status |
| --- | --- | --- |
| BUG-ITEM-001 | upgrade levels apply only the lowest matching block | Open. Requires changing item-upgrade application order and reapplying diary upgrades on save load; deferred. |
| BUG-ITEM-002 | a shop entry with an unknown item key reads item −1 | Fixed |
| BUG-ITEM-003 | the CD and DVD builds never select a weapon-specific attack animation | Fixed |
| BUG-ITEM-004 | a level block without `#param` leaves the eleventh override uninitialised | Fixed |
| BUG-ITEM-005 | an item type outside 0-14 writes through an unset pointer | Fixed |
| BUG-ITEM-006 | one link kind for two linked skills or spells | Open. Requires extending item data structures with a second link-kind field across callers. |
| BUG-ITEM-007 | the item loader shares the monster loader's parsing faults | Fixed |
| BUG-ITEM-008 | an `#item` without `#end` leaves unset pointers in `m_items` | Open. Claude NEW-ITEM-001. Bad data only. |
| BUG-ITEM-009 | item records start with garbage, so an `#item` without `#type`, `#price` or `#param` gets random values | Open. Claude NEW-ITEM-002. Bad data only. |
| BUG-ITEM-010 | unknown item keys from `FindKey` are used as −1 by field and battle `dropitem`, `#key` in an `if`, cutscene `getitem` and the battle-set `item` drop | Open. Claude NEW-ITEM-003. Bad data only. |

## Skills

| ID | Bug | Status |
| --- | --- | --- |
| BUG-SKILL-001 | forgetting an unknown skill clears C+0x54 | Fixed |
| BUG-SKILL-002 | skill damage reads a party flag for enemy targets | Fixed |
| BUG-SKILL-003 | `GetSkillTypeInfo` returns a record for a bad index | Fixed |
| BUG-SKILL-004 | `#key` copies into a 4-byte field without a length check | Fixed |
| BUG-SKILL-005 | the two passes read lines of different lengths | Fixed |
| BUG-SKILL-006 | tag lines are read without checking their word count | Fixed |
| BUG-SKILL-007 | tags after the last `#end` write past the array | Fixed |
| BUG-SKILL-008 | skill `0x1F` takes the sine of an angle in degrees | Fixed |
| BUG-SKILL-009 | skill `0xBB` measures its step with the target's own z | Fixed |
| BUG-SKILL-010 | skills `0x4B`, `0x9A` and `0x9D` never end their object | Fixed |
| BUG-SKILL-011 | the skill damage spread only ever lowers the damage | Fixed |
| BUG-SKILL-012 | the enemy level boost is worked out but not applied to skill damage | Fixed |
| BUG-SKILL-013 | skills `0x87` and `0x91` test the element of enemy 0, not of the target | Fixed |
| BUG-SKILL-014 | the HP test of skill `0x86` is always true | Fixed |
| BUG-SKILL-015 | the healing skills restore a share of the current HP, not of the maximum | Fixed |
| BUG-SKILL-016 | the money stolen back by skill `0x7C` is never capped at 999999 | Fixed |
| BUG-SKILL-017 | skills `0x87`, `0x8A` and `0x8B` read the wrong slot | Fixed |
| BUG-SKILL-018 | skills `0xAC` and `0xAE` give an enemy a negative speed | Fixed |
| BUG-SKILL-019 | the stolen-gold message gives the whole stolen amount as dropped | Fixed |
| BUG-SKILL-020 | skills 0x2E, 0x38, 0x49 and 0xAC change speed without calling `UpdateBattleSpeeds`, so the turn gauge keeps the old speed until something else refreshes it | Fixed |
| BUG-SKILL-021 | area skills test the caster's aimed-at fighter for "downed", not the fighter being hit, the skill copy of BUG-BATTLE-024 | Fixed |

## Session and characters

| ID | Bug | Status |
| --- | --- | --- |
| BUG-SESSION-001 | HP regeneration scaled by max MP | Fixed |
| BUG-SESSION-002 | current MP is clamped before the 포츈메일 max-MP change | Fixed |
| BUG-SESSION-003 | `_playerData.scr` magic and skills all go to character 0 | Fixed |
| BUG-SESSION-004 | splash victims show the main hit's number and take a roll against the main target | Fixed |
| BUG-SESSION-005 | the Footman's hammer key is misspelled in the 2001 builds | Fixed |
| BUG-SESSION-006 | the second crown-of-thorns test uses a swapped key in the 2001 builds | Fixed |

## Field and field scripts

| ID | Bug | Status |
| --- | --- | --- |
| BUG-FIELD-001 | the player turns faster one way than the other | Fixed |
| BUG-FIELD-002 | followers pick the wrong head-turn frame | Fixed |
| BUG-FIELD-003 | a party reorder during a `moveto` fade overwrites the arrival position | Fixed |
| BUG-FIELD-004 | placed actors are never lifted onto models above them (party members stuck in the ground) | Fixed |
| BUG-FIELD-005 | a zone push-back can be jumped over or cancelled by a party reorder | Open. Requires reworking field zone push-back and party-reorder interaction; deferred. |
| BUG-FIELD-006 | script labels are found by substring, so some map objects run another object's handler | Open (won't fix). Shipped scripts in every release rely on partial matching (e.g. the three `valkenswaard_3f` chests have doubled prefixes, and `tynie`'s stream uses a shorter name); even exact-first matching would break `phila_dungeon04`'s `나가기` exit, whose own label is an empty stub that only works by hitting `오른쪽나가기::Enter`. |
| BUG-FIELD-007 | a click on the compass ring always plays the click sound | Fixed |
| BUG-FIELD-008 | the `choose` menu scan can run past the end of the script | Fixed |
| BUG-FIELD-009 | placing the party leaks the trail records | Fixed |
| BUG-FIELD-010 | `else` after a taken `if` leaves its entry on the if stack | Fixed |
| BUG-FIELD-011 | `dirpad 5` and unknown directions use an unset angle | Fixed |
| BUG-FIELD-012 | `setspr` with four words reads a fifth | Fixed |
| BUG-FIELD-013 | `getitem` with an unknown key indexes item -1 | Fixed |
| BUG-FIELD-014 | `effect quake` with three words reads the time from word 4 | Fixed |
| BUG-FIELD-015 | field `activate` wakes the script's own actor | Fixed |
| BUG-FIELD-016 | `setfog` checks the range after dividing by 100 | Fixed |
| BUG-FIELD-017 | `darkscreen` clamps the level after storing it in a byte | Fixed |
| BUG-FIELD-018 | `choose` with more than 10 options writes past `m_choiceText[10]` | Open. Claude NEW-FIELD-001. Bad data only; the largest shipped menu has exactly 10 options. |
| BUG-FIELD-019 | the `RunScript` skips for `if`, `else` and `break` do not stop at the end of the script, so a script missing `endif`, `endchoose` or `end` reads past the lines | Open. Claude NEW-FIELD-002. Bad data only. |
| BUG-FIELD-020 | a bare `addangle` reads the missing word through `operator[]`, which shows two error boxes | Open. Claude NEW-FIELD-003. `ghelna.scr` (`ghelna_field02::Enter`) has one; the camera still turns by 0. |
| BUG-FIELD-021 | `moveaccel` to the point an actor already stands on divides by zero, so the actor gets a NaN position and never finishes the move | Open. Claude NEW-FLOAT-001. No shipped case found. |
| BUG-FIELD-022 | unknown character names from `FindCharacter` are used as `m_chars[-1]` in field `%who`, `copyplayer`, `averageexp`, `addmagic`, `addskill`, battle `addmagic`, `addskill`, `intrudeplayer`, `IntrudePlayer`, and the `setparty` and `#name` start data | Open. Claude NEW-LOOKUP-001, character part. Bad data only. |
| BUG-FIELD-023 | a sprite name without `.` makes `replace(find("."))` throw and end the game, in the RSW actors, and the battle, field and cutscene `setspr` | Open. Claude NEW-LOOKUP-002. Bad data only. |
| BUG-FIELD-024 | the field and battle expression tokenizers copy a word into `char buf[80]` without a bound | Open. Claude NEW-LOOKUP-003. Bad data only; the longest shipped word is 32 bytes. |

## Battle

| ID | Bug | Status |
| --- | --- | --- |
| BUG-BATTLE-001 | the full-gauge critical is thrown away | Fixed |
| BUG-BATTLE-002 | the adaptable-armour barrier cap tests the wrong stat | Fixed |
| BUG-BATTLE-003 | `move2` sends a party member to the wrong point | Fixed |
| BUG-BATTLE-004 | the summoned Juggler hits enemies for 10 instead of 3 | Fixed |
| BUG-BATTLE-005 | the results screen never announces new skills for three tables | Fixed (char-id-vs-level switch fixed; the two duplicate level-1 entries are left as shipped because the intended levels are unknown) |
| BUG-BATTLE-006 | surgical gloves are checked on the wrong caster when an enemy heals | Fixed |
| BUG-BATTLE-007 | the target list offers enemies that are already dead, and orders keep a raw pointer to them | Fixed (fading 0x2750 and gone 0x2760 enemies are excluded from the target picker; mid-walk order handling is kept as shipped) |
| BUG-BATTLE-008 | a hit on an enemy that is already dying restarts its death animation | Open. Reverted: later hits on a dying enemy, including double hits, are kept as shipped, and enough of them remove the enemy at once. The knock-out message `0x2739` still does not restart a death already under way. |
| BUG-BATTLE-009 | mirrored RGBA sprite layers ignore the battle actor's width scale | Fixed |
| BUG-BATTLE-010 | an enemy walking into skill range never gives up | Fixed |
| BUG-BATTLE-011 | PainLoid's skill 8 plays but does nothing | Fixed |
| BUG-BATTLE-012 | VegetableMan drops every skill order | Fixed |
| BUG-BATTLE-013 | Poltergeist's skill 0x2B freezes it | Fixed |
| BUG-BATTLE-014 | Three monster skill states loop their animation and never end | Fixed |
| BUG-BATTLE-015 | Nosferatu's skill 0x33 skips its approach and caption | Fixed |
| BUG-BATTLE-016 | Leviathan's skill 0x5E plays the wrong animation | Fixed |
| BUG-BATTLE-017 | Grandeur turns 11 degrees on every hit | Fixed |
| BUG-BATTLE-018 | Bandit skill approaches play the attack animation | Fixed |
| BUG-BATTLE-019 | Gargoyle counts each knock-out twice | Fixed |
| BUG-BATTLE-020 | Celine's arrows always look like short-bow arrows | Fixed |
| BUG-BATTLE-021 | A mistyped item name makes the cheese muffin fly as an orange | Fixed |
| BUG-BATTLE-022 | the Juggler keeps its attack pose while it steps away | Fixed |
| BUG-BATTLE-023 | an area item gets the x coordinate twice | Fixed |
| BUG-BATTLE-024 | the spell's dead-target check looks at the caster's target, not at the fighter being hit | Fixed |
| BUG-BATTLE-025 | forgetting an unknown spell clears the battle gauge | Fixed |
| BUG-BATTLE-026 | the weakest-spell search never finds an enemy spell | Fixed |
| BUG-BATTLE-027 | Death Penalty kills its target again on every frame and awards its EXP and gold each time | Fixed |
| BUG-BATTLE-028 | enemy damage to the party falls as the enemy's level rises above the target's | Fixed |
| BUG-BATTLE-029 | the MVP guard in the enemy hit handler always passes, so a re-hit on a dying enemy takes the MVP | Fixed |
| BUG-BATTLE-030 | an MVP stop with a one-member party divides by zero and crashes | Fixed |
| BUG-BATTLE-031 | a turn that opens in the same frame as the last kill leaves an empty target list, and Attack crashes | Fixed |
| BUG-BATTLE-032 | two field enemies that touch the player in the same frame save the battle music as the field music | Fixed |
| BUG-BATTLE-033 | a freeze or knock-down that follows lethal spell damage overwrites the dying state, so a 0 HP enemy stays targetable and | Fixed |
| BUG-BATTLE-034 | the Stone Earring adds the whole battle EXP on the shared and MVP stops | Fixed |
| BUG-BATTLE-035 | the skill-learned notice draws an unset text buffer | Fixed |
| BUG-BATTLE-036 | battle set lines past the table sizes write past the arrays | Fixed |
| BUG-BATTLE-037 | random enemies can fill more than the 6 enemy slots | Fixed |
| BUG-BATTLE-038 | battle drops are stored at the drop line's index, not at the count | Fixed |
| BUG-BATTLE-039 | the second screen wipe tests the first wipe's timer | Fixed |
| BUG-BATTLE-040 | a split hit that empties BP exactly loses its second part | Fixed |
| BUG-BATTLE-041 | the party's heavy-hit stun guard reads the record of the character whose id equals the battle slot | Fixed |
| BUG-BATTLE-042 | releasing the party's hold tests a constant instead of the hold state | Fixed |
| BUG-BATTLE-043 | Celine's dash 0x2766 ends in the lift 0x2754, so her finisher 0x2767 never runs | Fixed |
| BUG-BATTLE-044 | `MagicDamage` reads a party flag for enemy targets | Fixed |
| BUG-BATTLE-045 | fighters get stuck on multi-box models and blocked tiles during battle movement | Fixed |
| BUG-BATTLE-046 | the battle-start leap bypasses walk-grid and model collision, trapping fighters on podiums or bridges | Fixed |
| BUG-BEV-001 | `warp` reads its coordinates from the wrong words | Fixed |
| BUG-BEV-002 | `sysex quake` word counts are off by one | Fixed |
| BUG-BEV-003 | `sysex crowd` reads a fixed-slot time from a missing word | Fixed |
| BUG-BEV-004 | `%who` with an unknown name uses character −1 | Fixed |
| BUG-BEV-005 | `#key` and `@itemnumber` with an unknown item use item −1 | Fixed |
| BUG-BEV-006 | writing `@alldead` reports the wrong name | Fixed |
| BUG-BEV-007 | `getitem` with an unknown item uses item −1 | Fixed |
| BUG-BEV-008 | a blank line inside a skipped `if` block | Fixed |
| BUG-BEV-009 | an `if` with a taken branch and an `else` never pops the if stack | Fixed |
| BUG-BEV-010 | `stateheal` with an invalid state id still runs | Fixed |
| BUG-BEV-011 | `intrudeplayer` goes on after its full-party error | Fixed |
| BUG-AI-001 | the party heal target is ranked by enemy HP | Fixed |
| BUG-AI-002 | fleeing enemies stand still | Fixed |
| BUG-AI-003 | enemy support choice reads records by slot number | Fixed |
| BUG-AI-004 | enemy attack choice does not exclude area skills | Fixed |

## Camera, models, world map and cutscene actors

| ID | Bug | Status |
| --- | --- | --- |
| BUG-CAM-001 | the explicit look-at point is clamped on the max side only | Fixed |
| BUG-CAM-002 | the distance and pitch steps compare an integer gap | Fixed |
| BUG-CAM-003 | exiting the F5 overview camera near map edges zooms to the 150-unit clamp and snaps to the party | Fixed |
| BUG-MODEL-001 | an unknown action is created instead of reported | Fixed |
| BUG-MODEL-002 | the RSM screen-vertex buffer has no bound | Fixed |
| BUG-MODEL-003 | effect texture wrap only fixes the first vertex | Fixed |
| BUG-MODEL-004 | the 3dmodel shadow is projected with the model matrix | Open. 3D model shadow projection matrix fix needs visual verification on field maps; deferred. |
| BUG-MODEL-005 | the flat shadow mesh writes past its triangle | Fixed |
| BUG-MACRO-001 | the head-turn frame wraps the angle gap by 180 instead of 360 | Fixed |
| BUG-WMAP-001 | the location loader has no bound on the 300 records | Fixed |
| BUG-WMAP-002 | `addworldmappoint` checks neither for a full list nor for duplicates | Fixed |
| BUG-WMAP-003 | the map screen divides by zero when no location is visible | Fixed |
| BUG-WMAP-004 | leaving the map screen does not call `C3dFrame::End` | Fixed |

## Resources and file formats

| ID | Bug | Status |
| --- | --- | --- |
| BUG-RES-001 | act sprite indices are checked against 999, not the frame count | Fixed |
| BUG-RES-002 | ground textures go into a fixed global table without bounds checks | Fixed |
| BUG-RES-003 | smooth model lighting overflows two 1000-entry static tables | Fixed |
| BUG-RES-004 | a model node whose parent or root is missing crashes the loader | Fixed |
| BUG-RES-005 | RSM 1.1 faces lose their two-sided flag | Fixed |
| BUG-RES-006 | RSM smooth lighting has no bound on its 3000-entry tables | Fixed |
| BUG-RES-007 | RSM node-matrix identity test truncates to an integer | Fixed |
| BUG-RES-008 | rotation keys drop the RSM node scale | Fixed |
| BUG-RES-009 | a book whose file is missing is read anyway | Fixed |
| BUG-RES-010 | files opened for writing are never closed | Fixed |
| BUG-RES-011 | a frame before the first key reads the element before the key array | Fixed |
| BUG-RES-012 | slerp between two equal keys divides zero by zero | Fixed |
| BUG-RES-013 | a read of 0 bytes at the end of a memory file fails | Fixed |
| BUG-RES-014 | a scrap name without a closing `>` reads past the last word | Fixed |
| BUG-RES-015 | the scrap text assumes CR LF line ends | Fixed |
| BUG-RES-016 | `UnmountAll` frees the last archive twice | Fixed |
| BUG-RES-017 | an empty PAK leaks its stream | Fixed |
| BUG-RES-018 | `VfsOpen` copies the path into a 128-byte buffer without a length check | Fixed |
| BUG-RES-019 | `VfsScanf` writes numbers and strings without a length limit | Open. VfsScanf output buffer length limits require caller API changes; deferred. |
| BUG-RES-020 | `FindName` builds a string from a null pointer when the resource is not loaded | Fixed |
| BUG-RES-021 | `Get` loads through a null pointer for an unknown extension | Fixed |
| BUG-RES-022 | an `.act` whose `.spr` is missing crashes the loader | Fixed |
| BUG-RES-023 | a bad alpha picture leaks the colour picture | Fixed |
| BUG-RES-024 | each RLE row is built in a 2048-byte stack buffer without a bound check | Fixed |
| BUG-RES-025 | an unknown green mask leaves the pixel colour uninitialised | Fixed |
| BUG-RES-026 | the alpha buffer is sized from the alpha picture but filled with the colour picture's size | Fixed |
| BUG-RES-027 | 24-bit pictures whose width is not a multiple of 4 are read skewed | Fixed |
| BUG-RES-028 | 565 conversion drops the lowest green bit | Fixed |
| BUG-RES-029 | a corrupt RSX node leaks memory | Fixed |
| BUG-RES-030 | the RSX loader never checks the magic or the version | Fixed |
| BUG-RES-031 | a book file too big to allocate crashes the reader | Fixed |
| BUG-RES-032 | every book read leaks the whole file buffer | Fixed |
| BUG-RES-033 | the script key lookup tests the global map against the world map's end | Fixed |
| BUG-RES-034 | `CDataFile::Open` builds the path in `char path[80]` without a check | Open. Claude NEW-RES-001. Bad data only; the longest shipped path is 74 bytes. |
| BUG-RES-035 | the bitmap run-length loops read one byte past the picture | Open. Claude NEW-RES-002. The byte is never used. |
| BUG-RES-036 | 3D enemy `.rma` action tables: `GetModelName` is called before `IsDefined` and does not check the action, and a negative `#action` passes the unsigned size test | Open. Claude NEW-RMA-001. Bad data only. |
| BUG-RES-037 | `MonsterTypeInfo()` leaves its numbers unset, so an unknown monster gets garbage stats, and the monster and item diary writes take index −1 for an unknown name | Open. Claude NEW-RES-003, remainder of BUG-MONSTER-001. The debug script `test-battle.scr` names three monsters that `monster.txt` does not have. |
| BUG-MAGIC-001 | `GetMagicTypeInfo` returns a record for a bad index | Fixed |
| BUG-MAGIC-002 | `#key` copies into a 4-byte field without a length check | Fixed |
| BUG-MAGIC-003 | the two passes read lines of different lengths | Fixed |
| BUG-MAGIC-004 | tag lines are read without checking their word count | Fixed |
| BUG-MAGIC-005 | tags after the last `#end` write past the array | Fixed |
| BUG-MONSTER-001 | `GetMonsterTypeInfo` returns a record for a bad index | Fixed |
| BUG-MONSTER-002 | diary lines lose their last letter in a file with LF line ends | Fixed |
| BUG-MONSTER-003 | tag lines are read without checking their word count | Fixed |
| BUG-MONSTER-004 | tags after the last `#end` write past the array | Fixed |
| BUG-MONSTER-005 | the two passes read lines of different lengths | Fixed |

## Title screen

| ID | Bug | Status |
| --- | --- | --- |
| BUG-TITLE-001 | the title's quit dialog scales the mouse x twice | Fixed |
| BUG-TITLE-002 | a click beside or below the menu chooses the highlighted entry | Fixed |
| BUG-TITLE-003 | leaving the load window does not restart the title music | Fixed |

## Memory management

| ID | Bug | Status |
| --- | --- | --- |
| BUG-MEM-001 | arrays allocated with `new[]` are freed with scalar `delete` (`ui_pane.cpp`, `worldmap.cpp`) | Fixed |

## Launchers (`src/Arcturus/`)

| ID | Bug | Status |
| --- | --- | --- |
| BUG-LNCH-001 | `Bmp_Load` checks the BMP signature by comparing two string literals, so the header is never checked | Fixed |
| BUG-LNCH-002 | the hardware dialog copies the display-driver name into `deviceName[0x28]` without a bound, and a name of 52 characters or more overwrites `useCompressedTexture` | Fixed. Claude NEW-LNCH-001. |
| BUG-LNCH-003 | `ButtonObj::Expand` searches for `%` from the front again after each replacement, so a `%` in the install folder name loops forever | Fixed. Claude NEW-LNCH-002. |
| BUG-LNCH-004 | `Stream_Open` copies the launcher path into `char local[128]` without a bound, so a launcher path of 128 characters or more overruns the stack at start-up | Fixed. Claude NEW-LNCH-003. |

## Fan-translation data

The 2018 English fan translation by Helly_ ships its own `.rsa` files and book texts. Some of them have faults in the data itself: channel names with spaces, lines over 1024 bytes, missing terminators, text that is not in the encoding the game expects, or translated `<%keyword%>` tags that are not in `diary/scraps.txt`. These are data faults, not faults in the game code, so they have no bug identifier and are not changed here. The engine-side crashes and memory corruption that malformed files could trigger are covered by BUG-RSA-001, BUG-RSA-002, BUG-RSA-010, BUG-RSA-014, BUG-RSA-016 and BUG-DIARY-001, which are fixed in a way that leaves the retail data unaffected.
