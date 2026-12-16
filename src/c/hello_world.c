/*
    Forked from https://github.com/TTV/SnowTime
    Adapted to the emery platform
    Mostly just made cosmetic changes:
        Adjusted screen resolution (static in all places only for Emery, needs to be configurable for other models).
        As snowflakes fall downward, they aimless drift left or right at random, or not.
        Snow is randomly one of two colours (white or light blue) to add visual interest.
        Scene refreshes every 2 seconds (configurable with ALT_FLAG 1 or 0) in hopes that this improves battery life and the screen lasts longer.
        Alternatively, half of the flakes fall on even seconds, the other half on odds. This might look more dynamic but I don't prefer it.
        A red blow-mold candle appears at the right; its height changes to indicate battery charge state.
        Lights in the house turn on and off at different times of day (will make this configurable).
        House graphic modified to look nicer (subjective) and fill more of the screen on the newer model.
*/

#include <pebble.h>
#include <time.h>
#include "bitmap.h"

#define MAX_FLAKES 32
#define APPMSG_ACTION 1
#define DISABLE_SHAKE 1
#define DAY_OFFSET 3
#define ALT_FLAG 1

Window *window;
TextLayer *text_layer;
BitmapLayer *bitmap_layer;
Layer *layer_bkgnd, *layer_cndl;
GBitmap *bkgnd, *bitmap, *cndl, *new_bitmap;
AppTimer* phraseTimer;
static char txt[] = "sleeps: xxx__dd/mm/yy__battery: xxx%_conn: xxx     "; // Needs to be static because it's used by the system later.

int32_t disableShake;
int32_t dayOffset;

static struct TFlake{
    bool active;
    GPoint pos;
    int sparkle;
} flakes[MAX_FLAKES];

void reset_scene() {
    bmpFill(bitmap, GColorBlack);
    bmpCopy(bkgnd, bitmap);
    bmpCopy(cndl, new_bitmap);

    int c;
    for (c = 0; c < MAX_FLAKES; c++){
        flakes[c].active = 0;
        flakes[c].pos = GPoint(0, -1);
        flakes[c].sparkle = rand() % 8;
    }
}

static void update_display(Layer *layer, GContext *ctx) {
    graphics_context_set_compositing_mode(ctx, GCompOpSet);
    //graphics_draw_bitmap_in_rect(ctx, bitmap, GRect(0, 0, 200, 228));

    graphics_context_set_fill_color(ctx, GColorYellow);
    GRect screenBounds = GRect(0, 0, 200, 228);
    graphics_fill_rect(ctx, screenBounds, 0, GCornersAll);

    time_t def_time;
    struct tm *now;
    def_time = time(NULL);
	now = localtime(&def_time);
    int hour = now->tm_hour;

    GRect downstairsLights = GRect(62, 192, 77, 35);
    GRect upstairsLights = GRect(62, 162, 77, 28);
    GRect atticLights = GRect(90, 130, 20, 25);

    if (hour >= 0 && hour < 6) { // between midnight and 6AM, all lights are off
        graphics_context_set_fill_color(ctx, GColorBlack);
        graphics_fill_rect(ctx, downstairsLights, 0, GCornersAll);
        graphics_fill_rect(ctx, upstairsLights, 0, GCornersAll);
        graphics_fill_rect(ctx, atticLights, 0, GCornersAll);
    }
    if (hour >= 6 && hour < 9) { // from 6 to 9, downstairs lights are on
        graphics_context_set_fill_color(ctx, GColorYellow);
        graphics_fill_rect(ctx, downstairsLights, 0, GCornersAll);
        graphics_context_set_fill_color(ctx, GColorBlack);
        graphics_fill_rect(ctx, atticLights, 0, GCornersAll);
        graphics_fill_rect(ctx, upstairsLights, 0, GCornersAll);
    }
    if (hour >= 9 && hour < 17) { // from 9 to 5PM, attic and downstairs lights are on, upstairs lights are off
        graphics_context_set_fill_color(ctx, GColorYellow);
        graphics_fill_rect(ctx, atticLights, 0, GCornersAll);
        graphics_fill_rect(ctx, downstairsLights, 0, GCornersAll);
        graphics_context_set_fill_color(ctx, GColorBlack);
        graphics_fill_rect(ctx, upstairsLights, 0, GCornersAll);
    }
    if (hour >= 17 && hour < 21) { // from 5 to 9PM, attic lights are off and upstairs + downstairs are on
        graphics_context_set_fill_color(ctx, GColorBlack);
        graphics_fill_rect(ctx, atticLights, 0, GCornersAll);
        graphics_context_set_fill_color(ctx, GColorYellow);
        graphics_fill_rect(ctx, downstairsLights, 0, GCornersAll);
        graphics_fill_rect(ctx, upstairsLights, 0, GCornersAll);
    }
    if (hour >= 21 && hour < 24) { // after 9PM all lights are off
        graphics_context_set_fill_color(ctx, GColorBlack);
        graphics_fill_rect(ctx, downstairsLights, 0, GCornersAll);
        graphics_fill_rect(ctx, upstairsLights, 0, GCornersAll);
        graphics_fill_rect(ctx, atticLights, 0, GCornersAll);
    }

    BatteryChargeState state = battery_state_service_peek();
    graphics_draw_bitmap_in_rect(ctx, bitmap, gbitmap_get_bounds(bitmap));

    // Relate the battery charge percentage to the height of the red NOEL candle.
    // The graphic is 48 pixels tall but the body is 32, so at 0% charge the candle flame will still be visible (move 32 pixels down).
    int height = (int)(state.charge_percent * 32) / 100;
    if (!state.is_charging) {
        if (height > 32) {
            height = 32;
        }

    }

    graphics_draw_bitmap_in_rect(ctx, new_bitmap, GRect(166, 212 - height, 11, 48));

    GRect bounds = layer_get_bounds(layer);
    GRect frame = GRect(0, 32, bounds.size.w, bounds.size.h);

    if (clock_is_24h_style())
        strftime(txt, sizeof(txt), "%H:%M", now);
    else
        strftime(txt, sizeof(txt), "%l:%M", now);

    frame.origin.x += 2;
    frame.origin.y += 2;
    graphics_context_set_text_color(ctx, GColorBlack);
    graphics_draw_text(ctx,
                       txt,
                       fonts_get_system_font(FONT_KEY_LECO_36_BOLD_NUMBERS),
                       frame,
                       GTextOverflowModeTrailingEllipsis,
                       GTextAlignmentCenter,
                       NULL
                      );
    frame.origin.x -= 2;
    frame.origin.y -= 2;
    graphics_context_set_text_color(ctx, GColorYellow);
    graphics_draw_text(ctx,
                       txt,
                       fonts_get_system_font(FONT_KEY_LECO_36_BOLD_NUMBERS),
                       frame,
                       GTextOverflowModeTrailingEllipsis,
                       GTextAlignmentCenter,
                       NULL
                      );
    frame = GRect(82, 68, 32, 32);
    graphics_context_set_text_color(ctx, GColorBlack);
    snprintf(txt, sizeof(txt), "%d", now->tm_mday);
    graphics_draw_text(ctx,
                       txt,
                       fonts_get_system_font(FONT_KEY_LECO_26_BOLD_NUMBERS_AM_PM),
                       frame,
                       GTextOverflowModeTrailingEllipsis,
                       GTextAlignmentCenter,
                       NULL
                      );
    frame = GRect(80, 66, 32, 32);
    graphics_context_set_text_color(ctx, GColorYellow);
    snprintf(txt, sizeof(txt), "%d", now->tm_mday);
    graphics_draw_text(ctx,
                       txt,
                       fonts_get_system_font(FONT_KEY_LECO_26_BOLD_NUMBERS_AM_PM),
                       frame,
                       GTextOverflowModeTrailingEllipsis,
                       GTextAlignmentCenter,
                       NULL
                      );
}

int isEmpty(int x, int y){
     if (gcolor_equal(bmpGetPixel(bitmap, x * 2, y * 2), GColorBlack) &&
        gcolor_equal(bmpGetPixel(bitmap, x * 2 + 1, y * 2), GColorBlack) &&
        gcolor_equal(bmpGetPixel(bitmap, x * 2, y * 2 + 1), GColorBlack) &&
        gcolor_equal(bmpGetPixel(bitmap, x * 2 + 1, y * 2 + 1), GColorBlack))
        return 1;
    else
        return 0;
}

static void handle_phrase_timeout(void *data) {
    phraseTimer = NULL;

    layer_set_hidden(layer_bkgnd, true);
    layer_set_hidden(bitmap_layer_get_layer(bitmap_layer), false);
}

static void easter_egg() {
    if (phraseTimer)
        return;

    strcpy(txt, "\nIt's\nHere\n\n:-)");

    text_layer_set_text(text_layer, txt);

    Layer *root_layer = window_get_root_layer(window);
    GRect frame = layer_get_frame(root_layer);
    layer_set_frame(text_layer_get_layer(text_layer), GRect(0, 0, frame.size.w, frame.size.h));

    layer_set_hidden(bitmap_layer_get_layer(bitmap_layer), true);
    layer_set_hidden(layer_bkgnd, false);
    phraseTimer = app_timer_register(15000, &handle_phrase_timeout, NULL);  // 15 second delay before hide

    vibes_long_pulse();
}

static void handle_accel(AccelAxisType axis, int32_t direction) {
    if (disableShake) {
        return;
    }
    if (phraseTimer) {
        return;
    }

    static char txt2[] = "                                        ";

    strcpy(txt, "");

    int day = 60 * 60 * 24;
    int diff;
    time_t iNow, iTarget;
    struct tm *now;
    struct tm target;
    iNow = time(NULL); // now as a struct
	now = localtime(&iNow); // now as an int
    memcpy(&target, now, sizeof(struct tm)); // target is struct of mignight magic
    target.tm_hour = 0;
    target.tm_min = 0;
    target.tm_sec = 0;
    iNow = mktime(&target); // iNow = midnight today
    target.tm_mday = 25;
    target.tm_mon = 11;
    iTarget = mktime(&target); // iTarget = midnight 25 Dec
    diff = ((iTarget - iNow) / day) + dayOffset; // sec to days with offset

    if (diff < 0) {
        diff += 365; // does not account for leap years
    }
    snprintf(txt, sizeof(txt), "Sleeps: %d\n\n", diff);

    // todo : JSconfiguration for date format
    strftime(txt2, sizeof(txt), "%d/%m/%y", now);
    strcat(txt, txt2);
    strcat(txt, "\n\n");

    strcat(txt, "Battery: ");
    BatteryChargeState state = battery_state_service_peek();
    if (state.is_charging)
        strcat(txt, "?");
    else {
        snprintf(txt2, sizeof(txt2), "%d%%", state.charge_percent);
        strcat(txt, txt2);
    }
    strcat(txt, "\n");

    strcat(txt, "Conn: ");
    if (bluetooth_connection_service_peek())
        strcat(txt, "Yes");
    else
        strcat(txt, "No");

    text_layer_set_text(text_layer, txt);

    Layer *root_layer = window_get_root_layer(window);
    GRect frame = layer_get_frame(root_layer);
    layer_set_frame(text_layer_get_layer(text_layer), GRect(0, 0, frame.size.w, frame.size.h));

    layer_set_hidden(bitmap_layer_get_layer(bitmap_layer), true);
    layer_set_hidden(layer_bkgnd, false);
    phraseTimer = app_timer_register(2000, &handle_phrase_timeout, NULL);  // 6 second delay before hide
}

static void handle_tick(struct tm *tick_time, TimeUnits units_changed) {
    // easter egg at mignight
    if ((tick_time->tm_hour == 0) && (tick_time->tm_min == 0) && (tick_time->tm_sec < 10)){
        int day = 60 * 60 * 24;
        int diff;
        time_t iNow, iTarget;
        struct tm *now;
        struct tm target;
        iNow = time(NULL); // now as a struct
    	now = localtime(&iNow); // now as an int
        memcpy(&target, now, sizeof(struct tm)); // target is struct of mignight magic
        target.tm_hour = 0;
        target.tm_min = 0;
        target.tm_sec = 0;
        iNow = mktime(&target); // iNow = midnight today
        target.tm_mday = 25;
        target.tm_mon = 11;
        iTarget = mktime(&target); // iTarget = midnight 25 Dec
        diff = ((iTarget - iNow) / day) + dayOffset; // sec to days with offset
        if (diff == 0) {
            easter_egg();
            return;
        }
    }

    if (tick_time->tm_sec % 2 != 0 && ALT_FLAG) {
        return;
    }

    int c;
    for (c = 0; c < MAX_FLAKES; c++) {

        // Turn ALT_FLAG off (zero) to have even flakes move on even frames and odd flakes move on odd frames.
        // Set ALT_FLAG to 1 and all flakes will move together and the screen will animate at 2 seconds per frame (or 0.5 fps).
        bool evenSecond = tick_time->tm_sec % 2 || ALT_FLAG;
        bool evenFlake = c % 2 || ALT_FLAG;
        bool alternate = evenSecond == evenFlake;

        if (flakes[c].active && alternate) {
            if (flakes[c].pos.y != -1) {

                bool below = isEmpty(flakes[c].pos.x, flakes[c].pos.y + 1);
                bool left = flakes[c].pos.x > 0 && isEmpty(flakes[c].pos.x - 1, flakes[c].pos.y + 1);
                bool right = flakes[c].pos.x < 199 && isEmpty(flakes[c].pos.x + 1, flakes[c].pos.y + 1);
                // There is a 1 in 4 chance that a flake will statically "sparkle" a light blue colour, adding contrast and texture amongst plain white.
                // Might change this to dynamically sparkle in the air, but settle on a colour when it lands (becomes inactive).
                const GColor flakeColour = (flakes[c].sparkle >= 6) ? GColorPictonBlue : GColorWhite;
                
                if (below && left && right) {
                    bmpFillRect(bitmap, GRect(flakes[c].pos.x * 2, flakes[c].pos.y * 2, 2, 2), GColorBlack);
                    flakes[c].pos.y++;
                    int direction = rand() % 6;
                    if (direction >= 4) {
                        flakes[c].pos.x++;
                    } else if (direction >= 2) {
                        flakes[c].pos.x--;
                    }
                    bmpFillRect(bitmap, GRect(flakes[c].pos.x * 2, flakes[c].pos.y * 2, 2, 2), flakeColour);
                } else if (!below && left && right) {
                    bmpFillRect(bitmap, GRect(flakes[c].pos.x * 2, flakes[c].pos.y * 2, 2, 2), GColorBlack);
                    if (rand() % 2 == 0) {
                        flakes[c].pos.x++;
                        flakes[c].pos.y++;
                    } else {
                        flakes[c].pos.y++;
                        flakes[c].pos.x--;
                    }
                    bmpFillRect(bitmap, GRect(flakes[c].pos.x * 2, flakes[c].pos.y * 2, 2, 2), flakeColour);
                } else if (below && !left && !right) {
                    bmpFillRect(bitmap, GRect(flakes[c].pos.x * 2, flakes[c].pos.y * 2, 2, 2), GColorBlack);
                    flakes[c].pos.y++;
                    bmpFillRect(bitmap, GRect(flakes[c].pos.x * 2, flakes[c].pos.y * 2, 2, 2), flakeColour);
                } else if (below && right && !left) {
                    bmpFillRect(bitmap, GRect(flakes[c].pos.x * 2, flakes[c].pos.y * 2, 2, 2), GColorBlack);
                    if (rand() % 2 == 0) {
                        flakes[c].pos.x++;
                    }
                    flakes[c].pos.y++;
                    bmpFillRect(bitmap, GRect(flakes[c].pos.x * 2, flakes[c].pos.y * 2, 2, 2), flakeColour);
                } else if (below && !right && left) {
                    bmpFillRect(bitmap, GRect(flakes[c].pos.x * 2, flakes[c].pos.y * 2, 2, 2), GColorBlack);
                    if (rand() % 2 == 0) {
                        flakes[c].pos.x--;
                    }
                    flakes[c].pos.y++;
                    bmpFillRect(bitmap, GRect(flakes[c].pos.x * 2, flakes[c].pos.y * 2, 2, 2), flakeColour);
                } else if (!below && !right && left) {
                    bmpFillRect(bitmap, GRect(flakes[c].pos.x * 2, flakes[c].pos.y * 2, 2, 2), GColorBlack);
                    flakes[c].pos.x--;
                    flakes[c].pos.y++;
                    bmpFillRect(bitmap, GRect(flakes[c].pos.x * 2, flakes[c].pos.y * 2, 2, 2), flakeColour);
                } else if (!below && right && !left) {
                    bmpFillRect(bitmap, GRect(flakes[c].pos.x * 2, flakes[c].pos.y * 2, 2, 2), GColorBlack);
                    flakes[c].pos.x++;
                    flakes[c].pos.y++;
                    bmpFillRect(bitmap, GRect(flakes[c].pos.x * 2, flakes[c].pos.y * 2, 2, 2), flakeColour);
                } else {
                    flakes[c].active = 0;
                }
            }
        }
    }

    // Seed the RNG so flakes don't spawn at the same x positions at the top upon every scene reset.
    srand(time(NULL));
    if (rand() % 4 == 0)
        for (c = 0; c < MAX_FLAKES; c++)
            if (!flakes[c].active){
                int t = rand() % 100;
                flakes[c].pos.x = t;
                flakes[c].pos.y = 0;
                while (!isEmpty(t, flakes[c].pos.y + 1)){
                    t++;
                    if (t == 200)
                        t = 0;
                    if (t == flakes[c].pos.x){
                        // Screen is full
                        reset_scene();
                        // vibes_short_pulse();
                    }
                }
                flakes[c].pos.x = t;
                flakes[c].active = 1;
                break;
        }

		layer_mark_dirty(bitmap_layer_get_layer(bitmap_layer));
}

static void appmsg_in_received(DictionaryIterator *received, void *context) {
    Tuple *action_tuple = dict_find(received, APPMSG_ACTION);
    Tuple *disable_shake_tuple, *day_offset_tuple;
    int32_t v;
    if (action_tuple) {
        int32_t action = action_tuple->value->int32;
        switch (action) {
            case (0):
                // get settings
                // todo : somehow return the current settings
                break;
            case (1):
                // set settings
                disable_shake_tuple = dict_find(received, DISABLE_SHAKE);
                if (disable_shake_tuple) {
                    v = disable_shake_tuple->value->int32;
                    if (v != disableShake) {
                        disableShake = v;
                        persist_write_int(DISABLE_SHAKE, disableShake);
                        APP_LOG(APP_LOG_LEVEL_DEBUG, "SET disableShake : %d", (int)disableShake);
                    }
                }
                day_offset_tuple = dict_find(received, DAY_OFFSET);
                if (day_offset_tuple) {
                    v = day_offset_tuple->value->int32;
                    if (v != dayOffset) {
                        dayOffset = v;
                        persist_write_int(DAY_OFFSET, dayOffset);
                        APP_LOG(APP_LOG_LEVEL_DEBUG, "SET dayOffset : %d", (int)dayOffset);
                    }
                }
            break;
        }
    }
}

void handle_init(void) {
	// Create a window
	window = window_create();
    // main scene
    bitmap = gbitmap_create_blank(GSize(200, 228), GBitmapFormat8Bit);
    new_bitmap = gbitmap_create_blank(GSize(11, 48), GBitmapFormat8Bit);
    // background and candle from PNG resources
    bkgnd = gbitmap_create_with_resource(RESOURCE_ID_IMAGE_BKGND_2);
    cndl = gbitmap_create_with_resource(RESOURCE_ID_IMAGE_CNDL_1);

    // initialization
    phraseTimer = NULL;
    reset_scene();


    // Create background layer
    layer_bkgnd = layer_create(GRect(0, 0, 200, 228));
    layer_cndl = layer_create(GRect(150, 150, 11, 17));
    layer_add_child(window_get_root_layer(window), layer_bkgnd);
    layer_add_child(window_get_root_layer(window), layer_cndl);
    layer_set_hidden(layer_bkgnd, true);

    // Create text layer
    text_layer = text_layer_create(GRect(0, 0, 200, 228));

    // Set the text, font, and text alignment
    text_layer_set_text(text_layer, "");
    text_layer_set_font(text_layer, fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD));
    text_layer_set_text_alignment(text_layer, GTextAlignmentCenter);
    text_layer_set_background_color(text_layer, GColorBlack);
    text_layer_set_text_color(text_layer, GColorWhite);

    // Add the text layer to the window
    layer_add_child(layer_bkgnd, text_layer_get_layer(text_layer));

    // Create bitmap layer
    bitmap_layer = bitmap_layer_create(GRect(0, 0, 200, 228));
    bitmap_layer_set_bitmap(bitmap_layer, bitmap);
    layer_set_update_proc(bitmap_layer_get_layer(bitmap_layer), update_display);

    // Add bitmap layer
    layer_add_child(window_get_root_layer(window), bitmap_layer_get_layer(bitmap_layer));

    // Push the window
    window_stack_push(window, true);

    // tick event
    tick_timer_service_subscribe(SECOND_UNIT, &handle_tick);

    // settings
    disableShake = persist_exists(DISABLE_SHAKE) ? persist_read_int(DISABLE_SHAKE) : 0;
    dayOffset = persist_exists(DAY_OFFSET) ? persist_read_int(DAY_OFFSET) : 0;
    // APP_LOG(APP_LOG_LEVEL_DEBUG, "disableShake : %d", (int)disableShake);

    // accel event
    accel_tap_service_subscribe(&handle_accel);

    // config appSetting callback
    app_message_register_inbox_received(&appmsg_in_received);
    app_message_open(128, 128);

}

void handle_deinit(void) {
    // unsubscribes
    accel_tap_service_unsubscribe();
    tick_timer_service_unsubscribe();

    // Destroy the text layer
    text_layer_destroy(text_layer);
    layer_destroy(layer_bkgnd);

    // Destroy graphics
    bitmap_layer_destroy(bitmap_layer);

    // background
    gbitmap_destroy(bkgnd);

    // main scene
    gbitmap_destroy(bitmap);

    // Destroy the window
    window_destroy(window);
}

int main(void) {
	handle_init();
	app_event_loop();
	handle_deinit();
}
