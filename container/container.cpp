#include "container.h"

#include "../EvictionPolicy/EvictionPolicyFactory.h"
#include <stdexcept>

#include <utility>

Container::Container(std::string fileName, uint32_t bufferPoolSize,
                     EvictionPolicyType evictionPolicyType)
    : walStorageAdapter(fileName + ".wal"), readDiskPage(diskManager),
      writeDiskPage(diskManager), walLog(walStorageAdapter),
      appendWalRecord(walLog), flushWal(walLog), readWalRecords(walLog),
      getWalState(walLog), resetWal(walLog),
      walDatabasePageAdapter(readDiskPage, writeDiskPage),
      recoverDatabase(walLog, walDatabasePageAdapter),
      walPageLogAdapter(appendWalRecord, flushWal),
      readFreePageMetadataAdapter(readDiskPage),
      writeFreePageMetadataAdapter(writeDiskPage),
      allocatePage(readFreePageMetadataAdapter, writeFreePageMetadataAdapter),
      createFpmPage(writeFreePageMetadataAdapter),
      evictionPolicy(EvictionPolicyFactory::Create(evictionPolicyType)),
      readPageAdapter(readDiskPage), writePageAdapter(writeDiskPage),
      bufferPool(bufferPoolSize), allocatePageAdapter(allocatePage),
      fetchPage(bufferPool, readPageAdapter, writePageAdapter,
                walPageLogAdapter, *evictionPolicy),
      unpinPage(bufferPool, *evictionPolicy),
      flushPage(bufferPool, writePageAdapter, walPageLogAdapter),
      newPage(bufferPool, allocatePageAdapter, writePageAdapter,
              walPageLogAdapter, *evictionPolicy),
      writePage(bufferPool), logModifiedPages(bufferPool, walPageLogAdapter),
      metadataFetchPageAdapter(fetchPage), metadataNewPageAdapter(newPage),
      metadataUnpinPageAdapter(unpinPage), metadataWritePageAdapter(writePage),
      allocateNextTableId(metadataFetchPageAdapter, metadataWritePageAdapter,
                          metadataUnpinPageAdapter),
      catalogFetchPageAdapter(fetchPage), catalogNewPageAdapter(newPage),
      catalogUnpinPageAdapter(unpinPage), catalogWritePageAdapter(writePage),
      createTable(catalogFetchPageAdapter, catalogNewPageAdapter,
                  catalogWritePageAdapter, catalogUnpinPageAdapter),
      getTableByName(catalogFetchPageAdapter, catalogUnpinPageAdapter),
      updateTable(catalogFetchPageAdapter, catalogNewPageAdapter,
                  catalogWritePageAdapter, catalogUnpinPageAdapter),
      tupleFetchPageAdapter(fetchPage, unpinPage), tupleNewPageAdapter(newPage),
      tupleUnpinPageAdapter(unpinPage), tupleWritePageAdapter(writePage),
      createRdbMetadataPage(metadataNewPageAdapter, metadataWritePageAdapter,
                            metadataUnpinPageAdapter),
      updateRdbMetadataPage(metadataFetchPageAdapter, metadataWritePageAdapter,
                            metadataUnpinPageAdapter),
      createRootCatalogPage(catalogNewPageAdapter, catalogWritePageAdapter,
                            catalogUnpinPageAdapter),
      createRdbMetadataPageAdapter(createRdbMetadataPage),
      createRootCatalogPageAdapter(createRootCatalogPage),
      updateRdbMetadataPageAdapter(updateRdbMetadataPage),
      initializeRdb(createRdbMetadataPageAdapter, createRootCatalogPageAdapter,
                    updateRdbMetadataPageAdapter),
      getCatalogRootId(metadataFetchPageAdapter, metadataUnpinPageAdapter),
      getCatalogRootPageIdAdapter(getCatalogRootId),
      allocateNextTableIdAdapter(allocateNextTableId),
      createCatalogTableAdapter(createTable),
      getCatalogTableByNameAdapter(getTableByName),
      rdbCreateTable(getCatalogRootPageIdAdapter, allocateNextTableIdAdapter,
                     createCatalogTableAdapter),
      rdbGetTableDefinition(getCatalogRootPageIdAdapter,
                            getCatalogTableByNameAdapter),
      createTuplePage(tupleNewPageAdapter, tupleWritePageAdapter,
                      tupleUnpinPageAdapter),
      createTuple(tupleFetchPageAdapter, tupleWritePageAdapter,
                  tupleUnpinPageAdapter),
      calculateRequiredSpace(),
      getAllTuples(tupleFetchPageAdapter, tupleUnpinPageAdapter),
      spaceMapFetchPageAdapter(fetchPage), spaceMapNewPageAdapter(newPage),
      spaceMapUnpinPageAdapter(unpinPage), spaceMapWritePageAdapter(writePage),
      spaceMapCreateTuplePageAdapter(createTuplePage),
      createSpaceMapPage(spaceMapNewPageAdapter, spaceMapWritePageAdapter,
                         spaceMapUnpinPageAdapter),
      findPageWithSpace(spaceMapFetchPageAdapter, spaceMapUnpinPageAdapter,
                        spaceMapWritePageAdapter, spaceMapNewPageAdapter,
                        spaceMapCreateTuplePageAdapter),
      getTablePages(spaceMapFetchPageAdapter, spaceMapUnpinPageAdapter),
      updateFreeSpace(spaceMapFetchPageAdapter, spaceMapWritePageAdapter,
                      spaceMapUnpinPageAdapter),
      createSpaceMapPageAdapter(createSpaceMapPage),
      findPageWithSpaceAdapter(findPageWithSpace),
      getTablePagesAdapter(getTablePages), createTupleAdapter(createTuple),
      calculateRequiredSpaceAdapter(calculateRequiredSpace),
      updateFreeSpaceAdapter(updateFreeSpace),
      getAllTuplesAdapter(getAllTuples), updateCatalogTableAdapter(updateTable),
      rdbInsertRow(getCatalogRootPageIdAdapter, getCatalogTableByNameAdapter,
                   updateCatalogTableAdapter, createSpaceMapPageAdapter,
                   calculateRequiredSpaceAdapter, findPageWithSpaceAdapter,
                   createTupleAdapter, updateFreeSpaceAdapter),
      rdbSelectAllRows(getCatalogRootPageIdAdapter,
                       getCatalogTableByNameAdapter, getTablePagesAdapter,
                       getAllTuplesAdapter),
      qesRdbServiceAdapter(RDB_METADATA_PAGE_ID, rdbCreateTable,
                           rdbGetTableDefinition, rdbInsertRow,
                           rdbSelectAllRows),
      sqlParser(), executeQuery(qesRdbServiceAdapter, sqlParser) {
  databaseFileName = std::move(fileName);
  diskManager.fileName = databaseFileName;
}

void Container::flushDirtyPages() {
  // Iterate frames without holding the pool mutex while FlushPageAction writes.
  for (uint32_t frameId = 0; frameId < bufferPool.size(); ++frameId) {
    const Frame &frame = bufferPool.getFrame(frameId);
    if (frame.isOccupied() && frame.isDirty()) {
      flushPage.execute(frame.getPageId());
    }
  }
}

void Container::commitDurably() { logModifiedPages.execute(); }
