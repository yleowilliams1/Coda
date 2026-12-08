#pragma once
#include <raylib.h>
#include "instance.h"
#include "map.h"

void update_player(struct CritterInstance *p, struct Map *m, Camera2D cam);
