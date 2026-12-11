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
static uint8_t input[CUBE_INPUT_BYTES+1];
static uint32_t input_state,input_length,completion;
static int32_t request_numeric(uint32_t owner,const uint8_t *initial,uint32_t length,uint32_t action) {
  assert(owner==19 && length<sizeof(input));memcpy(input,initial,length);input[length]=0;
  input_length=length;input_state=CUBE_INPUT_EDITING;completion=action;return 0;
}
static int32_t read_input(uint32_t owner,uint8_t *output,uint32_t capacity,uint32_t *state) {
  assert(owner==19 && capacity>input_length);memcpy(output,input,input_length+1);*state=input_state;return (int32_t)input_length;
}
static unsigned writes;
static int32_t set(uint32_t owner,uint32_t value) {assert(owner==19);writes++;milliseconds=(int32_t)value;return 0;}
static void redraw(uint32_t owner) {assert(owner==19);}
static cube_host_v1 host={.size=sizeof(host),.abi=1,.owner=19,.get_screen_timeout_ms=get,.set_screen_timeout_ms=set,.redraw=redraw,.request_numeric=request_numeric,.read_input=read_input};
static cube_page_layout_ui_v1 ui={.file.file.directory.ui={.size=sizeof(ui),.abi=1,.owner=19,.parent=9,.row=row},.configure_page=layout};
static void render(void) { count=0;assert(cube_plugin.render(0,&ui.file.file.directory.ui)==0); }
int main(void) {
  assert(cube_plugin.activate(NULL)<0);assert(cube_plugin.activate(&host)==0);
  render();assert(count==3 && reads==1 && layouts==1);
  assert(!strcmp(rows[0].title,"当前值") && !strcmp(rows[0].value,"5"));
  assert(rows[1].action==4 && rows[1].flags==(CUBE_ROW_INFO|CUBE_ROW_GAP));
  assert(!strcmp(rows[2].title,"修改秒数") && rows[2].flags==CUBE_ROW_LINK && rows[2].action==1);
  milliseconds=15999;render();assert(!strcmp(rows[0].value,"15"));
  milliseconds=2147483647;render();assert(!strcmp(rows[0].value,"2147483"));
  assert(cube_plugin.event(0,0)<0 && cube_plugin.event(0,3)<0);
  assert(cube_plugin.event(0,1)==0);input_state=CUBE_INPUT_CANCELLED;
  assert(cube_plugin.event(0,completion)==0 && milliseconds==2147483647 && writes==0);
  assert(cube_plugin.event(0,1)==0);strcpy((char *)input,"30");input_length=2;input_state=CUBE_INPUT_ACCEPTED;
  assert(cube_plugin.event(0,completion)==0 && milliseconds==30000 && writes==1);
  for (unsigned i=0;i<6;i++) {
    const char *invalid[]={"","0","2147484","42949672960","-1","1.5"};
    assert(cube_plugin.event(0,1)==0);strcpy((char *)input,invalid[i]);input_length=(uint32_t)strlen(invalid[i]);input_state=CUBE_INPUT_ACCEPTED;
    unsigned before=writes;assert(cube_plugin.event(0,completion)==0 && writes==before && milliseconds==30000);
    render();assert(!strcmp(rows[3].title,"输入无效"));
  }

  assert(cube_plugin.event(0,1)==0);input_state=CUBE_INPUT_CANCELLED;assert(cube_plugin.event(0,completion)==0);
  milliseconds=-19;render();assert(!strcmp(rows[0].value,"不可用"));
  milliseconds=0;render();assert(!strcmp(rows[0].value,"不可用"));
  unsigned before=reads;host.size=offsetof(cube_host_v1,get_screen_timeout_ms);
  render();assert(reads==before && !strcmp(rows[0].value,"不可用"));
  ui.configure_page=NULL;render();assert(count==4 && rows[0].action==6);
  ui.file.file.directory.ui.size=sizeof(cube_ui_v1);render();
  assert(count==4 && rows[0].action==6 && !strcmp(rows[1].title,"当前值"));
  assert(cube_plugin.deactivate()==0 && cube_plugin.render(0,&ui.file.file.directory.ui)<0);
  puts("screen timeout module passed: live display, numeric timeout, cancellation/invalid input, layout and old ABI");
}
