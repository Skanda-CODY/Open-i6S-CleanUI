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

#if defined(GVARS_IN_CURVES_SCREEN)
  #warning "define still not added to CMakeLists.txt"
  #define CURVE_SELECTED() (sub >= 0 && sub < MAX_CURVES)
  #define GVAR_SELECTED()  (sub >= MAX_CURVES)
#else
  #define CURVE_SELECTED() (sub >= 0)
#endif

void drawCurve(coord_t offset)
{
  drawFunction(applyCurrentCurve, offset);
  
  uint8_t i = 0;
  do {
    point_t point = getPoint(i);
    i++;
    if (point.x == 0) break;
    lcdDrawFilledRect(point.x-offset, point.y-1, 3, 3, SOLID, FORCE); // do markup square
  } while (1);
}

// OpenI6S skin: bordered curve graph for the CURVES list page.
// Geometry identical to the INPUTS expo graph:
//   outer box x 64..126, y 9..63 (63 x 55, 1-px border FORCE|ROUND)
//   inner     x 65..125, y 10..62, centre (95, 36), half width 30, half height 26
//   dotted centre crosshair (pattern 0xee, FORCE = ink)
//   curve of the selected curve (applyCurrentCurve) in FORCE strokes
//   3x3 point markers from getPoint() remapped from the old full-screen
//   coordinate system into this box.
static void drawCurveInBox()
{
  const coord_t gx0 = 64, gx1 = 126;
  const coord_t gy0 = 9, gy1 = 63;
  const coord_t gl = gx0 + 1, gr = gx1 - 1;          // 65..125
  const coord_t gt = gy0 + 1, gb = gy1 - 1;          // 10..62
  const coord_t gcx = (gl + gr) / 2;                 // 95
  const coord_t gcy = (gt + gb) / 2;                 // 36
  const coord_t ghw = (gr - gl) / 2;                 // 30

  lcdDrawRect(gx0, gy0, gx1 - gx0 + 1, gy1 - gy0 + 1, SOLID, FORCE | ROUND);
  lcdDrawVerticalLine(gcx, gt, gb - gt + 1, 0xee, FORCE);
  lcdDrawHorizontalLine(gl, gcy, gr - gl + 1, 0xee, FORCE);

  // curve line
  coord_t prev_yv = (coord_t)-1;
  for (coord_t xv = -ghw; xv <= ghw; xv++) {
    int v = applyCurrentCurve(xv * (RESX / ghw));
    coord_t yv = gb - (coord_t)(((uint32_t)(uint16_t)(RESX + v) * (gb - gt)) / (2 * RESX));
    if (yv < gt) yv = gt;
    if (yv > gb) yv = gb;
    if (prev_yv != (coord_t)-1) {
      // always draw the segment (even when yv == prev_yv -> 1 px), so a flat
      // curve is drawn as a solid line as well
      coord_t y0 = (yv < prev_yv) ? yv : prev_yv;
      coord_t y1 = (yv < prev_yv) ? prev_yv : yv;
      lcdDrawSolidVerticalLine(gcx + xv, y0, y1 - y0 + 1, FORCE);
    }
    prev_yv = yv;
  }

  // point markers: getPoint() returns coordinates of the old full-screen
  // graph (x CURVE_CENTER_X-1-CURVE_SIDE_WIDTH .. +2*CURVE_SIDE_WIDTH,
  // y CURVE_CENTER_Y +/- CURVE_SIDE_WIDTH-1) -> remap linearly into the box
  for (uint8_t i = 0; i < 5 + g_model.curves[s_currIdxSubMenu].points; i++) {
    point_t point = getPoint(i);
    if (point.x == 0) break;
    coord_t bx = gl + (coord_t)((int32_t)(point.x - (CURVE_CENTER_X - 1 - CURVE_SIDE_WIDTH)) * (gr - gl) / (2 * CURVE_SIDE_WIDTH));
    coord_t by = gcy - (coord_t)((int32_t)(CURVE_CENTER_Y - point.y) * (gb - gt) / (2 * (CURVE_SIDE_WIDTH - 1)));
    if (bx < gl + 1) bx = gl + 1;
    if (bx > gr - 1) bx = gr - 1;
    if (by < gt + 1) by = gt + 1;
    if (by > gb - 1) by = gb - 1;
    lcdDrawFilledRect(bx - 1, by - 1, 3, 3, SOLID, FORCE);   // 3x3 marker
  }
}

void menuModelCurvesAll(event_t event)
{
#if defined(GVARS_IN_CURVES_SCREEN)
  SIMPLE_MENU(STR_MENUCURVES, menuTabModel, MENU_MODEL_CURVES, HEADER_LINE+MAX_CURVES+MAX_GVARS);
#else
  SIMPLE_MENU(STR_MENUCURVES, menuTabModel, MENU_MODEL_CURVES, HEADER_LINE+MAX_CURVES);
#endif

  int8_t sub = menuVerticalPosition - HEADER_LINE;

  switch (event) {
#if defined(ROTARY_ENCODER_NAVIGATION)
    case EVT_ROTARY_BREAK:
#endif
#if !defined(PCBTARANIS)
    case EVT_KEY_FIRST(KEY_RIGHT):
#endif
    case EVT_KEY_FIRST(KEY_ENTER):
      if (CURVE_SELECTED() && !READ_ONLY()) {
        s_currIdxSubMenu = sub;
        pushMenu(menuModelCurveOne);
      }
      break;
  }

  for (uint32_t i=0; i<LCD_LINES-1; i++) {
    coord_t y = MENU_HEADER_HEIGHT + 1 + i*FH;
    uint8_t k = i + menuVerticalOffset;
    LcdFlags attr = (sub == k ? INVERS : 0);
#if defined(GVARS_IN_CURVES_SCREEN)
    if (k >= MAX_CURVES) {
      drawStringWithIndex(0, y, STR_GV, k-MAX_CURVES+1);
      if (GVAR_SELECTED()) {
        if (attr && s_editMode>0) attr |= BLINK;
        lcdDrawNumber(10*FW, y, GVAR_VALUE(k-MAX_CURVES, -1), attr);
        if (attr) g_model.gvars[k-MAX_CURVES] = checkIncDec(event, g_model.gvars[k-MAX_CURVES], -1000, 1000, EE_MODEL);
      }
    }
    else
#endif
    {
      drawStringWithIndex(0, y, STR_CV, k+1, attr);
      CurveData & crv = g_model.curves[k];
      editName(4*FW, y, crv.name, sizeof(crv.name), 0, 0);
#if LCD_W >= 212
      lcdDrawNumber(11*FW, y, 5+crv.points, LEFT);
      lcdDrawText(lcdLastRightPos, y, STR_PTS, 0);
#endif
    }
  }

  if (CURVE_SELECTED()) {
    s_currIdxSubMenu = sub;
#if LCD_W >= 212
    drawCurve(23);
#else
    // OpenI6S skin: bordered graph on the right half (does not overlap the
    // title bar / the CV list on the left).
    drawCurveInBox();
#endif
  }
}

void editCurveRef(coord_t x, coord_t y, CurveRef & curve, event_t event, LcdFlags flags)
{
  coord_t x1 = x;
  LcdFlags flags1 = flags;
  if (flags & RIGHT) {
    x1 -= 9*FW;
    flags1 -= RIGHT;
  }
  else {
    x += 5*FW;
  }

  uint8_t active = (flags & INVERS);

  if (menuHorizontalPosition == 0) {
    flags = flags & RIGHT;
  }
  else {
    flags1 = 0;
  }

  lcdDrawTextAtIndex(x1, y, "\004DiffExpoFuncCstm", curve.type, flags1);

  if (active && menuHorizontalPosition==0) {
    CHECK_INCDEC_MODELVAR_ZERO(event, curve.type, CURVE_REF_CUSTOM);
    if (checkIncDec_Ret) curve.value = 0;
  }
  switch (curve.type) {
    case CURVE_REF_DIFF:
    case CURVE_REF_EXPO:
      curve.value = GVAR_MENU_ITEM(x, y, curve.value, -100, 100, LEFT | flags, 0, event);
      break;
    case CURVE_REF_FUNC:
      lcdDrawTextAtIndex(x, y, STR_VCURVEFUNC, curve.value, flags);
      if (active && menuHorizontalPosition==1) CHECK_INCDEC_MODELVAR_ZERO(event, curve.value, CURVE_BASE-1);
      break;
    case CURVE_REF_CUSTOM:
      drawCurveName(x, y, curve.value, flags);
      if (active && menuHorizontalPosition==1) {
        if (event==EVT_KEY_LONG(KEY_ENTER) && curve.value!=0) {
          s_currIdxSubMenu = (curve.value<0 ? -curve.value-1 : curve.value-1);
          pushMenu(menuModelCurveOne);
        }
        else {
          CHECK_INCDEC_MODELVAR(event, curve.value, -MAX_CURVES, MAX_CURVES);
        }
      }
      break;
  }
}
