#pragma once

#include "../domain/BufferPool.h"
#include "../port/PageLogPort.h"
#include "../port/WritePagePort.h"

class FlushPageAction {

public:
  FlushPageAction(BufferPool &bufferPool, WritePagePort &writePagePort,
                  PageLogPort &pageLogPort);
  void execute(BufferPoolPageId pageId);

private:
  BufferPool &bufferPool;
  WritePagePort &writePagePort;
  PageLogPort &pageLogPort;
};
