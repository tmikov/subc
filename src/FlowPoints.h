#ifndef FLOWPOINTS_H
#define FLOWPOINTS_H

/// \file FlowPoints.h
/// The points of a function that control goes through and the ways between them, as the walk over
/// its body makes them (SemaFlow.c), and which of them are reached from the start.
///
/// A way leads on whenever control is at its start. A choice does not: it is one of the ways out of
/// a condition that is always true or always false when nobody knows which. So a point is reached
/// for certain by ways alone, and perhaps by choices too. Where both ways out of such a condition
/// meet again control comes in any case: to see that, what is behind each of the two is an arm of a
/// fork (FlowPoints_openFork()) until it is known where it ends.

#include "GrowableBuffer.h"

#include <stdbool.h>
#include <stddef.h>

/// A point: POINT_NOWHERE, POINT_START, or one that FlowPoints_new() made. What comes after it, up
/// to the next one, is at it.
typedef size_t FlowPoint;

/// Control never comes here.
#define POINT_NOWHERE ((FlowPoint)0)
/// The start of the function, and all that is known to be reached from it.
#define POINT_START ((FlowPoint)1)

/// How control comes to a point.
typedef enum FlowReach {
  /// Never.
  REACHED_NEVER,
  /// Perhaps never: that depends on a choice.
  REACHED_PERHAPS,
  /// For certain, as far as that is known before the function runs.
  REACHED_SURELY,
} FlowReach;

/// The points and ways of a function. All fields are private.
typedef struct FlowPoints {
  /// The points (FlowPointState), by their numbers.
  GrowableBuffer points_;
  /// The ways and choices (FlowWay).
  GrowableBuffer ways_;
  /// The open forks (FlowFork), the innermost last.
  GrowableBuffer forks_;
} FlowPoints;

/// \param p The points to initialize: POINT_NOWHERE and POINT_START.
void FlowPoints_init(FlowPoints *p);

/// Free the memory of \p p.
///
/// \param p The points.
void FlowPoints_done(FlowPoints *p);

/// \param p The points.
/// \return a new point, to which nothing leads yet.
FlowPoint FlowPoints_new(FlowPoints *p);

/// Add a way.
///
/// One to the start of an open arm counts for FlowPoints_follow() as any other. While the arm is
/// open it changes nothing in what FlowPoints_baseOf() says: that is asked of what control comes to
/// from the start, wherever it comes to the start from.
///
/// \param p The points.
/// \param from Where it starts; from POINT_NOWHERE there is none.
/// \param to Where it leads.
void FlowPoints_addWay(FlowPoints *p, FlowPoint from, FlowPoint to);

/// Add a choice.
///
/// \param p The points.
/// \param from Where it starts; POINT_NOWHERE for none.
/// \return the new point it leads to; POINT_NOWHERE if there is none.
FlowPoint FlowPoints_choose(FlowPoints *p, FlowPoint from);

/// \param p The points.
/// \param a A point.
/// \param b Another one.
/// \return the point where the ways from the two meet.
FlowPoint FlowPoints_join(FlowPoints *p, FlowPoint a, FlowPoint b);

/// Open a fork, what is behind the two ways out of a condition, and the first arm of it. Forks are
/// closed in the reverse order.
///
/// \param p The points.
/// \param base From where control comes to one of the two ways for certain; POINT_NOWHERE if from
///   nowhere.
/// \param from The way that the arm is behind; POINT_NOWHERE if control never takes it.
/// \return the start of the arm, a point of its own, where the walk goes on.
FlowPoint FlowPoints_openFork(FlowPoints *p, FlowPoint base, FlowPoint from);

/// \param p The points.
/// \param end Where the walk came to in the open arm of the innermost fork.
/// \return the base of the fork, if control always comes to \p end once it is in the arm, and the
///   end of the first arm is come to in the same way, if this is the second one: from there control
///   comes to the ends for certain. Otherwise, or if that is not known, POINT_NOWHERE.
FlowPoint FlowPoints_baseOf(FlowPoints *p, FlowPoint end);

/// Close the first arm of the innermost fork and open the second one.
///
/// \param p The points.
/// \param end Where the walk is at the end of the first arm.
/// \param from The way that the second arm is behind, as with FlowPoints_openFork().
/// \return the start of the second arm.
FlowPoint FlowPoints_nextArm(FlowPoints *p, FlowPoint end, FlowPoint from);

/// Close the innermost fork.
///
/// \param p The points.
void FlowPoints_closeFork(FlowPoints *p);

/// Follow the ways, then the choices, from the start of the function. Nothing is added after it.
///
/// \param p The points.
void FlowPoints_follow(FlowPoints *p);

/// \param p The points, after FlowPoints_follow().
/// \param point A point.
/// \return how control comes to it.
FlowReach FlowPoints_reach(const FlowPoints *p, FlowPoint point);

#endif // FLOWPOINTS_H
