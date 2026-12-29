/* The two 6WB HUD forks with a lane strip in F36.7 rgchsdraw. Each
 * branch consists of overlapping short quadrilaterals. Match all their
 * coordinates, not just the point counts which a trace happens to retain.
 * Coordinates were obtained with the local renderer (120 x 72, arrow box
 * 24,0 72x72, compact_6wb, types 13 and 14). Tests compare both separate
 * tone masks at every pixel centre, with and without shared boundaries.
 * Only fitted scratch is changed. The original stays available for the
 * drawing key, later updates, and any change to the terminal geometry. */
#ifndef F36_H4_FORK_H
#define F36_H4_FORK_H

static const uint8_t h4_quads[2][19][8] = {
  {
    {58,33,63,33,63,44,58,44},
    {58,32,64,32,63,36,58,36},
    {58,33,59,29,64,30,63,34},
    {58,31,60,28,65,30,63,33},
    {59,29,60,25,65,28,64,32},
    {60,28,62,25,67,28,64,30},
    {60,25,69,15,73,18,65,29},
    {67,17,70,13,74,16,72,20},
    {68,15,70,12,75,15,74,18},
    {69,15,70,11,75,12,75,16},
    {70,13,70,10,75,10,75,14},
    {70,4,75,4,75,12,70,12},
    {49,20,54,17,61,26,57,29},
    {55,28,60,25,62,28,57,30},
    {56,28,61,26,63,29,57,32},
    {57,30,62,28,63,31,58,33},
    {57,30,63,30,63,33,58,34},
    {57,32,63,32,63,36,58,36},
    {58,33,63,33,63,44,58,44}
  }, {
    {55,33,60,33,60,44,55,44},
    {54,32,60,32,60,36,55,36},
    {54,30,60,29,60,33,55,34},
    {54,30,60,28,60,31,55,33},
    {53,28,58,25,60,29,54,32},
    {52,28,57,25,59,28,54,30},
    {45,18,49,15,58,25,53,29},
    {44,16,49,13,51,17,46,20},
    {44,15,49,12,50,15,45,18},
    {43,12,49,11,49,15,44,16},
    {43,10,49,10,49,13,43,14},
    {43,4,49,4,49,12,43,12},
    {57,26,64,17,69,20,62,29},
    {57,28,58,25,63,28,61,30},
    {56,29,57,26,62,28,61,32},
    {55,31,57,28,62,30,60,33},
    {55,33,56,30,61,30,60,34},
    {55,32,61,32,60,36,55,36},
    {55,33,60,33,60,44,55,44}
  }
};

/* One contour per branch. The outline follows the outside scanline spans
 * of the original filled pieces. Arrow tips and every lane stay untouched. */
static const struct chs_pt h4_stems[2][2][16] = {
  {
    {{75,4},{75,16},{74,17},{70,22},{70,23},{69,23},{65,30},{63,35},
     {63,44},{58,44},{58,32},{60,25},{67,17},{68,15},{70,12},{70,4}},
    {{54,17},{61,26},{63,29},{62,29},{63,30},{63,44},{58,44},{58,37},
     {57,31},{56,29},{55,28},{56,28},{49,20}}
  }, {
    {{49,4},{49,12},{50,15},{51,17},{58,25},{60,29},{60,44},{55,44},
     {55,37},{54,31},{53,29},{52,28},{48,22},{45,18},{43,13},{43,4}},
    {{64,17},{69,20},{66,24},{65,25},{63,28},{62,29},{60,36},{60,44},
     {55,44},{55,32},{56,31},{55,31},{56,29},{57,26}}
  }
};

static int h4_compact_fork(struct chs_drawing *d, const struct chs_fit *fit)
{
  unsigned i, j, side;
  if (fit->box.w != 120 || fit->box.h != 72 || fit->max_points < 16 ||
      fit->convex_only || fit->outline_only || d->n_poly < 23 || d->n_poly > CHS_DRAW_POLYS ||
      d->n_pt < 76 || d->n_pt > CHS_DRAW_POINTS) return 0;
  side = d->pt[0].x == h4_quads[1][0][0];
  for (i = 0; i < d->n_poly; i++) {
    const struct chs_draw_poly *p = &d->poly[i];
    if (p->flags != CHS_DRAW_FILLED || p->colour || p->n < 3 || p->first + p->n > d->n_pt) return 0;
    if (i >= 19) {
      if (p->first < 76) return 0;
      continue;
    }
    if (p->first != i*4 || p->n != 4 ||
        p->tone != (i < 12 ? CHS_TONE_CONTEXT : CHS_TONE_ROUTE)) return 0;
    for (j = 0; j < 4; j++) {
      const struct chs_pt *q = &d->pt[p->first+j];
      if (q->x != h4_quads[side][i][j*2] || q->y != h4_quads[side][i][j*2+1]) return 0;
    }
  }
  if (d->poly[19].n != (side ? 8 : 9) || d->poly[20].n != (side ? 5 : 6) ||
      d->poly[21].n != 3) return 0;
  d->poly[1] = d->poly[12];
  for (i = 0; i < 2; i++) {
    struct chs_draw_poly *p = &d->poly[i];
    p->first = (uint16_t)(i*16);
    p->n = (uint16_t)(i ? 13+side : 16);
    for (j = 0; j < p->n; j++) d->pt[p->first+j] = h4_stems[side][i][j];
  }
  /* The tail references its original point offsets, all past the two
   * compact contours. Leave those vertices and the drawing texts intact. */
  for (i = 19; i < d->n_poly; i++) d->poly[i-17] = d->poly[i];
  d->n_poly -= 17;
  return 1;
}
#endif
