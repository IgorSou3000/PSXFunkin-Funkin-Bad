/*
  This Source Code Form is subject to the terms of the Mozilla Public
  License, v. 2.0. If a copy of the MPL was not distributed with this
  file, You can obtain one at http://mozilla.org/MPL/2.0/.
*/

#include "walter.h"

#include "../mem.h"
#include "../archive.h"
#include "../stage.h"
#include "../main.h"

//YO MR WHITE!
#include "jesse.h"

//Walter White character structure
enum
{
	Walter_ArcMain_Body,
	
	Walter_Arc_Max,
};

typedef struct
{
	//Character base structure
	Character character;
	
	//Render data and state
	Gfx_Tex tex_body, tex_mouth; //I separated the mouth from the body so it will use way less ram
	u8 frame, tex_id;

	Character* jesse;
} Char_Walter;

//Walter White character definitions
static const CharFrame char_walter_frame[] = {
	//I'm repeating this so i can use the correct mouth sprite
	{Walter_ArcMain_Body, {  0,   0, 129, 148}, { 69, 148}}, //0 idle 1

	{Walter_ArcMain_Body, {  0,   0, 129, 148}, { 69, 148}}, //1 left 1
	{Walter_ArcMain_Body, {  0,   0, 129, 148}, { 69, 148}}, //2 left 2

	{Walter_ArcMain_Body, {  0,   0, 129, 148}, { 69, 148}}, //3 down 1
	{Walter_ArcMain_Body, {  0,   0, 129, 148}, { 69, 148}}, //4 down 2

	{Walter_ArcMain_Body, {  0,   0, 129, 148}, { 69, 148}}, //5 up 1
	{Walter_ArcMain_Body, {  0,   0, 129, 148}, { 69, 148}}, //6 up 2

	{Walter_ArcMain_Body, {  0,   0, 129, 148}, { 69, 148}}, //7 right 1
	{Walter_ArcMain_Body, {  0,   0, 129, 148}, { 69, 148}}, //8 right 2
};

static const Animation char_walter_anim[CharAnim_Max] = {
	{2, (const u8[]){ 0, ASCR_BACK, 1}}, //CharAnim_Idle
	{2, (const u8[]){ 1,  2, ASCR_BACK, 1}},         //CharAnim_Left
	{0, (const u8[]){ASCR_CHGANI, CharAnim_Idle}},   //CharAnim_LeftAlt
	{2, (const u8[]){ 3,  4, ASCR_BACK, 1}},         //CharAnim_Down
	{0, (const u8[]){ASCR_CHGANI, CharAnim_Idle}},   //CharAnim_DownAlt
	{2, (const u8[]){ 5,  6, ASCR_BACK, 1}},         //CharAnim_Up
	{0, (const u8[]){ASCR_CHGANI, CharAnim_Idle}},   //CharAnim_UpAlt
	{2, (const u8[]){ 7,  8, ASCR_BACK, 1}},         //CharAnim_Right
	{0, (const u8[]){ASCR_CHGANI, CharAnim_Idle}},   //CharAnim_RightAlt
};

//Walter White character functions
void Char_Walter_SetFrame(void *user, u8 frame)
{
	Char_Walter *this = (Char_Walter*)user;

	if (frame != this->frame)
		this->frame = frame;
}

void Char_Walter_Tick(Character *character)
{
	Char_Walter *this = (Char_Walter*)character;
	
	//Perform idle dance
	if ((character->pad_held & (INPUT_LEFT | INPUT_DOWN | INPUT_UP | INPUT_RIGHT)) == 0)
		Character_PerformIdle(character);

	//Draw Mouth
	RECT mouth_src = {
		this->frame % 7 * 32,
		this->frame / 7 * 32,
		32,
		32
	};

	const CharFrame* walter_src = &char_walter_frame[this->frame];

	RECT_FIXED mouth_dst = {
		character->x - (walter_src->off[0] << FIXED_SHIFT) + FIXED_DEC(83,1) - stage.camera.x,
		character->y - (walter_src->off[1] << FIXED_SHIFT) + FIXED_DEC(74,1) - stage.camera.y,
		mouth_src.w << FIXED_SHIFT,
		mouth_src.h << FIXED_SHIFT
	};

	Stage_DrawTex(&this->tex_mouth, &mouth_src, &mouth_dst, stage.camera.bzoom);
	
	//Animate and draw body
	Animatable_Animate(&character->animatable, (void*)this, Char_Walter_SetFrame);
	Character_Draw(character, &this->tex_body, &char_walter_frame[this->frame]);

	//Draw Jesse Pinkman
	this->jesse->tick(this->jesse);
}

void Char_Walter_SetAnim(Character *character, u8 anim)
{
	Char_Walter *this = (Char_Walter*)character;

	//Set animation
	if (stage.stage_id == StageId_1_1 && stage.song_step >= 571 && stage.song_step <= 703)
	{
		character->health_i = 2;
		this->jesse->set_anim(this->jesse, anim);
		Animatable_SetAnim(&character->animatable, CharAnim_Idle);
	}

	else
	{
		character->health_i = 1;
		Animatable_SetAnim(&character->animatable, anim);
		
	}
	Character_CheckStartSing(character);

	
}

void Char_Walter_Free(Character *character)
{
	Char_Walter *this = (Char_Walter*)character;

	this->jesse->free(this->jesse);
}

Character *Char_Walter_New(fixed_t x, fixed_t y)
{
	//Allocate walter object
	Char_Walter *this = Mem_Alloc(sizeof(Char_Walter));
	if (this == NULL)
	{
		sprintf(error_msg, "[Char_Walter_New] Failed to allocate walter object");
		ErrorLock();
		return NULL;
	}
	
	//Initialize character
	this->character.tick = Char_Walter_Tick;
	this->character.set_anim = Char_Walter_SetAnim;
	this->character.free = Char_Walter_Free;

	//Initialize Jesse boi
	this->jesse = Char_Jesse_New(x + FIXED_DEC(110,1), y - FIXED_DEC(15,1));
	
	Animatable_Init(&this->character.animatable, char_walter_anim);
	Character_Init((Character*)this, x, y);
	
	//Set character information
	this->character.spec = 0;
	
	this->character.health_i = 1;
	
	this->character.focus_x = FIXED_DEC(65,1);
	this->character.focus_y = FIXED_DEC(-105,1);
	this->character.focus_zoom = FIXED_DEC(1,1);
	
	//Load art
	Gfx_LoadTex(&this->tex_body, IO_Read("\\CHAR\\WALTERB.TIM;1"), GFX_LOADTEX_FREE);
	Gfx_LoadTex(&this->tex_mouth, IO_Read("\\CHAR\\WALTERM.TIM;1"), GFX_LOADTEX_FREE);

	//Initialize render state
	this->tex_id = this->frame = 0;
	
	return (Character*)this;
}
