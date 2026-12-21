#pragma once

#include "../QueryExecutionService/actions/ExecuteQueryAction.h"

#include <functional>
#include <iosfwd>

class SqlShell {
public:
  // commitStatement runs after every executed statement, before its outcome
  // is printed, and must make the statement's changes durable. If it throws,
  // the statement is reported as failed.
  SqlShell(QueryExecutionService::ExecuteQueryAction &executeQueryAction,
           std::istream &input, std::ostream &output, std::ostream &error,
           std::function<void()> commitStatement = {});

  // Reads one SQL statement per line until EOF or a quit command.
  void run();

private:
  QueryExecutionService::ExecuteQueryAction &executeQueryAction;
  std::istream &input;
  std::ostream &output;
  std::ostream &error;
  std::function<void()> commitStatement;
};
