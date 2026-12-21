#pragma once

#include "../domain/Frame.h"
#include "../port/PageLogPort.h"

// Enforces WAL-before-page-write: logs the frame's current bytes if they
// changed since their last logged image, then waits until that image is
// durable. Call immediately before writing the frame's page to disk. Throws,
// without writing anything, if logging or the log flush fails.
inline void LogFrameBeforePageWrite(Frame &frame, PageLogPort &pageLogPort) {
  if (frame.needsLogging()) {
    frame.markLogged(
        pageLogPort.logPageImage(frame.getPageId(), frame.getPage()));
  }
  if (frame.getPageLsn() != NO_PAGE_LSN) {
    pageLogPort.flushLogThrough(frame.getPageLsn());
  }
}
