/*
Copyright 2020 Jz_Wong <@wj-zhe>

This program is free software: you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation, either version 2 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program.  If not, see <http://www.gnu.org/licenses/>.
*/

/* Split side setting */
#define MASTER_RIGHT

/* Pointing Device */
#ifdef POINTING_DEVICE_ENABLE
#   define POINTING_DEVICE_RIGHT
#   define PMW33XX_CPI 900
#   define SLOW_CPI 100
#   define POINTING_DEVICE_ROTATION_180
#   define POINTING_DEVICE_INVERT_X
#endif

// FSR Sensor
#define FSR_ENABLE

/* Indicator light sync for split keyboard */
#define SPLIT_LED_STATE_ENABLE

/* RGB light */
#ifdef RGBLIGHT_ENABLE
#   define RGBLIGHT_LAYERS_OVERRIDE_RGB_OFF
#   define RGBLIGHT_SLEEP
#   define RGBLIGHT_SPLIT
#   define RGBLIGHT_LIMIT_VAL 100
#endif

// Double-tap reset boot-loader entry
#define RP2040_BOOTLOADER_DOUBLE_TAP_RESET // Activates the double-tap behavior
#define RP2040_BOOTLOADER_DOUBLE_TAP_RESET_TIMEOUT 200U // Timeout window in ms in which the double tap can occur.
// #define RP2040_BOOTLOADER_DOUBLE_TAP_RESET_LED GP17 // Specify a optional status led by GPIO number which blinks when entering the bootloader

/* tap-hold option */
/* #define TAPPING_TERM 175 */
#define TAPPING_TERM_PER_KEY
#define PERMISSIVE_HOLD_PER_KEY
// #define HOLD_ON_OTHER_KEY_PRESS_PER_KEY

// Combo option
#define COMBO_TERM_PER_COMBO
#define COMBO_MUST_HOLD_PER_COMBO

/* Auto-Shift option */
#ifdef AUTO_SHIFT_ENABLE
#   define AUTO_SHIFT_TIMEOUT 150
#   define NO_AUTO_SHIFT_SPECIAL
#   define NO_AUTO_SHIFT_NUMERIC
#   define NO_AUTO_SHIFT_ALPHA
#   define NO_AUTO_SHIFT_TAB
#endif

/* One-shot-key option */
#define ONESHOT_TIMEOUT 500  /* Time (in ms) before the one shot key is released */

