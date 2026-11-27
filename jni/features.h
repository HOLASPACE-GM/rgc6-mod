#pragma once
#include <stdatomic.h>

static _Atomic float  fire_rate_mult   = 1.0f;
static _Atomic int    fire_rate_on     = 0;
static _Atomic int    explosive_on     = 0;
static _Atomic float  veh_max_speed    = 80.0f;
static _Atomic int    veh_speed_on     = 0;
static _Atomic int    shoot_from_car   = 0;
static _Atomic int    veh_invincible   = 0;
static _Atomic int    unlimited_ammo   = 0;
static _Atomic int    no_reload        = 0;
static _Atomic int    god_mode         = 0;
static _Atomic int    no_wanted        = 0;
static _Atomic float  walk_speed_mult  = 1.0f;
static _Atomic int    walk_speed_on    = 0;
