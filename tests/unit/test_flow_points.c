/// \file test_flow_points.c
/// Unit tests for FlowPoints: what is reached by ways and by choices, back too; where two points
/// meet; the ends of the arms of forks, in each other too; and a chain of any length in linear
/// time.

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

/// Where the arms of forks end.
static void testForks(void) {
  FlowPoints p;
  FlowPoints_init(&p);
  FlowPoint at = FlowPoints_new(&p);
  FlowPoint start = FlowPoints_openFork(&p, at, FlowPoints_choose(&p, at));
  FlowPoint next = FlowPoints_new(&p), loose = FlowPoints_new(&p);
  FlowPoints_addWay(&p, start, next);
  FlowPoint chosen = FlowPoints_choose(&p, next);
  TEST_ASSERT(FlowPoints_baseOf(&p, start) == at, "its start");
  TEST_ASSERT(FlowPoints_baseOf(&p, next) == at, "a way");
  TEST_ASSERT(FlowPoints_baseOf(&p, chosen) == POINT_NOWHERE, "not by a choice");
  TEST_ASSERT(FlowPoints_baseOf(&p, loose) == POINT_NOWHERE, "not without a way");
  TEST_ASSERT(FlowPoints_baseOf(&p, at) == POINT_NOWHERE, "not back");
  TEST_ASSERT(FlowPoints_baseOf(&p, POINT_NOWHERE) == POINT_NOWHERE, "not nowhere");

  // A fork in the arm, the first arm of it by a way and the second one by a choice.
  FlowPoint inner = FlowPoints_openFork(&p, next, next);
  FlowPoint end = FlowPoints_new(&p);
  FlowPoints_addWay(&p, inner, end);
  TEST_ASSERT(FlowPoints_baseOf(&p, end) == next, "the inner one");
  FlowPoint second = FlowPoints_nextArm(&p, end, chosen);
  FlowPoint other = FlowPoints_new(&p);
  FlowPoints_addWay(&p, second, other);
  TEST_ASSERT(FlowPoints_baseOf(&p, other) == next, "both arms come to their ends");
  TEST_ASSERT(FlowPoints_baseOf(&p, end) == POINT_NOWHERE, "not to the end of the other arm");
  FlowPoint both = FlowPoints_join(&p, other, end);
  FlowPoints_closeFork(&p);
  TEST_ASSERT(FlowPoints_baseOf(&p, end) == at, "the outer one, after it");
  TEST_ASSERT(FlowPoints_baseOf(&p, other) == POINT_NOWHERE, "not what is behind a choice");
  TEST_ASSERT(FlowPoints_baseOf(&p, both) == at, "where the two meet");

  // The first arm that does not come to its end decides for both.
  FlowPoints_openFork(&p, next, next);
  second = FlowPoints_nextArm(&p, POINT_NOWHERE, chosen);
  TEST_ASSERT(FlowPoints_baseOf(&p, second) == POINT_NOWHERE, "the first arm has no end");
  FlowPoints_closeFork(&p);
  FlowPoints_closeFork(&p);

  FlowPoints_addWay(&p, POINT_START, at);
  FlowPoints_follow(&p);
  TEST_ASSERT(FlowPoints_reach(&p, both) == REACHED_PERHAPS, "all of it is behind a choice");
  FlowPoints_done(&p);
  TEST_PASS();
}

/// Ways to the start of an open arm, from outside of all forks, from another arm and from the arm.
static void testWayToStart(void) {
  FlowPoints p;
  FlowPoints_init(&p);
  FlowPoint at = FlowPoints_new(&p);
  FlowPoint outer = FlowPoints_openFork(&p, at, FlowPoints_choose(&p, at));
  FlowPoint start = FlowPoints_openFork(&p, outer, FlowPoints_choose(&p, outer));
  FlowPoint end = FlowPoints_new(&p);
  FlowPoints_addWay(&p, start, end);
  FlowPoints_addWay(&p, end, start);
  FlowPoints_addWay(&p, outer, start);
  FlowPoints_addWay(&p, POINT_START, start);
  TEST_ASSERT(FlowPoints_baseOf(&p, start) == outer, "still its start");
  TEST_ASSERT(FlowPoints_baseOf(&p, end) == outer, "still its end");
  FlowPoints_closeFork(&p);
  TEST_ASSERT(FlowPoints_baseOf(&p, outer) == at, "the outer one is open");
  FlowPoints_addWay(&p, outer, start);
  TEST_ASSERT(FlowPoints_baseOf(&p, end) == at, "a way to the start of a closed arm");
  FlowPoints_closeFork(&p);
  FlowPoints_follow(&p);
  TEST_ASSERT(FlowPoints_reach(&p, at) == REACHED_NEVER, "nothing leads to the fork");
  TEST_ASSERT(FlowPoints_reach(&p, end) == REACHED_SURELY, "the way to the start is one");
  FlowPoints_done(&p);
  TEST_PASS();
}

/// A chain of points in each of many arms.
static void testMany(void) {
  enum { COUNT = 200000 };
  clock_t before = clock();
  FlowPoints p;
  FlowPoints_init(&p);
  FlowPoint at = FlowPoints_openFork(&p, POINT_START, POINT_START);
  bool always = true;
  for (int i = 0; i < COUNT; ++i) {
    FlowPoint start = FlowPoints_openFork(&p, POINT_START, at);
    at = FlowPoints_new(&p);
    FlowPoints_addWay(&p, start, at);
    always = always && FlowPoints_baseOf(&p, at) == POINT_START;
    FlowPoints_closeFork(&p);
  }
  always = always && FlowPoints_baseOf(&p, at) == POINT_START;
  FlowPoints_closeFork(&p);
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
  testForks();
  testWayToStart();
  testMany();
  return 0;
}
