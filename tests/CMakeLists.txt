function(qdebi_add_test TARGET_NAME SOURCE_FILE)
    add_executable(${TARGET_NAME} ${SOURCE_FILE})
    target_link_libraries(${TARGET_NAME}
        PRIVATE
            qdebi_core
            Qt6::Test
    )
    add_test(NAME ${TARGET_NAME} COMMAND ${TARGET_NAME})
    set_tests_properties(${TARGET_NAME} PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )
endfunction()

qdebi_add_test(TestAppInfo TestAppInfo.cpp)
qdebi_add_test(TestControlFileParser TestControlFileParser.cpp)
qdebi_add_test(TestDebArchiveReader TestDebArchiveReader.cpp)
qdebi_add_test(TestAptOutputParser TestAptOutputParser.cpp)
qdebi_add_test(TestPackageController TestPackageController.cpp)
