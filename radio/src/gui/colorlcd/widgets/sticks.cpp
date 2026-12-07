/*
 * Copyright (C) EdgeTX
 *
 * Based on code named
 *   opentx - https://github.com/opentx/opentx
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

#include "widget.h"

#include "hal/adc_driver.h"
#include "edgetx.h"
#include "input_mapping.h"

// defined in mixer.cpp, no header declares it
int getStickTrimValue(int stick, int stickValue);

// Shows the two gimbals as squares with a dot, like the calibration page.
// Left square: stick 0 (x) / 1 (y). Right square: stick 3 (x) / 2 (y).
class SticksWidget : public Widget
{
 public:
  SticksWidget(const WidgetFactory* factory, Window* parent, const rect_t& rect,
               int screenNum, int zoneNum) :
      Widget(factory, parent, rect, screenNum, zoneNum)
  {
    unsigned count = adcGetMaxInputs(ADC_INPUT_MAIN) > 2 ? 2 : 1;

    // side of one square: two side by side must fit in the zone
    coord_t side = width() / count - PAD_SMALL;
    if (height() < side) side = height();
    side &= ~1;
    if (side < 2 * DOT_MIN) side = 2 * DOT_MIN;

    dotSize = side / 7;
    if (dotSize < DOT_MIN) dotSize = DOT_MIN;
    travel = (side - dotSize) / 2;

    coord_t gap = count > 1 ? (width() - 2 * side) / 3 : (width() - side) / 2;
    if (gap < 0) gap = 0;
    coord_t top = (height() - side) / 2;
    if (top < 0) top = 0;

    for (unsigned i = 0; i < count; i++) {
      auto bg = lv_obj_create(lvobj);
      etx_obj_add_style(bg, styles->rounded, LV_PART_MAIN);
      etx_obj_add_style(bg, styles->border, LV_PART_MAIN);
      etx_obj_add_style(bg, styles->border_color[COLOR_THEME_PRIMARY2_INDEX],
                        LV_PART_MAIN);
      lv_obj_clear_flag(bg, LV_OBJ_FLAG_CLICKABLE);
      lv_obj_set_size(bg, side, side);
      lv_obj_set_pos(bg, gap + i * (side + gap), top);

      // crosshair
      auto h = lv_obj_create(bg);
      etx_solid_bg(h, COLOR_GREY_INDEX);
      lv_obj_clear_flag(h, LV_OBJ_FLAG_CLICKABLE);
      lv_obj_set_size(h, side - 2 * PAD_SMALL, 1);
      lv_obj_align(h, LV_ALIGN_CENTER, 0, 0);
      auto v = lv_obj_create(bg);
      etx_solid_bg(v, COLOR_GREY_INDEX);
      lv_obj_clear_flag(v, LV_OBJ_FLAG_CLICKABLE);
      lv_obj_set_size(v, 1, side - 2 * PAD_SMALL);
      lv_obj_align(v, LV_ALIGN_CENTER, 0, 0);

      dot[i] = lv_obj_create(bg);
      etx_solid_bg(dot[i], COLOR_WHITE_INDEX);
      etx_obj_add_style(dot[i], styles->circle, LV_PART_MAIN);
      etx_obj_add_style(dot[i], styles->border, LV_PART_MAIN);
      etx_obj_add_style(dot[i], styles->border_color[COLOR_RED_INDEX],
                        LV_PART_MAIN);
      lv_obj_clear_flag(dot[i], LV_OBJ_FLAG_CLICKABLE);
      lv_obj_set_size(dot[i], dotSize, dotSize);
    }
    this->count = count;
    foreground();
  }

  void foreground() override
  {
    if (deleted()) return;

    static const uint8_t axes[2][2] = {{0, 1}, {3, 2}};
    for (unsigned i = 0; i < count; i++) {
      int32_t x = stickWithTrim(axes[i][0]);
      int32_t y = stickWithTrim(axes[i][1]);
      coord_t dx = travel + (travel * x) / RESX;
      coord_t dy = travel - (travel * y) / RESX;
      if (dx != last[i][0] || dy != last[i][1]) {
        last[i][0] = dx;
        last[i][1] = dy;
        lv_obj_set_pos(dot[i], dx, dy);
      }
    }
  }

 protected:
  // Stick position plus its trim, as the mixer adds it to the input
  static int32_t stickWithTrim(uint8_t analog)
  {
    int32_t v = calibratedAnalogs[analog];
    v += getStickTrimValue(inputMappingConvertMode(analog), v);
    return limit<int32_t>(-RESX, v, RESX);
  }

  static constexpr coord_t DOT_MIN = 6;
  unsigned count = 1;
  coord_t dotSize = DOT_MIN;
  coord_t travel = 0;
  lv_obj_t* dot[2] = {nullptr, nullptr};
  coord_t last[2][2] = {{-1000, -1000}, {-1000, -1000}};
};

BaseWidgetFactory<SticksWidget> sticksWidget("Sticks", nullptr, "Sticks");
