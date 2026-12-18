#ifdef __cplusplus
extern "C" {
#endif

#include <string.h>
#include <stdio.h>

#include "ui_eez_screens.h"
#include "ui_eez_images.h"
#include "ui_eez_fonts.h"
#include "ui_eez_actions.h"
#include "ui_eez_vars.h"
#include "ui_eez_styles.h"
#include "ui_eez_ui.h"
#include "ui_eez_settings.h"
#include "ui_eez_wifi_form.h"
#include "ui_eez_ble_mac_form.h"
#include "climate_regulator.h"

#include <string.h>

objects_t objects;

lv_obj_t *tick_value_change_obj;

static lv_obj_t *s_spCluster = NULL;
static lv_obj_t *s_spValueRow = NULL;

static void alignTempUnit(lv_obj_t *valueLbl, lv_obj_t *unitLbl) {
    if (!valueLbl || !unitLbl) {
        return;
    }
    lv_obj_align_to(unitLbl, valueLbl, LV_ALIGN_OUT_RIGHT_TOP, 4, 2);
}

static void resetSpLabelLayout(lv_obj_t *obj) {
    if (!obj) {
        return;
    }
    lv_obj_set_style_align(obj, LV_ALIGN_DEFAULT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_pos(obj, 0, 0);
}

/** Jednorázově: sloupec titulku, hodnoty a vodního SP mezi tlačítky −/+. */
static void initSpControlCluster(void) {
    if (s_spCluster || !objects.btn_minus || !objects.btn_plus) {
        return;
    }

    lv_obj_t *parent = lv_obj_get_parent(objects.btn_minus);
    if (!parent) {
        return;
    }

    s_spCluster = lv_obj_create(parent);
    lv_obj_remove_flag(s_spCluster,
                       (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE));
    lv_obj_set_style_bg_opa(s_spCluster, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(s_spCluster, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(s_spCluster, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_row(s_spCluster, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_flex_flow(s_spCluster, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_flex_align(s_spCluster, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);

    s_spValueRow = lv_obj_create(s_spCluster);
    lv_obj_remove_flag(s_spValueRow,
                       (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLLABLE | LV_OBJ_FLAG_CLICKABLE));
    lv_obj_set_style_bg_opa(s_spValueRow, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(s_spValueRow, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(s_spValueRow, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_column(s_spValueRow, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_flex_flow(s_spValueRow, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(s_spValueRow, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_set_width(s_spValueRow, LV_PCT(100));
    lv_obj_set_height(s_spValueRow, LV_SIZE_CONTENT);

    if (objects.lbl_setpoint_title) {
        lv_obj_set_parent(objects.lbl_setpoint_title, s_spCluster);
        resetSpLabelLayout(objects.lbl_setpoint_title);
        lv_obj_set_width(objects.lbl_setpoint_title, LV_PCT(100));
        lv_obj_set_style_text_align(objects.lbl_setpoint_title, LV_TEXT_ALIGN_CENTER,
                                    LV_PART_MAIN | LV_STATE_DEFAULT);
    }
    if (objects.lbl_setpoint) {
        lv_obj_set_parent(objects.lbl_setpoint, s_spValueRow);
        resetSpLabelLayout(objects.lbl_setpoint);
    }
    if (objects.lbl_setpoint_unit) {
        lv_obj_set_parent(objects.lbl_setpoint_unit, s_spValueRow);
        resetSpLabelLayout(objects.lbl_setpoint_unit);
    }
    if (objects.lbl_water_sp) {
        lv_obj_set_parent(objects.lbl_water_sp, s_spCluster);
        resetSpLabelLayout(objects.lbl_water_sp);
        lv_obj_set_width(objects.lbl_water_sp, LV_PCT(100));
        lv_obj_set_style_text_align(objects.lbl_water_sp, LV_TEXT_ALIGN_CENTER,
                                    LV_PART_MAIN | LV_STATE_DEFAULT);
    }

    lv_obj_move_to_index(objects.lbl_setpoint_title, 0);
    lv_obj_move_to_index(s_spValueRow, 1);
    lv_obj_move_to_index(objects.lbl_water_sp, 2);
    lv_obj_move_background(s_spCluster);
}

/** Umístí flex kontejner do mezery mezi tlačítky −/+. */
static void layoutSpControlCluster(void) {
    if (!objects.btn_minus || !objects.btn_plus) {
        return;
    }
    if (!s_spCluster) {
        initSpControlCluster();
    }
    if (!s_spCluster) {
        return;
    }

    const int gapL = lv_obj_get_x(objects.btn_minus) + lv_obj_get_width(objects.btn_minus);
    const int gapR = lv_obj_get_x(objects.btn_plus);
    const int gapW = gapR - gapL - 12;
    if (gapW < 80) {
        return;
    }

    const int btnY = lv_obj_get_y(objects.btn_minus);
    const int btnH = lv_obj_get_height(objects.btn_minus);
    lv_obj_set_pos(s_spCluster, gapL + 6, btnY);
    lv_obj_set_size(s_spCluster, gapW, btnH);
}

static void centerTitleAboveValue(lv_obj_t *title, lv_obj_t *value, lv_coord_t gap) {
    if (!title || !value) {
        return;
    }
    lv_obj_update_layout(value);
    lv_obj_align_to(title, value, LV_ALIGN_OUT_TOP_MID, 0, -gap);
}

/**
 * Spodní telemetrie: 5 sloupců × 204 px před MENU.
 * Popisek i číslo na střed sloupce (pevná šířka — bez měření textu).
 */
static void layoutBottomTelemetry(void) {
    constexpr int kMenuX = 1024;
    constexpr int kCells = 5;
    constexpr int kCellW = kMenuX / kCells;  // 204
    constexpr int kTitleY = 612;
    constexpr int kValueY = 652;

    lv_obj_t *titles[kCells] = {
        objects.lbl_vnitrni_title, objects.lbl_venkovni_title, objects.lbl_vstup_title,
        objects.lbl_vystup_title, objects.lbl_cop_title};
    lv_obj_t *values[kCells] = {
        objects.lbl_vnitrni_value, objects.lbl_venkovni_value, objects.lbl_vstup_value,
        objects.lbl_vystup_value, objects.lbl_cop_value};

    for (int i = 0; i < kCells; ++i) {
        const int cellX = i * kCellW;
        if (titles[i]) {
            lv_obj_set_pos(titles[i], cellX, kTitleY);
            lv_obj_set_width(titles[i], kCellW);
            lv_obj_set_style_text_align(titles[i], LV_TEXT_ALIGN_CENTER,
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        if (values[i]) {
            lv_obj_set_pos(values[i], cellX, kValueY);
            lv_obj_set_width(values[i], kCellW);
            lv_obj_set_style_text_align(values[i], LV_TEXT_ALIGN_CENTER,
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        }
    }
}

static void setTempValueAndUnit(lv_obj_t *valueLbl, lv_obj_t *unitLbl, const char *new_val,
                               uint32_t onlineColor, uint8_t slot) {
    const char *cur_val = lv_label_get_text(valueLbl);
    if (strcmp(new_val, cur_val) != 0) {
        tick_value_change_obj = valueLbl;
        lv_label_set_text(valueLbl, new_val);
        tick_value_change_obj = NULL;
        alignTempUnit(valueLbl, unitLbl);
    }
    const uint32_t col =
        (strcmp(new_val, "___") == 0 || strcmp(new_val, "off") == 0 ||
         strcmp(new_val, "---") == 0)
            ? 0x8e8e93u
            : onlineColor;
    static uint32_t s_lastCol[5] = {0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu,
                                    0xFFFFFFFFu};
    if (slot < 5 && s_lastCol[slot] != col) {
        s_lastCol[slot] = col;
        lv_obj_set_style_text_color(valueLbl, lv_color_hex(col), LV_PART_MAIN | LV_STATE_DEFAULT);
        if (unitLbl) {
            lv_obj_set_style_text_color(unitLbl, lv_color_hex(col),
                                        LV_PART_MAIN | LV_STATE_DEFAULT);
        }
    }
}

//
// Event handlers
//

//
// Screens
//

void create_screen_main() {
    // screen_main
    lv_obj_t *obj = lv_obj_create(0);
    objects.main = obj;
    lv_obj_set_pos(obj, 0, 0);
    lv_obj_set_size(obj, 1280, 720);
    lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
    lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_CLICKABLE|LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER));
    lv_obj_set_style_bg_color(obj, lv_color_hex(0x121214), LV_PART_MAIN | LV_STATE_DEFAULT);
    {
        lv_obj_t *parent_obj = obj;
        {
            // panel_screen
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.panel_screen = obj;
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, 1280, 720);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_CLICKABLE|LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            lv_obj_set_style_bg_color(obj, lv_color_hex(0x121214), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            // panel_top
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.panel_top = obj;
            lv_obj_set_pos(obj, 0, 0);
            lv_obj_set_size(obj, 1280, 60);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_CLICKABLE|LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            lv_obj_set_style_bg_color(obj, lv_color_lighten(lv_color_hex(0x1a1a1f), 5), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_side(obj, LV_BORDER_SIDE_BOTTOM, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_color(obj, lv_color_hex(0x24242b), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            // panel_bottom
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.panel_bottom = obj;
            lv_obj_set_pos(obj, 0, 600);
            lv_obj_set_size(obj, 1280, 120);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_CLICKABLE|LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            lv_obj_set_style_bg_color(obj, lv_color_lighten(lv_color_hex(0x1a1a1f), 5), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_color(obj, lv_color_hex(0x24242b), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                // 5 buněk × 204 px před MENU (1024)
                const int divX[4] = {204, 408, 612, 816};
                lv_obj_t **divObjs[4] = {
                    &objects.button_divider_1, &objects.button_divider_2,
                    &objects.button_divider_3, &objects.button_divider_4};
                for (int i = 0; i < 4; ++i) {
                    lv_obj_t *obj = lv_obj_create(parent_obj);
                    *divObjs[i] = obj;
                    lv_obj_set_pos(obj, divX[i], 0);
                    lv_obj_set_size(obj, 2, 120);
                    lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_color(obj, lv_color_lighten(lv_color_hex(0x2f3237), 0), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_border_width(obj, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
                }
            }
        }
        {
            // panel_tech
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.panel_tech = obj;
            lv_obj_set_pos(obj, 1329, -18);
            lv_obj_set_size(obj, 430, 540);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_CLICKABLE|LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            lv_obj_set_style_bg_color(obj, lv_color_lighten(lv_color_hex(0x1a1a1f), 5), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 4, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_side(obj, LV_BORDER_SIDE_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_color(obj, lv_color_hex(0x2f3237), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            // divider_main
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.divider_main = obj;
            lv_obj_set_pos(obj, 850, 60);
            lv_obj_set_size(obj, 2, 540);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_CLICKABLE|LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            lv_obj_set_style_bg_color(obj, lv_color_hex(0x24242b), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            // lbl_cas
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_cas = obj;
            lv_obj_set_pos(obj, 30, 16);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_style_text_font(obj, &ui_font_font_cs_24, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text(obj, "");
        }
        {
            // lbl_wifi
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_wifi = obj;
            lv_obj_set_pos(obj, 365, 15);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_style_text_font(obj, &ui_font_font_cs_24, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(0x30d158), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text(obj, "");
        }
        {
            // lbl_mqtt
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_mqtt = obj;
            lv_obj_set_pos(obj, 695, 15);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_style_text_font(obj, &ui_font_font_cs_24, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(0x30d158), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text(obj, "");
        }
        {
            // btn_tichy
            lv_obj_t *obj = lv_button_create(parent_obj);
            objects.btn_tichy = obj;
            lv_obj_set_pos(obj, 1040, 12);
            lv_obj_set_size(obj, 210, 36);
            add_style_btn_tichy(obj);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_add_event_cb(obj, action_akce_tichy_rezim, LV_EVENT_CLICKED, (void *)0);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            {
                lv_obj_t *parent_obj = obj;
                {
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.obj0 = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
                    lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &ui_font_font_cs_24, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "Tichý režim");
                }
            }
        }
        {
            // lbl_setpoint_title
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_setpoint_title = obj;
            lv_obj_set_pos(obj, -292, -202);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_style_text_font(obj, &ui_font_font_cs_24, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text_static(obj, "POŽADOVANÁ TEPLOTA");
        }
        {
            // btn_minus
            lv_obj_t *obj = lv_button_create(parent_obj);
            objects.btn_minus = obj;
            lv_obj_set_pos(obj, 48, 120);
            lv_obj_set_size(obj, 128, 128);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_add_event_cb(obj, action_akce_teplota_minus, LV_EVENT_CLICKED, (void *)0);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            add_style_btn1(obj);
            {
                lv_obj_t *parent_obj = obj;
                {
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.obj1 = obj;
                    lv_obj_set_pos(obj, 0, -6);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
                    lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_48, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "-");
                }
            }
        }
        {
            // lbl_setpoint
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_setpoint = obj;
            lv_obj_set_pos(obj, -308, -148);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_48, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text(obj, "");
        }
        {
            // lbl_setpoint_unit
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_setpoint_unit = obj;
            lv_obj_set_pos(obj, 399, 200);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_style_text_font(obj, &ui_font_font_cs_24, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text_static(obj, "°C");
        }
        {
            // lbl_water_sp — skutečný SP vody v Auto režimu
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_water_sp = obj;
            lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
            lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_style_text_font(obj, &ui_font_font_cs_24, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(0x8e8e93), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text(obj, "");
        }
        {
            // btn_plus
            lv_obj_t *obj = lv_button_create(parent_obj);
            objects.btn_plus = obj;
            lv_obj_set_pos(obj, 608, 120);
            lv_obj_set_size(obj, 128, 128);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_add_event_cb(obj, action_akce_teplota_plus, LV_EVENT_CLICKED, (void *)0);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            add_style_btn1(obj);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0x1a1a1f), LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.obj2 = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
                    lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &lv_font_montserrat_48, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "+");
                }
            }
        }
        {
            // panel_plan
            lv_obj_t *obj = lv_obj_create(parent_obj);
            objects.panel_plan = obj;
            lv_obj_set_pos(obj, 40, 430);
            lv_obj_set_size(obj, 770, 90);
            lv_obj_set_style_pad_left(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_top(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_right(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_pad_bottom(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_CLICKABLE|LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            lv_obj_set_style_bg_color(obj, lv_color_hex(0x1a1a1f), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_radius(obj, 8, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_width(obj, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_border_color(obj, lv_color_hex(0x24242b), LV_PART_MAIN | LV_STATE_DEFAULT);
        }
        {
            // lbl_plan_title
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_plan_title = obj;
            lv_obj_set_pos(obj, 60, 445);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            add_style_text_24(obj);
            lv_obj_set_style_text_font(obj, &ui_font_font_cs_24, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(0xff9f0a), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text_static(obj, "TÝDENNÍ PLÁN AKTIVNÍ");
        }
        {
            // lbl_plan_text
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_plan_text = obj;
            lv_obj_set_pos(obj, 60, 478);
            lv_obj_set_size(obj, 720, LV_SIZE_CONTENT);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_style_text_font(obj, &ui_font_font_cs_24, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(0xaeaeae), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text(obj, "");
        }
        {
            // btn_run
            lv_obj_t *obj = lv_button_create(parent_obj);
            objects.btn_run = obj;
            lv_obj_set_pos(obj, 865, 90);
            lv_obj_set_size(obj, 195, 90);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_add_event_cb(obj, action_akce_start, LV_EVENT_CLICKED, (void *)0);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            add_style_btn_run(obj);
            lv_obj_set_style_text_font(obj, &ui_font_font_cs_24, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0x1a1a1f), LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.obj3 = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
                    lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &ui_font_font_cs_24, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "START");
                }
            }
        }
        {
            // btn_stop
            lv_obj_t *obj = lv_button_create(parent_obj);
            objects.btn_stop = obj;
            lv_obj_set_pos(obj, 1070, 90);
            lv_obj_set_size(obj, 195, 90);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_add_event_cb(obj, action_akce_stop, LV_EVENT_CLICKED, (void *)0);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            add_style_btn_stop(obj);
            lv_obj_set_style_bg_color(obj, lv_color_hex(0x1a1a1f), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_bg_opa(obj, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
            {
                lv_obj_t *parent_obj = obj;
                {
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.obj4 = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
                    lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &ui_font_font_cs_24, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "STOP");
                }
            }
        }
        {
            // led_chod
            lv_obj_t *obj = lv_led_create(parent_obj);
            objects.led_chod = obj;
            lv_obj_set_pos(obj, 870, 215);
            lv_obj_set_size(obj, 14, 14);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_CLICKABLE|LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM|LV_OBJ_FLAG_SCROLL_WITH_ARROW));
        }
        {
            // lbl_chod
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_chod = obj;
            lv_obj_set_pos(obj, 901, 209);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_font(obj, &ui_font_font_cs_24, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_font(obj, &ui_font_font_cs_24, LV_PART_MAIN | LV_STATE_PRESSED);
            lv_obj_set_style_text_color(obj, lv_color_hex(0xe0e0e6), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text_static(obj, "ZAPNUTO");
        }
        {
            // led_cerpadlo
            lv_obj_t *obj = lv_led_create(parent_obj);
            objects.led_cerpadlo = obj;
            lv_obj_set_pos(obj, 870, 257);
            lv_obj_set_size(obj, 14, 14);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_CLICKABLE|LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM|LV_OBJ_FLAG_SCROLL_WITH_ARROW));
        }
        {
            // lbl_cerpadlo
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_cerpadlo = obj;
            lv_obj_set_pos(obj, 901, 251);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_style_text_font(obj, &ui_font_font_cs_24, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(0xe0e0e6), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text_static(obj, "OBĚHOVÉ ČERPADLO");
        }
        {
            // led_kompresor
            lv_obj_t *obj = lv_led_create(parent_obj);
            objects.led_kompresor = obj;
            lv_obj_set_pos(obj, 870, 299);
            lv_obj_set_size(obj, 14, 14);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_CLICKABLE|LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM|LV_OBJ_FLAG_SCROLL_WITH_ARROW));
        }
        {
            // lbl_kompresor
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_kompresor = obj;
            lv_obj_set_pos(obj, 901, 293);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_style_text_font(obj, &ui_font_font_cs_24, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(0xe0e0e6), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text_static(obj, "KOMPRESOR");
        }
        {
            // led_odmrazovani
            lv_obj_t *obj = lv_led_create(parent_obj);
            objects.led_odmrazovani = obj;
            lv_obj_set_pos(obj, 870, 341);
            lv_obj_set_size(obj, 14, 14);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_CLICKABLE|LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM|LV_OBJ_FLAG_SCROLL_WITH_ARROW));
        }
        {
            // lbl_odmrazovani
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_odmrazovani = obj;
            lv_obj_set_pos(obj, 901, 335);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_style_text_font(obj, &ui_font_font_cs_24, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(0xe0e0e6), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text_static(obj, "ODMRAZOVÁNÍ");
        }
        {
            // led_el_topeni
            lv_obj_t *obj = lv_led_create(parent_obj);
            objects.led_el_topeni = obj;
            lv_obj_set_pos(obj, 870, 383);
            lv_obj_set_size(obj, 14, 14);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_CLICKABLE|LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM|LV_OBJ_FLAG_SCROLL_WITH_ARROW));
        }
        {
            // lbl_el_topeni
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_el_topeni = obj;
            lv_obj_set_pos(obj, 901, 377);
            lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_style_text_font(obj, &ui_font_font_cs_24, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(0xe0e0e6), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text_static(obj, "PŘÍDAVNÉ EL. TOPENÍ");
        }
        {
            // lbl_vnitrni_title
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_vnitrni_title = obj;
            lv_obj_set_pos(obj, 0, 612);
            lv_obj_set_size(obj, 204, LV_SIZE_CONTENT);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            add_style_text_24(obj);
            lv_obj_set_style_text_font(obj, &ui_font_font_cs_24, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text_static(obj, "Vnitřní");
        }
        {
            // lbl_vnitrni_value
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_vnitrni_value = obj;
            lv_obj_set_pos(obj, 0, 652);
            lv_obj_set_size(obj, 204, LV_SIZE_CONTENT);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_32, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text(obj, "");
        }
        {
            // lbl_venkovni_title
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_venkovni_title = obj;
            lv_obj_set_pos(obj, 204, 612);
            lv_obj_set_size(obj, 204, LV_SIZE_CONTENT);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            add_style_text_24(obj);
            lv_obj_set_style_text_font(obj, &ui_font_font_cs_24, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text_static(obj, "Venkovní");
        }
        {
            // lbl_venkovni_value
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_venkovni_value = obj;
            lv_obj_set_pos(obj, 204, 652);
            lv_obj_set_size(obj, 204, LV_SIZE_CONTENT);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_32, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(0x64d2ff), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text(obj, "");
        }
        {
            // lbl_vstup_title
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_vstup_title = obj;
            lv_obj_set_pos(obj, 408, 612);
            lv_obj_set_size(obj, 204, LV_SIZE_CONTENT);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            add_style_text_24(obj);
            lv_obj_set_style_text_font(obj, &ui_font_font_cs_24, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text_static(obj, "Vstupní voda");
        }
        {
            // lbl_vstup_value
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_vstup_value = obj;
            lv_obj_set_pos(obj, 408, 652);
            lv_obj_set_size(obj, 204, LV_SIZE_CONTENT);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_32, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text(obj, "");
        }
        {
            // lbl_vystup_title
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_vystup_title = obj;
            lv_obj_set_pos(obj, 612, 612);
            lv_obj_set_size(obj, 204, LV_SIZE_CONTENT);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            add_style_text_24(obj);
            lv_obj_set_style_text_font(obj, &ui_font_font_cs_24, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text_static(obj, "Výstupní voda");
        }
        {
            // lbl_vystup_value
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_vystup_value = obj;
            lv_obj_set_pos(obj, 612, 652);
            lv_obj_set_size(obj, 204, LV_SIZE_CONTENT);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_32, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(0xff9f0a), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text(obj, "");
        }
        {
            // lbl_cop_title
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_cop_title = obj;
            lv_obj_set_pos(obj, 816, 612);
            lv_obj_set_size(obj, 204, LV_SIZE_CONTENT);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            add_style_text_24(obj);
            lv_obj_set_style_text_font(obj, &ui_font_font_cs_24, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text_static(obj, "COP");
        }
        {
            // lbl_cop_value
            lv_obj_t *obj = lv_label_create(parent_obj);
            objects.lbl_cop_value = obj;
            lv_obj_set_pos(obj, 816, 652);
            lv_obj_set_size(obj, 204, LV_SIZE_CONTENT);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_set_style_text_font(obj, &lv_font_montserrat_32, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_color(obj, lv_color_hex(0x30d158), LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_obj_set_style_text_align(obj, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
            lv_label_set_text(obj, "");
        }
        {
            // btn_menu
            lv_obj_t *obj = lv_button_create(parent_obj);
            objects.btn_menu = obj;
            lv_obj_set_pos(obj, 1024, 600);
            lv_obj_set_size(obj, 256, 120);
            add_style_btn_menu(obj);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
            lv_obj_add_event_cb(obj, action_akce_menu, LV_EVENT_CLICKED, (void *)0);
            lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
            lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            {
                lv_obj_t *parent_obj = obj;
                {
                    lv_obj_t *obj = lv_label_create(parent_obj);
                    objects.obj5 = obj;
                    lv_obj_set_pos(obj, 0, 0);
                    lv_obj_set_size(obj, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
                    lv_obj_add_flag(obj, LV_OBJ_FLAG_SCROLL_CHAIN);
                    lv_obj_remove_flag(obj, (lv_obj_flag_t)(LV_OBJ_FLAG_SCROLLABLE|LV_OBJ_FLAG_SCROLL_CHAIN_HOR|LV_OBJ_FLAG_SCROLL_CHAIN_VER|LV_OBJ_FLAG_SCROLL_ELASTIC|LV_OBJ_FLAG_SCROLL_MOMENTUM));
            lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
                    lv_obj_set_style_align(obj, LV_ALIGN_CENTER, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_font(obj, &ui_font_font_cs_24, LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_obj_set_style_text_color(obj, lv_color_hex(0xffffff), LV_PART_MAIN | LV_STATE_DEFAULT);
                    lv_label_set_text_static(obj, "MENU");
                }
            }
        }
    }
    
    initSpControlCluster();
    layoutSpControlCluster();
    layoutBottomTelemetry();
    tick_screen_main();
}

void tick_screen_main() {
    {
        const char *new_val = get_var_cas_text();
        const char *cur_val = lv_label_get_text(objects.lbl_cas);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.lbl_cas;
            lv_label_set_text(objects.lbl_cas, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = get_var_sig_wifi____wi_fi__ok_____wi_fi______();
        const char *cur_val = lv_label_get_text(objects.lbl_wifi);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.lbl_wifi;
            lv_label_set_text(objects.lbl_wifi, new_val);
            tick_value_change_obj = NULL;
        }
        uint32_t col = get_var_sig_wifi_color();
        static uint32_t s_wifiCol = 0;
        if (s_wifiCol != col) {
            s_wifiCol = col;
            lv_obj_set_style_text_color(
                objects.lbl_wifi, lv_color_hex(col), LV_PART_MAIN | LV_STATE_DEFAULT);
        }
    }
    {
        const char *new_val = get_var_sig_mqtt____mqtt__pripojeno_____mqtt______();
        const char *cur_val = lv_label_get_text(objects.lbl_mqtt);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.lbl_mqtt;
            lv_label_set_text(objects.lbl_mqtt, new_val);
            tick_value_change_obj = NULL;
        }
        uint32_t col = get_var_sig_mqtt_color();
        static uint32_t s_mqttCol = 0;
        if (s_mqttCol != col) {
            s_mqttCol = col;
            lv_obj_set_style_text_color(
                objects.lbl_mqtt, lv_color_hex(col), LV_PART_MAIN | LV_STATE_DEFAULT);
        }
    }
    {
        const char *new_val = get_var_teplota_vody_set();
        const char *cur_val = lv_label_get_text(objects.lbl_setpoint);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.lbl_setpoint;
            lv_label_set_text(objects.lbl_setpoint, new_val);
            tick_value_change_obj = NULL;
        }
        uint32_t col = get_var_teplota_vody_set_color();
        static uint32_t s_spCol = 0;
        if (s_spCol != col) {
            s_spCol = col;
            lv_obj_set_style_text_color(
                objects.lbl_setpoint, lv_color_hex(col), LV_PART_MAIN | LV_STATE_DEFAULT);
            if (objects.lbl_setpoint_unit) {
                lv_obj_set_style_text_color(
                    objects.lbl_setpoint_unit, lv_color_hex(col),
                    LV_PART_MAIN | LV_STATE_DEFAULT);
            }
        }
    }
    {
        const int32_t rezim = get_var_rezim();
        const char *title = "Nastavení teploty vody";
        uint32_t titleCol = 0xFF9F0Au;
        if (rezim == 0) {
            title = "Nastavení pokojové teploty";
            titleCol = 0x0A84FFu;
        } else if (rezim == 2) {
            title = "Ekviterm (korekce +-5)";
            titleCol = 0x64D2FFu;
        }
        const char *cur = lv_label_get_text(objects.lbl_setpoint_title);
        if (!cur || strcmp(cur, title) != 0) {
            lv_label_set_text(objects.lbl_setpoint_title, title);
        }
        static int8_t s_lastMode = -1;
        const int8_t modeNow = (int8_t)rezim;
        if (s_lastMode != modeNow) {
            s_lastMode = modeNow;
            lv_obj_set_style_text_color(
                objects.lbl_setpoint_title, lv_color_hex(titleCol),
                LV_PART_MAIN | LV_STATE_DEFAULT);
        }
    }
    {
        if (objects.lbl_water_sp) {
            const int32_t rezim = get_var_rezim();
            if (rezim == 0) {
                lv_obj_remove_flag(objects.lbl_water_sp, LV_OBJ_FLAG_HIDDEN);
                char line[48];
                snprintf(line, sizeof(line), "Voda SP %s °C",
                         get_var_teplota_vody_set_lin());
                const char *cur = lv_label_get_text(objects.lbl_water_sp);
                if (!cur || strcmp(cur, line) != 0) {
                    lv_label_set_text(objects.lbl_water_sp, line);
                }
            } else if (rezim == 2) {
                lv_obj_remove_flag(objects.lbl_water_sp, LV_OBJ_FLAG_HIDDEN);
                char line[48];
                const RegulatorConfig *cfg = climateRegulatorGetConfig();
                snprintf(line, sizeof(line), "Korekce %+.0f °C",
                         cfg ? (double)cfg->offset_c : 0.0);
                const char *cur = lv_label_get_text(objects.lbl_water_sp);
                if (!cur || strcmp(cur, line) != 0) {
                    lv_label_set_text(objects.lbl_water_sp, line);
                }
            } else {
                lv_obj_add_flag(objects.lbl_water_sp, LV_OBJ_FLAG_HIDDEN);
            }
        }
    }
    {
        const char *new_val = get_var_plan_text();
        const char *cur_val = lv_label_get_text(objects.lbl_plan_text);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.lbl_plan_text;
            lv_label_set_text(objects.lbl_plan_text, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        const char *new_val = get_var_plan_title();
        const char *cur_val = lv_label_get_text(objects.lbl_plan_title);
        if (strcmp(new_val, cur_val) != 0) {
            tick_value_change_obj = objects.lbl_plan_title;
            lv_label_set_text(objects.lbl_plan_title, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        static uint32_t last_hex = 0xFFFFFFFF;
        uint32_t hex = get_var_sig_chod___3199320___0x2c2c2e();
        if (hex != last_hex) {
            last_hex = hex;
            tick_value_change_obj = objects.led_chod;
            lv_led_set_color(objects.led_chod, lv_color_hex(hex));
            tick_value_change_obj = NULL;
        }
    }
    {
        int32_t new_val = get_var_sig_chod___255___50();
        if (new_val < 0) new_val = 0;
        else if (new_val > 255) new_val = 255;
        int32_t cur_val = lv_led_get_brightness(objects.led_chod);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.led_chod;
            lv_led_set_brightness(objects.led_chod, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        static uint32_t last_hex = 0xFFFFFFFF;
        uint32_t hex = get_var_sig_cerpadlo___3199320___0x2c2c2e();
        if (hex != last_hex) {
            last_hex = hex;
            tick_value_change_obj = objects.led_cerpadlo;
            lv_led_set_color(objects.led_cerpadlo, lv_color_hex(hex));
            tick_value_change_obj = NULL;
        }
    }
    {
        int32_t new_val = get_var_sig_cerpadlo___255___50();
        if (new_val < 0) new_val = 0;
        else if (new_val > 255) new_val = 255;
        int32_t cur_val = lv_led_get_brightness(objects.led_cerpadlo);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.led_cerpadlo;
            lv_led_set_brightness(objects.led_cerpadlo, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        static uint32_t last_hex = 0xFFFFFFFF;
        uint32_t hex = get_var_sig_kompresor___16752394___0x2c2c2e();
        if (hex != last_hex) {
            last_hex = hex;
            tick_value_change_obj = objects.led_kompresor;
            lv_led_set_color(objects.led_kompresor, lv_color_hex(hex));
            tick_value_change_obj = NULL;
        }
    }
    {
        int32_t new_val = get_var_sig_kompresor___255___50();
        if (new_val < 0) new_val = 0;
        else if (new_val > 255) new_val = 255;
        int32_t cur_val = lv_led_get_brightness(objects.led_kompresor);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.led_kompresor;
            lv_led_set_brightness(objects.led_kompresor, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        static uint32_t last_hex = 0xFFFFFFFF;
        uint32_t hex = get_var_sig_odmrazovani___3199320___0x2c2c2e();
        if (hex != last_hex) {
            last_hex = hex;
            tick_value_change_obj = objects.led_odmrazovani;
            lv_led_set_color(objects.led_odmrazovani, lv_color_hex(hex));
            tick_value_change_obj = NULL;
        }
    }
    {
        int32_t new_val = get_var_sig_odmrazovani___255___50();
        if (new_val < 0) new_val = 0;
        else if (new_val > 255) new_val = 255;
        int32_t cur_val = lv_led_get_brightness(objects.led_odmrazovani);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.led_odmrazovani;
            lv_led_set_brightness(objects.led_odmrazovani, new_val);
            tick_value_change_obj = NULL;
        }
    }
    {
        static uint32_t last_hex = 0xFFFFFFFF;
        uint32_t hex = get_var_sig_el_topeni___16752394___0x2c2c2e();
        if (hex != last_hex) {
            last_hex = hex;
            tick_value_change_obj = objects.led_el_topeni;
            lv_led_set_color(objects.led_el_topeni, lv_color_hex(hex));
            tick_value_change_obj = NULL;
        }
    }
    {
        int32_t new_val = get_var_sig_el_topeni___255___50();
        if (new_val < 0) new_val = 0;
        else if (new_val > 255) new_val = 255;
        int32_t cur_val = lv_led_get_brightness(objects.led_el_topeni);
        if (new_val != cur_val) {
            tick_value_change_obj = objects.led_el_topeni;
            lv_led_set_brightness(objects.led_el_topeni, new_val);
            tick_value_change_obj = NULL;
        }
    }
    // Spodní telemetrie + COP: stejné tempo jako občerstvení teplot (~3 s).
    // Příkon PZEM je minutový — mezi PWR se COP jen filtruje, UI sem.
    {
        static uint32_t s_lastBottomMs = 0;
        const uint32_t now = lv_tick_get();
        if (s_lastBottomMs == 0 || (now - s_lastBottomMs) >= 3000u) {
            s_lastBottomMs = now;
            setTempValueAndUnit(objects.lbl_vnitrni_value, nullptr,
                                get_var_teplota_vnitrni(), 0xffffffu, 0);
            setTempValueAndUnit(objects.lbl_venkovni_value, nullptr,
                                get_var_teplota_venkovni(), 0x64d2ffu, 1);
            setTempValueAndUnit(objects.lbl_vstup_value, nullptr,
                                get_var_teplota_vody_vstup(), 0xffffffu, 2);
            setTempValueAndUnit(objects.lbl_vystup_value, nullptr,
                                get_var_teplota_vody_vystup(), 0xff9f0au, 3);
            setTempValueAndUnit(objects.lbl_cop_value, nullptr, get_var_cop(),
                                0x30d158u, 4);
        }
    }
    layoutSpControlCluster();
}

#include "ui_eez_plan.h"
#include "ui_eez_regulator.h"
#include "ui_eez_energy.h"
#include "ui_eez_hp_config.h"
#include "ui_eez_ble_mac_form.h"

typedef void (*tick_screen_func_t)();
tick_screen_func_t tick_screen_funcs[] = {
    tick_screen_main,
    uiSettingsTick,
    uiWifiFormTick,
    uiPlanTick,
    uiRegulatorTick,
    uiBleMacFormTick,
    uiEnergyTick,
    uiHpConfigTick,
};
void tick_screen(int screen_index) {
    if (screen_index >= 0 && screen_index < 8) {
        tick_screen_funcs[screen_index]();
    }
}
void tick_screen_by_id(enum ScreensEnum screenId) {
    tick_screen(screenId - 1);
}

//
// Fonts
//

ext_font_desc_t fonts[] = {
    { "font_cs_16", &ui_font_font_cs_16 },
    { "font_cs_24", &ui_font_font_cs_24 },
    { "font_cs_28", &ui_font_font_cs_28 },
#if LV_FONT_MONTSERRAT_8
    { "MONTSERRAT_8", &lv_font_montserrat_8 },
#endif
#if LV_FONT_MONTSERRAT_10
    { "MONTSERRAT_10", &lv_font_montserrat_10 },
#endif
#if LV_FONT_MONTSERRAT_12
    { "MONTSERRAT_12", &lv_font_montserrat_12 },
#endif
#if LV_FONT_MONTSERRAT_14
    { "MONTSERRAT_14", &lv_font_montserrat_14 },
#endif
#if LV_FONT_MONTSERRAT_16
    { "MONTSERRAT_16", &lv_font_montserrat_16 },
#endif
#if LV_FONT_MONTSERRAT_18
    { "MONTSERRAT_18", &lv_font_montserrat_18 },
#endif
#if LV_FONT_MONTSERRAT_20
    { "MONTSERRAT_20", &lv_font_montserrat_20 },
#endif
#if LV_FONT_MONTSERRAT_22
    { "MONTSERRAT_22", &lv_font_montserrat_22 },
#endif
#if LV_FONT_MONTSERRAT_24
    { "MONTSERRAT_24", &lv_font_montserrat_24 },
#endif
#if LV_FONT_MONTSERRAT_26
    { "MONTSERRAT_26", &lv_font_montserrat_26 },
#endif
#if LV_FONT_MONTSERRAT_28
    { "MONTSERRAT_28", &lv_font_montserrat_28 },
#endif
#if LV_FONT_MONTSERRAT_30
    { "MONTSERRAT_30", &lv_font_montserrat_30 },
#endif
#if LV_FONT_MONTSERRAT_32
    { "MONTSERRAT_32", &lv_font_montserrat_32 },
#endif
#if LV_FONT_MONTSERRAT_34
    { "MONTSERRAT_34", &lv_font_montserrat_34 },
#endif
#if LV_FONT_MONTSERRAT_36
    { "MONTSERRAT_36", &lv_font_montserrat_36 },
#endif
#if LV_FONT_MONTSERRAT_38
    { "MONTSERRAT_38", &lv_font_montserrat_38 },
#endif
#if LV_FONT_MONTSERRAT_40
    { "MONTSERRAT_40", &lv_font_montserrat_48 },
#endif
#if LV_FONT_MONTSERRAT_42
    { "MONTSERRAT_42", &lv_font_montserrat_42 },
#endif
#if LV_FONT_MONTSERRAT_44
    { "MONTSERRAT_44", &lv_font_montserrat_44 },
#endif
#if LV_FONT_MONTSERRAT_46
    { "MONTSERRAT_46", &lv_font_montserrat_46 },
#endif
#if LV_FONT_MONTSERRAT_48
    { "MONTSERRAT_48", &lv_font_montserrat_48 },
#endif
};

//
// Color themes
//

uint32_t active_theme_index = 0;

//
//
//

void create_screens() {

// Set default LVGL theme
    lv_display_t *dispp = lv_display_get_default();
    lv_theme_t *theme = lv_theme_default_init(
        dispp, lv_palette_main(LV_PALETTE_BLUE), lv_palette_main(LV_PALETTE_RED),
        true, &ui_font_font_cs_24);
    lv_display_set_theme(dispp, theme);
    
    // Initialize screens
    // Create screens
    create_screen_main();
}
#ifdef __cplusplus
}
#endif
