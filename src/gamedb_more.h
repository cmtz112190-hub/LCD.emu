// Made by gendb.py from the Windows LCD.emu: Tiger, Konami, Tronica, Coleco, Nelsonic and Elektronika games.
#pragma once
#include "gamedb_types.h"

static const PadBind PAD_ktmnt[]={{12,0,2},{13,0,4},{14,0,1},{15,0,8},{4,2,1},{5,2,2},{9,1,8},{3,1,1}};
static const Action ACT_ktmnt[]={{"Left",0,1},{"Up",0,2},{"Down",0,4},{"Right",0,8},{"Game Select",1,1},{"Sound",1,2},{"Power Off",1,4},{"Power On / Start",1,8},{"Attack Left",2,1},{"Attack Right",2,2}};
static const PadBind PAD_ktmnt2[]={{12,1,4},{13,1,8},{14,1,2},{15,1,1},{4,2,1},{5,2,1},{0,2,1},{9,0,8},{3,0,2}};
static const Action ACT_ktmnt2[]={{"Power Off",0,1},{"In-game Pause",0,2},{"Sound",0,4},{"Power On / Start",0,8},{"Right",1,1},{"Left",1,2},{"Up",1,4},{"Down",1,8},{"Attack",2,1}};
static const PadBind PAD_ktmnt3[]={{12,0,2},{14,0,1},{13,1,2},{15,1,1},{4,2,8},{5,2,8},{0,2,8},{9,0,8},{3,0,4}};
static const Action ACT_ktmnt3[]={{"Left",0,1},{"Up",0,2},{"In-game Pause",0,4},{"Power On / Start",0,8},{"Right",1,1},{"Down",1,2},{"Power Off",1,4},{"Sound",1,8},{"Attack",2,8}};
static const PadBind PAD_kbucky[]={{12,0,1},{13,1,1},{4,0,2},{5,0,2},{0,0,2},{9,0,8},{3,0,4}};
static const Action ACT_kbucky[]={{"Up",0,1},{"Fire",0,2},{"In-game Pause",0,4},{"Power On / Start",0,8},{"Down",1,1},{"Power Off",1,4},{"Sound",1,8}};
static const PadBind PAD_trsrescue[]={{14,0,8},{15,0,1},{9,1,4},{3,1,2}};
static const Action ACT_trsrescue[]={{"Right",0,1},{"Left",0,8},{"Alarm",1,1},{"Game B",1,2},{"Game A",1,4},{"Time (clock)",1,8}};
static const PadBind PAD_trsgkeep[]={{12,1,2},{13,1,4},{14,1,8},{15,1,1},{9,2,4},{3,2,2}};
static const Action ACT_trsgkeep[]={{"Dive Right-Down",1,1},{"Dive Right-Up",1,2},{"Dive Left-Down",1,4},{"Dive Left-Up",1,8},{"Time",2,1},{"Game B",2,2},{"Game A",2,4},{"Alarm",2,8}};
static const PadBind PAD_tbatman[]={{12,0,4},{15,1,2},{13,2,2},{0,3,2},{2,3,1},{4,3,2},{5,3,2},{9,5,8},{3,4,1}};
static const Action ACT_tbatman[]={{"Up",0,4},{"Right",1,2},{"Down",2,2},{"Pick",3,1},{"Attack",3,2},{"Max Score",4,1},{"Power On / Start",5,8}};
static const PadBind PAD_kcontra[]={{14,0,1},{15,0,8},{4,1,8},{5,1,8},{0,1,8},{9,2,1},{3,1,1}};
static const Action ACT_kcontra[]={{"Left",0,1},{"Right",0,8},{"Game Select",1,1},{"Sound",1,2},{"Power Off",1,4},{"Shoot",1,8},{"Power On / Start",2,1}};
static const PadBind PAD_kgradius[]={{12,1,1},{13,1,2},{4,1,4},{5,1,4},{0,1,4},{9,0,1},{3,0,4}};
static const Action ACT_kgradius[]={{"Power On / Start",0,1},{"Power Off",0,2},{"Game Select",0,4},{"Sound",0,8},{"Up",1,1},{"Down",1,2},{"Fire",1,4}};
static const PadBind PAD_ktmntbb[]={{12,0,2},{13,0,4},{14,0,1},{15,0,8},{4,2,8},{5,2,8},{0,2,8},{9,1,8},{3,1,4}};
static const Action ACT_ktmntbb[]={{"Left",0,1},{"Up",0,2},{"Down",0,4},{"Right",0,8},{"Power Off",1,1},{"Sound",1,2},{"In-game Pause",1,4},{"Power On / Start",1,8},{"Shoot",2,8}};
static const PadBind PAD_tddragon[]={{12,0,4},{15,1,2},{14,1,4},{13,2,2},{2,3,1},{0,3,2},{4,3,1},{5,3,2},{9,5,8},{3,4,1}};
static const Action ACT_tddragon[]={{"Up",0,4},{"Right",1,2},{"Left",1,4},{"Down",2,2},{"Punch",3,1},{"Kick",3,2},{"Max Score",4,1},{"Power On / Start",5,8}};
static const PadBind PAD_cdkong[]={{14,1,32768},{15,1,2},{12,1,1},{13,1,4},{0,0,1}};
static const Action ACT_cdkong[]={{"Jump",0,1},{"Up",1,1},{"Right",1,2},{"Down",1,4},{"Left",1,32768}};
static const PadBind PAD_cgalaxn[]={{14,0,4},{15,0,8},{0,2,1},{7,3,1}};
static const Action ACT_cgalaxn[]={{"P2 Left",0,1},{"P2 Right",0,2},{"Left",0,4},{"Right",0,8},{"Fire",2,1},{"P2 Fire",3,1}};
static const PadBind PAD_cpacman[]={{14,1,8},{15,1,2},{12,1,1},{13,1,4}};
static const Action ACT_cpacman[]={{"Difficulty",0,1},{"Up",1,1},{"Right",1,2},{"Down",1,4},{"Left",1,8},{"P2 Up",2,1},{"P2 Right",2,2},{"P2 Down",2,4},{"P2 Left",2,8}};
static const PadBind PAD_cmspacmn[]={{14,2,8},{15,2,2},{12,2,1},{13,2,4}};
static const Action ACT_cmspacmn[]={{"Difficulty",0,1},{"P2 Up",1,1},{"P2 Right",1,2},{"P2 Down",1,4},{"P2 Left",1,8},{"Up",2,1},{"Right",2,2},{"Down",2,4},{"Left",2,8}};
static const PadBind PAD_ktopgun[]={{14,0,1},{12,0,2},{13,0,4},{15,0,8},{0,1,8},{4,1,8},{5,1,8},{9,2,1},{3,1,1}};
static const Action ACT_ktopgun[]={{"Left",0,1},{"Up",0,2},{"Down",0,4},{"Right",0,8},{"Game Select",1,1},{"Sound",1,2},{"Power Off",1,4},{"Fire",1,8},{"Power On / Start",2,1}};
static const PadBind PAD_ktopgun2[]={{14,0,1},{15,1,1},{12,0,2},{13,1,2},{0,0,2},{4,0,2},{5,0,2},{9,0,8},{3,0,4}};
static const Action ACT_ktopgun2[]={{"Left",0,1},{"Fire / Up-Stick",0,2},{"Pause / Select",0,4},{"Power On / Start",0,8},{"Right",1,1},{"Dive / Down-Stick",1,2},{"Power Off",1,4},{"Sound",1,8}};
static const PadBind PAD_tddragon2[]={{12,0,4},{14,1,4},{15,1,2},{13,2,2},{0,4,1},{2,4,2},{1,3,2},{9,6,8},{3,5,1}};
static const Action ACT_tddragon2[]={{"Jump",0,4},{"Right",1,2},{"Left",1,4},{"Down",2,2},{"Kick Right",3,2},{"Punch",4,1},{"Kick Left",4,2},{"Pause",5,1},{"Power On / Start",6,8}};
static const PadBind PAD_tddragon3[]={{12,0,4},{14,1,4},{15,1,2},{13,2,2},{0,4,1},{2,4,2},{1,3,2},{9,6,8},{3,5,1}};
static const Action ACT_tddragon3[]={{"Jump",0,4},{"Right",1,2},{"Left",1,4},{"Down/Pick",2,2},{"Punch",3,2},{"Throw",4,1},{"Kick",4,2},{"Select",5,1},{"Power On / Start",6,8}};
static const PadBind PAD_tgaiden[]={{12,0,4},{15,1,2},{14,1,4},{13,2,2},{2,3,1},{0,3,2},{4,3,1},{5,3,2},{9,5,8},{3,4,1}};
static const Action ACT_tgaiden[]={{"Up",0,4},{"Right",1,2},{"Left",1,4},{"Down",2,2},{"Sword",3,1},{"Jump",3,2},{"Max Score",4,1},{"Power On / Start",5,8}};
static const PadBind PAD_tgaiden3[]={{12,0,4},{15,1,2},{14,1,4},{13,2,2},{2,3,1},{0,3,2},{4,3,1},{5,3,2},{9,5,8},{3,4,1}};
static const Action ACT_tgaiden3[]={{"Up",0,4},{"Right",1,2},{"Left",1,4},{"Down",2,2},{"Sword",3,1},{"Jump",3,2},{"Max Score",4,1},{"Power On / Start",5,8}};
static const PadBind PAD_tgaunt[]={{12,0,4},{14,1,4},{15,1,2},{13,2,2},{2,0,1},{0,4,1},{1,3,2},{3,4,2},{9,6,8},{4,5,1}};
static const Action ACT_tgaunt[]={{"Pick",0,1},{"Up",0,4},{"Right",1,2},{"Left",1,4},{"Down",2,2},{"Bomb",3,2},{"Attack",4,1},{"Key",4,2},{"Select",5,1},{"Power On / Start",6,8},{"Pause",5,1}};
static const PadBind PAD_thalone[]={{12,0,4},{15,1,2},{14,1,4},{13,2,2},{1,3,2},{0,4,1},{2,4,2},{3,5,1},{9,6,8}};
static const Action ACT_thalone[]={{"Up",0,4},{"Right",1,2},{"Left",1,4},{"Down",2,2},{"Trap Right",3,2},{"Climb",4,1},{"Trap Left",4,2},{"Pause",5,1},{"Power On/Start",6,8}};
static const PadBind PAD_thalone2[]={{12,0,4},{15,1,2},{14,1,4},{13,2,2},{1,3,2},{0,4,1},{2,4,2},{3,5,1},{9,6,8}};
static const Action ACT_thalone2[]={{"Up",0,4},{"Right",1,2},{"Left",1,4},{"Down",2,2},{"Trap/Flash Right",3,2},{"Climb/Pick",4,1},{"Trap/Flash Left",4,2},{"Pause",5,1},{"Power On/Start",6,8}};
static const PadBind PAD_tjpark[]={{12,0,1},{0,0,4},{15,1,2},{14,1,4},{13,2,2},{2,3,2},{3,4,1},{9,5,8}};
static const Action ACT_tjpark[]={{"Jump/Climb",0,1},{"Swing/Power",0,4},{"Right",1,2},{"Left",1,4},{"Forward",2,2},{"Call",3,2},{"Pause",4,1},{"Power On/Start",5,8}};
static const PadBind PAD_tmkombat[]={{0,0,1},{12,0,4},{15,1,2},{14,1,4},{13,2,2},{1,3,2},{2,4,1},{3,4,2},{4,5,1},{9,6,8}};
static const Action ACT_tmkombat[]={{"Punch High",0,1},{"Up",0,4},{"Right",1,2},{"Left",1,4},{"Down",2,2},{"Kick High",3,2},{"Punch Low",4,1},{"Kick Low",4,2},{"Select",5,1},{"Power On/Start",6,8}};
static const PadBind PAD_tsfight2[]={{12,0,4},{15,1,2},{14,1,4},{13,2,2},{1,3,2},{0,4,1},{2,4,2},{3,5,1},{9,6,8}};
static const Action ACT_tsfight2[]={{"Up",0,4},{"Right",1,2},{"Left",1,4},{"Down",2,2},{"Kick Right",3,2},{"Punch/Special Move",4,1},{"Kick Left",4,2},{"Game",5,1},{"Power On/Start",6,8}};
static const PadBind PAD_tsjam[]={{12,0,4},{15,1,2},{14,1,4},{13,2,2},{0,3,2},{2,3,1},{4,3,1},{5,3,2},{9,5,8},{3,4,1}};
static const Action ACT_tsjam[]={{"Up",0,4},{"Right",1,2},{"Left",1,4},{"Down",2,2},{"Shoot",3,2},{"Pass",3,1},{"Max Score",4,1},{"Power On / Start",5,8}};
static const PadBind PAD_tsonic[]={{12,1,4},{14,2,4},{15,2,2},{13,3,2},{0,4,1},{2,4,1},{4,4,1},{5,4,1},{9,6,8},{3,5,1}};
static const Action ACT_tsonic[]={{"Up",1,4},{"Right",2,2},{"Down",3,2},{"Jump",4,2},{"Spin",4,1},{"Max Score",5,1},{"Power On / Start",6,8}};
static const PadBind PAD_tsonic2[]={{12,1,4},{14,2,4},{15,2,2},{13,3,2},{0,4,1},{2,4,1},{4,4,1},{5,4,1},{9,6,8},{3,5,1}};
static const Action ACT_tsonic2[]={{"Up",1,4},{"Right",2,2},{"Down",3,2},{"Jump",4,2},{"Spin",4,1},{"Max Score",5,1},{"Power On / Start",6,8}};
static const PadBind PAD_tbttf[]={{12,0,4},{15,1,2},{14,1,4},{13,2,2},{0,3,1},{2,3,2},{3,4,1},{9,5,8}};
static const Action ACT_tbttf[]={{"Repair",0,4},{"Right",1,2},{"Left",1,4},{"Brake",2,2},{"Accelerate",3,1},{"Rescue",3,2},{"Pause",4,1},{"Power On/Start",5,8}};
static const PadBind PAD_tgoldeye[]={{0,0,1},{12,0,4},{15,1,2},{14,1,4},{13,2,2},{1,3,2},{2,4,1},{3,4,2},{4,5,1},{9,6,8}};
static const Action ACT_tgoldeye[]={{"Kick",0,1},{"Up",0,4},{"Right",1,2},{"Left",1,4},{"Down",2,2},{"Q",3,2},{"Punch",4,1},{"Fire",4,2},{"Pause",5,1},{"Power On/Start",6,8}};
static const PadBind PAD_tbatfor[]={{0,0,1},{12,0,4},{15,1,2},{14,1,4},{13,2,2},{1,3,2},{2,4,1},{3,4,2},{4,5,1},{9,6,8}};
static const Action ACT_tbatfor[]={{"Grappling Gun",0,1},{"Up",0,4},{"Right",1,2},{"Left",1,4},{"Down",2,2},{"Help",3,2},{"Batarang",4,1},{"Thruster",4,2},{"Pause",5,1},{"Power On/Start",6,8}};
static const PadBind PAD_tstrider[]={{12,0,4},{15,1,2},{14,1,4},{13,2,2},{2,3,1},{0,3,2},{9,5,8},{3,4,1}};
static const Action ACT_tstrider[]={{"Up",0,4},{"Right",1,2},{"Left",1,4},{"Down",2,2},{"Sword",3,1},{"Jump",3,2},{"Max Score",4,1},{"Power On / Start",5,8}};
static const PadBind PAD_tinday[]={{12,0,1},{0,0,4},{15,1,2},{14,1,4},{13,2,2},{2,3,2},{3,4,1},{9,5,8}};
static const Action ACT_tinday[]={{"Shield",0,1},{"Fire",0,4},{"Right",1,2},{"Left",1,4},{"Alert",2,2},{"Velocity",3,2},{"Pause",4,1},{"Power On/Start",5,8}};
static const PadBind PAD_tmchammer[]={{2,0,1},{12,0,4},{1,1,1},{3,1,2},{0,2,2},{15,2,4},{14,3,4},{13,4,4},{4,5,4},{9,6,8}};
static const Action ACT_tmchammer[]={{"Leg Footwork Left",0,1},{"Arm Up",0,4},{"Leg Footwork Right",1,1},{"Leg Leaps Up/Jump",1,2},{"Leg Leaps Down",2,2},{"Arm Splits Right",2,4},{"Arm Splits Left",3,4},{"Arm Down",4,4},{"Mode",5,4},{"Power On/Start",6,8}};
static const PadBind PAD_tdennis[]={{12,0,4},{14,1,4},{15,1,2},{13,2,2},{2,0,1},{3,4,1},{0,3,2},{1,4,2},{9,6,8},{4,5,1}};
static const Action ACT_tdennis[]={{"Slingshot L",0,1},{"Up",0,4},{"Right",1,2},{"Left",1,4},{"Brake",2,2},{"Pick L",3,2},{"Slingshot R",4,1},{"Pick R",4,2},{"Pause",5,1},{"Power On / Start",6,8},{"Pause",5,1}};
static const PadBind PAD_tsimquest[]={{12,0,4},{15,1,2},{14,1,4},{13,2,2},{0,3,2},{3,4,1},{1,4,2},{4,4,2},{5,5,1},{9,6,8}};
static const Action ACT_tsimquest[]={{"Whip Up",0,4},{"Right",1,2},{"Left",1,4},{"Whip Down",2,2},{"Sword",3,2},{"Jump Up",4,1},{"Jump Right",4,2},{"Max Score",5,1},{"Power On / Start",6,8}};
static const PadBind PAD_tnmarebc[]={{12,0,4},{15,1,2},{14,1,4},{13,2,2},{0,3,1},{3,4,1},{9,6,8},{3,5,1}};
static const Action ACT_tnmarebc[]={{"Up",0,4},{"Right",1,2},{"Left",1,4},{"Down",2,2},{"Button1",3,1},{"Pause",4,1},{"Power On/Start",6,8}};
static const PadBind PAD_trockteer[]={{12,0,4},{14,1,4},{15,1,2},{13,2,2},{3,4,1},{2,4,2},{1,3,2},{9,6,8},{4,5,1}};
static const Action ACT_trockteer[]={{"Up / Rocket Pack",0,4},{"Right",1,2},{"Rescue",1,4},{"Down / Pick",2,2},{"Fire Right",3,2},{"Fire Up",4,1},{"Fire Left",4,2},{"Pause",5,1},{"Power On / Start",6,8},{"Pause",5,1}};
static const PadBind PAD_tgargnf[]={{15,2,2},{14,2,4},{0,4,2},{2,5,1},{3,6,1},{9,7,8}};
static const Action ACT_tgargnf[]={{"Right",2,2},{"Left",2,4},{"Punch/Claw",4,2},{"Call",5,1},{"Max Score",6,1},{"Power On/Start",7,8}};
static const PadBind PAD_kdribble[]={{14,0,1},{12,0,2},{13,0,4},{15,0,8},{0,1,8},{4,1,8},{5,1,8},{9,2,1},{3,1,1}};
static const Action ACT_kdribble[]={{"Left",0,1},{"Up",0,2},{"Down",0,4},{"Right",0,8},{"Level Select",1,1},{"Sound",1,2},{"Power Off",1,4},{"Shoot / Pass",1,8},{"Power On / Start",2,1}};
static const PadBind PAD_kbilly[]={{14,0,1},{12,0,2},{13,0,4},{15,0,8},{3,2,2},{0,2,4},{4,1,4},{9,1,8}};
static const Action ACT_kbilly[]={{"Left",0,1},{"Up",0,2},{"Down",0,4},{"Right",0,8},{"Aim Up (R-stick)",2,2},{"Aim Down (R-stick)",2,4},{"Pause",1,4},{"Sound",1,2},{"Power Off",1,1},{"Power On / Start",1,8}};
static const PadBind PAD_kgarfld[]={{14,0,1},{12,0,2},{15,1,1},{13,1,2},{0,2,8},{4,2,8},{5,2,8},{9,1,8},{3,1,4}};
static const Action ACT_kgarfld[]={{"Left",0,1},{"Up",0,2},{"Power Off",0,4},{"Sound",0,8},{"Right",1,1},{"Down",1,2},{"Pause / Select",1,4},{"Power On / Start",1,8},{"Action",2,8}};
static const PadBind PAD_kst25[]={{14,0,1},{15,0,8},{12,0,2},{13,0,2},{0,2,4},{4,2,4},{5,2,4},{9,1,8},{6,1,4}};
static const Action ACT_kst25[]={{"Left",0,1},{"Up / Down",0,2},{"Right",0,8},{"Power Off",1,1},{"Sound",1,2},{"Pause",1,4},{"Power On / Start",1,8},{"Phaser",2,4}};
static const PadBind PAD_kloneran[]={{14,0,1},{15,0,8},{0,0,2},{4,0,2},{5,0,2},{9,1,8},{6,1,4}};
static const Action ACT_kloneran[]={{"Left",0,1},{"Fire",0,2},{"Right",0,8},{"Power Off",1,1},{"Sound",1,2},{"Pause",1,4},{"Power On / Start",1,8}};
static const PadBind PAD_kskatedie[]={{14,0,1},{12,0,2},{15,0,8},{0,0,4},{2,2,4},{9,1,8},{3,1,4}};
static const Action ACT_kskatedie[]={{"Left",0,1},{"Up / Jump",0,2},{"Right",0,8},{"Trick Down",0,4},{"Trick Up",2,4},{"Power Off",1,1},{"Sound",1,2},{"Continue",1,4},{"Power On / Start",1,8}};
static const PadBind PAD_knascar[]={{14,0,1},{15,1,1},{12,0,2},{13,1,2},{0,0,2},{2,1,2},{9,0,8},{4,0,4}};
static const Action ACT_knascar[]={{"Left",0,1},{"Right",1,1},{"Accelerate",0,2},{"Brake",1,2},{"Pause",0,4},{"Power On / Start",0,8},{"Power Off",1,4},{"Sound",1,8}};
static const PadBind PAD_knfl[]={{14,0,1},{12,0,2},{13,0,4},{15,0,8},{0,2,1},{4,2,1},{5,2,1},{9,1,8},{6,1,4}};
static const Action ACT_knfl[]={{"Left",0,1},{"Up",0,2},{"Down",0,4},{"Right",0,8},{"Power Off",1,1},{"Sound",1,2},{"Pause",1,4},{"Power On / Start",1,8},{"Action",2,1}};
static const PadBind PAD_kblades[]={{14,0,1},{12,0,2},{13,0,4},{15,0,8},{0,2,1},{4,2,1},{5,2,1},{6,1,4},{9,1,8}};
static const Action ACT_kblades[]={{"Left",0,1},{"Up",0,2},{"Down",0,4},{"Right",0,8},{"Shoot / Check",2,1},{"Pause",1,4},{"Sound",1,2},{"Power Off",1,1},{"Power On / Start",1,8}};
static const PadBind PAD_kbottom9[]={{14,0,1},{12,0,2},{13,0,4},{15,0,8},{0,2,4},{4,2,4},{5,2,4},{6,1,4},{9,1,8}};
static const Action ACT_kbottom9[]={{"Left",0,1},{"Up",0,2},{"Down",0,4},{"Right",0,8},{"Swing / Pitch",2,4},{"Level / Time",1,4},{"Sound",1,2},{"Power Off",1,1},{"Power On / Start",1,8}};
static const PadBind PAD_kchqflag[]={{14,0,1},{15,1,1},{12,0,2},{13,1,2},{0,0,2},{2,1,2},{9,0,8},{4,0,4}};
static const Action ACT_kchqflag[]={{"Left",0,1},{"Right",1,1},{"Accelerate",0,2},{"Brake",1,2},{"Pause",0,4},{"Power On / Start",0,8},{"Power Off",1,4},{"Sound",1,8}};
static const PadBind PAD_tkarnov[]={{12,0,1},{15,1,1},{14,1,2},{13,2,2},{0,3,2},{3,4,2},{4,4,4},{6,5,4},{9,6,8}};
static const Action ACT_tkarnov[]={{"Joystick Up",0,1},{"Joystick Right",1,1},{"Joystick Left",1,2},{"Joystick Down",2,2},{"Fire-Ball",3,2},{"Boomerang",4,2},{"Shield",4,4},{"Max Score",5,4},{"Power On/Start",6,8}};
static const PadBind PAD_tvindictr[]={{12,0,4},{14,1,4},{15,1,2},{0,4,1},{1,3,2},{2,4,2},{3,5,1},{9,6,8}};
static const Action ACT_tvindictr[]={{"Joystick Up",0,4},{"Joystick Right",1,2},{"Joystick Left",1,4},{"Gun Right",3,2},{"Fire",4,1},{"Gun Left",4,2},{"Max Score",5,1},{"Power On/Start",6,8}};
static const PadBind PAD_taltbeast[]={{12,0,4},{15,1,2},{14,1,4},{13,2,2},{3,3,2},{0,4,1},{1,4,2},{2,5,1},{9,6,8}};
static const Action ACT_taltbeast[]={{"Up",0,4},{"Right",1,2},{"Left",1,4},{"Down",2,2},{"Punch Right",3,2},{"Kick Attack",4,1},{"Punch Left",4,2},{"Pause",5,1},{"Power On/Start",6,8}};
static const PadBind PAD_tgoldnaxe[]={{12,0,4},{15,1,2},{14,1,4},{13,2,2},{5,3,2},{2,5,1},{9,6,8}};
static const Action ACT_tgoldnaxe[]={{"Joystick Up",0,4},{"Joystick Right",1,2},{"Joystick Left",1,4},{"Joystick Down",2,2},{"Magic",3,2},{"Attack Left",4,1},{"Attack Right",4,2},{"Pause",5,1},{"Power On/Start",6,8}};
static const PadBind PAD_trobocop2[]={{12,0,4},{15,1,2},{6,1,4},{13,2,2},{14,4,2},{2,5,1},{9,6,8}};
static const Action ACT_trobocop2[]={{"Joystick Up",0,4},{"Joystick Right",1,2},{"Rescue",1,4},{"Down/Pick",2,2},{"Shoot Right",3,2},{"Shoot Up",4,1},{"Shoot Left",4,2},{"Pause",5,1},{"Power On/Start",6,8}};
static const PadBind PAD_tsharr2[]={{12,0,4},{15,1,2},{14,1,4},{13,2,2},{6,3,1},{7,4,1},{9,5,8}};
static const Action ACT_tsharr2[]={{"Joystick Up",0,4},{"Joystick Right",1,2},{"Joystick Left",1,4},{"Joystick Down",2,2},{"Button1",3,1},{"Max Score",4,1},{"Power On/Start",5,8}};
static const PadBind PAD_tbtoads[]={{12,0,4},{14,1,4},{15,1,2},{13,2,2},{0,4,2},{1,3,2},{2,4,1},{3,5,1},{9,6,8}};
static const Action ACT_tbtoads[]={{"Joystick Up",0,4},{"Joystick Right",1,2},{"Joystick Left",1,4},{"Joystick Down",2,2},{"Attack Right",3,2},{"Select",4,1},{"Attack Left",4,2},{"Score",5,1},{"Power On/Start",6,8}};
static const PadBind PAD_tflash[]={{14,1,4},{15,3,2},{0,4,2},{2,5,1},{9,7,8},{11,6,1}};
static const Action ACT_tflash[]={{"Punch Brake",1,4},{"Run",3,2},{"Tie",4,2},{"Pick",5,1},{"Pause",6,1},{"Power On/Start",7,8}};
static const PadBind PAD_thook[]={{12,0,4},{14,1,4},{15,1,2},{13,2,2},{2,4,2},{1,3,2},{0,4,1},{3,5,1},{9,6,8}};
static const Action ACT_thook[]={{"Sword Up",0,4},{"Joystick Right",1,2},{"Joystick Left",1,4},{"Sword Down/Dodge",2,2},{"Swing Right",3,2},{"Attack/Pick",4,1},{"Swing Left",4,2},{"Pause",5,1},{"Power On/Start",6,8}};
static const PadBind PAD_tmegaman3[]={{12,0,4},{15,1,2},{2,1,4},{13,2,2},{0,3,1},{6,3,2},{9,5,8},{3,4,1}};
static const Action ACT_tmegaman3[]={{"Joystick Up",0,4},{"Joystick Right",1,2},{"Pick",1,4},{"Joystick Down",2,2},{"Attack",3,1},{"Weapon",3,2},{"Select",4,1},{"Power On/Start",5,8}};
static const PadBind PAD_tpitfight[]={{14,0,1},{15,1,1},{2,5,4},{9,6,8},{4,0,4},{6,3,4},{5,1,2},{7,2,2}};
static const Action ACT_tpitfight[]={{"Joystickright Left",0,1},{"Left Attack High",0,4},{"Right Attack Low",1,1},{"Right Attack High",1,2},{"Pick On Right",2,2},{"Joystickleft Right",2,4},{"Left Attack Low",3,4},{"Pick On Left",4,4},{"Select",5,4},{"Power On/Start",6,8}};
static const PadBind PAD_trobhood[]={{2,0,1},{12,0,4},{15,1,2},{14,1,4},{13,2,2},{0,4,1},{6,4,2},{9,6,8},{7,3,2},{3,5,1}};
static const Action ACT_trobhood[]={{"Pick",0,1},{"Joystick Up",0,4},{"Joystick Right",1,2},{"Joystick Left",1,4},{"Joystick Down",2,2},{"Attack",4,1},{"Key",4,2},{"Select",5,1},{"Power On/Start",6,8},{"Money",3,2}};
static const PadBind PAD_tsf2010[]={{12,0,4},{15,1,2},{14,1,4},{13,2,2},{0,4,1},{2,5,1},{9,6,8}};
static const Action ACT_tsf2010[]={{"Joystick Up",0,4},{"Joystick Right",1,2},{"Joystick Left",1,4},{"Joystick Down",2,2},{"Punch Right",3,2},{"Kick",4,1},{"Punch Left",4,2},{"Select Planet",5,1},{"Power On/Start",6,8}};
static const PadBind PAD_tspidman[]={{12,0,4},{15,1,2},{14,1,4},{13,2,2},{6,5,1},{9,6,8}};
static const Action ACT_tspidman[]={{"Joystick Up",0,4},{"Joystick Right",1,2},{"Joystick Left",1,4},{"Joystick Down",2,2},{"Shoot Right/Kick",3,2},{"Shoot Up/Punch",4,1},{"Shoot Left/Rescue",4,2},{"Status",5,1},{"Power On/Start",6,8}};
static const PadBind PAD_tswampt[]={{12,0,4},{15,1,2},{14,1,4},{13,2,2},{0,3,1},{3,3,2},{2,4,1},{9,5,8}};
static const Action ACT_tswampt[]={{"Joystick Up",0,4},{"Joystick Right",1,2},{"Joystick Left",1,4},{"Joystick Down",2,2},{"Punch/Fire",3,1},{"Throw",3,2},{"Pause",4,1},{"Power On/Start",5,8}};
static const PadBind PAD_txmen[]={{12,0,4},{14,1,4},{15,1,2},{13,2,2},{0,4,1},{1,3,2},{2,4,2},{3,5,1},{9,6,8}};
static const Action ACT_txmen[]={{"Joystick Up",0,4},{"Joystick Right",1,2},{"Joystick Left",1,4},{"Joystick Down",2,2},{"Attack/Pick Right",3,2},{"Punch Claws",4,1},{"Attack Pick Left",4,2},{"Pause",5,1},{"Power On/Start",6,8}};
static const PadBind PAD_taddams[]={{12,0,4},{15,1,2},{14,1,4},{13,2,2},{6,3,2},{3,4,1},{2,4,2},{9,6,8},{11,5,1}};
static const Action ACT_taddams[]={{"Joystick Up",0,4},{"Joystick Right",1,2},{"Joystick Left",1,4},{"Joystick Down",2,2},{"Take",3,2},{"Throw",4,1},{"Select",4,2},{"Pause",5,1},{"Power On/Start",6,8}};
static const PadBind PAD_tbatmana[]={{1,1,4},{6,3,2},{0,4,2},{7,6,1},{9,7,8}};
static const Action ACT_tbatmana[]={{"Jump",1,4},{"Fast",3,2},{"Throw Attack",4,2},{"Max Score",6,1},{"Power On/Start",7,8}};
static const PadBind PAD_trobocop3[]={{1,0,4},{15,1,2},{6,1,4},{13,2,2},{12,4,1},{14,4,2},{2,5,1},{9,6,8}};
static const Action ACT_trobocop3[]={{"Jump/Fly",0,4},{"Joystick Right",1,2},{"Rescue",1,4},{"Down/Pick",2,2},{"Shoot Right",3,2},{"Shoot Up",4,1},{"Shoot Left",4,2},{"Pause",5,1},{"Power On/Start",6,8}};
static const PadBind PAD_twworld[]={{6,0,4},{15,1,2},{14,1,4},{13,2,2},{0,4,1},{2,5,1},{9,6,8}};
static const Action ACT_twworld[]={{"High Five",0,4},{"Joystick Right",1,2},{"Joystick Left",1,4},{"Joystick Down",2,2},{"Hockey Right",3,2},{"Shoot Cassandra",4,1},{"Hockey Left",4,2},{"Pause",5,1},{"Power On/Start",6,8}};
static const PadBind PAD_tdummies[]={{12,0,4},{14,1,4},{15,1,2},{13,2,2},{0,3,1},{1,3,2},{9,5,8},{11,4,1}};
static const Action ACT_tdummies[]={{"Joystick Up",0,4},{"Crash",1,2},{"Brake",1,4},{"Joystick Down",2,2},{"Accelerate",3,1},{"Pick",3,2},{"Pause",4,1},{"Power On/Start",5,8}};
static const PadBind PAD_tsddragon[]={{14,0,1},{1,0,4},{15,1,2},{13,2,2},{5,3,2},{0,4,2},{2,5,1},{9,6,8}};
static const Action ACT_tsddragon[]={{"Kick Left",0,1},{"Jump",0,4},{"Joystick Right",1,2},{"Joystick Left",1,4},{"Down/Pick",2,2},{"Special Technique",3,2},{"Kick Right",4,1},{"Punch",4,2},{"Select",5,1},{"Power On/Start",6,8}};
static const PadBind PAD_ttransf2[]={{12,0,4},{15,1,2},{14,1,4},{13,2,2},{0,3,1},{6,4,1},{7,4,2},{2,5,1},{9,6,8}};
static const Action ACT_ttransf2[]={{"Joystick Up",0,4},{"Joystick Right",1,2},{"Joystick Left",1,4},{"Joystick Down",2,2},{"Attack",3,1},{"Call",4,1},{"Transform",4,2},{"Pause",5,1},{"Power On/Start",6,8}};
static const PadBind PAD_txmenpx[]={{12,0,4},{15,1,2},{14,1,4},{2,2,2},{1,3,1},{6,3,2},{9,5,8},{11,4,1}};
static const Action ACT_txmenpx[]={{"Joystick Up",0,4},{"Joystick Right",1,2},{"Joystick Left",1,4},{"Pick",2,2},{"Jump",3,1},{"Move",3,2},{"Pause",4,1},{"Power On/Start",5,8}};
static const PadBind PAD_tmigmax[]={{15,2,2},{14,2,4},{2,4,2},{6,5,1},{7,6,1},{9,7,8}};
static const Action ACT_tmigmax[]={{"Joystick Right",2,2},{"Joystick Left",2,4},{"Pick",4,2},{"Call",5,1},{"Max Score",6,1},{"Power On/Start",7,8}};
static const PadBind PAD_topaliens[]={{12,0,4},{15,1,2},{14,1,4},{13,2,2},{0,3,1},{2,3,2},{9,5,8},{11,4,1}};
static const Action ACT_topaliens[]={{"Joystick Up",0,4},{"Joystick Right",1,2},{"Joystick Left",1,4},{"Joystick Down",2,2},{"Attack",3,1},{"Pick",3,2},{"Pause",4,1},{"Power On/Start",5,8}};
static const PadBind PAD_tshadow[]={{12,0,4},{15,1,2},{14,1,4},{13,2,2},{0,3,2},{6,4,1},{2,5,1},{9,6,8},{1,4,2}};
static const Action ACT_tshadow[]={{"Joystick Up",0,4},{"Joystick Right",1,2},{"Joystick Left",1,4},{"Joystick Down",2,2},{"Punch",3,2},{"Shadow",4,1},{"Kick",4,2},{"Pause",5,1},{"Power On/Start",6,8}};
static const PadBind PAD_tskelwarr[]={{12,0,4},{15,1,2},{14,1,4},{13,2,2},{2,4,1},{9,6,8},{11,5,1},{0,3,2},{1,4,2}};
static const Action ACT_tskelwarr[]={{"Joystick Up",0,4},{"Joystick Right",1,2},{"Joystick Left",1,4},{"Joystick Down",2,2},{"Attack Right",3,2},{"Pick/Call",4,1},{"Attack Left",4,2},{"Pause",5,1},{"Power On/Start",6,8}};
static const PadBind PAD_tapollo13[]={{14,1,4},{12,0,4},{15,1,2},{13,2,2},{4,0,1},{5,4,1},{3,3,2},{0,4,2},{2,5,1},{9,6,8}};
static const Action ACT_tapollo13[]={{"Thruster Left",0,1},{"Up",0,4},{"Right",1,2},{"Left",1,4},{"Down",2,2},{"Parachute",3,2},{"Thruster Right",4,1},{"Capture",4,2},{"Pause",5,1},{"Power On/Start",6,8}};
static const PadBind PAD_tjdredd[]={{0,0,1},{12,0,4},{15,1,2},{14,1,4},{13,2,2},{2,3,2},{9,6,8},{1,4,1},{3,4,2},{11,5,1}};
static const Action ACT_tjdredd[]={{"Kick",0,1},{"Joystick Up",0,4},{"Joystick Right",1,2},{"Joystick Left",1,4},{"Joystick Down",2,2},{"Pick/Call",3,2},{"Punch",4,1},{"Fire",4,2},{"Pause",5,1},{"Power On/Start",6,8}};
static const PadBind PAD_tkazaam[]={{0,0,1},{12,0,4},{15,1,2},{14,1,4},{13,2,2},{2,3,2},{9,6,8},{1,4,1},{3,4,2},{11,5,1}};
static const Action ACT_tkazaam[]={{"Kick",0,1},{"Joystick Up",0,4},{"Joystick Right",1,2},{"Joystick Left",1,4},{"Joystick Down",2,2},{"Pick/Rescue",3,2},{"Punch Forward",4,1},{"Punch Back",4,2},{"Pause",5,1},{"Power On/Start",6,8}};
static const PadBind PAD_tsuperman[]={{15,2,2},{14,2,4},{6,5,1},{7,6,1},{9,7,8},{0,4,2}};
static const Action ACT_tsuperman[]={{"Joystick Right",2,2},{"Joystick Left",2,4},{"Call",5,1},{"Max Score",6,1},{"Power On/Start",7,8},{"Punch",4,2}};
static const PadBind PAD_nsmb3[]={{0,0,2},{1,0,4},{9,0,2},{3,0,4},{12,0,16},{15,0,32},{13,0,64},{14,0,128}};
static const Action ACT_nsmb3[]={{"Button1",0,2},{"Button2",0,4},{"Joystick Up",0,16},{"Joystick Right",0,32},{"Joystick Down",0,64},{"Joystick Left",0,128}};
static const PadBind PAD_nsmw[]={{0,0,2},{1,0,4},{9,0,2},{3,0,4},{12,0,16},{15,0,32},{13,0,64},{14,0,128}};
static const Action ACT_nsmw[]={{"Button1",0,2},{"Button2",0,4},{"Joystick Up",0,16},{"Joystick Right",0,32},{"Joystick Down",0,64},{"Joystick Left",0,128}};
static const PadBind PAD_nstarfox[]={{0,0,2},{1,0,4},{9,0,2},{3,0,4},{12,0,16},{15,0,32},{13,0,64},{14,0,128}};
static const Action ACT_nstarfox[]={{"Joystick Up",0,16},{"Joystick Right",0,32},{"Joystick Down",0,64},{"Joystick Left",0,128},{"Button1",0,2},{"Button2",0,4}};
static const PadBind PAD_trthuball[]={{15,0,1},{14,0,8},{6,1,2},{7,1,4},{10,1,8}};
static const Action ACT_trthuball[]={{"Joystick Right",0,1},{"Joystick Left",0,8},{"Game B",1,2},{"Game A",1,4},{"Time",1,8}};

static const GameDef GAMEDB_MORE[]={
  {"ktmnt","Teenage Mutant Ninja Turtles","Teenage Mutant Ninja Turtles",1989,"sm511",-1,-1,3,0,"92156c35fbbb414007ee6804fe635128a741d5f1",4096,"bd91ca1d5cd7e2a62eef05c0033b19dcdbe441ca","917c0ed8e83d949e5115c897cacda8d60e42d74d","",5,-5,0.92,0.87,0,0,1,1,0,0,1,1,"",PAD_ktmnt,8,{{0,1},{0,8},{0,2},{0,4}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_ktmnt,10,0},
  {"ktmnt2","TMNT II - Splinter Speaks","TMNT II: Splinter Speaks",1990,"sm511",-1,-1,3,0,"10251abae89317258d3fa45f9378ec458128b080",4096,"f29e3dd268b2f2c6d5ed6ffb68051ac462bcac8a","cb2569426eec18c3fb4cedfc4d1f95a92e818e9a","",0,0,0.88,0.91,0,0,1,1,0,0,1,1,"",PAD_ktmnt2,9,{{1,2},{1,1},{1,4},{1,8}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_ktmnt2,9,0},
  {"ktmnt3","TMNT 3 - Shredder's Last Stand","TMNT 3: Shredder's Last Stand",1991,"sm511",-1,-1,3,0,"45badb94fb3e32350efb7e46e2e271c18135e2aa",4096,"443c4b9c2564e0901a0777d90ab8c138b24788ea","276e42a7dce9d57647b9168a0843dd988d043d88","",0,0,0.88,0.91,0,0,1,1,0,0,1,1,"",PAD_ktmnt3,9,{{0,1},{1,1},{0,2},{1,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_ktmnt3,9,0},
  {"kbucky","Bucky O'Hare","Bucky O'Hare (handheld)",1991,"sm511",-1,-1,3,0,"1b55ac64a71af746fd0a0f44266fcc92cca77482",4096,"3e9a3843c6ab392f5989f3366df87a2d26cb8620","60c0120c7955a694bb07eb013e42c7a71757ab9f","",0,0,0.88,0.91,0,0,1,1,0,0,1,1,"",PAD_kbucky,7,{{0,0},{0,0},{0,1},{1,1}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_kbucky,7,0},
  {"trsrescue","Space Rescue","Space Rescue (Tronica)",1982,"sm510",-1,-1,3,0,"2d843b3520de66463e628cea9344a04015d1f5f1",4096,"","9762ebbe4753a3194d7f0844c91addb8e1f8930b","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_trsrescue,4,{{0,8},{0,1},{0,0},{0,0}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_trsrescue,6,0},
  {"trsgkeep","Super Goal Keeper","Super Goal Keeper (Tronica)",1983,"sm5a",-1,-1,3,0,"030e18ec05bbc98a474105d8d6f503082ab638cc",1856,"","359fb4eee1cfd85965efd1308f0002ebf38d231a","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_trsgkeep,6,{{1,8},{1,1},{1,2},{1,4}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_trsgkeep,8,0},
  {"tbatman","Batman","Batman (Tiger LCD)",1989,"sm510",-1,5,3,0,"fe811675dc5c5ef9f6f969685c933926c8b9e868",4096,"","0508f925f29b2152b41c478447e63c74fce718ad","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tbatman,9,{{0,0},{1,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tbatman,7,0},
  {"kcontra","Contra","Contra (handheld)",1989,"sm511",-1,-1,3,0,"055dd56ec16d63afba61ab866481fd9c029fb54d",4096,"703938e496db0eeacd14fe7605d4b5c39e0a5bc8","7d8f2fac40605a3fd6f1386c945a53412b2f2b15","",0,0,0.88,0.91,0,0,1,1,0,0,1,1,"",PAD_kcontra,7,{{0,1},{0,8},{0,0},{0,0}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_kcontra,7,0},
  {"kgradius","Gradius","Gradius (handheld)",1989,"sm511",-1,-1,3,0,"bb9ebd4e52831cc02cd92dd4b37675f34cf37b8c",4096,"14c5ab2898013a577f678970a648c374749cc66d","bd75d0c08387a69bbcf4fd100252846499a261b3","",0,0,0.88,0.91,0,0,1,1,0,0,1,1,"",PAD_kgradius,7,{{1,0},{1,0},{1,1},{1,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_kgradius,7,0},
  {"ktmntbb","TMNT - Basketball","TMNT: Basketball",1991,"sm511",-1,-1,3,0,"1c4161e5c53f6c6dd9752a228f361cf053f181f4",4096,"e9b6d3947c415a3ed520a3dab66a381159dfd79b","1b300e24a8890ad36a7f6e65ba8d5e41e2de2858","",0,0,0.88,0.91,0,0,1,1,0,0,1,1,"",PAD_ktmntbb,9,{{0,1},{0,8},{0,2},{0,4}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_ktmntbb,9,0},
  {"tddragon","Double Dragon","Double Dragon (Tiger LCD)",1990,"sm510",-1,5,3,0,"fee77acf93e057a8b4627389dfd481c6d9cbd02b",4096,"","15fd328e28362402eab1094851dddd8e20a0bcec","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tddragon,10,{{1,4},{1,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tddragon,8,0},
  {"cdkong","Donkey Kong (Coleco)","Donkey Kong (Coleco Tabletop)",1982,"hmcs40",-1,-1,3,0,"da85d1eb4b048b77f3168630662ab94ec9baa262",4352,"","32d77aa05620127e346f07a64f1fe102ecdd960e","",0,0,1,1,0,0,1,1,0,0,1,1,"#000000",PAD_cdkong,5,{{1,32768},{1,2},{1,1},{1,4}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_cdkong,5,0},
  {"cgalaxn","Galaxian (Coleco)","Galaxian (Coleco Tabletop)",1981,"hmcs40",-1,-1,3,0,"0f647cb78437d7e62411febf7c9ce3c5b6753a80",4352,"","de55011338deca7fb7f1a06040492b897ce2cadb","",0,0,1,1,0,0,1,1,0,0,1,1,"#000000",PAD_cgalaxn,4,{{0,4},{0,8},{0,0},{0,0}},1,{{0,1},{0,2},{0,0},{0,0}},ACT_cgalaxn,6,0},
  {"cpacman","Pac-Man (Coleco)","Pac-Man (Coleco Tabletop)",1981,"hmcs40",-1,-1,3,0,"0ef73132bd41f6ca1e4c001ae19f7f7c97eaa8d1",4352,"","3ddb04f8d0671e1696f0a048c4064d4d9858db59","",0,0,1,1,0,0,1,1,0,0,1,1,"#000000",PAD_cpacman,4,{{1,8},{1,2},{1,1},{1,4}},1,{{2,8},{2,2},{2,1},{2,4}},ACT_cpacman,9,0},
  {"cmspacmn","Ms. Pac-Man (Coleco)","Ms. Pac-Man (Coleco Tabletop)",1983,"hmcs40",-1,-1,3,0,"9d6ff3f49b4cdaee5c9e238c1ed638bfb9b99aa7",4352,"","8bb27f23e3dbecbb4c6d31553732cfdc850da067","",0,0,1,1,0,0,1,1,0,0,1,1,"#000000",PAD_cmspacmn,4,{{2,8},{2,2},{2,1},{2,4}},1,{{1,8},{1,2},{1,1},{1,4}},ACT_cmspacmn,9,0},
  {"ktopgun","Top Gun","Top Gun (handheld)",1989,"sm510",-1,-1,3,0,"cda1260c2e1c180995eced04b7d7ff51616dcef5",4096,"","cbdc7cfaf1785b393c806dabd1a355d325bddc3f","",0,0,0.88,0.91,0,0,1,1,0,0,1,1,"",PAD_ktopgun,9,{{0,1},{0,8},{0,2},{0,4}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_ktopgun,9,0},
  {"ktopgun2","Top Gun - Second Mission","Top Gun: Second Mission (handheld)",1991,"sm511",-1,-1,3,0,"7bb21d1736ef7fdfc58ffc0e9dc633ec3c491117",4096,"27ce9c02e69c38120fd3608577176cdce29f6f06","f2b55bfba784919f6601a7adaeeb7e5951a03367","",0,0,0.88,0.91,0,0,1,1,0,0,1,1,"",PAD_ktopgun2,9,{{0,1},{1,1},{0,2},{1,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_ktopgun2,8,0},
  {"tddragon2","Double Dragon II","Double Dragon II (Tiger LCD)",1990,"sm510",-1,6,3,0,"44c6ad512a01126799cfbc87634fa04edf81b6af",4096,"","578f1b3bf7fe757162d231cd0f93d05bbb120ed1","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tddragon2,9,{{1,4},{1,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tddragon2,9,0},
  {"tddragon3","Double Dragon 3","Double Dragon 3 (Tiger LCD)",1992,"sm510",-1,6,3,0,"54dd05124b4c605975b0cb1eadd7456ff4a94d68",4096,"","e2717db6c0279da4813550f0035a23bdaaa8b7bb","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tddragon3,9,{{1,4},{1,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tddragon3,9,0},
  {"tgaiden","Ninja Gaiden","Ninja Gaiden (Tiger LCD)",1989,"sm510",-1,5,3,0,"14396a0010bade0fde705969151200ed432321e7",4096,"","c4b0d4d85e4b58a051920b6b34668847049c57a7","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tgaiden,10,{{1,4},{1,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tgaiden,8,0},
  {"tgaiden3","Ninja Gaiden III","Ninja Gaiden III (Tiger LCD)",1991,"sm510",-1,5,3,0,"ca1e9f87706e44fb14c302626bdb4d1b274ffe03",4096,"","c50279d8133f5fb4d1e3da5c6ebefbc9bbd9dbcd","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tgaiden3,10,{{1,4},{1,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tgaiden3,8,0},
  {"tgaunt","Gauntlet","Gauntlet (Tiger LCD)",1988,"sm510",-1,6,3,0,"9f776e8b9b4321e8118481e6b1304f8a38f9932e",4096,"","3e57c6aaa665e2874e6e7e051245a81ab7a917b3","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tgaunt,10,{{1,4},{1,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tgaunt,11,0},
  {"thalone","Home Alone","Home Alone (Tiger LCD)",1991,"sm510",-1,6,3,0,"20c9ffcf914db61aba03716fe146bac42873ac82",4096,"","061413d6e0893106b335ca42cf0260f45c7dacc7","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_thalone,9,{{1,4},{1,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_thalone,9,0},
  {"thalone2","Home Alone 2 - Lost in New York","Home Alone 2: Lost in New York (Tiger LCD)",1992,"sm510",-1,6,3,0,"9024f74e34056f90b7dbf439300797183f74eb00",4096,"","7df9654b7f700662f29ca7cabe25ac78b2c4b04b","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_thalone2,9,{{1,4},{1,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_thalone2,9,0},
  {"tjpark","Jurassic Park","Jurassic Park (Tiger LCD)",1993,"sm510",-1,5,3,0,"4cfa743dcd6e44a3c1f56206d5824fddba16df01",4096,"","97f67bb496d985b62dc094f6f1d6b5597a4df895","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tjpark,8,{{1,4},{1,2},{0,1},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tjpark,8,0},
  {"tmkombat","Mortal Kombat","Mortal Kombat (Tiger LCD)",1993,"sm510",-1,6,3,0,"a711199c2623979f19c11067ebfff9355256c2c3",4096,"","4d093f34c64caf60233e156fe160d8fceb15b6c6","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tmkombat,10,{{1,4},{1,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tmkombat,10,0},
  {"tsfight2","Street Fighter II","Street Fighter II (Tiger LCD)",1993,"sm510",-1,6,3,0,"350417d101ce034b3974b4a1d2e04bcb3bf70605",4096,"","8e18d0cfd629478973f2c857105daad70eae46d9","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tsfight2,9,{{1,4},{1,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tsfight2,9,0},
  {"tsjam","Space Jam","Space Jam (Tiger LCD)",1996,"sm510",-1,5,3,0,"f0ecbd6f65fe72ce2d8a452685be2e77a63fc9f0",4096,"","f277a064e6ecd6219c930736a0bdf56196279b42","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tsjam,10,{{1,4},{1,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tsjam,8,0},
  {"tsonic","Sonic the Hedgehog","Sonic the Hedgehog (Tiger LCD)",1991,"sm511",-1,6,3,0,"bf8d0ab88d153fabc688ffec19959209ca79c3db",4096,"81cb75d73fab4479cd92fcb13d9cb03cec2afdd5","fa944958eb64e8283d35951ff105cead28e6ab8a","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tsonic,10,{{2,4},{2,2},{1,4},{3,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tsonic,7,0},
  {"tsonic2","Sonic the Hedgehog 2","Sonic the Hedgehog 2 (Tiger LCD)",1992,"sm511",-1,6,3,0,"b7eb1f56cbc781ba0b90f6b4b5b51944120733cc",4096,"222772d311fd3b3b05d80cfd539c2c862bed0be5","24ffbc8fae606dcd2f60a4d95fe1dcfd261c3576","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tsonic2,10,{{2,4},{2,2},{1,4},{3,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tsonic2,7,0},
  {"tbttf","Back to the Future","Back to the Future (Tiger LCD)",1992,"sm510",-1,5,3,0,"c09fa5caac8b574f8460265b98c0bea1d5e78c6a",4096,"","9b622e08cc44e3d48b71a283cd07b89fbcc6faa4","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tbttf,8,{{1,4},{1,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tbttf,8,0},
  {"tgoldeye","GoldenEye 007","GoldenEye 007 (Tiger LCD)",1996,"sm510",-1,6,3,0,"3c90c0fa43e6e5e1f76b306e402f902d19175c96",4096,"","23555bd5fdaebed190ce02054a8ee681c88a8afb","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tgoldeye,10,{{1,4},{1,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tgoldeye,10,0},
  {"tbatfor","Batman Forever","Batman Forever (Tiger LCD)",1995,"sm510",-1,6,3,0,"0c89e21024315ce7c086af5390c60f5766028c4f",4096,"","fa8b4198099748570a9cc9772c81aa583ac7ea72","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tbatfor,10,{{1,4},{1,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tbatfor,10,0},
  {"tstrider","Strider","Strider (Tiger LCD)",1990,"sm510",-1,5,3,0,"b037c220c4a456f0dac67d759736f202a7609ee5",4096,"","9d67a96affee18dacaf3d49d89f60940c33492aa","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tstrider,8,{{1,4},{1,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tstrider,8,0},
  {"tinday","Independence Day","Independence Day (Tiger LCD)",1996,"sm510",-1,5,3,0,"06326b26d0f6757180724ba0bdeb4110cc7e29d6",4096,"","0348f0aca5d9b8e24f83c7e73b5e31f419fe60df","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tinday,8,{{1,4},{1,2},{0,1},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tinday,8,0},
  {"tmchammer","MC Hammer - U Can't Touch This","MC Hammer: U Can't Touch This (Tiger LCD)",1991,"sm511",-1,6,3,0,"296689be1ee05238e52e9882812868b2ea96202c",4096,"c00ae3b7c64dd9db96eab520fe674a40571fc15f","092396c56adae7f872c3b5916ef3ecf67ab30161","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tmchammer,10,{{3,4},{2,4},{0,4},{4,4}},1,{{0,1},{1,1},{1,2},{2,2}},ACT_tmchammer,10,0},
  {"tdennis","Dennis the Menace","Dennis the Menace (Tiger LCD)",1993,"sm510",-1,6,3,0,"1b3a170f32deec98e54ad09c04b404f5ae03dcea",4096,"","b84ef988051a6a883f3435a779ea67e544d50dae","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tdennis,10,{{1,4},{1,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tdennis,11,0},
  {"tsimquest","Castlevania II - Simon's Quest","Castlevania II: Simon's Quest (Tiger LCD)",1988,"sm510",-1,6,3,0,"86255bf9fea63f27d10552fbbfc5f8764846f0ab",4096,"","42cff257f28a1796a66fffd142c95644e0130e3b","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tsimquest,10,{{1,4},{1,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tsimquest,9,0},
  {"tnmarebc","Nightmare Before Christmas","Nightmare Before Christmas (Tiger LCD)",1993,"sm510",-1,6,3,0,"8fd458575111b89d7c33c969e76703bde5ad2c36",4096,"","f0d2b6e6ee2328f54255532ad03d5d505ebbb23b","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tnmarebc,8,{{1,4},{1,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tnmarebc,7,0},
  {"trockteer","The Rocketeer","The Rocketeer (Tiger LCD)",1991,"sm510",-1,6,3,0,"04275833e1a79fd33226faf060890b66ae54e1d3",4096,"","5cd94655654614206ed11844ba31650edb51eb22","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_trockteer,9,{{1,4},{1,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_trockteer,10,0},
  {"tgargnf","Gargoyles - Night Flight","Gargoyles: Night Flight (Tiger LCD)",1995,"sm511",-1,7,3,0,"dc01a89ac856133f948453aca5367b49d1b4b42b",4096,"81590f6a6c2b1aa53a9e9260a0e79eb4ce2f2d62","2c382b483683f1b9ea9ba2dd7d27479c0524a511","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tgargnf,6,{{2,4},{2,2},{0,0},{0,0}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tgargnf,6,0},
  {"kdribble","Double Dribble","Double Dribble (handheld)",1989,"sm510",-1,-1,3,0,"64567f9f161e830a0634d5c89917ab866c26c0f8",4096,"","b5deb398bb9f5e56e5bbcbe477d54528fb989487","",0,0,0.88,0.91,0,0,1,1,0,0,1,1,"",PAD_kdribble,9,{{0,1},{0,8},{0,2},{0,4}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_kdribble,9,0},
  {"kbilly","The Adventures of Bayou Billy","The Adventures of Bayou Billy (handheld)",1990,"sm511",-1,-1,3,0,"619dd527187b43276d081cdb1b13e0a9a81f2c6a",4096,"8fc60081f46e392978d6950c74711fb7ebd154de","3e5f520733e8b720966028ed6a72062be5381f27","",0,0,0.88,0.91,0,0,1,1,0,0,1,1,"",PAD_kbilly,8,{{0,1},{0,8},{0,2},{0,4}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_kbilly,10,0},
  {"kgarfld","Garfield","Garfield (handheld)",1991,"sm511",-1,-1,3,0,"26d4d891160d254dfd752734e1047126243f88dd",4096,"76f6a19e8182ee3f00c9f4ef007b5dde75a9c00d","fbf0236cd0d4228403823d2623c6fd2d68349f7a","",0,0,0.98,1,0,0,1,1,0,0,1,1,"",PAD_kgarfld,9,{{0,1},{1,1},{0,2},{1,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_kgarfld,9,0},
  {"kst25","Star Trek - 25th Anniversary","Star Trek: 25th Anniversary (handheld)",1991,"sm511",-1,-1,3,0,"b947fcf4c6c9696b606eabdc74594076013ff73c",4096,"efdfa49c4fd89f2ca5d5cfc6bf9fa741ac227338","993c84ae46277d0d8e0af66473f6ce324b697638","",-10,-5,0.88,0.9,0,0,1,1,0,0,1,1,"",PAD_kst25,9,{{0,1},{0,8},{0,2},{0,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_kst25,8,0},
  {"kloneran","The Lone Ranger","The Lone Ranger (handheld)",1990,"sm511",-1,-1,3,0,"06c5ef6e7e781b1176d4c1f2445f765ccf18b3f7",4096,"55089f04833ccb318524ab2b584c4817505f4019","9e5841dc67e50b789f0161693ebbd75f79915980","",0,0,0.88,0.91,0,0,1,1,0,0,1,1,"",PAD_kloneran,7,{{0,1},{0,8},{0,0},{0,0}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_kloneran,7,0},
  {"kskatedie","Skate or Die","Skate or Die (handheld)",1989,"sm511",-1,-1,3,0,"1fe0795515c6787c2af1d38f18a5c4c5c9d87408",4096,"c33da2415bbd1a414e5dda3b05e139c1d22d267a","402dfba32947aac75bc9386079b95e7223f78e6d","",0,0,0.88,0.91,0,0,1,1,0,0,1,1,"",PAD_kskatedie,7,{{0,1},{0,8},{0,2},{0,4}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_kskatedie,9,0},
  {"knascar","NASCAR","NASCAR (handheld)",1990,"sm511",-1,-1,3,0,"199203fad96e0d2b173b876b9746064b0c30dc7b",4096,"a3b21eefb170aa54eb53cf56f88b0c00dd29703f","6fd061eda61f925a9f85cf5fb4b7024f15e1e1fe","",0,0,0.88,0.91,0,0,1,1,0,0,1,1,"",PAD_knascar,8,{{0,1},{1,1},{0,2},{1,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_knascar,8,0},
  {"knfl","NFL Football","NFL Football (handheld)",1990,"sm511",-1,-1,3,0,"44cdcd284713ff0b194b24beff9f1b94c8bc63b2",4096,"d3c21e2f8491fef101907b8e0871b1e1c1ed58f5","1f3a704f091b78c89c06108ba11310f4072cc178","",0,0,0.88,0.91,0,0,1,1,0,0,1,1,"",PAD_knfl,9,{{0,1},{0,8},{0,2},{0,4}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_knfl,9,0},
  {"kblades","Blades of Steel","Blades of Steel (handheld)",1990,"sm511",-1,-1,10,0,"84c64b65d3cabfa20c18f4649c9ede2578b82523",4096,"3852c014dc9136566322b4f9e2aab0e3ec3a7387","ed999ef4b3f0ae94c243219ea8ea1eedd7179c26","",0,0,0.88,0.91,0,0,1,1,0,0,1,1,"",PAD_kblades,9,{{0,1},{0,8},{0,2},{0,4}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_kblades,9,0},
  {"kbottom9","Bottom of the Ninth","Bottom of the Ninth (handheld)",1990,"sm511",-1,-1,3,0,"01f67fad87648e00278a5aa707a3cd827e6d68cf",4096,"24f1d9b381c3f6a3f9ee1b336593d0ca46744978","eba3bee0dba7c2d37405fea6156adc0e2fe6cb07","",0,0,0.88,0.91,0,0,1,1,0,0,1,1,"",PAD_kbottom9,9,{{0,1},{0,8},{0,2},{0,4}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_kbottom9,9,0},
  {"kchqflag","Chequered Flag","Chequered Flag (handheld)",1990,"sm511",-1,-1,3,0,"199203fad96e0d2b173b876b9746064b0c30dc7b",4096,"a3b21eefb170aa54eb53cf56f88b0c00dd29703f","eb0fe02a4f285081f0fd422df17bca48498112de","",-1,3,0.98,0.93,0,0,1,1,0,0,1,1,"",PAD_kchqflag,8,{{0,1},{1,1},{0,2},{1,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_kchqflag,8,0},
  {"tkarnov","Karnov","Karnov (Tiger LCD)",1988,"sm510",-1,6,3,0,"143e39524f1dea523e0575f327ed189343cc87f5",4096,"","087cfde97e106c6fd8c52d3a1138e6bde2ad9289","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tkarnov,9,{{1,2},{1,1},{0,1},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tkarnov,9,0},
  {"tvindictr","Vindicators","Vindicators (Tiger LCD)",1989,"sm510",-1,6,3,0,"d2cb0f2e21ca2defe49a4b45f4c8e169ae9979ab",4096,"","3c8e7ab2cd81de72740b2948def07a2fc000a78a","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tvindictr,8,{{1,4},{1,2},{0,4},{0,0}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tvindictr,8,0},
  {"taltbeast","Altered Beast","Altered Beast (Tiger LCD)",1990,"sm510",-1,6,3,0,"78371230dff872d6c07eefdbc4856c2a3336eb61",4096,"","ad005deaa35189e59317a07d860403adeef51aad","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_taltbeast,9,{{1,4},{1,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_taltbeast,9,0},
  {"tgoldnaxe","Golden Axe","Golden Axe (Tiger LCD)",1990,"sm510",-1,6,3,0,"23716e2a7c4bb4842b2af1a43fe88db44e18dc17",4096,"","bf9c2a1f4ae98ebe5eb9d381b0729588a150fa27","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tgoldnaxe,7,{{4,1},{4,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tgoldnaxe,9,0},
  {"trobocop2","Robocop 2","Robocop 2 (Tiger LCD)",1990,"sm510",-1,6,3,0,"04275833e1a79fd33226faf060890b66ae54e1d3",4096,"","2932825ca03e008e5c2993882d363ae00df43f26","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_trobocop2,7,{{4,2},{3,2},{4,1},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_trobocop2,9,0},
  {"tsharr2","Space Harrier II","Space Harrier II (Tiger LCD)",1990,"sm510",-1,5,3,0,"9889dfec26089313ba2bdac845a75a26742d09e1",4096,"","2c523531059acdfa3a0cebac9d8f84f1971e1086","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tsharr2,7,{{1,4},{1,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tsharr2,7,0},
  {"tbtoads","Battletoads","Battletoads (Tiger LCD)",1991,"sm510",-1,6,3,0,"2be97e63dfed51313e180d7388dd431058db5a51",4096,"","def54ab2f10123246f7809fc3caf3e9d26800f87","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tbtoads,9,{{1,4},{1,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tbtoads,9,0},
  {"tflash","The Flash","The Flash (Tiger LCD)",1991,"sm510",-1,7,3,0,"49a7a931450cf27fe69076c4e15ffb34814e25d4",4096,"","fa8b4610a914de8ae95123c4273a12cdb4353a39","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tflash,6,{{1,4},{3,2},{0,0},{0,0}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tflash,6,0},
  {"thook","Hook","Hook (Tiger LCD)",1991,"sm510",-1,6,3,0,"f4a09ab95c968b0ddbe56cd7bb2667881c145731",4096,"","438b0fe6f4c0196952bd179075498d6bd19c3e48","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_thook,9,{{1,4},{1,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_thook,9,0},
  {"tmegaman3","Mega Man 3","Mega Man 3 (Tiger LCD)",1991,"sm510",-1,5,3,0,"0b67db3fe6ffcdee0427d9fea895de6943a28abc",4096,"","0fc68b999aa4d00eef3fa1d1226dfdf8ee2aeb7b","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tmegaman3,8,{{0,0},{1,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tmegaman3,8,0},
  {"tpitfight","Pit-Fighter","Pit-Fighter (Tiger LCD)",1991,"sm510",-1,6,3,0,"f857da9a498dfbae10307c55f3c4e49c94fe4ea8",4096,"","e489c63a4bbbf9f146a25a451227f1916df7e868","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tpitfight,8,{{4,4},{2,4},{0,0},{0,0}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tpitfight,10,0},
  {"trobhood","Robin Hood","Robin Hood (Tiger LCD)",1991,"sm510",-1,6,3,0,"9f776e8b9b4321e8118481e6b1304f8a38f9932e",4096,"","8f68a7f4240489d42934d3875f82456aceabfb48","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_trobhood,10,{{1,4},{1,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_trobhood,10,0},
  {"tsf2010","Street Fighter 2010 - The Final Fight","Street Fighter 2010: The Final Fight (Tiger LCD)",1991,"sm510",-1,6,3,0,"c5f90b860128658576bb837e9cabbb3045ad2756",4096,"","4389580e3d47dda0243b01625427013eb7ec4336","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tsf2010,7,{{4,2},{3,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tsf2010,9,0},
  {"tspidman","Spider-Man","Spider-Man (Tiger, 1991 version)",1991,"sm510",-1,6,3,0,"7c10434ae899637264de706045d48e3fce1d30a7",4096,"","69043096e28709821ddc26ef05f60f353fc3e35d","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tspidman,6,{{4,2},{3,2},{4,1},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tspidman,9,0},
  {"tswampt","Swamp Thing","Swamp Thing (Tiger LCD)",1991,"sm510",-1,5,3,0,"60716d3bba92dc8ac3f1ee29c5734c9e894a1aff",4096,"","176426fe9bf4855256e0ff7804ca48e619fa0cf3","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tswampt,8,{{1,4},{1,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tswampt,8,0},
  {"txmen","X-Men","X-Men (Tiger LCD)",1991,"sm510",-1,6,3,0,"aa24fbc3a4117ea51ebf951ee343a36c77692b72",4096,"","bd57cba8f380185beda2eb5ea7b5d1f25c8d447b","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_txmen,9,{{1,4},{1,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_txmen,9,0},
  {"taddams","The Addams Family","The Addams Family (Tiger LCD)",1992,"sm510",-1,6,3,0,"676ada238c389d1dd02dcb29731d69624f60b342",4096,"","088dbfbe760b782988bbfe6d29d89b8427844992","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_taddams,9,{{1,4},{1,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_taddams,9,0},
  {"tbatmana","Batman - The Animated Series","Batman: The Animated Series (Tiger LCD)",1992,"sm511",-1,7,3,0,"d55c2fb92fb9bd41d6001f42143691b84f3f389a",4096,"5c286ae1bfc943bbe8c8f4cdc9c8b73d9b3c186e","d8c52441466943254bffcd6449af47a9fad6296b","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tbatmana,5,{{0,0},{0,0},{0,0},{0,0}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tbatmana,5,0},
  {"trobocop3","Robocop 3","Robocop 3 (Tiger LCD)",1992,"sm510",-1,6,3,0,"3165c85e16c062d2d9d0c0f1b1f6bd6079b4de15",4096,"","e8f692deecf489be22be570510175b750d65d5c5","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_trobocop3,8,{{4,2},{3,2},{4,1},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_trobocop3,9,0},
  {"twworld","Wayne's World","Wayne's World (Tiger LCD)",1992,"sm510",-1,6,3,0,"539989e12bbc4a719818546c5edcfda02b98210e",4096,"","e9c5adfb02b860fb97968957f282e685b1a4e3bc","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_twworld,7,{{4,2},{3,2},{0,0},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_twworld,9,0},
  {"tdummies","The Incredible Crash Dummies","The Incredible Crash Dummies (Tiger LCD)",1993,"sm510",-1,5,3,0,"0b26913a3fd2fde2b39549f0f7cbc3daaa41eb50",4096,"","937b3edd9c0949b9f7d01ef8920ac63b61e64909","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tdummies,8,{{1,4},{1,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tdummies,8,0},
  {"tsddragon","Super Double Dragon","Super Double Dragon (Tiger LCD)",1993,"sm510",-1,6,3,0,"470eb2f09a58ef05eb0b7c8e11380ad1d8ce4e1a",4096,"","4e4acb1b97845e529522ba21de846ce1dc74357d","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tsddragon,8,{{1,4},{4,1},{0,0},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tsddragon,10,0},
  {"ttransf2","Transformers - Generation 2","Transformers: Generation 2 (Tiger LCD)",1993,"sm510",-1,6,3,0,"b1bc3887c5088b3fe359585658e5c5236c09af9e",4096,"","9ce35bbfe1ea61c431eccaf32274faa4181587da","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_ttransf2,9,{{1,4},{1,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_ttransf2,9,0},
  {"txmenpx","X-Men - Project X","X-Men: Project X (Tiger LCD)",1993,"sm510",-1,5,3,0,"f94b1e3e60f002398b39c98946469dd1a6aa8e77",4096,"","78ac7cd32b36f214b5e6eada725378ccbca91987","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_txmenpx,8,{{1,4},{1,2},{0,4},{0,0}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_txmenpx,8,0},
  {"tmigmax","Mighty Max","Mighty Max (Tiger LCD)",1994,"sm511",-1,7,3,0,"829c722bf2c9554cb22baa6e987034c417196cc4",4096,"6bf2e3e8cecf9ec659ca587d53a2428521b702d8","ade145888aee60aac1a184d5b35754711dab22a0","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tmigmax,6,{{2,4},{2,2},{0,0},{0,0}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tmigmax,6,0},
  {"topaliens","Operation Aliens","Operation: Aliens (Tiger LCD)",1994,"sm510",-1,5,3,0,"f18f7cf842cddecf90d05ab0f90257bb76514f54",4096,"","efac0833f421212a81a8fc9b35c97369375aa1a9","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_topaliens,8,{{1,4},{1,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_topaliens,8,0},
  {"tshadow","The Shadow","The Shadow (Tiger LCD)",1994,"sm510",-1,6,3,0,"30cae8b783a4f388193aee248fa18c6c1042e0ec",4096,"","94fcef33066e97266efcd0d91b60229859088b36","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tshadow,9,{{1,4},{1,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tshadow,9,0},
  {"tskelwarr","Skeleton Warriors - The Dark Crusade","Skeleton Warriors: The Dark Crusade (Tiger LCD)",1994,"sm510",-1,6,3,0,"74ff143605684df0c70db604a5f22dbf512044d7",4096,"","70e06a7fe8a1a8b8fee483c08522996da9917501","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tskelwarr,9,{{4,2},{3,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tskelwarr,9,0},
  {"tapollo13","Apollo 13","Apollo 13 (Tiger LCD)",1995,"sm510",-1,6,3,0,"d5de99d5e0ee08ec2ebeef7189ebac1c008d2e7d",4096,"","d67367212f2be1685de0f3acaebaae0dc67734c4","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tapollo13,10,{{1,4},{1,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tapollo13,10,0},
  {"tjdredd","Judge Dredd","Judge Dredd (Tiger LCD)",1995,"sm510",-1,6,3,0,"9a190197c5751b43a9ab2dc8c536934dc5fc5e83",4096,"","9838e2ae5806a48be595f53e6096b7c150b91651","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tjdredd,10,{{1,4},{1,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tjdredd,10,0},
  {"tkazaam","Kazaam","Kazaam (Tiger LCD)",1996,"sm510",-1,6,3,0,"fdaea736e1df46c19fca08ed981e9659e038d15a",4096,"","bcf64df4f342d16d5fd3d4cb503fceb1e5485591","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tkazaam,10,{{1,4},{1,2},{0,4},{2,2}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tkazaam,10,0},
  {"tsuperman","Superman","Superman (Tiger LCD)",1996,"sm511",-1,7,3,0,"dc01a89ac856133f948453aca5367b49d1b4b42b",4096,"81590f6a6c2b1aa53a9e9260a0e79eb4ce2f2d62","d25a0198a705ed84ef00a9020819d047f10192a6","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_tsuperman,6,{{2,4},{2,2},{0,0},{0,0}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_tsuperman,6,0},
  {"nsmb3","Super Mario Bros. 3","Super Mario Bros. 3 (Nelsonic)",1990,"sm530",-1,-1,3,0,"1271d15e6168d73852f8ade9ade4d5f3b1838bf5",2048,"94b5865fc669b7f6487845647866c06f4f581f63","2e95bdf55b8ba050efbd8fd27442a1872d93685f","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_nsmb3,8,{{0,128},{0,32},{0,16},{0,64}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_nsmb3,6,0},
  {"nsmw","Super Mario World","Super Mario World (Nelsonic)",1991,"sm530",-1,-1,3,0,"384ba68e597c7901cc9db2eb991cb80049113503",2048,"98d5f78b5bcf59a232ccb5c61210568948c4501b","cecf9bb7ad21896c9a68ca606359f2b6f9c08d5d","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_nsmw,8,{{0,128},{0,32},{0,16},{0,64}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_nsmw,6,0},
  {"nstarfox","Star Fox","Star Fox (Nelsonic)",1993,"sm530",-1,-1,3,0,"165cefeba9abc8725e55d15fdc218b07857d4cfe",2048,"32056467f796cb2e3c9f05c364419e7935fd1361","bed08fcc8e9fd20624052d91db90923897a1cf7c","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_nstarfox,8,{{0,128},{0,32},{0,16},{0,64}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_nstarfox,6,0},
  {"trthuball","Thunder Ball","Thunder Ball (Tronica)",1983,"sm510",-1,-1,3,0,"2d843b3520de66463e628cea9344a04015d1f5f1",4096,"","4cebe3c742c6947c6fddb8a84ae2f7d0cea1b527","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_trthuball,5,{{0,8},{0,1},{0,0},{0,0}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_trthuball,5,0},
  {"taynyoke","Secrets of the Ocean (Soviet Octopus)","Tayny okeana",1988,"sm5a",-1,-1,3,0,"07b4feb9265c83b159f96c7e8ee1c61a2cc17dc5",1856,"","1fe427a60bbf78fdf29ea401ec86b225098b68bb","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_gnw_octopus,3,{{-1,2},{-1,1},{0,0},{0,0}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_gnw_octopus,4,0},
  {"kosmicmt","Space Bridge (Soviet Fire)","Kosmicheskiy most",1989,"sm5a",-1,-1,3,0,"6b57120a0f9d2fd4dcd65ad57a5f32def71d905f",1856,"","6e72f7f517da754075af11283d71fc8d24ac0529","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_gnw_fire,3,{{-1,2},{-1,1},{0,0},{0,0}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_gnw_fire,4,0},
  {"vespovar","Merry Cook (Soviet Chef)","Vesyolyy povar",1989,"sm5a",-1,-1,3,0,"18261a80eec5bf768bb88b803c598f80e078c71f",1856,"","e15bf643f17b7ead37407c985e053e6434683d7c","",0,0,1,1,0,0,1,1,0,0,1,1,"",PAD_gnw_chef,4,{{1,8},{1,4},{0,0},{0,0}},0,{{0,0},{0,0},{0,0},{0,0}},ACT_gnw_chef,6,0}
};
