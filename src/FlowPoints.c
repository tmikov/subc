/// \file FlowPoints.c
/// The points of a function and the ways between them (see FlowPoints.h).
///
/// To know where an arm ends, each point has the start of an open arm from which control always
/// comes to it, handed on along the ways. The start of an open arm has itself; that of a closed one
/// has what the point before the arm had, which then holds for all that was reached from it.

#include "FlowPoints.h"

#include <assert.h>
#include <stdint.h>
#include <string.h>

/// No way.
#define NO_WAY SIZE_MAX

/// What is known of a point.
typedef struct FlowPointState {
  /// The last way from it, an index in FlowPoints::ways_, or NO_WAY.
  size_t lastWay;
  /// A point from which control always comes to it: the start of an arm, or POINT_START;
  /// POINT_NOWHERE if none is known. See rootOf().
  FlowPoint root;
  /// How it is reached; known once the ways are followed.
  FlowReach reach;
} FlowPointState;

/// A way or a choice.
typedef struct FlowWay {
  /// Where it leads.
  FlowPoint to;
  /// The one from the same point before it, or NO_WAY.
  size_t next;
  /// Whether it is a choice.
  bool isChoice;
} FlowWay;

/// A fork that is open.
typedef struct FlowFork {
  /// From where control comes to the end of each arm so far for certain; POINT_NOWHERE if from
  /// nowhere.
  FlowPoint base;
  /// The start of the open arm.
  FlowPoint start;
  /// The way that the arm is behind.
  FlowPoint from;
} FlowFork;

/// \param p The points.
/// \param point A point.
/// \return what is known of it, valid until the next one is made.
static FlowPointState *stateOf(const FlowPoints *p, FlowPoint point) {
  return (FlowPointState *)(void *)p->points_.data + point;
}

/// \param p The points.
/// \param point A point.
/// \return the start of the open arm from which control always comes to \p point, POINT_START if it
///   always does from there, or POINT_NOWHERE if none is known.
static FlowPoint rootOf(FlowPoints *p, FlowPoint point) {
  FlowPoint root = point;
  // That of POINT_NOWHERE is itself, as is that of POINT_START.
  while (stateOf(p, root)->root != root)
    root = stateOf(p, root)->root;
  // The next time there is one step for each point on the way.
  while (point != root) {
    FlowPoint next = stateOf(p, point)->root;
    stateOf(p, point)->root = root;
    point = next;
  }
  return root;
}

void FlowPoints_init(FlowPoints *p) {
  memset(p, 0, sizeof(*p));
  for (FlowPoint i = POINT_NOWHERE; i <= POINT_START; ++i)
    stateOf(p, FlowPoints_new(p))->root = i;
}

void FlowPoints_done(FlowPoints *p) {
  GrowableBuffer_done(&p->points_);
  GrowableBuffer_done(&p->ways_);
  GrowableBuffer_done(&p->forks_);
}

FlowPoint FlowPoints_new(FlowPoints *p) {
  FlowPointState state = {NO_WAY, POINT_NOWHERE, REACHED_NEVER};
  GrowableBuffer_append(&p->points_, &state, sizeof(state));
  return p->points_.used / sizeof(FlowPointState) - 1;
}

/// Add a way or a choice.
///
/// \param p The points.
/// \param from Where it starts, not POINT_NOWHERE.
/// \param to Where it leads.
/// \param isChoice Whether it is a choice.
static void add(FlowPoints *p, FlowPoint from, FlowPoint to, bool isChoice) {
  FlowPointState *state = stateOf(p, from);
  FlowWay way = {to, state->lastWay, isChoice};
  state->lastWay = p->ways_.used / sizeof(FlowWay);
  GrowableBuffer_append(&p->ways_, &way, sizeof(way));
}

void FlowPoints_addWay(FlowPoints *p, FlowPoint from, FlowPoint to) {
  if (from == POINT_NOWHERE || from == to)
    return;
  add(p, from, to, false);
  FlowPoint root = rootOf(p, to);
  FlowPoint other = rootOf(p, from);
  // The start of an open arm keeps itself. An arm that was opened before is closed after;
  // POINT_START comes before all.
  if (root == to)
    return;
  if (root == POINT_NOWHERE || (other != POINT_NOWHERE && other < root))
    stateOf(p, to)->root = other;
}

FlowPoint FlowPoints_choose(FlowPoints *p, FlowPoint from) {
  if (from == POINT_NOWHERE)
    return POINT_NOWHERE;
  FlowPoint to = FlowPoints_new(p);
  add(p, from, to, true);
  return to;
}

FlowPoint FlowPoints_join(FlowPoints *p, FlowPoint a, FlowPoint b) {
  if (a == b || b == POINT_NOWHERE || a == POINT_START)
    return a;
  if (a == POINT_NOWHERE || b == POINT_START)
    return b;
  FlowPoint both = FlowPoints_new(p);
  FlowPoints_addWay(p, a, both);
  FlowPoints_addWay(p, b, both);
  return both;
}

/// Open an arm.
///
/// \param p The points.
/// \param fork The fork; its start and the way to it are set.
/// \param from The way that the arm is behind.
/// \return its start.
static FlowPoint openArm(FlowPoints *p, FlowFork *fork, FlowPoint from) {
  fork->start = FlowPoints_new(p);
  fork->from = from;
  if (from != POINT_NOWHERE)
    add(p, from, fork->start, false);
  stateOf(p, fork->start)->root = fork->start;
  return fork->start;
}

/// Close the open arm of a fork.
///
/// \param p The points.
/// \param fork The fork.
static void closeArm(FlowPoints *p, const FlowFork *fork) {
  assert(stateOf(p, fork->start)->root == fork->start && "an open arm");
  stateOf(p, fork->start)->root = rootOf(p, fork->from);
}

/// \param p The points.
/// \return the innermost fork.
static FlowFork *innermostFork(FlowPoints *p) {
  assert(p->forks_.used && "an open fork");
  return (FlowFork *)(void *)(p->forks_.data + p->forks_.used) - 1;
}

FlowPoint FlowPoints_openFork(FlowPoints *p, FlowPoint base, FlowPoint from) {
  FlowFork fork = {base, POINT_NOWHERE, POINT_NOWHERE};
  openArm(p, &fork, from);
  GrowableBuffer_append(&p->forks_, &fork, sizeof(fork));
  return fork.start;
}

FlowPoint FlowPoints_baseOf(FlowPoints *p, FlowPoint end) {
  const FlowFork *fork = innermostFork(p);
  return rootOf(p, end) == fork->start ? fork->base : POINT_NOWHERE;
}

FlowPoint FlowPoints_nextArm(FlowPoints *p, FlowPoint end, FlowPoint from) {
  FlowFork *fork = innermostFork(p);
  fork->base = FlowPoints_baseOf(p, end);
  closeArm(p, fork);
  return openArm(p, fork, from);
}

void FlowPoints_closeFork(FlowPoints *p) {
  closeArm(p, innermostFork(p));
  p->forks_.used -= sizeof(FlowFork);
}

void FlowPoints_follow(FlowPoints *p) {
  assert(!p->forks_.used && "each fork was closed");
  // The points reached whose ways are still to be followed, and those that a choice leads to.
  GrowableBuffer left, chosen;
  GrowableBuffer_init(&left, 16 * sizeof(FlowPoint));
  memset(&chosen, 0, sizeof(chosen));
  FlowPoint point = POINT_START;
  stateOf(p, point)->reach = REACHED_SURELY;
  GrowableBuffer_append(&left, &point, sizeof(point));
  const FlowWay *ways = (const FlowWay *)(const void *)p->ways_.data;
  for (FlowReach how = REACHED_SURELY;; how = REACHED_PERHAPS) {
    while (left.used) {
      left.used -= sizeof(point);
      memcpy(&point, left.data + left.used, sizeof(point));
      for (size_t i = stateOf(p, point)->lastWay; i != NO_WAY; i = ways[i].next) {
        FlowPointState *to = stateOf(p, ways[i].to);
        if (to->reach != REACHED_NEVER)
          continue;
        if (ways[i].isChoice && how == REACHED_SURELY) {
          GrowableBuffer_append(&chosen, &ways[i].to, sizeof(point));
          continue;
        }
        to->reach = how;
        GrowableBuffer_append(&left, &ways[i].to, sizeof(point));
      }
    }
    if (how == REACHED_PERHAPS)
      break;
    for (size_t i = 0; i < chosen.used; i += sizeof(point)) {
      memcpy(&point, chosen.data + i, sizeof(point));
      if (stateOf(p, point)->reach != REACHED_NEVER)
        continue;
      stateOf(p, point)->reach = REACHED_PERHAPS;
      GrowableBuffer_append(&left, &point, sizeof(point));
    }
  }
  GrowableBuffer_done(&left);
  GrowableBuffer_done(&chosen);
}

FlowReach FlowPoints_reach(const FlowPoints *p, FlowPoint point) {
  return stateOf(p, point)->reach;
}
