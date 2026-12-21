cmake_minimum_required(VERSION 3.16)

project(UniDB)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(UNIDB_ENABLE_STRICT_WARNINGS
    "Enable additional compiler warnings for UniDB targets"
    ON
)

function(unidb_enable_strict_warnings target)
    if(NOT UNIDB_ENABLE_STRICT_WARNINGS)
        return()
    endif()

    target_compile_options(${target} PRIVATE
        $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-Wall>
        $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-Wextra>
        $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-Wpedantic>
        $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-Werror>
        $<$<CXX_COMPILER_ID:MSVC>:/W4>
        $<$<CXX_COMPILER_ID:MSVC>:/WX>
    )
endfunction()

find_package(GTest REQUIRED)
find_package(OpenSSL 3.0 REQUIRED)
find_package(Threads REQUIRED)

set(UNIDB_SOURCES
    container/container.cpp
    ConnectionProtocol/SqlRequestFramer.cpp
    ConnectionProtocol/SqlConnectionServer.cpp

    DiskManager/adapter/FileDiskManagerAdapter.cpp
    WALService/adapter/FileLogStorageAdapter.cpp
    WALService/adapter/DiskManagerDatabasePageAdapter.cpp
    WALService/domain/Crc32c.cpp
    WALService/domain/WalRecordCodec.cpp
    WALService/domain/WalLog.cpp
    WALService/actions/AppendWalRecordAction.cpp
    WALService/actions/FlushWalAction.cpp
    WALService/actions/ReadWalRecordsAction.cpp
    WALService/actions/GetWalStateAction.cpp
    WALService/actions/ResetWalAction.cpp
    WALService/actions/RecoverDatabaseAction.cpp
    DiskManager/actions/ReadDiskPageAction.cpp
    DiskManager/actions/WriteDiskPageAction.cpp

    FreePageManager/adapter/ReadFreePageMetadataAdapter.cpp
    FreePageManager/adapter/WriteFreePageMetadataAdapter.cpp
    FreePageManager/domain/MetadataPage.cpp
    FreePageManager/actions/AllocatePageAction.cpp
    FreePageManager/actions/CreateFpmPageAction.cpp

    EvictionPolicy/EvictionPolicyFactory.cpp
    EvictionPolicy/FIFOEvictionPolicy.cpp

    BufferPoolManager/adapter/ReadPageAdapter.cpp
    BufferPoolManager/adapter/WritePageAdapter.cpp
    BufferPoolManager/adapter/AllocatePageAdapter.cpp
    BufferPoolManager/adapter/WalPageLogAdapter.cpp
    BufferPoolManager/actions/FetchPageAction.cpp
    BufferPoolManager/actions/WritePageAction.cpp
    BufferPoolManager/actions/FlushPageAction.cpp
    BufferPoolManager/actions/NewPageAction.cpp
    BufferPoolManager/actions/UnpinPageAction.cpp
    BufferPoolManager/actions/LogModifiedPagesAction.cpp

    RdbMetadataService/domain/RdbMetadataPage.cpp
    RdbMetadataService/adapter/BufferPoolFetchPageAdapter.cpp
    RdbMetadataService/adapter/BufferPoolNewPageAdapter.cpp
    RdbMetadataService/adapter/BufferPoolUnpinPageAdapter.cpp
    RdbMetadataService/adapter/BufferPoolWritePageAdapter.cpp
    RdbMetadataService/actions/CreateRdbMetadataPageAction.cpp
    RdbMetadataService/actions/UpdateRdbMetadataPageAction.cpp
    RdbMetadataService/actions/GetCatalogRootPageIdAction.cpp
    RdbMetadataService/actions/AllocateNextTableIdAction.cpp

    CatalogService/adapter/BufferPoolFetchPageAdapter.cpp
    CatalogService/adapter/BufferPoolNewPageAdapter.cpp
    CatalogService/adapter/BufferPoolUnpinPageAdapter.cpp
    CatalogService/adapter/BufferPoolWritePageAdapter.cpp
    CatalogService/domain/CatalogPage.cpp
    CatalogService/actions/CreateRootCatalogPageAction.cpp
    CatalogService/actions/CreateTableAction.cpp
    CatalogService/actions/GetTableAction.cpp
    CatalogService/actions/DropTableAction.cpp

    SpaceMapService/domain/SpaceMapPage.cpp
    SpaceMapService/actions/CreateSpaceMapPageAction.cpp
    SpaceMapService/actions/FindPageWithSpaceAction.cpp
    SpaceMapService/actions/GetTablePagesAction.cpp
    SpaceMapService/actions/UpdateFreeSpaceAction.cpp
    SpaceMapService/adapter/SpaceMapBufferPoolFetchPageAdapter.cpp
    SpaceMapService/adapter/SpaceMapBufferPoolNewPageAdapter.cpp
    SpaceMapService/adapter/SpaceMapBufferPoolUnpinPageAdapter.cpp
    SpaceMapService/adapter/BufferPoolWritePageAdapter.cpp
    SpaceMapService/adapter/SpaceMapCreateTuplePageAdapter.cpp

    TupleService/domain/TuplePage.cpp
    TupleService/adapter/BufferPoolFetchPageAdapter.cpp
    TupleService/adapter/BufferPoolNewPageAdapter.cpp
    TupleService/adapter/BufferPoolUnpinPageAdapter.cpp
    TupleService/adapter/BufferPoolWritePageAdapter.cpp
    TupleService/actions/CreateTuplePageAction.cpp
    TupleService/actions/CreateTupleAction.cpp
    TupleService/actions/CalculateRequiredSpaceAction.cpp
    TupleService/actions/GetTupleAction.cpp
    TupleService/actions/GetAllTuplesAction.cpp
    TupleService/actions/DeleteTupleAction.cpp
    QueryExecutionService/domain/codec/SqlTupleCodec.cpp
    QueryExecutionService/domain/types/SqlTypeRegistry.cpp
    QueryExecutionService/domain/types/SqlIntegerSemantics.cpp
    QueryExecutionService/domain/types/SqlNumericSemantics.cpp
    QueryExecutionService/domain/types/SqlCharacterSemantics.cpp
    QueryExecutionService/domain/types/SqlDateTimeSemantics.cpp
    QueryExecutionService/domain/types/SqlDateArithmetic.cpp
    QueryExecutionService/domain/types/SqlDateTimeComparison.cpp
    QueryExecutionService/domain/types/SqlIntervalArithmetic.cpp
    QueryExecutionService/domain/types/SqlTimeArithmetic.cpp
    QueryExecutionService/domain/types/SqlTimeWithTimeZoneArithmetic.cpp
    QueryExecutionService/domain/types/SqlTimestampArithmetic.cpp
    QueryExecutionService/domain/codec/SqlNumericRowCodec.cpp
    QueryExecutionService/adapter/RdbServiceAdapter.cpp
    QueryExecutionService/domain/predicate/WherePredicateEvaluator.cpp
    QueryExecutionService/domain/expression/ScalarExpressionEvaluator.cpp
    QueryExecutionService/domain/aggregate/SqlAggregateCalculator.cpp
    QueryExecutionService/domain/planning/SqlStatementRules.cpp
    QueryExecutionService/domain/planning/SqlSelectPlanner.cpp
    QueryExecutionService/domain/planning/SqlSelectResultProcessor.cpp
    QueryExecutionService/domain/schema/SqlSchemaResolver.cpp
    QueryExecutionService/domain/join/JoinValidator.cpp
    QueryExecutionService/domain/join/JoinProjectionPlanner.cpp
    QueryExecutionService/domain/join/JoinExecutor.cpp
    QueryExecutionService/domain/expression/SqlExpressionCompiler.cpp
    QueryExecutionService/domain/predicate/WhereExpressionNormalizer.cpp
    QueryExecutionService/actions/ExecuteQueryAction.cpp

    RdbService/actions/InitializeRdbAction.cpp
    RdbService/actions/CreateTableAction.cpp
    RdbService/actions/GetTableDefinitionAction.cpp
    RdbService/actions/SelectAllRowsAction.cpp
    RdbService/actions/InsertRowAction.cpp
    RdbService/adapter/CreateRdbMetadataPageAdapter.cpp
    RdbService/adapter/CreateRootCatalogPageAdapter.cpp
    RdbService/adapter/CreateCatalogTableAdapter.cpp
    RdbService/adapter/GetCatalogTableByNameAdapter.cpp
    RdbService/adapter/UpdateCatalogTableAdapter.cpp
    RdbService/adapter/CreateSpaceMapPageAdapter.cpp
    RdbService/adapter/FindPageWithSpaceAdapter.cpp
    RdbService/adapter/GetTablePagesAdapter.cpp
    RdbService/adapter/CreateTuplePageAdapter.cpp
    RdbService/adapter/CreateTupleAdapter.cpp
    RdbService/adapter/CalculateRequiredSpaceAdapter.cpp
    RdbService/adapter/UpdateFreeSpaceAdapter.cpp
    RdbService/adapter/GetTupleAdapter.cpp
    RdbService/adapter/GetAllTuplesAdapter.cpp
    RdbService/adapter/UpdateRdbMetadataPageAdapter.cpp
    RdbService/adapter/AllocateNextTableIdAdapter.cpp
    RdbService/adapter/GetCatalogRootPageIdAdapter.cpp

    QueryExecutionService/domain/parser/SqlLexer.cpp
    QueryExecutionService/domain/parser/SqlParserImpl.cpp
    CatalogService/actions/GetTableByNameAction.cpp
    CatalogService/actions/UpdateTableAction.cpp
)

# Compile production translation units once and share them between the
# server executable and the test executable.
add_library(unidb_core STATIC
    DatabaseStartup.cpp
    ${UNIDB_SOURCES}
)
target_link_libraries(unidb_core PUBLIC OpenSSL::SSL OpenSSL::Crypto Threads::Threads)

add_executable(unidb
    main.cpp
    cli/SqlShell.cpp
)
target_link_libraries(unidb PRIVATE unidb_core)

add_executable(tests

    DiskManager/test/DiskManagerE2ETest.cpp
    WALService/test/FileLogStorageAdapterTest.cpp
    WALService/test/Crc32cTest.cpp
    WALService/test/WalRecordCodecTest.cpp
    WALService/test/WalLogTest.cpp
    WALService/test/RecoverDatabaseActionTest.cpp
    WALService/test/CrashRecoveryIntegrationTest.cpp
    WALService/test/WalTestSupport.h
    FreePageManager/test/TestFreePageMetadataPage.cpp
    EvictionPolicy/test/FIFOEvictionPolicyTest.cpp
    BufferPoolManager/test/FetchPageActionTest.cpp
    BufferPoolManager/test/UnpinPageAction/LastUnpinMakesPageEvictableTest.cpp
    BufferPoolManager/test/UnpinPageAction/PageRemainsNonEvictableWhileAnotherPinExistsTest.cpp
    BufferPoolManager/test/UnpinPageAction/UnknownPageThrowsWithoutChangingResidentPageTest.cpp
    BufferPoolManager/test/UnpinPageAction/RejectsPinCountUnderflowTest.cpp
    BufferPoolManager/test/UnpinPageAction/PolicyFailurePreservesFinalPinForRetryTest.cpp
    BufferPoolManager/test/UnpinPageAction/ReplacementDoesNotInheritVictimPinTest.cpp
    BufferPoolManager/test/UnpinPageAction/ReplacementWaitsForFinalUnpinToFinishTest.cpp
    BufferPoolManager/test/UnpinPageAction/PolicyFailureAfterReplacementDoesNotPinReplacementTest.cpp
    BufferPoolManager/test/NewPageActionTest.cpp
    BufferPoolManager/test/FlushPageActionTest.cpp
    BufferPoolManager/test/WritePageActionTest.cpp
    BufferPoolManager/test/FoundationIntegrationTest.cpp
    BufferPoolManager/test/WalOrderingTest.cpp
    BufferPoolManager/test/PageLogTestSupport.h
    CatalogService/test/CatalogPage/RemovingTableReclaimsSpaceAndPreservesOtherTablesTest.cpp
    CatalogService/test/CatalogPage/RemovingFirstEntryPreservesRemainingTablesTest.cpp
    CatalogService/test/CatalogPage/RemovingMiddleEntryPreservesRemainingTablesTest.cpp
    CatalogService/test/CatalogPage/RemovingLastEntryPreservesRemainingTablesTest.cpp
    CatalogService/test/CatalogPage/RemovingOnlyEntryLeavesPageEmptyAndReusableTest.cpp
    CatalogService/test/CatalogPage/RemovingMissingTableThrowsWithoutChangingPageTest.cpp
    CatalogService/test/CatalogPage/LooksUpAndUpdatesTableMetadataByNameTest.cpp
    CatalogService/test/CatalogPage/RepeatedGrowingUpdatesReuseCompactedPayloadSpaceTest.cpp
    CatalogService/test/CatalogPage/ReadsLegacyTablePayloadWithoutFreeSpaceMapPageIdTest.cpp
    CatalogService/test/CatalogPage/RoundTripsCharacterTypeMetadataTest.cpp
    CatalogService/test/CatalogPage/RoundTripsDateTimeTypeMetadataTest.cpp
    CatalogService/test/CatalogPage/CatalogPageTestSupport.h
    TupleService/test/TuplePage/UsesFullPageCapacityAndSkipsDeletedSlotsTest.cpp
    TupleService/test/TuplePage/RejectsCorruptSlotBoundsDuringScanTest.cpp
    TupleService/test/TuplePage/RejectsCorruptSlotCountDuringScanTest.cpp
    TupleService/test/TuplePage/MigratesLegacyEightByteHeaderWithoutLosingRowsTest.cpp
    TupleService/test/TuplePage/MigratesLegacyEmptyTupleWithoutLosingItsSlotTest.cpp
    TupleService/test/TuplePage/StoresEmptyTupleAndSkipsDeletedSlotTest.cpp
    TupleService/test/CreateTuplePageAction/AllocatesInitializesAndUnpinsPageTest.cpp
    TupleService/test/CreateTuplePageAction/UnpinsAllocatedPageWhenInitializationWriteFailsTest.cpp
    TupleService/test/CreateTuplePageAction/PropagatesAllocationFailureTest.cpp
    TupleService/test/CreateTupleAction/InsertsTupleWritesPageAndUnpinsTest.cpp
    TupleService/test/CreateTupleAction/RejectsTupleThatCannotFitAndUnpinsTest.cpp
    TupleService/test/CreateTupleAction/UnpinsWhenPageWriteFailsTest.cpp
    TupleService/test/CreateTupleAction/PropagatesFetchFailureTest.cpp
    TupleService/test/CalculateRequiredSpaceAction/ReturnsPayloadPlusSlotEntryBytesTest.cpp
    TupleService/test/CalculateRequiredSpaceAction/RejectsTupleTooLargeForEmptyPageTest.cpp
    TupleService/test/CalculateRequiredSpaceAction/ReturnsMaximumTupleSpaceTest.cpp
    TupleService/test/GetTupleAction/ReturnsTupleBytesAndUnpinsPageTest.cpp
    TupleService/test/GetTupleAction/RejectsOutOfRangeSlotAndUnpinsPageTest.cpp
    TupleService/test/GetTupleAction/RejectsDeletedSlotAndUnpinsPageTest.cpp
    TupleService/test/GetTupleAction/PropagatesFetchFailureWithoutUnpinningTest.cpp
    TupleService/test/GetAllTuplesAction/ReturnsLiveTuplesAndUnpinsPageTest.cpp
    TupleService/test/GetAllTuplesAction/SkipsDeletedTuplesTest.cpp
    TupleService/test/GetAllTuplesAction/ReturnsEmptyForEmptyPageTest.cpp
    TupleService/test/GetAllTuplesAction/DoesNotUnpinWhenFetchFailsTest.cpp
    TupleService/test/GetAllTuplesAction/UnpinsPageWhenScanFailsTest.cpp
    TupleService/test/GetAllTuplesAction/PropagatesUnpinFailureTest.cpp
    TupleService/test/GetAllTuplesAction/GetAllTuplesActionTestSupport.h
    TupleService/test/DeleteTupleAction/DeletesTupleAndPersistsPageTest.cpp
    TupleService/test/DeleteTupleAction/RejectsOutOfRangeSlotAndUnpinsPageTest.cpp
    TupleService/test/DeleteTupleAction/UnpinsWhenPageWriteFailsTest.cpp
    TupleService/test/DeleteTupleAction/PropagatesFetchFailureTest.cpp
    SpaceMapService/test/FindPageWithSpaceAction/ReturnsTuplePageAndOwningSpaceMapPageWhenSpaceIsAvailableTest.cpp
    SpaceMapService/test/FindPageWithSpaceAction/ReturnsOwningSpaceMapPageFoundLaterInChainTest.cpp
    SpaceMapService/test/FindPageWithSpaceAction/ReturnsOwningSpaceMapPageWhenItCreatesAndRegistersTuplePageTest.cpp
    SpaceMapService/test/FindPageWithSpaceAction/LeavesNoAllocationPinAfterExtendingFullSpaceMapChainTest.cpp
    SpaceMapService/test/FindPageWithSpaceAction/FindPageWithSpaceActionTestSupport.h
    SpaceMapService/test/GetTablePagesAction/ReturnsTuplePagesFromSingleSpaceMapPageTest.cpp
    SpaceMapService/test/GetTablePagesAction/TraversesChainedSpaceMapPagesTest.cpp
    SpaceMapService/test/GetTablePagesAction/RejectsCycleWithoutLeakingPinsTest.cpp
    SpaceMapService/test/GetTablePagesAction/RetriesUnpinFailureAndDoesNotLeakPinnedPageTest.cpp
    SpaceMapService/test/GetTablePagesAction/PropagatesFetchFailureWithoutUnpinningMissingPageTest.cpp
    SpaceMapService/test/GetTablePagesAction/ReturnsEmptyInventoryWhenRootPageIdIsInvalidTest.cpp
    SpaceMapService/test/GetTablePagesAction/RejectsCorruptEntryCountAndUnpinsPageTest.cpp
    SpaceMapService/test/GetTablePagesAction/GetTablePagesActionTestSupport.h
    ConnectionProtocol/test/SqlRequestFramer/ExtractsCompleteRequestsAcrossChunksTest.cpp
    ConnectionProtocol/test/SqlRequestFramer/AcceptsCrlfAndRejectsEmptyRequestTest.cpp
    ConnectionProtocol/test/SqlRequestFramer/RejectsOversizedRequestTest.cpp
    ConnectionProtocol/test/SqlServerSecurityMode/SecurityModeConfigurationTest.cpp
    ConnectionProtocol/test/SqlServerSocketIntegration/ExecutesCreateInsertAndSelectOverTcpConnectionTest.cpp
    QueryExecutionService/test/domain/WherePredicateEvaluatorTest.cpp
    QueryExecutionService/test/domain/ScalarExpressionEvaluatorTest.cpp
    QueryExecutionService/test/domain/SqlAggregateCalculatorTest.cpp
    QueryExecutionService/test/SqlTupleCodecTest.cpp
    QueryExecutionService/test/SqlTupleCodecCharacterTypesTest.cpp
    QueryExecutionService/test/SqlTypeDescriptorTest.cpp
    QueryExecutionService/test/domain/SqlTypeRegistryTest.cpp
    QueryExecutionService/test/domain/SqlIntegerSemanticsTest.cpp
    QueryExecutionService/test/domain/SqlNumericSemanticsTest.cpp
    QueryExecutionService/test/domain/SqlCharacterSemanticsTest.cpp
    QueryExecutionService/test/domain/SqlDateTimeValueTest.cpp
    QueryExecutionService/test/domain/SqlDateTimeSemanticsTest.cpp
    QueryExecutionService/test/domain/SqlDateArithmeticTest.cpp
    QueryExecutionService/test/domain/SqlDateTimeComparisonTest.cpp
    QueryExecutionService/test/domain/SqlIntervalArithmeticTest.cpp
    QueryExecutionService/test/domain/SqlTimeArithmeticTest.cpp
    QueryExecutionService/test/domain/SqlTimeWithTimeZoneArithmeticTest.cpp
    QueryExecutionService/test/domain/SqlTimestampArithmeticTest.cpp
    QueryExecutionService/test/SqlTupleCodec/SqlNumericRowCodecTest.cpp
    QueryExecutionService/test/SqlTupleCodec/LittleEndianEncodingTest.cpp
    QueryExecutionService/test/SqlTupleCodec/LittleEndianDecodingTest.cpp
    QueryExecutionService/test/ExecuteQueryAction/CreatesTableAndReturnsCommandResultTest.cpp
    QueryExecutionService/test/ExecuteQueryAction/InsertsValuesInSchemaOrderTest.cpp
    QueryExecutionService/test/ExecuteQueryAction/SelectStarDecodesRowsTest.cpp
    QueryExecutionService/test/ExecuteQueryAction/SelectProjectionTest.cpp
    QueryExecutionService/test/ExecuteQueryAction/UnionAllTest.cpp
    QueryExecutionService/test/ExecuteQueryAction/UnionTest.cpp
    QueryExecutionService/test/ExecuteQueryAction/CaseWhenTest.cpp
    QueryExecutionService/test/ExecuteQueryAction/IntegerArithmeticTest.cpp
    QueryExecutionService/test/ExecuteQueryAction/TextFunctionsTest.cpp
    QueryExecutionService/test/ExecuteQueryAction/OrderByAliasesTest.cpp
    QueryExecutionService/test/ExecuteQueryAction/SelectDistinctTest.cpp
    QueryExecutionService/test/ExecuteQueryAction/SelectAliasesTest.cpp
    QueryExecutionService/test/ExecuteQueryAction/SelectAggregatesTest.cpp
    QueryExecutionService/test/ExecuteQueryAction/SelectGroupByTest.cpp
    QueryExecutionService/test/ExecuteQueryAction/GroupedAggregateOrderLimitTest.cpp
    QueryExecutionService/test/ExecuteQueryAction/ExecutesInnerJoinProjectionTest.cpp
    QueryExecutionService/test/ExecuteQueryAction/ResolvesInnerJoinColumnsTest.cpp
    QueryExecutionService/test/ExecuteQueryAction/ExecutesInnerJoinTest.cpp
    QueryExecutionService/test/ExecuteQueryAction/ExecutesRightJoinThroughContainerTest.cpp
    QueryExecutionService/test/ExecuteQueryAction/ExecutesRightJoinTest.cpp
    QueryExecutionService/test/ExecuteQueryAction/WhereFilteringTest.cpp
    QueryExecutionService/test/ExecuteQueryAction/ParenthesizedWhereExpressionsTest.cpp
    QueryExecutionService/test/ExecuteQueryAction/ReturnsStructuredParseAndExecutionErrorsTest.cpp
    QueryExecutionService/test/ExecuteQueryAction/ExecutesCreateInsertSelectThroughContainerTest.cpp
    QueryExecutionService/test/ExecuteQueryAction/DateTimeSchemaPersistenceTest.cpp
    QueryExecutionService/test/ExecuteQueryAction/BooleanSchemaAndInsertTest.cpp
    QueryExecutionService/test/ExecuteQueryAction/NullInsertTest.cpp
    QueryExecutionService/test/ExecuteQueryAction/BooleanQueryExecutionTest.cpp
    cli/test/SqlShellCommandTest.cpp
    cli/test/SqlShellAutocompleteTest.cpp
    cli/test/SqlShellResultTableTest.cpp
    cli/SqlShell.cpp
    QueryExecutionService/domain/parser/test/SqlParserStatementTest.cpp
    QueryExecutionService/domain/parser/test/SqlParserBooleanTest.cpp
        QueryExecutionService/test/ExecuteQueryAction/NumericInsertSelectTest.cpp
    QueryExecutionService/test/ExecuteQueryAction/CharacterInsertAssignmentTest.cpp
    QueryExecutionService/test/ExecuteQueryAction/CharacterTypesPersistAcrossRestartTest.cpp
    QueryExecutionService/test/ExecuteQueryAction/NumericAggregateTest.cpp
    QueryExecutionService/domain/parser/test/SqlParserTypeDeclarationTest.cpp
    QueryExecutionService/domain/parser/test/SqlParserDateTimeLiteralTest.cpp
    QueryExecutionService/domain/parser/test/SqlParserWhereTest.cpp
    QueryExecutionService/domain/parser/test/SqlParserSelectClauseTest.cpp
    QueryExecutionService/domain/parser/test/SqlParserAggregateTest.cpp
    QueryExecutionService/domain/parser/test/SqlParserGroupByTest.cpp
    QueryExecutionService/domain/parser/test/SqlParserJoinTest.cpp
    QueryExecutionService/domain/parser/test/SqlParserUnionTest.cpp
    QueryExecutionService/domain/parser/test/SqlParserCaseTest.cpp
    QueryExecutionService/domain/parser/test/SqlParserIntegerExpressionTest.cpp
    QueryExecutionService/domain/parser/test/SqlParserTextFunctionTest.cpp
    CatalogService/test/CatalogActionTestSupport.h
    RdbService/test/CreateCatalogTableAdapter/ConvertsRdbColumnsWhenCreatingCatalogTableTest.cpp
    RdbService/test/GetCatalogTableByNameAdapter/ConvertsCatalogTableToRdbDefinitionTest.cpp
    RdbService/test/UpdateCatalogTableAdapter/PreservesExplicitSpaceMapPageIdWhenUpdatingTest.cpp
    RdbService/test/CreateTableAction/CreatesTableWithAllocatedIdTest.cpp
    RdbService/test/CreateTableAction/RejectsEmptyTableNameBeforeDependenciesTest.cpp
    RdbService/test/CreateTableAction/RejectsEmptySchemaBeforeDependenciesTest.cpp
    RdbService/test/CreateTableAction/RejectsDuplicateColumnNamesBeforeDependenciesTest.cpp
    RdbService/test/CreateTableAction/RejectsEmptyColumnNameBeforeDependenciesTest.cpp
    RdbService/test/CreateTableAction/RejectsZeroSizedVarcharBeforeDependenciesTest.cpp
    RdbService/test/GetTableDefinitionAction/ReturnsDefinitionForExistingTableTest.cpp
    RdbService/test/GetTableDefinitionAction/RejectsEmptyTableNameBeforeDependenciesTest.cpp
    RdbService/test/GetTableDefinitionAction/PropagatesLookupFailureTest.cpp
    RdbService/test/SelectAllRowsAction/SelectAllRowsActionTestSupport.h
    RdbService/test/SelectAllRowsAction/ReturnsRowsAcrossAllTablePagesTest.cpp
    RdbService/test/SelectAllRowsAction/ReturnsEmptyForTableWithoutSpaceMapRootTest.cpp
    RdbService/test/SelectAllRowsAction/RejectsEmptyTableNameBeforeDependenciesTest.cpp
    RdbService/test/SelectAllRowsAction/PropagatesPageEnumerationFailureTest.cpp
    RdbService/test/InsertRowAction/RejectsEmptyTableNameBeforeDependenciesTest.cpp
    RdbService/test/InsertRowAction/CreatesSpaceMapRootForFirstInsertedRowTest.cpp
    RdbService/test/InsertRowAction/UsesExistingSpaceMapRootTest.cpp
    RdbService/test/InsertRowAction/PropagatesPageDiscoveryFailureTest.cpp
    RdbService/test/InsertRowAction/PersistsNewSpaceMapRootBeforePageDiscoveryTest.cpp
    RdbService/test/InsertRowAction/RejectsTupleTooLargeForPageBeforeDependenciesTest.cpp
    RdbService/test/InsertRowAction/ReturnsCommittedLocationWhenSpaceMapUpdateFailsTest.cpp
    RdbService/test/CreateSpaceMapPageAdapter/DelegatesPageCreationTest.cpp
    RdbService/test/FindPageWithSpaceAdapter/DelegatesPageDiscoveryTest.cpp
    RdbService/test/GetTablePagesAdapter/DelegatesTablePageEnumerationTest.cpp
    RdbService/test/CreateTuplePageAdapter/DelegatesTuplePageCreationTest.cpp
    RdbService/test/CreateTupleAdapter/DelegatesTupleInsertionTest.cpp
    RdbService/test/CalculateRequiredSpaceAdapter/DelegatesRequiredSpaceCalculationTest.cpp
    RdbService/test/UpdateFreeSpaceAdapter/DelegatesFreeSpaceUpdateTest.cpp
    RdbService/test/InsertRowAction/UpdatesSpaceMapFreeSpaceAfterSuccessfulInsertTest.cpp
    RdbService/test/GetTupleAdapter/DelegatesTupleLookupTest.cpp
    RdbService/test/GetAllTuplesAdapter/DelegatesTupleScanTest.cpp
    CatalogService/test/CreateRootCatalogPageAction/CreatesWritesAndUnpinsRootPageTest.cpp
    CatalogService/test/CreateRootCatalogPageAction/PropagatesAllocationFailureWithoutPinningTest.cpp
    CatalogService/test/CreateRootCatalogPageAction/UnpinsAllocatedPageWhenWriteFailsTest.cpp
    CatalogService/test/CreateTableAction/CreatesTableOnNewPageWhenTailHasNoSpaceTest.cpp
    CatalogService/test/CreateTableAction/CreatesTableWithSchemaTest.cpp
    CatalogService/test/CreateTableAction/PropagatesFetchFailureWithoutLeakingPinsTest.cpp
    CatalogService/test/CreateTableAction/RejectsCyclicCatalogChainWithoutLeakingPinsTest.cpp
    CatalogService/test/CreateTableAction/RejectsDuplicateTableNameTest.cpp
    CatalogService/test/CreateTableAction/RejectsEmptyTableNameTest.cpp
    CatalogService/test/CreateTableAction/ReleasesTailPageWhenAllocationFailsTest.cpp
    CatalogService/test/CreateTableAction/UnpinsPageWhenTableWriteFailsTest.cpp
    CatalogService/test/DropTableAction/PropagatesFetchFailureWithoutPinningTest.cpp
    CatalogService/test/DropTableAction/RejectsCyclicCatalogChainWithoutLeakingPinsTest.cpp
    CatalogService/test/DropTableAction/RemovesMatchingTableAndPersistsPageTest.cpp
    CatalogService/test/DropTableAction/ThrowsWhenTableDoesNotExistTest.cpp
    CatalogService/test/DropTableAction/UnpinsPageWhenWriteFailsTest.cpp
    CatalogService/test/GetTableAction/FindsTableOnLaterCatalogPageTest.cpp
    CatalogService/test/GetTableAction/PropagatesFetchFailureWithoutPinningTest.cpp
    CatalogService/test/GetTableAction/RejectsCyclicCatalogChainWithoutLeakingPinsTest.cpp
    CatalogService/test/GetTableAction/ReturnsTableByIdAndUnpinsPageTest.cpp
    CatalogService/test/GetTableAction/ThrowsWhenTableIdIsMissingTest.cpp
    CatalogService/test/GetTableByNameAction/FindsTableOnLaterCatalogPageTest.cpp
    CatalogService/test/GetTableByNameAction/PropagatesFetchFailureWithoutPinningTest.cpp
    CatalogService/test/GetTableByNameAction/RejectsCyclicCatalogChainWithoutLeakingPinsTest.cpp
    CatalogService/test/GetTableByNameAction/RejectsEmptyNameTest.cpp
    CatalogService/test/GetTableByNameAction/ReturnsTableByNameAndUnpinsPageTest.cpp
    CatalogService/test/GetTableByNameAction/ThrowsWhenNameIsUnknownTest.cpp
    CatalogService/test/UpdateTableAction/PropagatesFetchFailureWithoutPinningTest.cpp
    CatalogService/test/UpdateTableAction/RejectsCyclicCatalogChainWithoutLeakingPinsTest.cpp
    CatalogService/test/UpdateTableAction/RejectsEmptyTableNameTest.cpp
    CatalogService/test/UpdateTableAction/RejectsNameUsedByDifferentTableOnAnotherPageTest.cpp
    CatalogService/test/UpdateTableAction/RelocatesGrowingTableWhenOriginalPageHasNoSpaceTest.cpp
    CatalogService/test/UpdateTableAction/PreservesOriginalTableWhenRelocationAllocationFailsTest.cpp
    CatalogService/test/UpdateTableAction/PreservesOriginalTableWhenRelocationWriteFailsTest.cpp
    CatalogService/test/UpdateTableAction/ThrowsWhenTableDoesNotExistTest.cpp
    CatalogService/test/UpdateTableAction/UnpinsPageWhenWriteFailsTest.cpp
    CatalogService/test/UpdateTableAction/UpdatesExistingTableAndPersistsPageTest.cpp
)

# Socket integration tests launch the built server executable as a child process.
add_dependencies(tests unidb)

target_link_libraries(tests
    PRIVATE
    unidb_core
    GTest::gtest
    GTest::gtest_main
)

enable_testing()
include(GoogleTest)
gtest_discover_tests(tests
    WORKING_DIRECTORY "$<TARGET_FILE_DIR:unidb>"
)

# Keep warning checks enabled for production code, the CLI, and test code.
# Treat every enabled compiler warning as an error so CI cannot introduce
# warning regressions silently.
unidb_enable_strict_warnings(unidb_core)
unidb_enable_strict_warnings(unidb)
unidb_enable_strict_warnings(tests)
