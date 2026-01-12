/*
  This Source Code Form is subject to the terms of the Mozilla Public
  License, v. 2.0. If a copy of the MPL was not distributed with this
  file, You can obtain one at http://mozilla.org/MPL/2.0/.
*/

#include "jesse.h"

#include "../mem.h"
#include "../archive.h"
#include "../stage.h"
#include "../main.h"

//Jesse Pinkman character structure
enum
{
	Jesse_ArcMain_Idle0,
	Jesse_ArcMain_Idle1,
	Jesse_ArcMain_Left,
	Jesse_ArcMain_Down,
	Jesse_ArcMain_Up,
	Jesse_ArcMain_Right,
	
	Jesse_Arc_Max,
};

typedef struct
{
	//Character base structure
	Character character;
	
	//Render data and state
	IO_Data arc_main;
	IO_Data arc_ptr[Jesse_Arc_Max];
	
	Gfx_Tex tex;
	u8 frame, tex_id;
} Char_Jesse;

//Jesse Pinkman character definitions
static const CharFrame char_jesse_frame[] = {
	{Jesse_ArcMain_Idle0, {  0,   0,  95, 131}, { 76, 131}}, //0 idle 1
	{Jesse_ArcMain_Idle0, { 96,   0,  96, 131}, { 76, 131}}, //1 idle 2
	{Jesse_ArcMain_Idle1, {  0,   0,  92, 132}, { 74, 132}}, //2 idle 3
	{Jesse_ArcMain_Idle1, { 93,   0,  90, 133}, { 73, 133}}, //3 idle 4
	
	{Jesse_ArcMain_Left, {  0,   0,  92, 137}, { 79, 137}}, //4 left 1
	{Jesse_ArcMain_Left, { 93,   0,  91, 137}, { 78, 137}}, //5 left 2
	
	{Jesse_ArcMain_Down, {  0,   0,  93, 132}, { 77, 132}}, //6 down 1
	{Jesse_ArcMain_Down, { 94,   0,  89, 137}, { 74, 137}}, //7 down 2
	
	{Jesse_ArcMain_Up, {  0,   0,  95, 138}, { 74, 138}}, //8 up 1
	{Jesse_ArcMain_Up, { 96,   0,  94, 136}, { 75, 136}}, //9 up 2
	
	{Jesse_ArcMain_Right, {  0,   0,  91, 137}, { 71, 137}}, //10 right 1
	{Jesse_ArcMain_Right, { 92,   0,  90, 137}, { 73, 137}}, //11 right 2
};

static const Animation char_jesse_anim[CharAnim_Max] = {
	{2, (const u8[]){ 0,  1,  2,  3, ASCR_BACK, 1}}, //CharAnim_Idle
	{2, (const u8[]){ 4,  5, ASCR_BACK, 1}},         //CharAnim_Left
	{0, (const u8[]){ASCR_CHGANI, CharAnim_Idle}},   //CharAnim_LeftAlt
	{2, (const u8[]){ 6,  7, ASCR_BACK, 1}},         //CharAnim_Down
	{0, (const u8[]){ASCR_CHGANI, CharAnim_Idle}},   //CharAnim_DownAlt
	{2, (const u8[]){ 8,  9, ASCR_BACK, 1}},         //CharAnim_Up
	{0, (const u8[]){ASCR_CHGANI, CharAnim_Idle}},   //CharAnim_UpAlt
	{2, (const u8[]){10, 11, ASCR_BACK, 1}},         //CharAnim_Right
	{0, (const u8[]){ASCR_CHGANI, CharAnim_Idle}},   //CharAnim_RightAlt
};

//Jesse Pinkman character functions
void Char_Jesse_SetFrame(void *user, u8 frame)
{
	Char_Jesse *this = (Char_Jesse*)user;
	
	//Check if this is a new frame
	if (frame != this->frame)
	{
		//Check if new art shall be loaded
		const CharFrame *cframe = &char_jesse_frame[this->frame = frame];
		if (cframe->tex != this->tex_id)
			Gfx_LoadTex(&this->tex, this->arc_ptr[this->tex_id = cframe->tex], 0);
	}
}

void Char_Jesse_Tick(Character *character)
{
	Char_Jesse *this = (Char_Jesse*)character;
	
	//Perform idle dance
	if ((character->pad_held & (INPUT_LEFT | INPUT_DOWN | INPUT_UP | INPUT_RIGHT)) == 0)
		Character_PerformIdle(character);
	
	//Animate and draw
	Animatable_Animate(&character->animatable, (void*)this, Char_Jesse_SetFrame);
	Character_Draw(character, &this->tex, &char_jesse_frame[this->frame]);
}

void Char_Jesse_SetAnim(Character *character, u8 anim)
{
	//Set animation
	Animatable_SetAnim(&character->animatable, anim);
	Character_CheckStartSing(character);
}

void Char_Jesse_Free(Character *character)
{
	Char_Jesse *this = (Char_Jesse*)character;
	
	//Free art
	Mem_Free(this->arc_main);
}

Character *Char_Jesse_New(fixed_t x, fixed_t y)
{
	//Allocate jesse object
	Char_Jesse *this = Mem_Alloc(sizeof(Char_Jesse));
	if (this == NULL)
	{
		sprintf(error_msg, "[Char_Jesse_New] Failed to allocate jesse object");
		ErrorLock();
		return NULL;
	}
	
	//Initialize character
	this->character.tick = Char_Jesse_Tick;
	this->character.set_anim = Char_Jesse_SetAnim;
	this->character.free = Char_Jesse_Free;
	
	Animatable_Init(&this->character.animatable, char_jesse_anim);
	Character_Init((Character*)this, x, y);
	
	//Set character information
	this->character.spec = 0;
	
	this->character.health_i = 1;
	
	this->character.focus_x = FIXED_DEC(65,1);
	this->character.focus_y = FIXED_DEC(-115,1);
	this->character.focus_zoom = FIXED_DEC(1,1);
	
	//Load art
	this->arc_main = IO_Read("\\CHAR\\JESSE.ARC;1");
	
	const char **pathp = (const char *[]){
		"idle0.tim", //Jesse Pinkman_ArcMain_Idle0
		"idle1.tim", //Jesse Pinkman_ArcMain_Idle1
		"left.tim",  //Jesse Pinkman_ArcMain_Left
		"down.tim",  //Jesse Pinkman_ArcMain_Down
		"up.tim",    //Jesse Pinkman_ArcMain_Up
		"right.tim", //Jesse Pinkman_ArcMain_Right
		NULL
	};
	IO_Data *arc_ptr = this->arc_ptr;
	for (; *pathp != NULL; pathp++)
		*arc_ptr++ = Archive_Find(this->arc_main, *pathp);
	
	//Initialize render state
	this->tex_id = this->frame = 0xFF;
	
	return (Character*)this;
}
