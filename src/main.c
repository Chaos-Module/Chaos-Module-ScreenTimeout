/* SPDX-License-Identifier: Apache-2.0 */
#include "cube_plugin.h"

static const cube_host_v1 *host;
static int pending,failed;
enum { MODIFY=1, INPUT_DONE=2 };
static int supported(void) {
  return host && host->size>=sizeof(*host) && host->get_screen_timeout_ms
      && host->set_screen_timeout_ms && host->request_numeric && host->read_input;
}

static int32_t activate(const cube_host_v1 *api) {
  if (!api || api->abi != CUBE_ABI_V1 ||
      api->size < offsetof(cube_host_v1, register_resource_sampler)) return -71;
  host = api;pending=failed=0;
  return 0;
}
static int32_t deactivate(void) { host = NULL;pending=failed=0; return 0; }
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
  int available=milliseconds>0 && supported();
  ui->row(ui->parent, "修改秒数", NULL, available ? MODIFY:0, available ? CUBE_ROW_LINK:CUBE_ROW_INFO);
  if (failed) ui->row(ui->parent,failed==2 ? "输入无效":failed==3 ? "键盘不可用":"设置失败",
      failed==2 ? "请输入1–2147483秒":failed==3 ? "请先启用键盘":"请重试",0,CUBE_ROW_INFO);
  return 0;
}
static int32_t event(uint32_t page, uint32_t action) {
  if (!host || page || !supported()) return -22;
  if (action==MODIFY) {
    int32_t value=host->get_screen_timeout_ms(host->owner);
    if (value<=0) return -19;
    uint8_t initial[11];uint32_t length=cube_format_u32(initial,(uint32_t)value/1000);
    int32_t result=host->request_numeric(host->owner,initial,length,INPUT_DONE);
    pending=result==0;failed=result<0 ? 3:0;
  } else if (action==INPUT_DONE) {
    if (!pending) return -22;
    uint8_t input[CUBE_INPUT_BYTES+1];uint32_t state=0,value=0;
    int32_t length=host->read_input(host->owner,input,sizeof(input),&state);
    pending=0;
    if (length<0 || state==CUBE_INPUT_CANCELLED) return 0;
    if (state!=CUBE_INPUT_ACCEPTED || cube_input_u32(input,(uint32_t)length,1,2147483,&value)<0) failed=2;
    else failed=host->set_screen_timeout_ms(host->owner,value*1000)<0;
  } else return -22;
  host->redraw(host->owner);return 0;
}

const cube_plugin_v1 cube_plugin = {
  .size = sizeof(cube_plugin_v1), .magic = CUBE_DESCRIPTOR_MAGIC,
  .abi = CUBE_ABI_V1, .id = "screen_timeout", .page_count = 1,
  .activate = activate, .deactivate = deactivate,
  .title = title, .render = render, .event = event,
};
