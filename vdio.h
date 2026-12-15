#pragma once

#include "jo_mpeg.h"
#include <vector>
#include <cstdio>
#include <cstring>

class game_life
{
private:
	unsigned char* rgbx = nullptr;
	int32_t width = 0;
	int32_t height = 0;
public:
	struct pxl
	{
		int x; int y;
	};
	game_life(const char* name_file);
	void generation(size_t size_of_generation);
	bool is_out(pxl p);
	bool is_pixel_alive(pxl p);
	void set_pixel(pxl p, bool alive);
	int idx_(pxl p);
	~game_life()
	{
		free(rgbx);
	}
	//char at_x(size_t i, size_t d_);
	//char at_y(size_t i, size_t d_);
	//void make_file(s);
};