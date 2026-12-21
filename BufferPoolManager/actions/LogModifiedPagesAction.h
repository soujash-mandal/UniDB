#pragma once

#include "../domain/BufferPool.h"
#include "../domain/BufferPoolLsn.h"
#include "../port/PageLogPort.h"

// Durability point for completed work. Logs an image of every resident page
// whose bytes changed since its last logged image, then returns only after
// the WAL is durable through every resident page's newest image. Pages stay
// dirty in memory; the WAL, not the database file, makes the work durable.
// Returns the highest LSN made durable (NO_PAGE_LSN if nothing was logged).
class LogModifiedPagesAction {
public:
  LogModifiedPagesAction(BufferPool &bufferPool, PageLogPort &pageLogPort);
  BufferPoolLsn execute();

private:
  BufferPool &bufferPool;
  PageLogPort &pageLogPort;
};
