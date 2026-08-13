include(third_part)
set(PROTOBUF_SOURCE_DIR ${CMAKE_SOURCE_DIR}/third_part/protobuf-3.11.2)
set(PROTOBUF_BINARY_DIR ${CMAKE_BINARY_DIR}/third_part/protobuf-3.11.2)

ImportThirdProject(protobuf-3.11.2 ${PROTOBUF_SOURCE_DIR}/cmake ${CMAKE_BINARY_DIR}
CMAKE_CACHE_ARGS
  -Dprotobuf_BUILD_TESTS:BOOL=OFF
  -Dprotobuf_BUILD_EXAMPLES:BOOL=OFF
  -Dprotobuf_BUILD_CONFORMANCE:BOOL=OFF
)

ImportThirdTargets(protobuf-3.11.2 libprotobuf)
ImportThirdTargets(protobuf-3.11.2 protoc)
