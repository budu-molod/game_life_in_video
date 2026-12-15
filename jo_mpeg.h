#pragma once

#include <stdio.h>
#include <math.h>
#include <memory.h>

void jo_write_mpeg(FILE* fp, const unsigned char* rgbx, int width, int height, int fps);