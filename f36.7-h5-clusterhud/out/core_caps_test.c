/* Appended to the core's actual state and capability functions in check_f36.py.
 * Check delivery without relying on any profile dimensions changing. */
#include <assert.h>
#include <stdio.h>
struct svc_session g_sess[SVC_MAX_SESSIONS];
static int notices;
void chs_log(int level,const char *fmt,...) {}
void ipc_event(const struct svc_session *s,uint8_t type,uint8_t display,uint8_t area,uint8_t detail,const char *app) {
  assert(s==&g_sess[0] && type==CHS_EV_CAPS_CHANGED);
  assert(detail==C.caps.generation && !display && !area && !app);
  notices++;
}
int main(void) {
  g_sess[0].used=1;
  caps_merge();
  assert(C.caps.generation==1 && notices==0);
  env_changed(0,CHS_CHG_CAPS);
  caps_merge();
  assert(C.caps.generation==1 && notices==0);
  env_changed(0,CHS_CHG_AREA);
  env_changed(0,CHS_CHG_AREA|CHS_CHG_PROBE);
  caps_merge();
  assert(C.caps.generation==2 && notices==1 && (C.dirty & CHS_CHG_PROBE));
  caps_merge();
  assert(C.caps.generation==2 && notices==1);
  C.base.night=1;
  env_changed(0,CHS_CHG_AREA);
  caps_merge();
  assert(C.caps.generation==3 && notices==2);
  puts("PASS core: one CAPS_CHANGED per changed area, simultaneous events coalesced");
}
uint32_t chs_mono_ms(void) { return 1000; }
