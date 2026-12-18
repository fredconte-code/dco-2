/* Copyright (c) 2026 Conte Audio Lab */
/* The fm1-base build's one data unit (fm1.toml o2): the developer's OS ROM when tools/gen_data.py wrote
 * build/gen/aj_data_gen.c (on the include path), else none. */
#if defined(__has_include)
#if __has_include("aj_data_gen.c")
#include "aj_data_gen.c"
#define AJ_DATA_BUILT_IN 1
#endif
#endif
#ifndef AJ_DATA_BUILT_IN
#include "aj_data_none.c"
#endif
