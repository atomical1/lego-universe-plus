set(DGAMETEST_SOURCES
	"GameDependencies.cpp"
)

add_subdirectory(dComponentsTests)
list(APPEND DGAMETEST_SOURCES ${DCOMPONENTS_TESTS})

add_subdirectory(dGameMessagesTests)
list(APPEND DGAMETEST_SOURCES ${DGAMEMESSAGES_TESTS})

add_subdirectory(dZoneManagerTests)
list(APPEND DGAMETEST_SOURCES ${DZONEMANAGER_TESTS})

file(COPY ${GAMEMESSAGE_TESTBITSTREAMS} DESTINATION ${CMAKE_CURRENT_BINARY_DIR})
file(COPY ${COMPONENT_TEST_DATA} DESTINATION ${CMAKE_CURRENT_BINARY_DIR})

# Add the executable.  Remember to add all tests above this!
add_executable(dGameTests ${DGAMETEST_SOURCES})

if(APPLE)
	add_custom_target(dGameTestsLink
		${CMAKE_COMMAND} -E copy $<TARGET_FILE:MariaDB::ConnCpp> ${CMAKE_CURRENT_BINARY_DIR})

	add_dependencies(dGameTests dGameTestsLink)
endif()

target_link_libraries(dGameTests ${COMMON_LIBRARIES} GTest::gtest_main
	dGame dScripts dPhysics Detour Recast tinyxml2 dWorldServer dZoneManager dChatFilter dNavigation)

# Discover the tests
gtest_discover_tests(dGameTests)

# A minimal target for save compatibility checks without the client or CDClient.
add_executable(PlusCheckpointTests
	"CheckpointTests.cpp"
	"${PROJECT_SOURCE_DIR}/dGame/dPlus/Checkpoints.cpp")
target_include_directories(PlusCheckpointTests PRIVATE "${PROJECT_SOURCE_DIR}/dGame/dPlus")
target_link_libraries(PlusCheckpointTests PRIVATE tinyxml2)
add_test(NAME Plus.Checkpoints COMMAND PlusCheckpointTests
	"${CMAKE_CURRENT_SOURCE_DIR}/dComponentsTests/TestData/test_xml_data.xml")
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/freight-test.ini" "plus_freight_checkpoints=1\n")

add_executable(PlusTravelTests
	"TravelTests.cpp"
	"${PROJECT_SOURCE_DIR}/dGame/dPlus/Checkpoints.cpp"
	"${PROJECT_SOURCE_DIR}/dGame/dPlus/Travel.cpp")
target_include_directories(PlusTravelTests PRIVATE "${PROJECT_SOURCE_DIR}/dGame/dPlus")
target_link_libraries(PlusTravelTests PRIVATE tinyxml2)
add_test(NAME Plus.Travel COMMAND PlusTravelTests)

add_executable(PlusCombatTests "CombatTests.cpp" "${PROJECT_SOURCE_DIR}/dGame/dPlus/Combat.cpp")
target_include_directories(PlusCombatTests PRIVATE "${PROJECT_SOURCE_DIR}/dGame/dPlus")
add_test(NAME Plus.Combat COMMAND PlusCombatTests)

add_executable(PlusRewardTests "RewardTests.cpp"
	"${PROJECT_SOURCE_DIR}/dGame/dPlus/Rewards.cpp"
	"${PROJECT_SOURCE_DIR}/dGame/dPlus/Checkpoints.cpp")
target_include_directories(PlusRewardTests PRIVATE "${PROJECT_SOURCE_DIR}/dGame/dPlus")
target_link_libraries(PlusRewardTests PRIVATE tinyxml2)
add_test(NAME Plus.Rewards COMMAND PlusRewardTests)

# Isolated encounter tests with no dependency on the client.
set(PLUS_DIR "${PROJECT_SOURCE_DIR}/dGame/dPlus")
foreach(room Gardens Cargo Finales)
	add_executable(Plus${room}Tests "${room}Tests.cpp" "${PLUS_DIR}/${room}.cpp")
	target_include_directories(Plus${room}Tests PRIVATE "${PLUS_DIR}")
	target_link_libraries(Plus${room}Tests PRIVATE tinyxml2)
	add_test(NAME Plus.${room} COMMAND Plus${room}Tests)
endforeach()
