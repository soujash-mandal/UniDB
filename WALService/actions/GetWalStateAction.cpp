#include "GetWalStateAction.h"

GetWalStateAction::GetWalStateAction(WalLog &walLog) : walLog(walLog) {}

WalState GetWalStateAction::execute() { return walLog.state(); }
