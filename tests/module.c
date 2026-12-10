/* SPDX-License-Identifier: Apache-2.0 */
#include "cube_plugin.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static int32_t milliseconds=5000;
static unsigned reads, layouts, count;
static struct { char title[48], value[24]; uint32_t action,flags; } rows[5];
static int32_t get(uint32_t owner) { assert(owner==19); ++reads; return milliseconds; }
static int32_t layout(uint32_t owner, int32_t dx, uint32_t top) {
  assert(owner==19 && dx==14 && top==6 && count==0); ++layouts; return 0;
}
static uint32_t row(uint32_t parent,const char *title,const char *value,uint32_t action,uint32_t flags) {
  assert(parent==9 && count<5);
  snprintf(rows[count].title,sizeof(rows[count].title),"%s",title);
  snprintf(rows[count].value,sizeof(rows[count].value),"%s",value ? value : "");
  rows[count].action=action;rows[count++].flags=flags;return count;
}
static cube_host_v1 host={.size=sizeof(host),.abi=1,.owner=19,.get_screen_timeout_ms=get};
static cube_page_layout_ui_v1 ui={.file.file.directory.ui={.size=sizeof(ui),.abi=1,.owner=19,.parent=9,.row=row},.configure_page=layout};
static void render(void) { count=0;assert(cube_plugin.render(0,&ui.file.file.directory.ui)==0); }
int main(void) {
  assert(cube_plugin.activate(NULL)<0);assert(cube_plugin.activate(&host)==0);
  render();assert(count==3 && reads==1 && layouts==1);
  assert(!strcmp(rows[0].title,"当前值") && !strcmp(rows[0].value,"5"));
  assert(rows[1].action==4 && rows[1].flags==(CUBE_ROW_INFO|CUBE_ROW_GAP));
  assert(!strcmp(rows[2].title,"修改秒数") && rows[2].flags==CUBE_ROW_INFO && rows[2].action==0);
  milliseconds=15999;render();assert(!strcmp(rows[0].value,"15"));
  milliseconds=2147483647;render();assert(!strcmp(rows[0].value,"2147483"));
  for (unsigned i=0;i<4;++i) assert(cube_plugin.event(0,i)<0);
  assert(milliseconds==2147483647); /* Nothing writable is exposed to this module. */
  milliseconds=-19;render();assert(!strcmp(rows[0].value,"不可用"));
  milliseconds=0;render();assert(!strcmp(rows[0].value,"不可用"));
  unsigned before=reads;host.size=offsetof(cube_host_v1,get_screen_timeout_ms);
  render();assert(reads==before && !strcmp(rows[0].value,"不可用"));
  ui.configure_page=NULL;render();assert(count==4 && rows[0].action==6);
  ui.file.file.directory.ui.size=sizeof(cube_ui_v1);render();
  assert(count==4 && rows[0].action==6 && !strcmp(rows[1].title,"当前值"));
  assert(cube_plugin.deactivate()==0 && cube_plugin.render(0,&ui.file.file.directory.ui)<0);
  puts("screen timeout module passed: read-only display, live reread, custom inert, layout and old ABI");
}
