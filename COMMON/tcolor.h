#ifndef COMMON_TCOLOR_H_
#define COMMON_TCOLOR_H_

#pragma unmanaged

#include "tmath.h"

//red green blue
static const float C_RED[4]     = { 1.0f, 0.0f, 0.0f, 0.5f };
static const float C_GREEN[4]   = { 0.0f, 1.0f, 0.0f, 0.5f };
static const float C_BLUE[4]    = { 0.0f, 0.0f, 1.0f, 0.5f };
static const float C_YELLOW[4]  = { 1.0f, 1.0f, 0.0f, 0.5f };
static const float C_MAGENTA[4] = { 1.0f, 0.0f, 1.0f, 0.5f };
static const float C_CYAN[4]    = { 0.0f, 1.0f, 1.0f, 0.5f };

static const float C_DARK_RED[4]     = { 0.5f, 0.0f, 0.0f, 0.5f };
static const float C_DARK_GREEN[4]   = { 0.0f, 0.5f, 0.0f, 0.5f };
static const float C_DARK_BLUE[4]    = { 0.0f, 0.0f, 0.5f, 0.5f };
static const float C_DARK_YELLOW[4]  = { 0.5f, 0.5f, 0.0f, 0.5f };
static const float C_DARK_MAGENTA[4] = { 0.5f, 0.0f, 0.5f, 0.5f };
static const float C_DARK_CYAN[4]    = { 0.0f, 0.5f, 0.5f, 0.5f };

static const float C_WHITE[4]     = { 1.0f, 1.0f, 1.0f, 0.5f };
static const float C_GRAY[4]      = { 0.5f, 0.5f, 0.5f, 0.5f };
static const float C_BLACK[4]     = { 0.0f, 0.0f, 0.0f, 0.5f };

static const float C_SHIN64[1]    = { 64 };

// マスク（領域）を新しく作るときに順番に割り当てる色
static const int NUM_MASK_COLORS = 14;
static const EVec3i MASK_COLORS[NUM_MASK_COLORS] = {
  EVec3i(255,  0,  0), EVec3i(  0,  0,255),
  EVec3i(  0,255,255), EVec3i(255,  0,255), EVec3i(255,255,  0),
  EVec3i(  0,128,128), EVec3i(128,  0,128), EVec3i(128,128,  0),
  EVec3i(255,128,  0), EVec3i(  0,255,128), EVec3i(128,  0,255),
  EVec3i(128,255,  0), EVec3i(  0,128,255), EVec3i(255,  0,128),
};

#endif