/* Build in place of tests/most/test_f36.c with a fresh CLUSTERHUD_HOME.
 * Exercise the real terminal setup, state file and guidance picture swap. */
#define main upstream_most_main
#include "test_most.c"
#undef main

static void open_6wb(const char *saved)
{
  wipe();
  put_state("most_family", "bmw-6wb measured\n");
  set_pref("most_tx", "0");
  if (saved) put_state("most_handles_00", saved);
  cluster(0x0101, 0x0102);
  fake_size(F, 0x1f, 120, 72);
  CHECK(open_be() == 0);
  run(3000);
}

static void add_item(unsigned item, unsigned kind)
{
  uint8_t d[] = { 0, 0x17, 0, (uint8_t)item, 0, 0, (uint8_t)kind };
  fake_inject(0x0101, 0x0103, 0x82, 0, F_FRAMEADD, MOST_OP_RESULTACK, d, sizeof d);
  run(60);
}

static void learn_6wb(int doubled, unsigned a, unsigned b)
{
  const uint8_t start[] = { 0, 1, 0, 0x17 };
  unsigned i;
  fake_inject(0x0101, 0x0103, 0x82, 0, F_CREATE, MOST_OP_RESULTACK, start, sizeof start);
  run(60);
  add_item(0x1a, 3);
  add_item(0x1b, 5);
  add_item(0x1c, 2);
  for (i = 0; i < 4; i++) {
    unsigned item = i < 2 ? 0x18 + i : 0x1d + i - 2;
    add_item(item, 4);
    if (doubled) add_item(item, 4);
  }
  add_item(a, 4);
  add_item(b, 4);
  add_item(0x35, 6);
  run(1500);
}

static void first_picture(unsigned a, unsigned b)
{
  struct chs_guidance g = guid(CHS_MAN_TURN, CHS_DIR_RIGHT, 250, "Test", 1);
  char pic[48], swap[48];
  snprintf(pic, sizeof pic, "00 t0 21d:%04x", a);
  snprintf(swap, sizeof swap, "00 t0 20e:%04x%04x", b, a);
  clear_log();
  CHECK(show(CHS_DISPLAY_CLUSTER, &g) == CHS_OK);
  CHECK(show(CHS_DISPLAY_HUD, &g) == CHS_OK);
  run(3000);
  CHECK(count(pic) == 1 && count(swap) == 1);
  CHECK(count("00 t0 21d:001d") == 0 && count("00 t0 20e:001d001d") == 0);
  CHECK(count("00 t0 210:001a") == 1 && count("00 t0 210:001b") == 1 && count("00 t0 210:001c") == 1);
  CHECK(count("02 t0 21d:001f") == 1 && count("02 t0 20e:0020001f") == 1);
}

int main(void)
{
  const char *home = getenv("CLUSTERHUD_HOME");
  const char *custom = "23 26 27 28 48 49 53\n";
  char b[80];
  if (!home || !*home || strlen(home) >= sizeof g_home) return 2;
  snprintf(g_home, sizeof g_home, "%s", home);

  /* No saved map. Duplicate setup results must never select a single plane
   * or persist it, even when the optional bar arrives after the pictures. */
  open_6wb(NULL);
  learn_6wb(1, 31, 32);
  CHECK(bcount("82/00 invalid learned picture 29/29 kept 31/32") == 2);
  CHECK(get_state("most_handles_00", b, sizeof b) < 0);
  first_picture(31, 32);
  CHECK(bcount("82/00 active picture 31/32") == 1);
  close_be();

  /* A duplicate from an earlier service must also fall back on restart. */
  open_6wb("23 26 27 28 29 29 53\n");
  CHECK(bcount("82/00 invalid saved handles kept 31/32") == 1);
  first_picture(31, 32);
  close_be();

  /* An existing valid pair can differ from the profile. Keep it on a bad
   * setup and let a new, valid setup succeed in the same session. */
  open_6wb(custom);
  learn_6wb(1, 31, 32);
  CHECK(bcount("82/00 invalid learned picture 29/29 kept 48/49") == 2);
  CHECK(get_state("most_handles_00", b, sizeof b) > 0 && !strcmp(b, custom));
  first_picture(48, 49);
  learn_6wb(0, 31, 32);
  CHECK(get_state("most_handles_00", b, sizeof b) > 0 && !strcmp(b, "23 26 27 28 31 32 53\n"));
  close_be();

  open_6wb(NULL);
  learn_6wb(0, 48, 49);
  CHECK(get_state("most_handles_00", b, sizeof b) > 0 && !strcmp(b, custom));
  first_picture(48, 49);
  close_be();
  t_handles(); /* other families and parser checks */
  printf("6WB setup and retained handles: %d checks, %d failed\n", g_checks, g_fail);
  return g_fail != 0;
}
