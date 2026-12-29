/* Offline geometry reproducer for the F36 6WB HUD. No vehicle connection.
 * Compile as C with clusterhud 0.5.21 src/render/fit.c and RC1 src/rgchsdraw.cpp
 * (C++), using the projects' normal include directories. No real route data.
 *
 * Assumptions: use the profile's guessed box until measurement. Test standard
 * controls with no lanes, 12 sample maneuvers and fill levels 0..8.
 * This exercises geometry only, not client lifetime, IPC or the actual HUD.
 */
#include "render.h"
#include "rgchsdraw.h"
#include <stdio.h>
static struct chs_drawing guessed, measured, fitted;
static void draw(struct chs_drawing *dst, int guess, unsigned type, int angle, unsigned level) {
  struct rgd_pic pic = {0};
  struct rgd_look look = {0};
  struct chs_area_info ai = {0};
  pic.type = type;
  pic.angle = angle;
  pic.level = level;
  ai.poly_flags = 7;
  ai.poly_points = 96;
  ai.poly_count = 64;
  ai.width = guess ? 144 : 120;
  ai.height = guess ? 82 : 72;
  ai.arrow = guess ? (struct chs_box){88, 12, 56, 70} : (struct chs_box){24, 0, 72, 72};
  rgd_picture(&pic, &look, &ai, dst);
}
int main(void) {
  struct chs_fit fit = {.box = {0, 0, 120, 72}, .max_points = 96, .max_polys = 64, .straight_first = 0};
  struct chs_fit old = fit;
  old.box.w = 144;
  old.box.h = 82;
  const int types[] = {1, 2, 3, 4, 6, 8, 17, 20, 22, 40, 47, 53},
            angles[] = {-90, 90, 0, 0, 30, -150, 0, 45, -30, 0, 0, 0};
  int bad = 0, tests = 0, rejected = 0;
  for (int i = 0; i < 12; i++)
    for (int level = 0; level <= 8; level++) {
      struct chs_limit lim = {0};
      draw(&guessed, 1, types[i], angles[i], level);
      draw(&measured, 0, types[i], angles[i], level);
      if (!guessed.n_poly)
        return 2;
      int before = chs_fit_drawing(&guessed, &old, &fitted);
      int recheck = chs_fit_drawing(&guessed, &fit, &fitted);
      int check = chs_fit_check(&guessed, &fit, &lim);
      int redraw = chs_fit_drawing(&measured, &fit, &fitted);
      if (!level)
        printf("type=%d old=%d recheck=%d check=%d limit=%d (%d/%d) rebuilt=%d\n", types[i], before, recheck,
               check, lim.what, lim.asked, lim.limit, redraw);
      tests++;
      if (recheck == CHS_E_TOO_BIG)
        rejected++;
      if (before <= 0 || redraw <= 0 || recheck != CHS_E_TOO_BIG || check != CHS_E_TOO_BIG ||
          (lim.what != CHS_LIM_X && lim.what != CHS_LIM_Y))
        bad++;
    }
  printf("tests=%d staleRejected=%d unexpectedResults=%d\n", tests, rejected, bad);
  return !tests || !rejected || bad;
}
