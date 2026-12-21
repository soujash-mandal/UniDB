#pragma once

#include "../domain/WalLog.h"
#include "../domain/WalRecord.h"

// Reports the last appended LSN, the last durable LSN, and the next record
// offset.
class GetWalStateAction {
public:
  explicit GetWalStateAction(WalLog &walLog);
  WalState execute();

private:
  WalLog &walLog;
};
