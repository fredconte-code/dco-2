/* Copyright (c) 2026 Conte Audio Lab */
/* The boot screen (fm1-base's APP_SPLASH): the DCO-2 lettering, drawn from its outline, over the DCO's waves. */
#pragma once
#include <stdint.h>

void splash_draw(uint16_t *px, int y0, int h);   /* rows y0 .. y0 + h - 1 into px (GFX_W wide) */
void splash_logo(int x, int y, uint16_t bg);     /* the lettering 64 px wide (13 high) at x, y over bg */
