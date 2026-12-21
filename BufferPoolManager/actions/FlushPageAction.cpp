#include "FlushPageAction.h"
#include "PageLogOrdering.h"
#include <mutex>

#include <stdexcept>

FlushPageAction::FlushPageAction(BufferPool &bufferPool,
                                 WritePagePort &writePagePort,
                                 PageLogPort &pageLogPort)
    : bufferPool(bufferPool), writePagePort(writePagePort),
      pageLogPort(pageLogPort) {}

void FlushPageAction::execute(BufferPoolPageId pageId) {
  std::lock_guard<std::mutex> lock(bufferPool.getSynchronizationMutex());
  for (uint32_t frameId = 0; frameId < bufferPool.size(); ++frameId) {
    Frame &frame = bufferPool.getFrame(frameId);
    if (frame.isOccupied() && frame.getPageId() == pageId) {
      LogFrameBeforePageWrite(frame, pageLogPort);
      writePagePort.writePage(pageId, frame.getPage());
      frame.setDirty(false);
      return;
    }
  }

  throw std::runtime_error("Page not found in buffer pool");
}
