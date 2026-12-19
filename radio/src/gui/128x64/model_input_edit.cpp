/*
 * Copyright (C) OpenTX
 *
 * Based on code named
 *   th9x - http://code.google.com/p/th9x
 *   er9x - http://code.google.com/p/er9x
 *   gruvin9x - http://code.google.com/p/gruvin9x
 *
 * License GPLv2: http://www.gnu.org/licenses/gpl-2.0.html
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 */

#include "opentx.h"

#define EXPO_ONE_2ND_COLUMN (7*FW+3*FW+2)

int expoFn(int x)
{
  ExpoData * ed = expoAddress(s_currIdx);
  int16_t anas[NUM_INPUTS] = {0};
  applyExpos(anas, e_perout_mode_inactive_flight_mode, ed->srcRaw, x);
  return anas[ed->chn];
}

void drawFunction(FnFuncP fn, uint8_t offset)
{
  lcdDrawVerticalLine(CURVE_CENTER_X-offset, 0/*TODO CURVE_CENTER_Y-CURVE_SIDE_WIDTH*/, CURVE_SIDE_WIDTH*2, 0xee);
  lcdDrawHorizontalLine(CURVE_CENTER_X-CURVE_SIDE_WIDTH-offset, CURVE_CENTER_Y, CURVE_SIDE_WIDTH*2, 0xee);

  coord_t prev_yv = (coord_t)-1;

  for (int xv=-CURVE_SIDE_WIDTH; xv<=CURVE_SIDE_WIDTH; xv++) {
    coord_t yv = (LCD_H-1) - (((uint16_t)RESX + fn(xv * (RESX/CURVE_SIDE_WIDTH))) / 2 * (LCD_H-1) / RESX);
    yv = limit (0, yv, LCD_H-1);
    if (prev_yv != (coord_t)-1) {
      if (abs((int8_t)yv-prev_yv) <= 1) {
        lcdDrawPoint(CURVE_CENTER_X+xv-offset-1, prev_yv, FORCE);
      }
      else {
        uint8_t tmp = (prev_yv < yv ? 0 : 1);
        lcdDrawSolidVerticalLine(CURVE_CENTER_X+xv-offset-1, yv+tmp, prev_yv-yv);
      }
    }
    prev_yv = yv;
  }
}

enum ExposFields {
  EXPO_FIELD_INPUT_NAME,
  EXPO_FIELD_LINE_NAME,
  EXPO_FIELD_SOURCE,
  EXPO_FIELD_SCALE,
  EXPO_FIELD_WEIGHT,
  EXPO_FIELD_OFFSET,
  EXPO_FIELD_CURVE_LABEL,
  EXPO_FIELD_CURVE,
  CASE_FLIGHT_MODES(EXPO_FIELD_FLIGHT_MODES_LABEL)
  CASE_FLIGHT_MODES(EXPO_FIELD_FLIGHT_MODES)
  EXPO_FIELD_SWITCH,
  EXPO_FIELD_SIDE,
  EXPO_FIELD_TRIM,
  EXPO_FIELD_MAX
};

void menuModelExpoOne(event_t event)
{
#if defined(NAVIGATION_X7)
  if (event == EVT_KEY_LONG(KEY_MENU)) {
    pushMenu(menuChannelsView);
    killEvents(event);
  }
#elif defined(NAVIGATION_XLITE)
  if (event == EVT_KEY_LONG(KEY_SHIFT)) {
    pushMenu(menuChannelsView);
    killEvents(event);
  }
#endif
  ExpoData * ed = expoAddress(s_currIdx);
  drawSource(PSIZE(TR_MENUINPUTS)*FW+FW, 0, MIXSRC_FIRST_INPUT+ed->chn, 0);
  
  SUBMENU(STR_MENUINPUTS, EXPO_FIELD_MAX, {0, 0, 0, ed->srcRaw >= MIXSRC_FIRST_TELEM ? (uint8_t)0 : (uint8_t)HIDDEN_ROW, 0, 0, LABEL(Curve), 1, CASE_FLIGHT_MODES(LABEL(Flight Mode)) CASE_FLIGHT_MODES((MAX_FLIGHT_MODES-1) | NAVIGATION_LINE_BY_LINE) 0 /*, ...*/});

  int8_t sub = menuVerticalPosition;

  coord_t y = MENU_HEADER_HEIGHT + 1;

  for (uint8_t k=0; k<NUM_BODY_LINES; k++) {
    int i = k + menuVerticalOffset;
    for (int j=0; j<=i; ++j) {
      if (j<(int)DIM(mstate_tab) && mstate_tab[j] == HIDDEN_ROW) {
        ++i;
      }
    }
    LcdFlags attr = (sub==i ? (s_editMode>0 ? BLINK|INVERS : INVERS) : 0);

    switch (i) {
      case EXPO_FIELD_INPUT_NAME:
        editSingleName(EXPO_ONE_2ND_COLUMN-LEN_INPUT_NAME*FW, y, STR_INPUTNAME, g_model.inputNames[ed->chn], LEN_INPUT_NAME, event, attr);
        break;

      case EXPO_FIELD_LINE_NAME:
        editSingleName(EXPO_ONE_2ND_COLUMN-LEN_EXPOMIX_NAME*FW, y, STR_EXPONAME, ed->name, LEN_EXPOMIX_NAME, event, attr);
        break;

      case EXPO_FIELD_SOURCE:
        lcdDrawTextAlignedLeft(y, STR_SOURCE);
        drawSource(EXPO_ONE_2ND_COLUMN, y, ed->srcRaw, RIGHT|STREXPANDED|attr);
        if (attr) ed->srcRaw = checkIncDec(event, ed->srcRaw, INPUTSRC_FIRST, INPUTSRC_LAST, EE_MODEL|INCDEC_SOURCE|NO_INCDEC_MARKS, isSourceAvailableInInputs);
        break;

      case EXPO_FIELD_SCALE:
        lcdDrawTextAlignedLeft(y, STR_SCALE);
        drawSensorCustomValue(EXPO_ONE_2ND_COLUMN, y, (ed->srcRaw - MIXSRC_FIRST_TELEM)/3, convertTelemValue(ed->srcRaw - MIXSRC_FIRST_TELEM + 1, ed->scale),  RIGHT | attr);
        if (attr) ed->scale = checkIncDec(event, ed->scale, 0, maxTelemValue(ed->srcRaw - MIXSRC_FIRST_TELEM + 1), EE_MODEL);
        break;

      case EXPO_FIELD_WEIGHT:
        lcdDrawTextAlignedLeft(y, STR_WEIGHT);
        I6_RESET_DEFAULT(event, attr, ed->weight = 100)
        ed->weight = GVAR_MENU_ITEM(EXPO_ONE_2ND_COLUMN, y, ed->weight, MIN_EXPO_WEIGHT, 100, RIGHT | attr, 0, event);
        break;

      case EXPO_FIELD_OFFSET:
        lcdDrawTextAlignedLeft(y, STR_OFFSET);
        I6_RESET_DEFAULT(event, attr, ed->offset = 0)
        ed->offset = GVAR_MENU_ITEM(EXPO_ONE_2ND_COLUMN, y, ed->offset, -100, 100, RIGHT | attr, 0, event);
        break;

      case EXPO_FIELD_CURVE_LABEL:
        // OpenI6S skin: half-width band (left half only) - the right half
        // holds the curve graph box.
        lcdDrawFilledRect(0, y - 1, LCD_W / 2, FH + 1, SOLID, FORCE);
        lcdDrawText(2, y, STR_CURVE, INVERS);
        break;

      case EXPO_FIELD_CURVE:
        editCurveRef(EXPO_ONE_2ND_COLUMN, y, ed->curve, s_editMode > 0 ? event : 0, RIGHT | attr);
        break;

#if defined(FLIGHT_MODES)
      case EXPO_FIELD_FLIGHT_MODES_LABEL:
        // half-width band (left half only) - see EXPO_FIELD_CURVE_LABEL
        lcdDrawFilledRect(0, y - 1, LCD_W / 2, FH + 1, SOLID, FORCE);
        lcdDrawText(2, y, STR_FLMODE, INVERS);
        break;

      case EXPO_FIELD_FLIGHT_MODES:
        ed->flightModes = editFlightModes(EXPO_ONE_2ND_COLUMN-9*FW+1, y, event, ed->flightModes, attr);
        break;
#endif

      case EXPO_FIELD_SWITCH:
        ed->swtch = editSwitch(EXPO_ONE_2ND_COLUMN, y, ed->swtch, RIGHT | attr, event);
        break;

      case EXPO_FIELD_SIDE:
        ed->mode = 4 - editChoice(EXPO_ONE_2ND_COLUMN, y, STR_SIDE, STR_VSIDE, 4-ed->mode, 1, 3, RIGHT | attr, event);
        break;

      case EXPO_FIELD_TRIM:
        uint8_t not_stick = (ed->srcRaw > MIXSRC_Ail);
        int8_t carryTrim = -ed->carryTrim;
        lcdDrawTextAlignedLeft(y, STR_TRIM);
        lcdDrawTextAtIndex(EXPO_ONE_2ND_COLUMN, y, STR_VMIXTRIMS, (not_stick && carryTrim == 0) ? 0 : carryTrim+1, RIGHT | (menuHorizontalPosition==0 ? attr : 0));
        if (attr) ed->carryTrim = -checkIncDecModel(event, carryTrim, not_stick ? TRIM_ON : -TRIM_OFF, -TRIM_LAST);
        break;
    }
    y += FH;
  }

  // ---------------------------------------------------------------------
  // OpenI6S skin: compact bordered curve graph for the INPUTS (expo edit)
  // page.  The stock code drew drawFunction() across the whole right half of
  // the screen - from row 0 to row 63 - which overlapped the title bar and
  // the row cards.  Now the graph lives in its own 1-px framed box on the
  // right, below the title bar (rows 10..44) and above the Curve band row:
  //   outer box : x 64..126, y 10..44   (1-px border, drawn with FORCE|ROUND)
  //   inner area: x 65..125, y 11..43   (61 x 33 px)
  //   centre    : cx=95, cy=27          (dotted crosshair axes)
  //   curve     : xv -30..+30 -> input -RESX..RESX; y mapped onto t..b
  //   marker    : small cross at the current input value / expo output
  // ---------------------------------------------------------------------
  {
    // OpenI6S skin v2: the graph takes the whole RIGHT HALF of the screen
    // below the title bar: outer box x 64..126, y 9..63 (63 x 55 px);
    // inner area x 65..125, y 10..62 (61 x 53); centre (95, 36).
    // This page's section bands are drawn only on the LEFT half (x<64) so
    // they never run under the graph.
    const coord_t gx0 = 64, gx1 = 126;
    const coord_t gy0 = 9, gy1 = 63;
    const coord_t gl = gx0 + 1, gr = gx1 - 1;          // 65..125
    const coord_t gt = gy0 + 1, gb = gy1 - 1;          // 10..62
    const coord_t gcx = (gl + gr) / 2;                 // 95
    const coord_t gcy = (gt + gb) / 2;                 // 36
    const coord_t ghw = (gr - gl) / 2;                 // 30
    const coord_t ghh = (gb - gt) / 2;                 // 26

    // 1-px border (FORCE = ink, ROUND = keep the 4 corners)
    lcdDrawRect(gx0, gy0, gx1 - gx0 + 1, gy1 - gy0 + 1, SOLID, FORCE | ROUND);
    // centre axes, same dotted pattern (0xee) as the original crosshair
    // att=FORCE: set ink (not XOR) - otherwise the curve drawn later over
    // the dashes would toggle them off, leaving gaps in the diagonal.
    lcdDrawVerticalLine(gcx, gt, gb - gt + 1, 0xee, FORCE);
    lcdDrawHorizontalLine(gl, gcy, gr - gl + 1, 0xee, FORCE);

    // curve: for every graph column compute the expo output y
    coord_t prev_yv = (coord_t)-1;
    for (coord_t xv = -ghw; xv <= ghw; xv++) {
      int v = expoFn(xv * (RESX / ghw));               // output for this input
      coord_t yv = gb - (coord_t)(((uint32_t)(uint16_t)(RESX + v) * (gb - gt)) / (2 * RESX));
      if (yv < gt) yv = gt;
      if (yv > gb) yv = gb;
      if (prev_yv != (coord_t)-1) {
        if (prev_yv != yv) {
          coord_t y0 = (yv < prev_yv) ? yv : prev_yv;
          coord_t y1 = (yv < prev_yv) ? prev_yv : yv;
          lcdDrawSolidVerticalLine(gcx + xv, y0, y1 - y0 + 1, FORCE);
        }
      }
      prev_yv = yv;
    }

    // marker at the current input value / expo output (small cross)
    int x512 = getValue(ed->srcRaw);
    if (ed->srcRaw >= MIXSRC_FIRST_TELEM) {
      if (ed->scale > 0) x512 = (x512 * 1024) / convertTelemValue(ed->srcRaw - MIXSRC_FIRST_TELEM + 1, ed->scale);
    }
    x512 = limit(-1024, x512, 1024);
    int y512 = expoFn(x512);
    y512 = limit(-1024, y512, 1024);
    coord_t px = gcx + (coord_t)(x512 / (1024 / ghw));
    coord_t py = gb - (coord_t)(((uint32_t)(uint16_t)(RESX + y512) * (gb - gt)) / (2 * RESX));
    if (px < gl) px = gl;
    if (px > gr) px = gr;
    if (py < gt) py = gt;
    if (py > gb) py = gb;
    // pointer: 7x7 hollow ring + 3x3 filled centre dot.  (The old thin cross
    // vanished into the dashed centre crosshair when the stick is centred.)
    // Clipped to the graph interior (gl..gr, gt..gb): the part of the ring
    // that would stick out over the border / outside the box is not drawn.
    for (coord_t dy = -3; dy <= 3; ++dy) {
      for (coord_t dx = -3; dx <= 3; ++dx) {
        const bool ring = (dx == -3 || dx == 3 || dy == -3 || dy == 3);
        const bool dot = (dx >= -1 && dx <= 1 && dy >= -1 && dy <= 1);
        if (!ring && !dot) continue;
        const coord_t gx = px + dx, gy = py + dy;
        if (gx < gl || gx > gr || gy < gt || gy > gb) continue;   // clip to inner area
        lcdDrawPoint(gx, gy, FORCE);
      }
    }
  }
}
