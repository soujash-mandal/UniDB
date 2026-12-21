#pragma once

#include <cstdint>
#include <memory>
#include <string>

#include "../WALService/actions/AppendWalRecordAction.h"
#include "../WALService/actions/FlushWalAction.h"
#include "../WALService/actions/GetWalStateAction.h"
#include "../WALService/actions/ReadWalRecordsAction.h"
#include "../WALService/actions/RecoverDatabaseAction.h"
#include "../WALService/actions/ResetWalAction.h"
#include "../WALService/adapter/DiskManagerDatabasePageAdapter.h"
#include "../WALService/adapter/FileLogStorageAdapter.h"
#include "../WALService/domain/WalLog.h"

#include "../DiskManager/actions/ReadDiskPageAction.h"
#include "../DiskManager/actions/WriteDiskPageAction.h"
#include "../DiskManager/adapter/FileDiskManagerAdapter.h"
#include "../DiskManager/port/DiskPort.h"
#include "../EvictionPolicy/EvictionPolicy.h"
#include "../EvictionPolicy/EvictionPolicyType.h"

#include "../BufferPoolManager/actions/FetchPageAction.h"
#include "../BufferPoolManager/actions/FlushPageAction.h"
#include "../BufferPoolManager/actions/LogModifiedPagesAction.h"
#include "../BufferPoolManager/actions/NewPageAction.h"
#include "../BufferPoolManager/actions/UnpinPageAction.h"
#include "../BufferPoolManager/actions/WritePageAction.h"
#include "../BufferPoolManager/domain/BufferPool.h"

#include "../BufferPoolManager/adapter/AllocatePageAdapter.h"
#include "../BufferPoolManager/adapter/ReadPageAdapter.h"
#include "../BufferPoolManager/adapter/WalPageLogAdapter.h"
#include "../BufferPoolManager/adapter/WritePageAdapter.h"

#include "../FreePageManager/actions/AllocatePageAction.h"
#include "../FreePageManager/actions/CreateFpmPageAction.h"
#include "../FreePageManager/adapter/ReadFreePageMetadataAdapter.h"
#include "../FreePageManager/adapter/WriteFreePageMetadataAdapter.h"

#include "../RdbMetadataService/actions/AllocateNextTableIdAction.h"
#include "../RdbMetadataService/actions/CreateRdbMetadataPageAction.h"
#include "../RdbMetadataService/actions/GetCatalogRootPageIdAction.h"
#include "../RdbMetadataService/actions/UpdateRdbMetadataPageAction.h"
#include "../RdbMetadataService/adapter/BufferPoolFetchPageAdapter.h"
#include "../RdbMetadataService/adapter/BufferPoolNewPageAdapter.h"
#include "../RdbMetadataService/adapter/BufferPoolUnpinPageAdapter.h"
#include "../RdbMetadataService/adapter/BufferPoolWritePageAdapter.h"

#include "../CatalogService/actions/CreateRootCatalogPageAction.h"
#include "../CatalogService/actions/CreateTableAction.h"
#include "../CatalogService/actions/GetTableByNameAction.h"
#include "../CatalogService/actions/UpdateTableAction.h"
#include "../CatalogService/adapter/BufferPoolFetchPageAdapter.h"
#include "../CatalogService/adapter/BufferPoolNewPageAdapter.h"
#include "../CatalogService/adapter/BufferPoolUnpinPageAdapter.h"
#include "../CatalogService/adapter/BufferPoolWritePageAdapter.h"

#include "../TupleService/adapter/BufferPoolFetchPageAdapter.h"
#include "../TupleService/adapter/BufferPoolNewPageAdapter.h"
#include "../TupleService/adapter/BufferPoolUnpinPageAdapter.h"
#include "../TupleService/adapter/BufferPoolWritePageAdapter.h"

#include "../RdbService/actions/CreateTableAction.h"
#include "../RdbService/actions/GetTableDefinitionAction.h"
#include "../RdbService/actions/InitializeRdbAction.h"
#include "../RdbService/actions/InsertRowAction.h"
#include "../RdbService/actions/SelectAllRowsAction.h"
#include "../RdbService/adapter/AllocateNextTableIdAdapter.h"
#include "../RdbService/adapter/CalculateRequiredSpaceAdapter.h"
#include "../RdbService/adapter/CreateCatalogTableAdapter.h"
#include "../RdbService/adapter/CreateRdbMetadataPageAdapter.h"
#include "../RdbService/adapter/CreateRootCatalogPageAdapter.h"
#include "../RdbService/adapter/CreateSpaceMapPageAdapter.h"
#include "../RdbService/adapter/CreateTupleAdapter.h"
#include "../RdbService/adapter/FindPageWithSpaceAdapter.h"
#include "../RdbService/adapter/GetAllTuplesAdapter.h"
#include "../RdbService/adapter/GetCatalogRootPageIdAdapter.h"
#include "../RdbService/adapter/GetCatalogTableByNameAdapter.h"
#include "../RdbService/adapter/GetTablePagesAdapter.h"
#include "../RdbService/adapter/UpdateCatalogTableAdapter.h"
#include "../RdbService/adapter/UpdateFreeSpaceAdapter.h"
#include "../RdbService/adapter/UpdateRdbMetadataPageAdapter.h"

#include "../TupleService/actions/CalculateRequiredSpaceAction.h"
#include "../TupleService/actions/CreateTupleAction.h"
#include "../TupleService/actions/CreateTuplePageAction.h"
#include "../TupleService/actions/GetAllTuplesAction.h"

#include "../SpaceMapService/actions/CreateSpaceMapPageAction.h"
#include "../SpaceMapService/actions/FindPageWithSpaceAction.h"
#include "../SpaceMapService/actions/GetTablePagesAction.h"
#include "../SpaceMapService/actions/UpdateFreeSpaceAction.h"
#include "../SpaceMapService/adapter/BufferPoolWritePageAdapter.h"
#include "../SpaceMapService/adapter/SpaceMapBufferPoolFetchPageAdapter.h"
#include "../SpaceMapService/adapter/SpaceMapBufferPoolNewPageAdapter.h"
#include "../SpaceMapService/adapter/SpaceMapBufferPoolUnpinPageAdapter.h"
#include "../SpaceMapService/adapter/SpaceMapCreateTuplePageAdapter.h"

#include "../QueryExecutionService/actions/ExecuteQueryAction.h"
#include "../QueryExecutionService/adapter/RdbServiceAdapter.h"
#include "../QueryExecutionService/domain/parser/SqlParserImpl.h"

class Container {
public:
  explicit Container(std::string databaseFileName, uint32_t bufferPoolSize,
                     EvictionPolicyType evictionPolicyType);

  const std::string &getDatabaseFileName() const { return databaseFileName; }

  // WAL recovery and inspection. Startup recovers before any page is cached.
  RecoverDatabaseAction &recoverDatabaseAction() { return recoverDatabase; }
  ResetWalAction &resetWalAction() { return resetWal; }
  GetWalStateAction &getWalStateAction() { return getWalState; }
  ReadWalRecordsAction &readWalRecordsAction() { return readWalRecords; }

  FetchPageAction &fetchPageAction() { return fetchPage; }
  UnpinPageAction &unpinPageAction() { return unpinPage; }
  FlushPageAction &flushPageAction() { return flushPage; }
  NewPageAction &newPageAction() { return newPage; }
  WritePageAction &writePageAction() { return writePage; }
  CreateFpmPageAction &createFpmPageAction() { return createFpmPage; }
  InitializeRdbAction &initializeRdbAction() { return initializeRdb; }
  RdbService::CreateTableAction &rdbCreateTableAction() {
    return rdbCreateTable;
  }
  RdbService::GetTableDefinitionAction &rdbGetTableDefinitionAction() {
    return rdbGetTableDefinition;
  }
  QueryExecutionService::ExecuteQueryAction &executeQueryAction() {
    return executeQuery;
  }
  // Writes every dirty resident page to disk; throws if any write fails.
  void flushDirtyPages();
  // Durability point after each statement: returns only when the WAL holds a
  // durable image of every page the statement changed. Throws if the WAL
  // cannot confirm durability; the caller must not report success then.
  void commitDurably();

  static constexpr uint32_t RDB_METADATA_PAGE_ID = 1;
  GetCatalogRootPageIdAction &getCatalogRootPageIdAction() {
    return getCatalogRootId;
  }
  AllocateNextTableIdAction &allocateNextTableIdAction() {
    return allocateNextTableId;
  }
  CreateTableAction &createTableAction() { return createTable; }
  GetTableByNameAction &getTableByNameAction() { return getTableByName; }
  UpdateTableAction &updateTableAction() { return updateTable; }

private:
  std::string databaseFileName;
  FileLogStorageAdapter walStorageAdapter;
  FileDiskManagerAdapter diskManager;

  ReadDiskPageAction readDiskPage;
  WriteDiskPageAction writeDiskPage;

  WalLog walLog;
  AppendWalRecordAction appendWalRecord;
  FlushWalAction flushWal;
  ReadWalRecordsAction readWalRecords;
  GetWalStateAction getWalState;
  ResetWalAction resetWal;
  DiskManagerDatabasePageAdapter walDatabasePageAdapter;
  RecoverDatabaseAction recoverDatabase;
  WalPageLogAdapter walPageLogAdapter;

  ReadFreePageMetadataAdapter readFreePageMetadataAdapter;
  WriteFreePageMetadataAdapter writeFreePageMetadataAdapter;

  AllocatePageAction allocatePage;
  CreateFpmPageAction createFpmPage;

  std::unique_ptr<EvictionPolicy> evictionPolicy;

  ReadPageAdapter readPageAdapter;
  WritePageAdapter writePageAdapter;
  BufferPool bufferPool;
  AllocatePageAdapter allocatePageAdapter;

  FetchPageAction fetchPage;
  UnpinPageAction unpinPage;
  FlushPageAction flushPage;
  NewPageAction newPage;
  WritePageAction writePage;
  LogModifiedPagesAction logModifiedPages;

  BufferPoolFetchPageAdapter metadataFetchPageAdapter;
  BufferPoolNewPageAdapter metadataNewPageAdapter;
  BufferPoolUnpinPageAdapter metadataUnpinPageAdapter;
  BufferPoolWritePageAdapter metadataWritePageAdapter;
  AllocateNextTableIdAction allocateNextTableId;

  CatalogBufferPoolFetchPageAdapter catalogFetchPageAdapter;
  CatalogBufferPoolNewPageAdapter catalogNewPageAdapter;
  CatalogBufferPoolUnpinPageAdapter catalogUnpinPageAdapter;
  CatalogBufferPoolWritePageAdapter catalogWritePageAdapter;

  CreateTableAction createTable;
  GetTableByNameAction getTableByName;
  UpdateTableAction updateTable;

  TupleBufferPoolFetchPageAdapter tupleFetchPageAdapter;
  TupleBufferPoolNewPageAdapter tupleNewPageAdapter;
  TupleBufferPoolUnpinPageAdapter tupleUnpinPageAdapter;
  TupleBufferPoolWritePageAdapter tupleWritePageAdapter;

  CreateRdbMetadataPageAction createRdbMetadataPage;
  UpdateRdbMetadataPageAction updateRdbMetadataPage;
  CreateRootCatalogPageAction createRootCatalogPage;

  CreateRdbMetadataPageAdapter createRdbMetadataPageAdapter;
  CreateRootCatalogPageAdapter createRootCatalogPageAdapter;
  UpdateRdbMetadataPageAdapter updateRdbMetadataPageAdapter;

  InitializeRdbAction initializeRdb;
  GetCatalogRootPageIdAction getCatalogRootId;

  GetCatalogRootPageIdAdapter getCatalogRootPageIdAdapter;
  AllocateNextTableIdAdapter allocateNextTableIdAdapter;
  CreateCatalogTableAdapter createCatalogTableAdapter;
  GetCatalogTableByNameAdapter getCatalogTableByNameAdapter;
  RdbService::CreateTableAction rdbCreateTable;
  RdbService::GetTableDefinitionAction rdbGetTableDefinition;

  CreateTuplePageAction createTuplePage;
  CreateTupleAction createTuple;
  CalculateRequiredSpaceAction calculateRequiredSpace;
  GetAllTuplesAction getAllTuples;

  SpaceMapBufferPoolFetchPageAdapter spaceMapFetchPageAdapter;
  SpaceMapBufferPoolNewPageAdapter spaceMapNewPageAdapter;
  SpaceMapBufferPoolUnpinPageAdapter spaceMapUnpinPageAdapter;
  SpaceMapBufferPoolWritePageAdapter spaceMapWritePageAdapter;
  SpaceMapCreateTuplePageAdapter spaceMapCreateTuplePageAdapter;

  CreateSpaceMapPageAction createSpaceMapPage;
  FindPageWithSpaceAction findPageWithSpace;
  GetTablePagesAction getTablePages;
  UpdateFreeSpaceAction updateFreeSpace;

  CreateSpaceMapPageAdapter createSpaceMapPageAdapter;
  FindPageWithSpaceAdapter findPageWithSpaceAdapter;
  GetTablePagesAdapter getTablePagesAdapter;
  CreateTupleAdapter createTupleAdapter;
  RdbService::CalculateRequiredSpaceAdapter calculateRequiredSpaceAdapter;
  RdbService::UpdateFreeSpaceAdapter updateFreeSpaceAdapter;
  GetAllTuplesAdapter getAllTuplesAdapter;
  UpdateCatalogTableAdapter updateCatalogTableAdapter;

  RdbService::InsertRowAction rdbInsertRow;
  RdbService::SelectAllRowsAction rdbSelectAllRows;

  QueryExecutionService::RdbServiceAdapter qesRdbServiceAdapter;
  unidb::sql::SqlParserImpl sqlParser;
  QueryExecutionService::ExecuteQueryAction executeQuery;
};
