#include <pebble.h>

// messageKeys defined in package.json — SDK assigns starting at 10000
#define MESSAGE_KEY_QR_SIZE 10000
#define MESSAGE_KEY_QR_DATA 10001

#define MAX_QR_BYTES 256
#define PERSIST_KEY_SIZE 1
#define PERSIST_KEY_DATA 2

static Window *s_window;
static Layer  *s_canvas;

static uint8_t s_qr_size = 0;
static uint8_t s_qr_data[MAX_QR_BYTES];

static bool get_module(int row, int col) {
  int idx = row * s_qr_size + col;
  return (s_qr_data[idx >> 3] >> (7 - (idx & 7))) & 1;
}

static void canvas_update_proc(Layer *layer, GContext *ctx) {
  GRect bounds = layer_get_bounds(layer);

  graphics_context_set_fill_color(ctx, GColorWhite);
  graphics_fill_rect(ctx, bounds, 0, GCornerNone);

  if (s_qr_size == 0) {
    graphics_context_set_text_color(ctx, GColorBlack);
    GRect r = GRect(10, bounds.size.h / 2 - 40, bounds.size.w - 20, 80);
    graphics_draw_text(ctx,
      "Open Pebble app\nSettings to set\nyour QR code",
      fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD),
      r, GTextOverflowModeWordWrap, GTextAlignmentCenter, NULL);
    return;
  }

  int min_dim = bounds.size.w < bounds.size.h ? bounds.size.w : bounds.size.h;
  int cell = (min_dim - 16) / s_qr_size;
  if (cell < 1) cell = 1;

  int qr_px = s_qr_size * cell;
  int x0 = (bounds.size.w - qr_px) / 2;
  int y0 = (bounds.size.h - qr_px) / 2;

  graphics_context_set_fill_color(ctx, GColorBlack);
  for (int r = 0; r < s_qr_size; r++) {
    for (int c = 0; c < s_qr_size; c++) {
      if (get_module(r, c)) {
        graphics_fill_rect(ctx,
          GRect(x0 + c * cell, y0 + r * cell, cell, cell),
          0, GCornerNone);
      }
    }
  }
}

static void inbox_received(DictionaryIterator *iter, void *context) {
  Tuple *size_t = dict_find(iter, MESSAGE_KEY_QR_SIZE);
  Tuple *data_t = dict_find(iter, MESSAGE_KEY_QR_DATA);

  if (!size_t || !data_t) return;

  uint8_t size = (uint8_t)size_t->value->uint8;
  int bytes = (size * size + 7) / 8;

  // Reject payloads that would overflow the buffer or that don't carry
  // enough bytes for the declared size.
  if (size == 0 || bytes > MAX_QR_BYTES || (int)data_t->length < bytes) return;

  s_qr_size = size;
  memcpy(s_qr_data, data_t->value->data, bytes);

  persist_write_int(PERSIST_KEY_SIZE, s_qr_size);
  persist_write_data(PERSIST_KEY_DATA, s_qr_data, bytes);

  layer_mark_dirty(s_canvas);
}

static void window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(root);

  s_canvas = layer_create(bounds);
  layer_set_update_proc(s_canvas, canvas_update_proc);
  layer_add_child(root, s_canvas);

  if (persist_exists(PERSIST_KEY_SIZE)) {
    s_qr_size = (uint8_t)persist_read_int(PERSIST_KEY_SIZE);
    int bytes = (s_qr_size * s_qr_size + 7) / 8;
    persist_read_data(PERSIST_KEY_DATA, s_qr_data, bytes);
  } else {
    // TEMP: show a "HOLA" QR until a real one is configured. Revert later.
    static const uint8_t demo[] = {254,75,252,20,144,110,144,187,117,37,219,163,174,193,117,7,250,175,224,7,0,251,205,81,75,74,25,253,52,16,67,200,191,74,128,95,35,250,44,208,75,204,186,233,53,212,73,46,181,57,5,131,79,235,75,0};
    s_qr_size = 21;
    memcpy(s_qr_data, demo, sizeof(demo));
  }

  app_message_open(512, 64);
  app_message_register_inbox_received(inbox_received);
}

static void window_unload(Window *window) {
  layer_destroy(s_canvas);
}

int main(void) {
  s_window = window_create();
  window_set_window_handlers(s_window, (WindowHandlers){
    .load   = window_load,
    .unload = window_unload,
  });
  window_stack_push(s_window, true);
  app_event_loop();
  window_destroy(s_window);
  return 0;
}
