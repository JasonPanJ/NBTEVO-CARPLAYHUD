// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// rgchsdraw.cpp — part of librghook-chs.so: the CarPlay directions' own pictures for the clusterhud service. The service draws nothing
// of its own (it fits, colours, paces and decides who is shown): on a MOST unit (HUDTerminal: MINI HUD, BMW 6WA / 6WB, the MINI digital
// cluster) the app hands it a finished struct chs_drawing. This file makes that drawing's polygons from the pictures 1.5.x drew itself
// (src/hudshapes.h + hudglyphs.h, Mapbox's maneuvers, lanes, roundabouts), with the effects of the menu "HUD effects" applied as hud.h
// applied them; rgchs.c adds the texts and sends it.
//
// The same steps as hud.h drawPicture: shapeOf -> applyFill (or allTone for the blink's bright phase) -> addLanes -> whole polygons
// (mergePieces) -> the picture box. What differs is only where the box comes from and the limits:
//   * the box: chs_area_info.arrow, where the unit's own arrow sits, in place of hud.h's chooseBox / measureBox. The three boxes 1.5.x
//     knew are mapped exactly as it mapped them: (35,15) 50 x 50 by halving (toMini, the MINI F54), (66,18) 100 x 125 in a plane of at
//     least 221 x 158 by toWide (the 6WB), (70,20) 100 x 100 unchanged (6WA); any other box linearly (toBox, hud.h's fitted box).
//     Without an arrow box: hud.h fitBox's rule on the area's size (6WA box when it holds 170 x 120, else a square of 25/36 of the
//     shorter side, centred across, two thirds down).
//   * the limits, respected up front: whole polygons are joined up to chs_area_info.poly_points (1.5.x: 96; the service's figure follows
//     the MOST transmission type, 40 in a type 4 batch), on a unit without CHS_POLY_CONCAVE only while they stay convex; more polygons
//     than poly_count (or points than a drawing holds) -> the lanes are left out, then nothing. A point outside the area is moved onto
//     its edge (the unit would not show it; the service refuses a drawing with one).
// Pure integer code, no floating point, no division by a variable (hudshapes.h udiv), no static constructors (zero-initialised work
// memory only): this runs in mm-ipod.
extern "C" {
void *memcpy(void *, const void *, __SIZE_TYPE__);
void *memset(void *, int, __SIZE_TYPE__);
}
#include "hudshapes.h"
#include "textfit.h"
#include "rgchsdraw.h"

namespace {
using namespace hud;

Shape g_s;   // large: not on the worker's stack
Polys g_m;
Pt g_tmp[2 * kPolyPts];

enum { kMapNone, kMap6wa, kMapMini, kMapWide, kMapBox };
struct Map {
  int kind;
  Box b;
};

bool boxIs(const chs_box &a, int x, int y, int w, int h) {
  return a.x == x && a.y == y && a.w == w && a.h == h;
}

Map chooseMap(const struct chs_area_info *ai) {
  Map m;
  m.kind = kMapNone;
  m.b.x0 = 70, m.b.y0 = 20, m.b.x1 = 170, m.b.y1 = 120;
  int W = ai->width, H = ai->height;
  if (!W || !H)
    return m;
  const chs_box &a = ai->arrow;
  if (a.w && a.h) {
    if (boxIs(a, 35, 15, 50, 50))
      m.kind = kMapMini;
    else if (boxIs(a, 66, 18, 100, 125) && W >= kWideW && H >= kWideH)
      m.kind = kMapWide;
    else if (boxIs(a, 70, 20, 100, 100))
      m.kind = kMap6wa;
    else {
      m.kind = kMapBox;
      m.b.x0 = a.x, m.b.y0 = a.y, m.b.x1 = a.x + (int)a.w, m.b.y1 = a.y + (int)a.h;
    }
    return m;
  }
  if (W >= 170 && H >= 120) {  // hud.h fitBox: a picture that holds the 6WA box gets it
    m.kind = kMap6wa;
    return m;
  }
  u32 sd = (u32)(W < H ? W : H) * 25 / 36;
  if (sd > 100)
    sd = 100;
  if (sd < 8)
    return m;
  int x = (int)(((u32)W - sd) / 2), y = (int)(((u32)H - sd + 1) * 2 / 3);
  if (x == 35 && y == 15 && sd == 50)
    m.kind = kMapMini;
  else {
    m.kind = kMapBox;
    m.b.x0 = x, m.b.y0 = y, m.b.x1 = x + (int)sd, m.b.y1 = y + (int)sd;
  }
  return m;
}

// a convex polygon: every turn the same way (straight runs allowed)
bool convexPoly(const Pt *p, u32 n) {
  int turn = 0;
  for (u32 i = 0; i < n; i++) {
    u32 j = wrapN(i + 1, n), k = wrapN(j + 1, n);
    int c = cross(p[i], p[j], p[k]);
    int s = c > 0 ? 1 : c < 0 ? -1 : 0;
    if (s) {
      if (turn && s != turn)
        return false;
      turn = s;
    }
  }
  return true;
}

// hudshapes.h mergePieces with the area's limit: joined only up to maxPts points, and (convexOnly) only while the result is convex
void mergeLimited(const Shape &s, Polys &m, u32 maxPts, bool convexOnly) {
  m.n = 0;
  for (u32 i = 0; i < s.n; i++) {
    Poly &q = m.q[m.n++];
    q.n = s.k[i];
    q.t = s.t[i];
    for (u32 j = 0; j < q.n; j++)
      q.p[j] = s.p[i][j];
  }
  for (u32 i = 0; i < m.n; i++) {
    for (u32 j = i + 1; j < m.n; j++) {
      Poly &a = m.q[i], &b = m.q[j];
      if (a.t != b.t)
        break;  // another tone between: stop here (keeps the drawing order)
      if (a.n + b.n - 2 > maxPts)
        continue;
      u32 fx = ~0u, fy = 0;
      for (u32 x = 0; x < a.n && fx == ~0u; x++)
        for (u32 y = 0; y < b.n; y++)
          if (samePt(a.p[x], b.p[wrapN(y + 1, b.n)]) && samePt(a.p[wrapN(x + 1, a.n)], b.p[y])) {
            fx = x;
            fy = y;
            break;
          }
      if (fx == ~0u)
        continue;
      u32 n = 0;
      for (u32 x = 0; x <= fx; x++)
        g_tmp[n++] = a.p[x];
      for (u32 k = 2; k < b.n; k++)
        g_tmp[n++] = b.p[wrapN(fy + k, b.n)];
      for (u32 x = fx + 1; x < a.n; x++)
        g_tmp[n++] = a.p[x];
      n = tidy(g_tmp, n);
      if (n < 3 || n > maxPts)
        continue;
      if (convexOnly && !convexPoly(g_tmp, n))
        continue;
      for (u32 k = 0; k < n; k++)
        a.p[k] = g_tmp[k];
      a.n = n;
      for (u32 k = j; k + 1 < m.n; k++)
        m.q[k] = m.q[k + 1];
      m.n--;
      j = i;  // a grew: look at the rest again
    }
  }
}

// into the area: hud.h polygon()'s mapping (convex pieces are hulled again, whole polygons tidied), then onto the area's edge
u32 place(Pt *q, u32 k, const Map &m, bool convex, int W, int H, unsigned *res) {
  switch (m.kind) {
    case kMapMini:
      k = convex ? toMini(q, k) : toMiniPoly(q, k);
      break;
    case kMapWide:
      k = convex ? toWide(q, k) : toWidePoly(q, k);
      break;
    case kMapBox:
      k = convex ? toBox(q, k, m.b) : toBoxPoly(q, k, m.b);
      break;
    default:
      break;  // the 6WA box as it is
  }
  bool moved = false;
  for (u32 i = 0; i < k; i++) {
    s16 x = q[i].x < 0 ? 0 : q[i].x > W ? (s16)W : q[i].x, y = q[i].y < 0 ? 0 : q[i].y > H ? (s16)H : q[i].y;
    if (x != q[i].x || y != q[i].y)
      moved = true;
    q[i].x = x;
    q[i].y = y;
  }
  if (moved) {
    *res |= RGD_CLAMPED;
    k = convex && k <= kPiecePts ? hull(q, k) : tidy(q, k);
  }
  return k;
}

// one polygon into the drawing; false = over the drawing's limits
bool emit(chs_drawing *out, const Pt *p, u32 k, u32 tone, const rgd_look *l, const Map &m, bool convex, int W, int H, u32 cap,
          unsigned *res) {
  static Pt q[kPolyPts];
  if (k > kPolyPts)
    return false;
  for (u32 i = 0; i < k; i++)
    q[i] = p[i];
  k = place(q, k, m, convex, W, H, res);
  if (k < 3)
    return true;  // folded flat by the mapping: nothing to draw, as hud.h
  if (out->n_poly >= cap || out->n_pt + k > CHS_DRAW_POINTS)
    return false;
  chs_draw_poly &d = out->poly[out->n_poly++];
  d.first = out->n_pt;
  d.n = (uint16_t)k;
  d.tone = (uint8_t)(tone == 2 ? (l->fx_context ? CHS_TONE_CONTEXT : CHS_TONE_EFFECT) : tone == 1 && !l->mono ? CHS_TONE_CONTEXT : CHS_TONE_ROUTE);
  d.colour = tone == 2 && !l->fx_context ? l->fx_colour : 0;
  d.flags = CHS_DRAW_FILLED;
  d.reserved = 0;
  for (u32 i = 0; i < k; i++) {
    out->pt[out->n_pt].x = q[i].x;
    out->pt[out->n_pt].y = q[i].y;
    out->n_pt++;
  }
  if (l->outline) {  // hud_outline (1.5.x on a 6WB): the same polygon again as an outline, after the fill; the unit chooses its colour
    if (out->n_poly >= cap || out->n_pt + k > CHS_DRAW_POINTS)
      return false;
    chs_draw_poly &o = out->poly[out->n_poly++];
    o = out->poly[out->n_poly - 2];
    o.first = out->n_pt;
    o.flags = 0;
    for (u32 i = 0; i < k; i++) {
      out->pt[out->n_pt] = out->pt[d.first + i];
      out->n_pt++;
    }
  }
  return true;
}

// F36.7. A 6WB accepts closed concave contours. One call per branch avoids
// sending the overlapping pieces of each curve one at a time on MOST.
static const Pt turnBack[] = {
    {90,119},{90,55},{92,44},{98,35},{106,29},{117,27},{128,29},{137,35},{142,44},{144,55},
    {144,84},{164,77},{137,119},{110,77},{130,84},{130,55},{128,48},{123,43},{117,41},
    {111,43},{106,48},{104,55},{104,119}
};
static const Pt straight[] = {{-2,30},{-2,12},{-9,12},{0,1},{9,12},{2,12},{2,30}};
static const Pt slight[] = {{-2,30},{-2,16},{3,9},{0,6},{10,2},{10,14},{7,12},{2,18},{2,30}};
static const Pt bend[] = {{-2,30},{-2,8},{3,8},{3,2},{10,11},{3,20},{3,14},{2,14},{2,30}};
static const Pt back[] = {{-9,30},{-9,9},{-7,4},{-3,2},{3,2},{7,5},{8,10},{8,17},{10,15},
                          {6,26},{0,15},{4,17},{4,10},{2,7},{-3,7},{-5,10},{-5,30}};

bool compactLanes(const rgd_pic *p, const rgd_look *l, const Map &m, int W, int H,
                  u32 cap, chs_drawing *out, unsigned *res) {
  const u32 n = p->nl < 8 ? p->nl : 8;
  if (!n) return true;
  int w = udiv(kLaneRight-kLaneLeft,n);
  if (w > kLaneMaxW) w = kLaneMaxW;
  const int x0 = 120 - (w * (int)n) / 2;
  // Draw dim directions first, then highlighted directions over the shared stem.
  for (int pass = 1; pass >= 0; pass--) for (u32 i=0;i<n;i++) {
    const rg_lane &lane = p->lanes[i];
    int angles[2]={0,0};
    u32 count=0;
    if (lane.hl != 1000) angles[count++]=normLane(lane.hl);
    for (u32 j=0;j<lane.na && j<4 && count<2;j++) {
      int a=normLane(lane.ang[j]);
      if (!count || a!=angles[0]) angles[count++]=a;
    }
    if (!count) count=1;
    for (u32 j=0;j<count;j++) {
      bool dim = !lane.status || (j && lane.hl!=1000);
      if (dim!=pass) continue;
      int a=angles[j], k=laneKind(a);
      bool flip=k==3 ? uturnDir(a,p->side==1)<0 : a<0;
      const Pt *points=k==0 ? straight : k==1 ? slight : k==2 ? bend : back;
      u32 size=(k==0 ? sizeof straight : k==1 ? sizeof slight : k==2 ? sizeof bend : sizeof back)/sizeof(Pt);
      Pt xy[sizeof back / sizeof(Pt)];
      for (u32 v=0;v<size;v++) {
        int x=flip ? -points[v].x : points[v].x;
        xy[v]={(s16)(x0+(int)i*w+((x+10)*(w-2)+10)/20+1), (s16)(kLaneTop+points[v].y+1)};
      }
      if (!emit(out,xy,size,dim,l,m,false,W,H,cap,res)) return false;
    }
  }
  return true;
}

// the whole picture; false = over the limits (out is emptied again)
bool build(const rgd_pic *p, const rgd_look *l, const struct chs_area_info *ai, const Map &m, bool lanes, chs_drawing *out,
           unsigned *res) {
  Shape &s = g_s;
  int ang[8];
  bool compact = l->compact_6wb && !l->pieces && !l->outline &&
                 (ai->poly_flags & CHS_POLY_CONCAVE) && ai->poly_points >= 24;
  bool uturn = compact && (p->type==4 || p->type==18 || p->type==26);
  for (u32 i = 0; i < 8; i++)
    ang[i] = p->ang[i];
  s = shapeOf(p->type, p->angle, p->side, p->jtype, ang, p->nang < 8 ? p->nang : 8);
  if (p->type != 11 && !(compact && (p->nl || uturn))) {
    if (p->high)
      allTone(s, 0, 2);
    else
      applyFill(s, p->level > 8 ? 8 : p->level);
  }
  if (lanes && p->nl && compact) {
    if (!uturn) shrinkPicture(s);
  } else if (lanes && p->nl) {
    Lane L[8];
    u32 n = p->nl < 8 ? p->nl : 8;
    for (u32 i = 0; i < n; i++) {
      L[i].status = p->lanes[i].status;
      L[i].hl = p->lanes[i].hl;
      L[i].na = p->lanes[i].na < 4 ? p->lanes[i].na : 4;
      for (u32 j = 0; j < 4; j++)
        L[i].ang[j] = p->lanes[i].ang[j];
    }
    addLanes(s, L, n, p->side == 1);
  }
  u32 cap = ai->poly_count && ai->poly_count < CHS_DRAW_POLYS ? ai->poly_count : CHS_DRAW_POLYS;
  u32 maxPts = ai->poly_points >= 3 && ai->poly_points < kPolyPts ? ai->poly_points : kPolyPts;
  bool convexOnly = !(ai->poly_flags & CHS_POLY_CONCAVE);
  int W = ai->width, H = ai->height;
  out->n_poly = 0;
  out->n_pt = 0;
  bool ok = true;
  if (uturn) {
    Pt points[sizeof turnBack/sizeof(Pt)];
    for (u32 i=0;i<sizeof points/sizeof(Pt);i++) {
      int x=p->side==1 ? turnBack[i].x : 240-turnBack[i].x;
      int y=turnBack[i].y;
      if (lanes) {
        x=120+(((x-120)*kLaneScale)>>4);
        y=20+(((y-20)*kLaneScale)>>4);
      }
      points[i]={(s16)x,(s16)y};
    }
    ok=emit(out,points,sizeof points/sizeof(Pt),0,l,m,false,W,H,cap,res);
  } else if (l->pieces && s.n <= cap) {  // hud_convex: the pieces as they are
    for (u32 i = 0; i < s.n && ok; i++)
      ok = emit(out, s.p[i], s.k[i], s.t[i], l, m, true, W, H, cap, res);
  } else {
    if (convexOnly) {
      if (maxPts > kPiecePts)
        maxPts = kPiecePts;  // a convex polygon is hulled again after the mapping (hudshapes.h hull: up to kPiecePts points)
      *res |= RGD_CONVEX;
    }
    mergeLimited(s, g_m, maxPts, convexOnly);
    for (u32 i = 0; i < g_m.n && ok; i++)
      ok = emit(out, g_m.q[i].p, g_m.q[i].n, g_m.q[i].t, l, m, convexOnly, W, H, cap, res);
  }
  if (ok && compact && lanes) ok=compactLanes(p,l,m,W,H,cap,out,res);
  if (!ok) {
    out->n_poly = 0;
    out->n_pt = 0;
  }
  return ok;
}

}  // namespace

extern "C" void rgchs_fit_road(const char *in, char *out, unsigned cap, unsigned width) {
  textfit::fitRoad(in, out, cap, width);
}
extern "C" unsigned rgd_picture(const rgd_pic *p, const rgd_look *l, const struct chs_area_info *ai, chs_drawing *out) {
  unsigned res = 0;
  out->n_poly = 0;
  out->n_pt = 0;
  if (!(ai->poly_flags & CHS_POLY_FILLED))
    return RGD_NO_FILL;
  Map m = chooseMap(ai);
  if (m.kind == kMapNone)
    return RGD_NO_ROOM;
  bool lanes = !l->no_lanes && p->nl;
  if (build(p, l, ai, m, lanes, out, &res))
    return res | (out->n_poly ? RGD_DRAWN : 0);
  if (lanes && build(p, l, ai, m, false, out, &res))
    return res | RGD_LANES_DROPPED | (out->n_poly ? RGD_DRAWN : 0);
  return res | RGD_TOO_BIG;
}
