/* Exercise the real MOST queue and the interval between an HMI notification
 * and the next backend tick. All calls use the in-process fake terminal. */
#define main upstream_most_main
#include "test_most.c"
#undef main
#include "chs_wire.h"
#include "rgchsdraw.h"
#include "most_hudterm/h4_fork.h"

static const int hud = CHS_DISPLAY_HUD;
static void paint(int plus)
{
  static uint32_t pixels[192*96];
  struct chs_picture p;
  struct chs_limit lim;
  memset(&p, 0, sizeof p);
  p.argb=pixels; p.x=-34; p.y=-12; p.w=192; p.h=96;
  p.flags=CHS_BMP_EXTENDED | (plus ? CHS_PIC_F36_REV : 0);
  clear_log();
  CHECK(B->show_bitmap(C,hud,CHS_AREA_MAP,&p,&lim)==CHS_OK);
  run(250);
  CHECK(count(" c05:")==1 && count(" 220:")==0);
  CHECK(count("204:002c00")+count("204:002d00")==0);
}

static int show_calls(void)
{
  return count("204:002c01")+count("204:002d01");
}

/* The legacy fake does not timestamp answers. Model the DSI clock and
 * inject bad timestamps without changing the rest of the MOST tests. */
static int (*raw_poll)(struct most_link *,struct most_rx *);
static int reply_clock;
static int timed_poll(struct most_link *link,struct most_rx *rx)
{
  int rc=raw_poll(link,rx);
  if (rc) {
    rx->ms=g_now;
    if (rx->fkt==F_SWITCHVIS && reply_clock) {
      struct most_ctx *c=(struct most_ctx *)C;
      struct most_term *t=most_term_of_display(c,hud);
      uint32_t pace=c->pref_wait ? c->pref_wait : t->pace_ms ? t->pace_ms : MOST_PACE_MS;
      if (reply_clock==1) rx->ms=t->inf.sent_ms-1;
      if (reply_clock==2) rx->ms=0;
      if (reply_clock==5) rx->ms=g_now+1;
      if (reply_clock==3) rx->ms=g_now=t->inf.sent_ms+pace;
      if (reply_clock==4) {
        rx->ms=t->inf.sent_ms;
        g_now=t->inf.sent_ms+pace+1;
      }
    }
  }
  return rc;
}

static void swaps(int plus, int clock_case)
{
  struct most_ctx *c;
  wipe();
  set_pref("family","bmw-6wb");
  set_pref("most_tx","2");
  cluster(0x0101,0x0102);
  CHECK(open_be()==0);
  c=(struct most_ctx *)C;
  raw_poll=c->link->poll;
  c->link->poll=timed_poll;
  run(3000);
  paint(plus);
  CHECK(count(" 20e:")==0 && show_calls()==1 && count("204:002601")==1);
  reply_clock=clock_case;
  paint(plus);
  reply_clock=0;
  CHECK(count(" 20e:")==1 && show_calls()==(!plus || clock_case) && count("204:002601")==!plus);
  CHECK(bcount("F36.7-H4 82/02 rev switch confirmed")== (plus && !clock_case));
  F->refuse_fkt=F_SWITCHVIS;
  F->refuse_n=1;
  paint(plus);
  CHECK(count(" 20e:")==1 && show_calls()==1);
  run(1200);
  paint(plus);
  CHECK(count(" 20e:")==1 && show_calls()==1 && count("204:002601")==1);
  B->forget(C,hud);
  paint(plus);
  CHECK(count(" 20e:")==0 && show_calls()==1 && count("204:002601")==1);
  c->link->poll=raw_poll;
  close_be();
}

static void take_over(int queued)
{
  struct chs_guidance first=guid(CHS_MAN_TURN,CHS_DIR_RIGHT,200,"Before",1);
  struct chs_guidance next=guid(CHS_MAN_TURN,CHS_DIR_LEFT,90,"Current",2);
  uint8_t text[]={0,0x1a,0}, screen[]={0,0x26,0,0x17,2};
  struct most_ctx *c;
  struct most_term *t;
  six_wb_open(0);
  c=(struct most_ctx *)C; t=most_term_of_display(c,hud);
  CHECK(show(hud,&first)==CHS_OK);
  if (!queued) run(2000);
  clear_log();
  struct chs_seen s={0};
  s.src=0x0102; s.dst=0x2021; s.fb=0x82; s.inst=2; s.fkt=F_SETTEXT;
  s.op=MOST_OP_RESULTACK; s.captured_ms=g_now; s.n=s.full=3;
  s.hash=most_hash(text,3); s.d=text;
  B->seen(C,&s);
  /* Core may receive a new guidance drawing before the next periodic tick. */
  CHECK(factory_of(c,t));
  CHECK(show(hud,&next)==CHS_OK);
  CHECK(count("02 t")==0);
  run(750);
  CHECK(B->factory_active(C,hud));
  CHECK(bcount(queued ? "H4 82/02 guidance queue stopped" : "H4 82/02 guidance already submitted")==1);
  seen(0x0102,0x2021,0x82,2,F_SCREEN,MOST_OP_RESULTACK,screen,5);
  seen(0x0102,0x2021,0x82,2,F_SCREEN,MOST_OP_RESULTACK,screen,5);
  run(8300);
  CHECK(show(CHS_DISPLAY_CLUSTER,&next)==CHS_OK);
  run(1700);
  CHECK(count("00 t")>0 && count("02 t")==0);
  seen(0x0102,0x2021,0x82,2,F_SETTEXT,MOST_OP_RESULTACK,text,3);
  run(1100);
  CHECK(B->factory_active(C,hud) && count("02 t")==0);
  run(450);
  CHECK(!B->factory_active(C,hud));
  B->forget(C,hud);
  clear_log();
  CHECK(show(hud,&next)==CHS_OK);
  run(1800);
  CHECK(count(" 21d:")==1 && count(" 20e:")==1);
  close_be();
}

/* Even/odd scan at pixel centres, with an explicit policy for points
 * exactly on an edge. Compare each separate tone before compositing. */
static int covered(const struct chs_drawing *d, unsigned tone, int x, int y, int boundary)
{
  unsigned i,j;
  for (i=0; i<d->n_poly; ++i) {
    const struct chs_draw_poly *p=&d->poly[i];
    const struct chs_pt *v=d->pt+p->first;
    int inside=0;
    if (p->tone!=tone) continue;
    for (j=0; j<p->n; ++j) {
      const struct chs_pt *a=&v[j], *b=&v[(j+1)%p->n];
      int ax=2*a->x-x, ay=2*a->y-y, bx=2*b->x-x, by=2*b->y-y;
      int cross=ax*by-bx*ay;
      if (!cross && ax*bx<=0 && ay*by<=0) { inside=boundary; break; }
      if ((ay<0)!=(by<0) && ((cross>0)==(by>ay))) inside^=1;
    }
    if (inside) return 1;
  }
  return 0;
}

static void fork_case(unsigned type)
{
  static struct chs_drawing orig, fitted, compact, altered;
  struct rgd_pic pic={0};
  struct rgd_look look={0};
  struct chs_area_info ai={0};
  struct chs_fit fit={.box={0,0,120,72},.max_points=40,.max_polys=64};
  uint8_t text[]={0,0x1a,0}, screen[]={0,0x26,0,0x17,2};
  unsigned i, k;
  int x,y;
  memset(&orig,0,sizeof orig);
  look.compact_6wb=1;
  pic.type=type; pic.nl=4;
  for (i=0; i<4; ++i) {
    pic.lanes[i].hl=0;
    pic.lanes[i].status=i==1 ? 2 : 0;
  }
  ai.poly_flags=7; ai.poly_points=40; ai.poly_count=64;
  ai.width=120; ai.height=72; ai.arrow=(struct chs_box){24,0,72,72};
  CHECK(rgd_picture(&pic,&look,&ai,&orig)==RGD_DRAWN);
  orig.bar=CHS_DRAW_NO_BAR;
  put_text(&orig,CHS_TEXT_ROAD,"Current");
  put_text(&orig,CHS_TEXT_DISTANCE,"80");
  put_text(&orig,CHS_TEXT_UNIT,"m");
  CHECK(chs_fit_drawing(&orig,&fit,&fitted)==26);
  compact=fitted;
  CHECK(h4_compact_fork(&compact,&fit)==1);
  CHECK(compact.n_poly==9);
  if (compact.n_poly!=9) return;
  CHECK(chs_fit_check(&compact,&fit,&g_lim)==CHS_OK);
  CHECK(!memcmp(compact.poly+2,fitted.poly+19,7*sizeof fitted.poly[0]));
  CHECK(!memcmp(compact.pt+76,fitted.pt+76,(fitted.n_pt-76)*sizeof fitted.pt[0]));
  for (k=0; k<2; ++k) {
    unsigned tone=k ? CHS_TONE_CONTEXT : CHS_TONE_ROUTE;
    int diff[2]={0};
    for (i=0; i<2; ++i) for (y=1; y<144; y+=2) for (x=1; x<240; x+=2)
      diff[i]+=covered(&fitted,tone,x,y,i)!=covered(&compact,tone,x,y,i);
    printf("fork %u tone %u pixel differences %d / %d\n",type,tone,diff[0],diff[1]);
    CHECK(diff[0]==0 && diff[1]==0);
  }
  for (i=0; i<76; ++i) {
    altered=fitted; ++altered.pt[i].y;
    CHECK(!h4_compact_fork(&altered,&fit) && altered.n_poly==26);
  }
  altered=fitted; altered.poly[5].tone=CHS_TONE_ROUTE;
  CHECK(!h4_compact_fork(&altered,&fit));
  altered=fitted; altered.poly[10].flags=0;
  CHECK(!h4_compact_fork(&altered,&fit));
  altered=fitted; fit.max_points=15;
  CHECK(!h4_compact_fork(&altered,&fit));
  /* Run the actual backend. First display and normal refresh stay full.
   * Only the release and its delayed retry may compact this exact fork. */
  six_wb_open(0);
  clear_log();
  CHECK(B->show_drawing(C,hud,CHS_AREA_GUIDANCE,&orig,&g_lim)==CHS_OK);
  run(4500);
  CHECK(count(" 21d:")==26 && !bcount("compact recovery"));
  clear_log();
  seen(0x0102,0x2021,0x82,2,F_SETTEXT,MOST_OP_RESULTACK,text,3);
  run(700);
  for (i=0; i<2; ++i) seen(0x0102,0x2021,0x82,2,F_SCREEN,MOST_OP_RESULTACK,screen,5);
  run(8900);
  CHECK(B->factory_active(C,hud) && !count("02 t"));
  seen(0x0102,0x2021,0x82,2,F_SETTEXT,MOST_OP_RESULTACK,text,3);
  run(1500);
  CHECK(!B->factory_active(C,hud));
  B->forget(C,hud);
  clear_log();
  CHECK(B->show_drawing(C,hud,CHS_AREA_GUIDANCE,&orig,&g_lim)==CHS_OK);
  run(1500);
  CHECK(count(" 21d:")==9 && count(" 20e:")==1 && bcount("compact recovery")==1);
  CHECK(count(" 210:")==3);
  CHECK(!memcmp(&((struct most_ctx *)C)->kept[1],&orig,sizeof orig));
  run(5500);
  CHECK(count(" 21d:")==18 && count(" 20e:")==2 && bcount("compact retry")==1);
  clear_log();
  CHECK(B->show_drawing(C,hud,CHS_AREA_GUIDANCE,&orig,&g_lim)==CHS_OK);
  run(1500);
  CHECK(count(" 21d:")==0);
  close_be();
}

int main(void)
{
  const char *home=getenv("CLUSTERHUD_HOME");
  if (!home || !*home || strlen(home)>=sizeof g_home) return 2;
  snprintf(g_home,sizeof g_home,"%s",home);
  swaps(0,0);
  for (int i=0;i<=5;i++) swaps(1,i);
  take_over(0);
  take_over(1);
  fork_case(13);
  fork_case(14);
  printf("H4 bitmap confirmation and warning handoff: %d checks, %d failed\n",g_checks,g_fail);
  return g_fail!=0;
}
