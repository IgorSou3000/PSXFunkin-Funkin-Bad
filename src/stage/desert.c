/*
  This Source Code Form is subject to the terms of the Mozilla Public
  License, v. 2.0. If a copy of the MPL was not distributed with this
  file, You can obtain one at http://mozilla.org/MPL/2.0/.
*/

#include "desert.h"

#include "../archive.h"
#include "../mem.h"
#include "../stage.h"
#include "../timer.h"

//Desert background structure
typedef struct
{
	//Stage background base structure
	StageBack back;

	//Textures
	Gfx_Tex tex_back0; //Desert Background part 1
	Gfx_Tex tex_back1; //Desert Background part 2
	Gfx_Tex tex_clouds; //Desert Clouds
	Gfx_Tex tex_smoke; //Van Meth Smoke
} Back_Desert;

//Desert background functions
void Back_Desert_DrawFG(StageBack* back)
{
	if (stage.stage_id == StageId_1_1 && stage.song_step >= 704 && stage.song_step <= 800)
		stage.is_mexico = true;
	else
		stage.is_mexico = false;

	RECT_FIXED bartop_src = {
		FIXED_DEC(-SCREEN_WIDTH2,1), 
		FIXED_DEC(-SCREEN_HEIGHT2,1), 
		FIXED_DEC(SCREEN_WIDTH,1), 
		FIXED_DEC(33,1)
	};

	RECT_FIXED barbottom_src = {
		FIXED_DEC(-SCREEN_WIDTH2,1), 
		FIXED_DEC(SCREEN_HEIGHT2 - 33,1), 
		FIXED_DEC(SCREEN_WIDTH,1), 
		FIXED_DEC(33,1)
	};

	Stage_DrawRect(&bartop_src, stage.camera.bzoom, 0, 0, 0);
	Stage_DrawRect(&barbottom_src, stage.camera.bzoom, 0, 0, 0);
}

void Back_Desert_DrawBG(StageBack* back)
{
	Back_Desert *this = (Back_Desert*)back;

	fixed_t fx, fy;
	
	//Draw Van Meth Smoke
	fx = (stage.camera.x * 3) >> 2;
	fy = (stage.camera.y * 3) >> 2;

	u32 animation_speed = (animf_count / 4) % 3;

	RECT smoke_src = {
		(animation_speed % 2) * 117, 
		(animation_speed / 2) * 97, 
		117, 
		97
	};

	RECT_FIXED smoke_dst = {
		FIXED_DEC(25,1) - fx,
		FIXED_DEC(-105,1) - fy,
		smoke_src.w << FIXED_SHIFT,
		smoke_src.h << FIXED_SHIFT
	};

	Stage_BlendTex(&this->tex_smoke, &smoke_src, &smoke_dst, stage.camera.bzoom, 0);

	//Draw desert background
	RECT desert_src = {0, 0, 250, 200};
	RECT_FIXED desert_dst = {
		FIXED_DEC(-250,1) - fx,
		FIXED_DEC(-55,1) - fy,
		desert_src.w << FIXED_SHIFT,
		desert_src.h << FIXED_SHIFT
	};

	Stage_DrawTex(&this->tex_back0, &desert_src, &desert_dst, stage.camera.bzoom);

	desert_dst.x += desert_dst.w;
	Stage_DrawTex(&this->tex_back1, &desert_src, &desert_dst, stage.camera.bzoom);

	//Draw Clouds
	fx = stage.camera.x >> 1;
	fy = stage.camera.y >> 1;

	RECT clouds_src = {0, 0, 232, 101};
	RECT_FIXED clouds_dst = {
		FIXED_DEC(-250,1) - fx,
		FIXED_DEC(-131,1) - fy,
		clouds_src.w << FIXED_SHIFT,
		clouds_src.h << FIXED_SHIFT
	};

	Stage_DrawTex(&this->tex_clouds, &clouds_src, &clouds_dst, stage.camera.bzoom);

	clouds_src.y += clouds_src.h;
	clouds_dst.x += clouds_dst.w;
	Stage_DrawTex(&this->tex_clouds, &clouds_src, &clouds_dst, stage.camera.bzoom);

	//Draw Sky
	RECT_FIXED sky_dst = {
		FIXED_DEC(-SCREEN_WIDTH2,1), 
		FIXED_DEC(-SCREEN_HEIGHT2,1), 
		FIXED_DEC(SCREEN_WIDTH,1),
		FIXED_DEC(SCREEN_HEIGHT,1)
	};

	if (stage.is_mexico)
		Stage_DrawRect(&sky_dst, stage.camera.bzoom, 146, 207, 84);
	else
		Stage_DrawRect(&sky_dst, stage.camera.bzoom, 146, 222, 224);
}

void Back_Desert_Free(StageBack *back)
{
	Back_Desert *this = (Back_Desert*)back;
	
	//Free structure
	Mem_Free(this);
}

StageBack *Back_Desert_New(void)
{
	//Allocate background structure
	Back_Desert *this = (Back_Desert*)Mem_Alloc(sizeof(Back_Desert));
	if (this == NULL)
		return NULL;
	
	//Set background functions
	this->back.draw_fg = Back_Desert_DrawFG;
	this->back.draw_md = NULL;
	this->back.draw_bg = Back_Desert_DrawBG;
	this->back.free = Back_Desert_Free;
	
	//Load background textures
	IO_Data arc_back = IO_Read("\\WEEK1\\BACK.ARC;1");
	Gfx_LoadTex(&this->tex_back0, Archive_Find(arc_back, "back0.tim"), 0);
	Gfx_LoadTex(&this->tex_back1, Archive_Find(arc_back, "back1.tim"), 0);
	Gfx_LoadTex(&this->tex_clouds, Archive_Find(arc_back, "clouds.tim"), 0);
	Gfx_LoadTex(&this->tex_smoke, Archive_Find(arc_back, "smoke.tim"), 0);
	Mem_Free(arc_back);
	
	return (StageBack*)this;
}
