/// \file test_flow_points.c
/// Unit tests for FlowPoints: what is reached by ways and by choices, back too; where two points
/// meet; the ends of arms, in each other too, and a chain of any length in linear time.

#include "FlowPoints.h"

#include "test_common.h"

#include <time.h>

/// The most seconds a chain of 200,000 points may take.
#define MAX_SECONDS TEST_MAX_SECONDS(2)

/// Ways and choices, and those of points that are not reached.
static void testReach(void) {
  FlowPoints p;
  FlowPoints_init(&p);
  FlowPoint sure = FlowPoints_new(&p), dead = FlowPoints_new(&p), both = FlowPoints_new(&p);
  FlowPoint behind = FlowPoints_new(&p), early = FlowPoints_new(&p);
  FlowPoint chosen = FlowPoints_choose(&p, sure);
  // Ways that are made before their start is reached, one back, and one to itself.
  FlowPoints_addWay(&p, early, both);
  FlowPoints_addWay(&p, chosen, behind);
  FlowPoints_addWay(&p, chosen, both);
  FlowPoints_addWay(&p, behind, chosen);
  FlowPoints_addWay(&p, behind, behind);
  FlowPoints_addWay(&p, sure, early);
  FlowPoints_addWay(&p, dead, behind);
  FlowPoints_addWay(&p, POINT_NOWHERE, dead);
  FlowPoints_addWay(&p, POINT_START, sure);
  FlowPoint deadChoice = FlowPoints_choose(&p, dead);
  TEST_ASSERT(FlowPoints_choose(&p, POINT_NOWHERE) == POINT_NOWHERE, "no choice from nowhere");
  FlowPoints_follow(&p);
  TEST_ASSERT(FlowPoints_reach(&p, POINT_START) == REACHED_SURELY, "the start");
  TEST_ASSERT(FlowPoints_reach(&p, POINT_NOWHERE) == REACHED_NEVER, "nowhere");
  TEST_ASSERT(FlowPoints_reach(&p, sure) == REACHED_SURELY, "a way");
  TEST_ASSERT(FlowPoints_reach(&p, both) == REACHED_SURELY, "a way beside a choice");
  TEST_ASSERT(FlowPoints_reach(&p, chosen) == REACHED_PERHAPS, "a choice");
  TEST_ASSERT(FlowPoints_reach(&p, behind) == REACHED_PERHAPS, "a way behind a choice");
  TEST_ASSERT(FlowPoints_reach(&p, dead) == REACHED_NEVER, "no way");
  TEST_ASSERT(FlowPoints_reach(&p, deadChoice) == REACHED_NEVER, "a choice behind none");
  FlowPoints_done(&p);
  TEST_PASS();
}

/// Where two points meet.
static void testJoin(void) {
  FlowPoints p;
  FlowPoints_init(&p);
  FlowPoint a = FlowPoints_new(&p), b = FlowPoints_new(&p);
  TEST_ASSERT(FlowPoints_join(&p, a, a) == a, "a point with itself");
  TEST_ASSERT(FlowPoints_join(&p, a, POINT_NOWHERE) == a, "nothing on the right");
  TEST_ASSERT(FlowPoints_join(&p, POINT_NOWHERE, b) == b, "nothing on the left");
  TEST_ASSERT(FlowPoints_join(&p, a, POINT_START) == POINT_START, "the start on the right");
  TEST_ASSERT(FlowPoints_join(&p, POINT_START, b) == POINT_START, "the start on the left");
  FlowPoint both = FlowPoints_join(&p, a, b);
  TEST_ASSERT(both != a && both != b, "another point");
  FlowPoints_addWay(&p, POINT_START, b);
  FlowPoints_follow(&p);
  TEST_ASSERT(FlowPoints_reach(&p, both) == REACHED_SURELY, "from one of them");
  FlowPoints_done(&p);
  TEST_PASS();
}

/// Where arms end.
static void testArms(void) {
  FlowPoints p;
  FlowPoints_init(&p);
  FlowPoint at = FlowPoints_new(&p);
  FlowArm outer = FlowPoints_openArm(&p, FlowPoints_choose(&p, at));
  FlowPoint next = FlowPoints_new(&p), loose = FlowPoints_new(&p);
  FlowPoints_addWay(&p, outer.start, next);
  FlowPoint chosen = FlowPoints_choose(&p, next);
  TEST_ASSERT(FlowPoints_alwaysComesTo(&p, outer, outer.start), "its start");
  TEST_ASSERT(FlowPoints_alwaysComesTo(&p, outer, next), "a way");
  TEST_ASSERT(!FlowPoints_alwaysComesTo(&p, outer, chosen), "not by a choice");
  TEST_ASSERT(!FlowPoints_alwaysComesTo(&p, outer, loose), "not without a way");
  TEST_ASSERT(!FlowPoints_alwaysComesTo(&p, outer, at), "not back");
  TEST_ASSERT(!FlowPoints_alwaysComesTo(&p, outer, POINT_NOWHERE), "not nowhere");

  // One by a way, one by a choice: control always comes from the outer one to what it always comes
  // to from the first.
  FlowArm inner = FlowPoints_openArm(&p, next);
  FlowPoint end = FlowPoints_new(&p);
  FlowPoints_addWay(&p, inner.start, end);
  TEST_ASSERT(FlowPoints_alwaysComesTo(&p, inner, end), "the inner one");
  FlowPoints_closeArm(&p, inner);
  TEST_ASSERT(FlowPoints_alwaysComesTo(&p, outer, end), "the outer one, after it");
  FlowArm second = FlowPoints_openArm(&p, chosen);
  FlowPoint other = FlowPoints_new(&p);
  FlowPoints_addWay(&p, second.start, other);
  FlowPoint both = FlowPoints_join(&p, other, end);
  FlowPoints_closeArm(&p, second);
  TEST_ASSERT(!FlowPoints_alwaysComesTo(&p, outer, other), "not what is behind a choice");
  TEST_ASSERT(FlowPoints_alwaysComesTo(&p, outer, both), "where the two meet");
  FlowPoints_closeArm(&p, outer);

  FlowPoints_addWay(&p, POINT_START, at);
  FlowPoints_follow(&p);
  TEST_ASSERT(FlowPoints_reach(&p, both) == REACHED_PERHAPS, "all of it is behind a choice");
  FlowPoints_done(&p);
  TEST_PASS();
}

/// A chain of points in each of many arms.
static void testMany(void) {
  enum { COUNT = 200000 };
  clock_t before = clock();
  FlowPoints p;
  FlowPoints_init(&p);
  FlowArm outer = FlowPoints_openArm(&p, POINT_START);
  FlowPoint at = outer.start;
  bool always = true;
  for (int i = 0; i < COUNT; ++i) {
    FlowArm arm = FlowPoints_openArm(&p, at);
    at = FlowPoints_new(&p);
    FlowPoints_addWay(&p, arm.start, at);
    always = always && FlowPoints_alwaysComesTo(&p, arm, at);
    FlowPoints_closeArm(&p, arm);
  }
  always = always && FlowPoints_alwaysComesTo(&p, outer, at);
  FlowPoints_closeArm(&p, outer);
  FlowPoints_follow(&p);
  double seconds = (double)(clock() - before) / CLOCKS_PER_SEC;
  printf("  %d arms: %.3f s\n", (int)COUNT, seconds);
  TEST_ASSERT(always, "to the end of each");
  TEST_ASSERT(FlowPoints_reach(&p, at) == REACHED_SURELY, "to the last one");
  TEST_ASSERT(seconds < MAX_SECONDS, "the time is linear");
  FlowPoints_done(&p);
  TEST_PASS();
}

int test_flow_points_main(void) {
  testReach();
  testJoin();
  testArms();
  testMany();
  return 0;
}
