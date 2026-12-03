#pragma once
#include <stdbool.h>
#include "util/gild_basic.h"

struct CritterInstanceStore;
bool serialize_instance_store(struct CritterInstanceStore *s, bool write, u32 save_file);
