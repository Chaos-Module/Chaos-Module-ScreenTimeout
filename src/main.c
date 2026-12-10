/* SPDX-License-Identifier: Apache-2.0 */
#include "cube_plugin.h"

static const cube_host_v1 *host;

static int32_t activate(const cube_host_v1 *api) {
  if (!api || api->abi != CUBE_ABI_V1 ||
      api->size < offsetof(cube_host_v1, register_resource_sampler)) return -71;
  host = api;
  return 0;
}
static int32_t deactivate(void) { host = NULL; return 0; }
static const char *title(uint32_t page) { (void)page; return "自动熄屏秒数"; }

static void seconds_text(char output[12], uint32_t ms) {
  char reverse[10]; uint32_t seconds = ms / 1000, count = 0, end = 0;
  do { reverse[count++] = (char)('0' + seconds % 10); seconds /= 10; } while (seconds);
  while (count) output[end++] = reverse[--count];
  output[end] = 0;
}

static int32_t render(uint32_t page, const cube_ui_v1 *ui) {
  if (!host || page || !ui || ui->abi != CUBE_ABI_V1 || ui->size < sizeof(*ui) || !ui->row)
    return -22;
  int configured = 0;
  if (ui->size >= sizeof(cube_page_layout_ui_v1)) {
    const cube_page_layout_ui_v1 *layout = (const cube_page_layout_ui_v1 *)ui;
    if (layout->configure_page) {
      if (layout->configure_page(ui->owner, 14, 6) < 0) return -22;
      configured = 1;
    }
  }
  if (!configured) {
    /* Older hosts retain their default header position; only add the top gap. */
    ui->row(ui->parent, "", NULL, 6, CUBE_ROW_INFO | CUBE_ROW_GAP);
  }
  int32_t milliseconds = -19;
  if (host->size >= offsetof(cube_host_v1, get_screen_timeout_ms) + sizeof(host->get_screen_timeout_ms)
      && host->get_screen_timeout_ms)
    milliseconds = host->get_screen_timeout_ms(host->owner);
  char value[12];
  if (milliseconds > 0) seconds_text(value, (uint32_t)milliseconds);
  ui->row(ui->parent, "当前值", milliseconds > 0 ? value : "不可用", 0, CUBE_ROW_INFO);
  /* Shared rows already add 8px; the source design specifies 12px. */
  ui->row(ui->parent, "", NULL, 4, CUBE_ROW_INFO | CUBE_ROW_GAP);
  /* User-requested custom placeholder, intentionally without a click action. */
  ui->row(ui->parent, "修改秒数", NULL, 0, CUBE_ROW_INFO);
  return 0;
}
static int32_t event(uint32_t page, uint32_t action) {
  (void)page; (void)action; return -22;
}

const cube_plugin_v1 cube_plugin = {
  .size = sizeof(cube_plugin_v1), .magic = CUBE_DESCRIPTOR_MAGIC,
  .abi = CUBE_ABI_V1, .id = "screen_timeout", .page_count = 1,
  .activate = activate, .deactivate = deactivate,
  .title = title, .render = render, .event = event,
};
