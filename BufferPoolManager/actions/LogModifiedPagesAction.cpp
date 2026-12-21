#include "LogModifiedPagesAction.h"

#include <algorithm>
#include <mutex>

LogModifiedPagesAction::LogModifiedPagesAction(BufferPool &bufferPool,
                                               PageLogPort &pageLogPort)
    : bufferPool(bufferPool), pageLogPort(pageLogPort) {}

BufferPoolLsn LogModifiedPagesAction::execute() {
  std::lock_guard<std::mutex> lock(bufferPool.getSynchronizationMutex());

  // Append every image first and sync once, so one statement's pages become
  // durable together instead of one sync per page.
  BufferPoolLsn highestLsn = NO_PAGE_LSN;
  for (uint32_t frameId = 0; frameId < bufferPool.size(); ++frameId) {
    Frame &frame = bufferPool.getFrame(frameId);
    if (!frame.isOccupied()) {
      continue;
    }
    if (frame.needsLogging()) {
      frame.markLogged(
          pageLogPort.logPageImage(frame.getPageId(), frame.getPage()));
    }
    highestLsn = std::max(highestLsn, frame.getPageLsn());
  }

  if (highestLsn != NO_PAGE_LSN) {
    pageLogPort.flushLogThrough(highestLsn);
  }
  return highestLsn;
}
