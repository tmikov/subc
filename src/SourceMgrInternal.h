#ifndef SOURCE_MGR_INTERNAL_H
#define SOURCE_MGR_INTERNAL_H

/// \file SourceMgrInternal.h
/// Private declarations shared by the files of the source manager: SourceMgr.c (buffers,
/// warning control, the default rendering and SourceMgr_reportDiagnostic()) and
/// SourceMgrExpansion.c (locations in macro expansions).

#include "SourceMgr.h"

/// Pass a diagnostic to the custom handler, or render it if there is none, preceded by its
/// include chain if that changed (see SourceMgr.h); SourceMgr_reportDiagnostic() writes what is
/// rendered. Nothing is resolved or counted.
///
/// \param sm The SourceMgr (must not be NULL)
/// \param info The diagnostic (must not be NULL)
void SourceMgr_deliver(SourceMgr *sm, const DiagnosticInfo *info);

/// Deliver a diagnostic that passed the warning filter and the diagnostic limit, with its
/// locations resolved out of macro expansions, followed by its expansion notes (but
/// not by the notes in \c info->notes). The primary location becomes its file location; the
/// primary range becomes its spelling range if the file location is the spelling location, and
/// otherwise the macro name at the file location; the secondary locations become their file
/// locations. A diagnostic with no location or range end in an expansion buffer is delivered as
/// the object \p info itself.
///
/// \param sm The SourceMgr (must not be NULL)
/// \param info The diagnostic (must not be NULL)
void SourceMgr_deliverResolved(SourceMgr *sm, const DiagnosticInfo *info);

#endif // SOURCE_MGR_INTERNAL_H
