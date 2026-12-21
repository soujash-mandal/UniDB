#include "ResetWalAction.h"

ResetWalAction::ResetWalAction(WalLog &walLog) : walLog(walLog) {}

void ResetWalAction::execute() { walLog.reset(); }
