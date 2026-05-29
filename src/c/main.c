#include "pebble_fonts.h"
#include <pebble.h>

#define SETTINGS_KEY 1

#define BUFSIZE 256

typedef struct ClaySettings {
  char TargetHost[BUFSIZE];
} ClaySettings;

static ClaySettings settings;

static Window *s_window;
static TextLayer *hr_text_layer;
static TextLayer *time_text_layer;
static HealthValue lastValue = 0;

static void prv_default_settings() {
  strcpy(settings.TargetHost, "192.168.0.1");
}

static void prv_save_settings() {
  persist_write_data(SETTINGS_KEY, &settings, sizeof(settings));
}

static void prv_load_settings() {
  prv_default_settings();
  persist_read_data(SETTINGS_KEY, &settings, sizeof(settings));
}

static void prv_on_health_data(HealthEventType type, void *context) {
  if (type == HealthEventHeartRateUpdate) {
    HealthValue value =
        health_service_peek_current_value(HealthMetricHeartRateBPM);
    if (value == lastValue) {
      return;
    }
    lastValue = value;
    static char s_hrm_buffer[8];
    snprintf(s_hrm_buffer, sizeof(s_hrm_buffer), "%lu BPM", (uint32_t)value);
    text_layer_set_text(hr_text_layer, s_hrm_buffer);
    DictionaryIterator *iter;
    app_message_outbox_begin(&iter);
    dict_write_uint32(iter, MESSAGE_KEY_HEARTRATE, value);
    app_message_outbox_send();
  }
}

static void prv_refresh_target_host() {
  APP_LOG(APP_LOG_LEVEL_INFO, "Sending target host from pebble...");
  DictionaryIterator *iter;
  app_message_outbox_begin(&iter);
  dict_write_cstring(iter, MESSAGE_KEY_TARGET_HOST, settings.TargetHost);
  app_message_outbox_send();
}

static void inbox_received_callback(DictionaryIterator *iterator,
                                    void *context) {
  APP_LOG(APP_LOG_LEVEL_INFO, "Inbox received!");
  Tuple *targetHost_tuple = dict_find(iterator, MESSAGE_KEY_TargetHostSetting);
  if (targetHost_tuple) {
    strncpy(settings.TargetHost, targetHost_tuple->value->cstring, BUFSIZE);
    prv_save_settings();
    prv_refresh_target_host();
  }
}

static void inbox_dropped_callback(AppMessageResult reason, void *context) {
  APP_LOG(APP_LOG_LEVEL_ERROR, "Message dropped!");
}

static void outbox_failed_callback(DictionaryIterator *iterator,
                                   AppMessageResult reason, void *context) {
  APP_LOG(APP_LOG_LEVEL_ERROR, "Outbox send failed!");
}

static void outbox_sent_callback(DictionaryIterator *iterator, void *context) {}

static void prv_select_click_handler(ClickRecognizerRef recognizer,
                                     void *context) {}

static void prv_up_click_handler(ClickRecognizerRef recognizer, void *context) {
}

static void prv_down_click_handler(ClickRecognizerRef recognizer,
                                   void *context) {}

static void prv_click_config_provider(void *context) {
  window_single_click_subscribe(BUTTON_ID_SELECT, prv_select_click_handler);
  window_single_click_subscribe(BUTTON_ID_UP, prv_up_click_handler);
  window_single_click_subscribe(BUTTON_ID_DOWN, prv_down_click_handler);
}

static void tick_handler(struct tm *tick_time, TimeUnits _) {
  // Get a tm structure
  time_t temp = time(NULL);

  // Write the current hours and minutes into a buffer
  static char s_time_buffer[8];
  strftime(s_time_buffer, sizeof(s_time_buffer),
           clock_is_24h_style() ? "%H:%M" : "%I:%M", tick_time);

  // Display this time on the TextLayer
  text_layer_set_text(time_text_layer, s_time_buffer);
}

static void prv_window_load(Window *window) {
  Layer *window_layer = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(window_layer);

  hr_text_layer = text_layer_create(GRect(0, 64, bounds.size.w, 50));
  text_layer_set_font(hr_text_layer,
                      fonts_get_system_font(FONT_KEY_BITHAM_42_BOLD));
  text_layer_set_text(hr_text_layer, "?? BPM");
  text_layer_set_text_alignment(hr_text_layer, GTextAlignmentCenter);
  layer_add_child(window_layer, text_layer_get_layer(hr_text_layer));

  time_text_layer = text_layer_create(GRect(0, 120, bounds.size.w, 50));
  text_layer_set_font(time_text_layer,
                      fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD));
  text_layer_set_text_alignment(time_text_layer, GTextAlignmentCenter);
  layer_add_child(window_layer, text_layer_get_layer(time_text_layer));
}

static void prv_window_unload(Window *window) {
  text_layer_destroy(hr_text_layer);
  text_layer_destroy(time_text_layer);
}

static void prv_init(void) {
  app_message_register_inbox_received(inbox_received_callback);
  app_message_register_inbox_dropped(inbox_dropped_callback);
  app_message_register_outbox_failed(outbox_failed_callback);
  app_message_register_outbox_sent(outbox_sent_callback);

  const int inbox_size = 128;
  const int outbox_size = 128;
  app_message_open(inbox_size, outbox_size);
  prv_load_settings();
  prv_refresh_target_host();

  bool success = health_service_set_heart_rate_sample_period(10);
  if (!success) {
    APP_LOG(APP_LOG_LEVEL_ERROR, "Failed to increase HRM sampling period.");
  }
  health_service_events_subscribe(prv_on_health_data, NULL);
  s_window = window_create();
  window_set_click_config_provider(s_window, prv_click_config_provider);
  window_set_window_handlers(s_window, (WindowHandlers){
                                           .load = prv_window_load,
                                           .unload = prv_window_unload,
                                       });
  const bool animated = true;
  window_stack_push(s_window, animated);
  tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
}

static void prv_deinit(void) {
  bool success = health_service_set_heart_rate_sample_period(0);
  if (!success) {
    APP_LOG(APP_LOG_LEVEL_ERROR, "Failed to reset HRM sampling period.");
  }
  window_destroy(s_window);
}

int main(void) {
  prv_init();

  APP_LOG(APP_LOG_LEVEL_DEBUG, "Done initializing, pushed window: %p",
          s_window);

  app_event_loop();
  prv_deinit();
}
