#pragma once

#include "../../EvictionPolicy/EvictionPolicy.h"
#include "../domain/BufferPool.h"
#include "../port/AllocatePagePort.h"
#include "../port/PageLogPort.h"
#include "../port/WritePagePort.h"

class NewPageAction {
public:
  NewPageAction(BufferPool &bufferPool, AllocatePagePort &allocatePagePort,
                WritePagePort &writePagePort, PageLogPort &pageLogPort,
                EvictionPolicy &evictionPolicy);

  BufferPoolPageId execute();

private:
  BufferPool &bufferPool;
  AllocatePagePort &allocatePagePort;
  WritePagePort &writePagePort;
  PageLogPort &pageLogPort;
  EvictionPolicy &evictionPolicy;
};