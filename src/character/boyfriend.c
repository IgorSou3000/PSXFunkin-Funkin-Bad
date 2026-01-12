/*
  This Source Code Form is subject to the terms of the Mozilla Public
  License, v. 2.0. If a copy of the MPL was not distributed with this
  file, You can obtain one at http://mozilla.org/MPL/2.0/.
*/

#include "boyfriend.h"

#include "../mem.h"
#include "../archive.h"
#include "../stage.h"
#include "../random.h"
#include "../main.h"

//Boyfriend skull fragments
static SkullFragment char_boyfriend_skull[15] = {
	{ 1 * 8, -87 * 8, -13, -13},
	{ 9 * 8, -88 * 8,   5, -22},
	{18 * 8, -87 * 8,   9, -22},
	{26 * 8, -85 * 8,  13, -13},
	
	{-3 * 8, -82 * 8, -13, -11},
	{ 8 * 8, -85 * 8,  -9, -15},
	{20 * 8, -82 * 8,   9, -15},
	{30 * 8, -79 * 8,  13, -11},
	
	{-1 * 8, -74 * 8, -13, -5},
	{ 8 * 8, -77 * 8,  -9, -9},
	{19 * 8, -75 * 8,   9, -9},
	{26 * 8, -74 * 8,  13, -5},
	
	{ 5 * 8, -73 * 8, -5, -3},
	{14 * 8, -76 * 8,  9, -6},
	{26 * 8, -67 * 8, 15, -3},
};

//Boyfriend player types
enum
{
	Boyfriend_ArcMain_BF0,
	Boyfriend_ArcMain_BF1,
	Boyfriend_ArcMain_BF2,
	Boyfriend_ArcMain_BF3,
	Boyfriend_ArcMain_Dead0, //BREAK
	
	Boyfriend_ArcMain_Max,
};

enum
{
	Boyfriend_ArcDead_Dead1, //Mic Drop
	Boyfriend_ArcDead_Dead2, //Twitch
	Boyfriend_ArcDead_Retry, //Retry prompt
	
	Boyfriend_ArcDead_Max,
};

#define Boyfriend_Arc_Max Boyfriend_ArcMain_Max

typedef struct
{
	//Character base structure
	Character character;
	
	//Render data and state
	IO_Data arc_main, arc_dead;
	CdlFILE file_dead_arc; //dead.arc file position
	IO_Data arc_ptr[Boyfriend_Arc_Max];
	
	Gfx_Tex tex, tex_retry;
	u8 frame, tex_id;
	
	u8 retry_bump;
	
	SkullFragment skull[COUNT_OF(char_boyfriend_skull)];
	u8 skull_scale;
} Char_Boyfriend;

//Boyfriend player definitions
static const CharFrame char_boyfriend_frame[] = {
	{Boyfriend_ArcMain_BF0, {  0,   0, 120, 114}, { 76, 114}}, //0 idle 1
	{Boyfriend_ArcMain_BF0, {121,   0, 119, 115}, { 76, 115}}, //1 idle 2
	{Boyfriend_ArcMain_BF0, {  0, 115, 120, 117}, { 74, 117}}, //2 idle 3
	{Boyfriend_ArcMain_BF0, {121, 116, 121, 118}, { 74, 118}}, //3 idle 4
	{Boyfriend_ArcMain_BF1, {  0,   0, 121, 119}, { 74, 119}}, //4 idle 5
	
	{Boyfriend_ArcMain_BF1, {122,   0, 121, 123}, { 83, 123}}, //5 left 1
	{Boyfriend_ArcMain_BF1, {  0, 120, 121, 121}, { 81, 121}}, //6 left 2
	
	{Boyfriend_ArcMain_BF1, {122, 124, 120, 114}, { 82, 114}}, //7 down 1
	{Boyfriend_ArcMain_BF2, {  0,   0, 120, 116}, { 80, 116}}, //8 down 2
	
	{Boyfriend_ArcMain_BF2, {121,   0, 122, 126}, { 74, 126}}, //9 up 1
	{Boyfriend_ArcMain_BF2, {  0, 117, 122, 124}, { 76, 124}}, //10 up 2
	
	{Boyfriend_ArcMain_BF2, {123, 127, 121, 119}, { 71, 119}}, //11 right 1
	{Boyfriend_ArcMain_BF3, {  0,   0, 121, 119}, { 73, 119}}, //12 right 2

	{Boyfriend_ArcMain_Dead0, {  0,   0, 108, 104}, { 53,  98}}, //13 dead0 0
	{Boyfriend_ArcMain_Dead0, {113,   0, 109, 103}, { 53,  98}}, //14 dead0 1
	{Boyfriend_ArcMain_Dead0, {  0, 107, 109, 103}, { 53,  98}}, //15 dead0 2
	{Boyfriend_ArcMain_Dead0, {128, 107, 110, 102}, { 53,  98}}, //16 dead0 3
	
	{Boyfriend_ArcDead_Dead1, {  0,   2, 109, 102}, { 53,  98}}, //17 dead1 0
	{Boyfriend_ArcDead_Dead1, {113,   1, 109, 102}, { 53,  98}}, //18 dead1 1
	{Boyfriend_ArcDead_Dead1, {  0, 106, 109, 109}, { 53,  98}}, //19 dead1 2
	{Boyfriend_ArcDead_Dead1, {128, 107, 110, 108}, { 53,  98}}, //20 dead1 3
	
	{Boyfriend_ArcDead_Dead2, {  0,   0, 110, 108}, { 53,  98}}, //21 dead2 body twitch 0
	{Boyfriend_ArcDead_Dead2, {113,   0, 110, 108}, { 53,  98}}, //22 dead2 body twitch 1
	{Boyfriend_ArcDead_Dead2, {  0, 114, 110, 108}, { 53,  98}}, //23 dead2 balls twitch 0
	{Boyfriend_ArcDead_Dead2, {114, 114, 110, 108}, { 53,  98}}, //24 dead2 balls twitch 1
};

static const Animation char_boyfriend_anim[PlayerAnim_Max] = {
	{2, (const u8[]){ 0,  1,  2,  3,  4, ASCR_BACK, 1}}, //CharAnim_Idle
	{2, (const u8[]){ 5,  6, ASCR_BACK, 1}},             //CharAnim_Left
	{0, (const u8[]){ASCR_CHGANI, CharAnim_Idle}},       //CharAnim_LeftAlt
	{2, (const u8[]){ 7,  8, ASCR_BACK, 1}},             //CharAnim_Down
	{0, (const u8[]){ASCR_CHGANI, CharAnim_Idle}},       //CharAnim_DownAlt
	{2, (const u8[]){ 9, 10, ASCR_BACK, 1}},             //CharAnim_Up
	{0, (const u8[]){ASCR_CHGANI, CharAnim_Idle}},       //CharAnim_UpAlt
	{2, (const u8[]){11, 12, ASCR_BACK, 1}},             //CharAnim_Right
	{0, (const u8[]){ASCR_CHGANI, CharAnim_Idle}},       //CharAnim_RightAlt
	
	{0, (const u8[]){ASCR_CHGANI, CharAnim_Idle}},       //PlayerAnim_LeftMiss
	{0, (const u8[]){ASCR_CHGANI, CharAnim_Idle}},       //PlayerAnim_DownMiss
	{0, (const u8[]){ASCR_CHGANI, CharAnim_Idle}},     	 //PlayerAnim_UpMiss
	{0, (const u8[]){ASCR_CHGANI, CharAnim_Idle}},     	 //PlayerAnim_RightMiss
	
	{2, (const u8[]){13, 14, 15, ASCR_BACK, 1}},         //PlayerAnim_Peace
	{2, (const u8[]){16, 17, 18, 19, ASCR_REPEAT}},      //PlayerAnim_Sweat
	
	{5, (const u8[]){13, 14, 15, 16, 16, 16, 16, 16, 16, 16, ASCR_CHGANI, PlayerAnim_Dead1}}, //PlayerAnim_Dead0
	{5, (const u8[]){16, ASCR_REPEAT}},                                                       //PlayerAnim_Dead1
	{3, (const u8[]){17, 18, 19, 20, 20, 20, 20, 20, 20, 20, ASCR_CHGANI, PlayerAnim_Dead3}}, //PlayerAnim_Dead2
	{3, (const u8[]){20, ASCR_REPEAT}},                                                       //PlayerAnim_Dead3
	{3, (const u8[]){21, 22, 20, 20, 20, 20, 20, ASCR_CHGANI, PlayerAnim_Dead3}},             //PlayerAnim_Dead4
	{3, (const u8[]){23, 24, 20, 20, 20, 20, 20, ASCR_CHGANI, PlayerAnim_Dead3}},             //PlayerAnim_Dead5
	
	{10, (const u8[]){20, 20, 20, ASCR_BACK, 1}}, //PlayerAnim_Dead4
	{ 3, (const u8[]){23, 24, 20, ASCR_REPEAT}},  //PlayerAnim_Dead5
};

//Boyfriend player functions
void Char_Boyfriend_SetFrame(void *user, u8 frame)
{
	Char_Boyfriend *this = (Char_Boyfriend*)user;
	
	//Check if this is a new frame
	if (frame != this->frame)
	{
		//Check if new art shall be loaded
		const CharFrame *cframe = &char_boyfriend_frame[this->frame = frame];
		if (cframe->tex != this->tex_id)
			Gfx_LoadTex(&this->tex, this->arc_ptr[this->tex_id = cframe->tex], 0);
	}
}

void Char_Boyfriend_Tick(Character *character)
{
	Char_Boyfriend *this = (Char_Boyfriend*)character;
	
	//Handle animation updates
	if ((character->pad_held & (INPUT_LEFT | INPUT_DOWN | INPUT_UP | INPUT_RIGHT)) == 0 ||
	    (character->animatable.anim != CharAnim_Left &&
	     character->animatable.anim != CharAnim_LeftAlt &&
	     character->animatable.anim != CharAnim_Down &&
	     character->animatable.anim != CharAnim_DownAlt &&
	     character->animatable.anim != CharAnim_Up &&
	     character->animatable.anim != CharAnim_UpAlt &&
	     character->animatable.anim != CharAnim_Right &&
	     character->animatable.anim != CharAnim_RightAlt))
		Character_CheckEndSing(character);
	
	if (stage.flag & STAGE_FLAG_JUST_STEP)
	{
		//Perform idle dance
		if (Animatable_Ended(&character->animatable) &&
			(character->animatable.anim != CharAnim_Left &&
		     character->animatable.anim != CharAnim_LeftAlt &&
		     character->animatable.anim != PlayerAnim_LeftMiss &&
		     character->animatable.anim != CharAnim_Down &&
		     character->animatable.anim != CharAnim_DownAlt &&
		     character->animatable.anim != PlayerAnim_DownMiss &&
		     character->animatable.anim != CharAnim_Up &&
		     character->animatable.anim != CharAnim_UpAlt &&
		     character->animatable.anim != PlayerAnim_UpMiss &&
		     character->animatable.anim != CharAnim_Right &&
		     character->animatable.anim != CharAnim_RightAlt &&
		     character->animatable.anim != PlayerAnim_RightMiss) &&
			(stage.song_step & 0x7) == 0)
			character->set_anim(character, CharAnim_Idle);
	}
	
	//Retry screen
	if (character->animatable.anim >= PlayerAnim_Dead3)
	{
		//Tick skull fragments
		if (this->skull_scale)
		{
			SkullFragment *frag = this->skull;
			for (size_t i = 0; i < COUNT_OF_MEMBER(Char_Boyfriend, skull); i++, frag++)
			{
				//Draw fragment
				RECT frag_src = {
					(i & 1) ? 112 : 96,
					(i >> 1) << 4,
					16,
					16
				};
				fixed_t skull_dim = (FIXED_DEC(16,1) * this->skull_scale) >> 6;
				fixed_t skull_rad = skull_dim >> 1;
				RECT_FIXED frag_dst = {
					character->x + (((fixed_t)frag->x << FIXED_SHIFT) >> 3) - skull_rad - stage.camera.x,
					character->y + (((fixed_t)frag->y << FIXED_SHIFT) >> 3) - skull_rad - stage.camera.y,
					skull_dim,
					skull_dim,
				};
				Stage_DrawTex(&this->tex_retry, &frag_src, &frag_dst, FIXED_MUL(stage.camera.zoom, stage.bump));
				
				//Move fragment
				frag->x += frag->xsp;
				frag->y += ++frag->ysp;
			}
			
			//Decrease scale
			this->skull_scale--;
		}
		
		//Draw input options
		u8 input_scale = 16 - this->skull_scale;
		if (input_scale > 16)
			input_scale = 0;
		
		RECT button_src = {
			 0, 96,
			16, 16
		};
		RECT_FIXED button_dst = {
			character->x - FIXED_DEC(32,1) - stage.camera.x,
			character->y - FIXED_DEC(88,1) - stage.camera.y,
			(FIXED_DEC(16,1) * input_scale) >> 4,
			FIXED_DEC(16,1),
		};
		
		//Cross - Retry
		Stage_DrawTex(&this->tex_retry, &button_src, &button_dst, FIXED_MUL(stage.camera.zoom, stage.bump));
		
		//Circle - Blueball
		button_src.x = 16;
		button_dst.y += FIXED_DEC(56,1);
		Stage_DrawTex(&this->tex_retry, &button_src, &button_dst, FIXED_MUL(stage.camera.zoom, stage.bump));
		
		//Draw 'RETRY'
		u8 retry_frame;
		
		if (character->animatable.anim == PlayerAnim_Dead6)
		{
			//Selected retry
			retry_frame = 2 - (this->retry_bump >> 3);
			if (retry_frame >= 3)
				retry_frame = 0;
			if (this->retry_bump & 2)
				retry_frame += 3;
			
			if (++this->retry_bump == 0xFF)
				this->retry_bump = 0xFD;
		}
		else
		{
			//Idle
			retry_frame = 1 +  (this->retry_bump >> 2);
			if (retry_frame >= 3)
				retry_frame = 0;
			
			if (++this->retry_bump >= 55)
				this->retry_bump = 0;
		}
		
		RECT retry_src = {
			(retry_frame & 1) ? 48 : 0,
			(retry_frame >> 1) << 5,
			48,
			32
		};
		RECT_FIXED retry_dst = {
			character->x -  FIXED_DEC(7,1) - stage.camera.x,
			character->y - FIXED_DEC(92,1) - stage.camera.y,
			FIXED_DEC(48,1),
			FIXED_DEC(32,1),
		};
		Stage_DrawTex(&this->tex_retry, &retry_src, &retry_dst, FIXED_MUL(stage.camera.zoom, stage.bump));
	}
	
	//Animate and draw character
	Animatable_Animate(&character->animatable, (void*)this, Char_Boyfriend_SetFrame);
	Character_Draw(character, &this->tex, &char_boyfriend_frame[this->frame]);
}

void Char_Boyfriend_SetAnim(Character *character, u8 anim)
{
	Char_Boyfriend *this = (Char_Boyfriend*)character;
	
	//Perform animation checks
	switch (anim)
	{
		case PlayerAnim_Dead0:
			//Begin reading dead.arc and adjust focus
			this->arc_dead = IO_AsyncReadFile(&this->file_dead_arc);
			character->focus_x = FIXED_DEC(0,1);
			character->focus_y = FIXED_DEC(-40,1);
			character->focus_zoom = FIXED_DEC(125,100);
			break;
		case PlayerAnim_Dead2:
			//Unload main.arc
			Mem_Free(this->arc_main);
			this->arc_main = this->arc_dead;
			this->arc_dead = NULL;
			
			//Find dead.arc files
			const char **pathp = (const char *[]){
				"dead1.tim", //Boyfriend_ArcDead_Dead1
				"dead2.tim", //Boyfriend_ArcDead_Dead2
				"retry.tim", //Boyfriend_ArcDead_Retry
				NULL
			};
			IO_Data *arc_ptr = this->arc_ptr;
			for (; *pathp != NULL; pathp++)
				*arc_ptr++ = Archive_Find(this->arc_main, *pathp);
			
			//Load retry art
			Gfx_LoadTex(&this->tex_retry, this->arc_ptr[Boyfriend_ArcDead_Retry], 0);
			break;
	}
	
	//Set animation
	Animatable_SetAnim(&character->animatable, anim);
	Character_CheckStartSing(character);
}

void Char_Boyfriend_Free(Character *character)
{
	Char_Boyfriend *this = (Char_Boyfriend*)character;
	
	//Free art
	Mem_Free(this->arc_main);
	Mem_Free(this->arc_dead);
}

Character *Char_Boyfriend_New(fixed_t x, fixed_t y)
{
	//Allocate boyfriend object
	Char_Boyfriend *this = Mem_Alloc(sizeof(Char_Boyfriend));
	if (this == NULL)
	{
		sprintf(error_msg, "[Char_Boyfriend_New] Failed to allocate boyfriend object");
		ErrorLock();
		return NULL;
	}
	
	//Initialize character
	this->character.tick = Char_Boyfriend_Tick;
	this->character.set_anim = Char_Boyfriend_SetAnim;
	this->character.free = Char_Boyfriend_Free;
	
	Animatable_Init(&this->character.animatable, char_boyfriend_anim);
	Character_Init((Character*)this, x, y);
	
	//Set character information
	this->character.spec = 0;
	
	this->character.health_i = 0;
	
	this->character.focus_x = FIXED_DEC(-35,1);
	this->character.focus_y = FIXED_DEC(-105,1);
	this->character.focus_zoom = FIXED_DEC(1,1);
	
	//Load art
	this->arc_main = IO_Read("\\CHAR\\BF.ARC;1");
	this->arc_dead = NULL;
	IO_FindFile(&this->file_dead_arc, "\\CHAR\\BFDEAD.ARC;1");
	
	const char **pathp = (const char *[]){
		"bf0.tim",   //Boyfriend_ArcMain_BF0
		"bf1.tim",   //Boyfriend_ArcMain_BF1
		"bf2.tim",   //Boyfriend_ArcMain_BF2
		"bf3.tim",   //Boyfriend_ArcMain_BF3
		"dead0.tim", //Boyfriend_ArcMain_Dead0
		NULL
	};
	IO_Data *arc_ptr = this->arc_ptr;
	for (; *pathp != NULL; pathp++)
		*arc_ptr++ = Archive_Find(this->arc_main, *pathp);
	
	//Initialize render state
	this->tex_id = this->frame = 0xFF;
	
	//Initialize player state
	this->retry_bump = 0;
	
	//Copy skull fragments
	memcpy(this->skull, char_boyfriend_skull, sizeof(char_boyfriend_skull));
	this->skull_scale = 64;
	
	SkullFragment *frag = this->skull;
	for (size_t i = 0; i < COUNT_OF_MEMBER(Char_Boyfriend, skull); i++, frag++)
	{
		//Randomize trajectory
		frag->xsp += RandomRange(-4, 4);
		frag->ysp += RandomRange(-2, 2);
	}
	
	return (Character*)this;
}
