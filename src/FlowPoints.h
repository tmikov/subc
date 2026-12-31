#ifndef FLOWPOINTS_H
#define FLOWPOINTS_H

/// \file FlowPoints.h
/// The points of a function that control goes through and the ways between them, as the walk over
/// its body makes them (SemaFlow.c), and which of them are reached from the start.
///
/// A way leads on whenever control is at its start. A choice does not: it is one of the ways out of
/// a condition that is always true or always false when nobody knows which. So a point is reached
/// for certain by ways alone, and perhaps by choices too. Where both ways out of such a condition
/// meet again control comes in any case: to see that, each of the two is an arm
/// (FlowPoints_openArm()) until it is known where it ends.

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
} FlowPoints;

/// One of the two ways out of a condition, while it is walked.
typedef struct FlowArm {
  /// Its start: a point of its own.
  FlowPoint start;
  /// Where control comes to it from.
  FlowPoint from;
} FlowArm;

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

/// Start an arm. Arms are closed in the reverse order.
///
/// \param p The points.
/// \param from Where control comes to it from; POINT_NOWHERE if it never does.
/// \return the arm; the walk goes on at its start.
FlowArm FlowPoints_openArm(FlowPoints *p, FlowPoint from);

/// \param p The points.
/// \param arm The arm opened last.
/// \param end Where the walk came to in it.
/// \return whether control always comes to \p end once it is in the arm, and that is known. It is
///   not said of an end that control comes to from outside of the arm in any case.
bool FlowPoints_alwaysComesTo(FlowPoints *p, FlowArm arm, FlowPoint end);

/// End the arm opened last.
///
/// \param p The points.
/// \param arm The arm.
void FlowPoints_closeArm(FlowPoints *p, FlowArm arm);

/// Follow the ways, then the choices, from the start of the function. Nothing is added after it.
///
/// \param p The points.
void FlowPoints_follow(FlowPoints *p);

/// \param p The points, after FlowPoints_follow().
/// \param point A point.
/// \return how control comes to it.
FlowReach FlowPoints_reach(const FlowPoints *p, FlowPoint point);

#endif // FLOWPOINTS_H
