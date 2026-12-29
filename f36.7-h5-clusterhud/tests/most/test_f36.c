/* Host-only check for clusterhud-service 0.5.21. Compile instead of
 * tests/most/test_most.c with tests/most on the include path, the real render
 * files and MOST_REAL_RENDER. CLUSTERHUD_HOME must be an empty temporary folder.
 * Fake cluster, simulated times and test triangles. No vehicle or route data.
 * The caller emulates core.c's forget + current drawing after factory release.
 * The actual HMI listener, route client, arbitration and glass are not tested. */
#define main upstream_most_main
#include "test_most.c"
#undef main
#include "chs_wire.h"

/* The 6WB backend uses coding 01 for the ASCII strings in this fixture. */
static void text_6wb(char out[96], unsigned handle, const char *s)
{
  int n = snprintf(out, 96, " 210:%04x01", handle);
  while (*s && n < 90) n += snprintf(out + n, 96 - n, "%02x", (unsigned char)*s++);
  snprintf(out + n, 96 - n, "00");
}

static void f36_replay(int changed, const char *tx)
{
  const int hud = CHS_DISPLAY_HUD;
  struct chs_guidance current = guid(CHS_MAN_TURN, CHS_DIR_RIGHT, 250, "RoadA", 1);
  char road[96], dist[96], unit[96], stale[96];
  wipe();
  set_pref("family", "bmw-6wb");
  set_pref("most_tx", tx);
  cluster(0x0101, 0x0102);
  F->echo = 1;
  fake_size(F, 0x1f, 120, 72);
  CHECK(open_be() == 0);
  run(3000);
  CHECK(show(hud, &current) == CHS_OK);
  run(2000);
  CHECK(count(" 21d:") == 1);
  clear_log();
  wb_text(0x1a);
  wb_bar(350);
  run(100);
  CHECK(B->factory_active(C, hud) && !B->factory_active(C, CHS_DISPLAY_CLUSTER));
  if (changed)
    current = guid(CHS_MAN_TURN, CHS_DIR_LEFT, 120, "RoadB", 2);
  wb_bar(100);
  run(1200);
  wb_bar(0);
  run(2000);
  wb_text(0x1b); /* late update must extend the quiet window */
  run(2400);
  CHECK(B->factory_active(C, hud));
  CHECK(count("02 t") == 0);
  run(800);
  CHECK(!B->factory_active(C, hud));
  CHECK(bcount("bar reached 0") == 1);
  clear_log();
  B->forget(C, hud);
  CHECK(show(hud, &current) == CHS_OK);
  run(1800);
  text_6wb(road, 0x1a, changed ? "RoadB" : "RoadA");
  text_6wb(dist, 0x1b, changed ? "120" : "250");
  text_6wb(unit, 0x1c, "m");
  text_6wb(stale, 0x1a, "RoadA");
  CHECK(count(" 21d:") == 1);
  CHECK(count(changed ? "00180048003c000000600047" : "00180048003c000000600046") == 1);
  CHECK(count(road) == 1 && count(dist) == 1 && count(unit) == 1);
  if (changed) CHECK(count(stale) == 0);
  if (g_fail) fputs(LOG, stderr);
  close_be();
}

static void compare_map(int swap) {
  static uint32_t pix[248*116];
  struct chs_picture p;
  struct chs_limit lim;
  int i,accepted=0,first=0,second=0,vis=0,off=0,clear=0,changes=0;
  memset(&p,0,sizeof p);
  p.argb=pix; p.x=-66; p.y=-27; p.w=248; p.h=116; p.flags=CHS_BMP_EXTENDED;
  wipe();
  set_pref("family","bmw-6wb"); set_pref("most_tx","2");
  set_pref("bmp_colours","64"); set_pref("bmp_noclear","1");
  if(!swap) set_pref("bmp_swap","0");
  cluster(0x0101,0x0102);
  CHECK(open_be()==0);
  run(3000);
  for(i=0;i<200;i++) {
    int k;
    for(k=0;k<248*116;k++) pix[k]=((k%248+i)%72<24)?0xff787878u:0xff2299ccu;
    clear_log();
    if(B->show_bitmap(C,CHS_DISPLAY_HUD,CHS_AREA_MAP,&p,&lim)==CHS_OK) accepted++;
    run(100);
    first+=count("02 t2 c05:002c"); second+=count("02 t2 c05:002d");
    vis+=count("204:002601"); changes+=count("20e:002c002d")+count("20e:002d002c");
    off+=count("204:002c00")+count("204:002d00"); clear+=count(" 220:");
    if(i==0||i==99||i==100||i==199) printf("%d %3d %3d %3d %3d %3d %3d %3d %3d\n",swap,i+1,accepted,first,second,vis,changes,off,clear);
  }
  CHECK(accepted==200); CHECK(first+second==200);
  CHECK(vis==(swap?200:1)); CHECK(off==0); CHECK(changes==(swap?199:1)); /* base+layer selects the base once at startup */
  CHECK(second==(swap?100:0));CHECK(clear==(swap?0:1));
  close_be();
}
/* Simulated HMI copies of short HUD text acknowledgements. Real addresses
 * are deliberately not used. Each test starts with a fresh service. */
static void f36_ack_case(int mode) {
  struct chs_guidance g = guid(CHS_MAN_TURN, CHS_DIR_RIGHT, 250, "RoadA", 1);
  uint8_t d[3] = {0,0x1a,0};
  int hud=CHS_DISPLAY_HUD;
  six_wb_open(0);
  CHECK(show(hud,&g)==CHS_OK);
  run(2000);
  CHECK(!B->factory_active(C,hud));
  if (mode==5) run(5100);
  if (mode==6) d[2]=1;
  if (mode==7) d[1]=0x29;
  if (mode!=1) seen_aged(0x0102,F->link.self,0x82,2,F_SETTEXT,MOST_OP_RESULTACK,d,3,mode>=9 ? 41 : 0);
  if (mode==2) g_now+=20;
  if (mode==3) d[1]=0x1b;
  if (mode==4) seen(0x0102,F->link.self,0x82,2,F_GETSIZE,MOST_OP_RESULTACK,d,3);
  if (mode==0) g_now++;
  if (mode==8) seen(0x2021,0x0102,0x82,2,F_SETTEXT,MOST_OP_START_RA,d,3);
  else seen_aged(0x0102,0x2021,0x82,2,F_SETTEXT,MOST_OP_RESULTACK,d,3,
                 mode==9 ? 40 : mode==10 ? 38 : mode==11 ? 42 : 0);
  if (!mode || mode==9) {
    CHECK(!B->factory_active(C,hud));
    CHECK(bcount("paired text ACK copy")==1);
    /* One self reply may explain only one adjacent copy. */
    seen(0x0102,0x2021,0x82,2,F_SETTEXT,MOST_OP_RESULTACK,d,3);
  }
  CHECK(B->factory_active(C,hud));
  close_be();
}

static void f36_clocks(void) {
  struct chs_m_seen m = {0};
  CHECK(chs_seen_capture(&m,202886,88)==202798);
  m.reserved=0x36;
  m.reserved2=202798;
  uint32_t first = chs_seen_capture(&m,202802,0);
  m.reserved2=202886;
  CHECK(first==202798 && chs_seen_capture(&m,202886,88)==first);
  m.reserved2=216498;
  first = chs_seen_capture(&m,216498,0);
  m.reserved2=216563;
  CHECK(chs_seen_capture(&m,216568,65)==first);
  CHECK(chs_seen_capture(&m,216568,62)==first+3);
  CHECK(chs_seen_capture(&m,216562,65)==216497);
  CHECK(chs_seen_capture(&m,216814,65)==216749);
  m.reserved2=0xfffffffeu;
  CHECK(chs_seen_capture(&m,3,2)==0xfffffffcu);
}

static void f36_teardown(int paired) {
  int i,hud=CHS_DISPLAY_HUD;
  struct chs_guidance g = guid(CHS_MAN_TURN, CHS_DIR_RIGHT, 250, "RoadA", 1);
  six_wb_open(0);
  CHECK(show(hud,&g)==CHS_OK);
  run(2400);
  clear_log();
  B->clear(C,hud,CHS_AREA_GUIDANCE);
  run(1400);
  CHECK(count("02 t0 210:")==3);
  for (i=0;i<3;i++) {
    uint8_t a[3]={0,(uint8_t)(0x1a+i),0};
    if (paired) seen(0x0102,F->link.self,0x82,2,F_SETTEXT,MOST_OP_RESULTACK,a,3);
    seen(0x0102,0x2021,0x82,2,F_SETTEXT,MOST_OP_RESULTACK,a,3);
  }
  run(1300);
  CHECK(show(hud,&g)==CHS_OK);
  run(100);
  CHECK(!!B->factory_active(C,hud)==!paired);
  close_be();
}

static void f36_text_cycle(void) {
  int i,hud=CHS_DISPLAY_HUD;
  struct chs_guidance g = guid(CHS_MAN_TURN, CHS_DIR_RIGHT, 250, "RoadA", 1);
  six_wb_open(0);
  CHECK(show(hud,&g)==CHS_OK);
  run(2000);
  for (i=0;i<3;i++) {
    uint8_t a[3]={0,(uint8_t)(0x1a+i),0};
    seen(0x0102,F->link.self,0x82,2,F_SETTEXT,MOST_OP_RESULTACK,a,3);
    seen(0x0102,0x2021,0x82,2,F_SETTEXT,MOST_OP_RESULTACK,a,3);
  }
  CHECK(!B->factory_active(C,hud));
  wb_bar(350);
  run(100);
  CHECK(B->factory_active(C,hud));
  wb_bar(0);
  run(2500);
  CHECK(B->factory_active(C,hud));
  run(700);
  CHECK(!B->factory_active(C,hud));
  close_be();
}

/* A first drawing with its buffer switch confirmed but no AddPolygon reply.
 * Exercise a late reply, a route end and a replacement before the repair. */
static void f37_start(int mode, const char *tx)
{
  const int hud = CHS_DISPLAY_HUD;
  struct chs_guidance g = guid(CHS_MAN_TURN,CHS_DIR_RIGHT,250,"RoadA",1);
  wipe();
  set_pref("family","bmw-6wb");
  set_pref("most_tx",tx);
  cluster(0x0101,0x0102);
  fake_size(F,0x1f,120,72);
  CHECK(open_be()==0);
  run(3000);
  clear_log();
  F->mute_polygon = mode!=0;
  if (mode==7) { F->refuse_n=0xff; F->refuse_fkt=F_SWITCHVIS; }
  CHECK(show(hud,&g)==CHS_OK);
  CHECK(show(CHS_DISPLAY_CLUSTER,&g)==CHS_OK);
  run(500);
  CHECK(count(" 21d:")==2);
  if (mode==2) B->clear(C,hud,CHS_AREA_GUIDANCE);
  if (mode==3) wb_bar(350);
  if (mode==4) {
    g.direction=CHS_DIR_LEFT;
    CHECK(show(hud,&g)==CHS_OK);
  }
  if (mode==5 || mode==6) {
    uint8_t a[8]={0};
    uint16_t buf=((struct most_ctx*)C)->term[1].visible;
    if (mode==6) buf++;
    a[0]=(uint8_t)(buf>>8);
    a[1]=(uint8_t)buf;
    fake_inject(0x0102,F->link.self,0x82,2,F_POLYGON,MOST_OP_RESULTACK,a,sizeof a);
  }
  run(10000);
  CHECK(count("00 t")==0 || count("00 t0 21d:")+count("00 t2 21d:")==1);
  CHECK(count(" 21d:")==((mode==1 || mode==4 || mode==6)?3:2));
  if (mode==3) CHECK(B->factory_active(C,hud));
  close_be();
}

/* The F36's generic cover starts with a short SetText answer to a different
 * client. It can update the shared fields until after the old four seconds. */
static void f37_cover(int mode)
{
  const int hud=CHS_DISPLAY_HUD;
  struct chs_guidance g = guid(CHS_MAN_TURN,CHS_DIR_RIGHT,250,"RoadA",1);
  uint8_t data[3]={0,0x1a,0};
  if (mode==5) data[1]=0x29;
  six_wb_open(0);
  CHECK(show(hud,&g)==CHS_OK);
  run(1800);
  clear_log();
  seen(0x0102,0x2021,0x82,2,F_SETTEXT,MOST_OP_RESULTACK,data,3);
  run(4600);
  CHECK(!!B->factory_active(C,hud)==(mode!=5));
  CHECK(count("02 t")==0);
  if (mode==5) {
    close_be();
    return;
  }
  if (mode==6) {
    /* Another client's side text at 4.6 s keeps its normal 4 s hold.
     * No new guidance text means no new 6 s quiet period. */
    data[1]=0x29;
    seen(0x0102,0x2021,0x82,2,F_SETTEXT,MOST_OP_RESULTACK,data,3);
    run(4100);
  } else if (mode==4) {
    for (int i=0;i<5;i++) {
      data[1]=0x1b;
      seen(0x0102,0x2021,0x82,2,F_SETTEXT,MOST_OP_RESULTACK,data,3);
      run(3800);
      CHECK(B->factory_active(C,hud) && !count("02 t"));
    }
    run(2500);
  } else run(1600);
  CHECK(!B->factory_active(C,hud));
  B->forget(C,hud);
  clear_log();
  CHECK(show(hud,&g)==CHS_OK);
  run(1300);
  CHECK(count(" 21d:")==1);
  if (mode==1) B->clear(C,hud,CHS_AREA_GUIDANCE);
  if (mode==2) wb_bar(250);
  if (mode==3) {
    g.direction=CHS_DIR_LEFT;
    CHECK(show(hud,&g)==CHS_OK);
  }
  if (mode==0) {
    g.distance_m=120;
    CHECK(show(hud,&g)==CHS_OK);
  }
  run(13000);
  if (mode==2) CHECK(B->factory_active(C,hud));
  CHECK(count(" 21d:")==((mode==1 || mode==2)?1:2));
  if (mode==0) {
    char road[96],dist[96],stale[96];
    text_6wb(road,0x1a,"RoadA");
    text_6wb(dist,0x1b,"120");
    text_6wb(stale,0x1b,"250");
    CHECK(count(road)==2 && count(dist)==2 && count(stale)==1);
  }
  close_be();
}

/* Synthetic messages matching the spacing in the F36 service traces.
 * Contents are made up. The traces retain lengths but not the original bytes. */
static void h1_case(int map, int mode, unsigned gap, unsigned duration)
{
  static uint32_t pix[248*116];
  const int hud = CHS_DISPLAY_HUD;
  struct chs_guidance g = guid(CHS_MAN_TURN, CHS_DIR_RIGHT, 250, "Start", 1);
  struct chs_picture p;
  struct chs_limit lim;
  uint8_t text[] = {0,0x1a,0}, screen[] = {0,0x26,0,0x17,2};
  memset(&p,0,sizeof p);
  p.argb=pix; p.x=-66; p.y=-27; p.w=248; p.h=116;
  p.flags=CHS_BMP_EXTENDED | CHS_PIC_F36_REV;
  six_wb_open(0);
  if (map) {
    CHECK(B->show_bitmap(C,hud,CHS_AREA_MAP,&p,&lim)==CHS_OK);
    run(500);
    clear_log();
    CHECK(B->show_bitmap(C,hud,CHS_AREA_MAP,&p,&lim)==CHS_OK);
    run(300);
    CHECK(count(" 20e:")==1 && count(" 204:002601")==0);
    run(1200);
    clear_log();
    CHECK(B->show_bitmap(C,hud,CHS_AREA_MAP,&p,&lim)==CHS_OK);
    run(500);
    CHECK(count(" 20e:")==1 && count(" 204:002601")==1);
  } else {
    CHECK(show(hud,&g)==CHS_OK);
    run(2000);
  }
  clear_log();
  if (mode==1) text[1]=0x29; /* side text */
  seen(0x0102,0x2021,0x82,2,F_SETTEXT,MOST_OP_RESULTACK,text,3);
  run(gap);
  if (mode!=1) CHECK(B->factory_active(C,hud));
  else if (map) CHECK(!B->factory_active(C,hud));
  if (mode!=1) {
    seen(0x0102,F->link.self,0x82,2,F_SCREEN,MOST_OP_RESULTACK,screen,5);
    seen(0x0102,0x2021,0x82,2,F_SCREEN,MOST_OP_RESULTACK,screen,5);
    if (mode==3) run(350);
    if (mode==4) screen[1]=0x28;
    seen(0x0102,F->link.self,0x82,2,F_SCREEN,MOST_OP_RESULTACK,screen,5);
    if (mode!=2) seen(0x0102,mode==5?0x2022:0x2021,0x82,2,F_SCREEN,MOST_OP_RESULTACK,screen,5);
  }
  if (mode==7) wb_bar(300);
  run(duration-gap);
  if (mode>=1 && mode<=5) {
    CHECK(!B->factory_active(C,hud) && !bcount("warning pair"));
  } else {
    CHECK(B->factory_active(C,hud) && !B->factory_active(C,CHS_DISPLAY_CLUSTER));
    CHECK(bcount("warning pair")==1 && count("02 t")==0);
    if (mode==6) {
      run(42000);
      CHECK(!B->factory_active(C,hud) && bcount("warning timeout")==1);
    } else if (mode==7) {
      wb_bar(0);
      run(3600);
      CHECK(!B->factory_active(C,hud) && bcount("bar reached 0")==1);
    } else {
      if (mode==8) {
        seen(0x0102,0x2022,0x82,2,F_SETTEXT,MOST_OP_RESULTACK,text,3);
        run(2200);
        CHECK(B->factory_active(C,hud));
      }
      seen(0x0102,0x2021,0x82,2,F_SETTEXT,MOST_OP_RESULTACK,text,3);
      run(600);
      CHECK(B->factory_active(C,hud) && !count("02 t"));
      run(1000);
      CHECK(!B->factory_active(C,hud) && bcount("warning end")==1);
      B->forget(C,hud);
      clear_log();
      if (map) {
        CHECK(B->show_bitmap(C,hud,CHS_AREA_MAP,&p,&lim)==CHS_OK);
        run(1500);
        CHECK(count(" 204:002601")==1 && count(" c05:")==1);
      } else {
        char dest[96];
        g = guid(CHS_MAN_TURN, CHS_DIR_LEFT, 110, "Next", 2);
        CHECK(show(hud,&g)==CHS_OK);
        run(1500);
        text_6wb(dest,0x1a,"Next");
        CHECK(count(" 21d:")==1 && count(dest)==1);
      }
    }
  }
  close_be();
}

int main(int argc, char **argv)
{
  if (argc == 2 && strcmp(argv[1], "--all-most") == 0) return upstream_most_main();
  const char *home = getenv("CLUSTERHUD_HOME");
  if (!home || !*home || strlen(home) >= sizeof g_home) return 2;
  snprintf(g_home, sizeof g_home, "%s", home);
  /* A late 82/02 measurement after a client has already queried its box. */
  struct chs_area_info ai;
  wipe();
  set_pref("family", "bmw-6wb");
  set_pref("most_tx", "0");
  cluster(0x0101, 0x0102);
  fake_size(F, 0x1f, 120, 72);
  F->mute_c04 = 1;
  CHECK(open_be() == 0);
  run(3000);
  B->area_info(C, CHS_DISPLAY_HUD, CHS_AREA_GUIDANCE, &ai);
  CHECK(ai.width==120 && ai.height==72 && ai.arrow.x==24 && ai.arrow.w==72);
  CHECK(!(g_chg & CHS_CHG_AREA));
  g_chg=0;
  F->mute_c04 = 0;
  run(6000);
  B->area_info(C, CHS_DISPLAY_HUD, CHS_AREA_GUIDANCE, &ai);
  CHECK(ai.width==120 && ai.height==72 && ai.arrow.x==24);
  CHECK(!(g_chg & CHS_CHG_AREA));
  g_chg=0;
  run(6000);
  CHECK(!(g_chg & CHS_CHG_AREA));
  close_be();
  six_wb_open(0);
  CHECK(!(g_chg & CHS_CHG_AREA));
  g_chg=0;
  run(4000);
  CHECK(!(g_chg & CHS_CHG_AREA));
  close_be();
  t_6wb_camera();
  t_6wb_hud_box();
  CHECK(g_chg & CHS_CHG_AREA); /* different 126x77 measurement */
  t_6wb_hud_button();
  t_6wb_texts();
  t_factory_redraw();
  t_bitmap();
  t_6wb_cluster_strip();
  for (int mode=0;mode<12;mode++) f36_ack_case(mode);
  f36_text_cycle();
  f36_clocks();
  f36_teardown(1);
  f36_teardown(0);
  puts("swap tick accepted 2c 2d frame_on switch hide clear");
  compare_map(0);
  compare_map(1);
  f36_replay(0, "0");
  f36_replay(1, "0");
  f36_replay(0, "2");
  f36_replay(1, "2");
  for (int mode=0;mode<8;mode++) {
    f37_start(mode,"0");
    f37_start(mode,"2");
  }
  for (int mode=0;mode<7;mode++) f37_cover(mode);
  h1_case(1,0,469,22354);
  h1_case(1,0,1039,22636);
  h1_case(0,0,676,21541);
  h1_case(0,0,569,21481);
  for (int mode=1;mode<=8;mode++) {
    h1_case(0,mode,600,22000);
    h1_case(1,mode,600,22000);
  }
  printf("6WB MOST geometry, MAP, camera, factory release, %d checks, %d failed\n", g_checks, g_fail);
  return g_fail != 0;
}
