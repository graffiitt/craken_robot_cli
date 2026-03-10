cmake_minimum_required(VERSION 4.0.2)
project(grpc_service)

set(protobuf_MODULE_COMPATIBLE TRUE)
set(_PROTOBUF_LIBPROTOBUF protobuf::libprotobuf)
set(_REFLECTION gRPC::grpc++_reflection)
set(_GRPC_GRPCPP gRPC::grpc++)

set(Protobuf_ROOT "/opt/homebrew/opt/protobuf@33")
find_package(Protobuf CONFIG REQUIRED)
find_package(gRPC CONFIG REQUIRED)
find_program(_PROTOBUF_PROTOC protoc)
find_package(Threads)
if (CMAKE_CROSSCOMPILING)
    find_program(_GRPC_CPP_PLUGIN_EXECUTABLE grpc_cpp_plugin)
else ()
    set(_GRPC_CPP_PLUGIN_EXECUTABLE $<TARGET_FILE:gRPC::grpc_cpp_plugin>)
endif ()

message(STATUS "Using protobuf ${Protobuf_VERSION}")
message(STATUS "Using gRPC ${gRPC_VERSION}")

set(
    PROTO_FILES
        proto/api_craken.proto
)

add_library(
    ${PROJECT_NAME} STATIC
    ${PROTO_FILES}
)

target_link_libraries(
    ${PROJECT_NAME} 
        PUBLIC
            protobuf::libprotobuf
            gRPC::grpc
            absl::check
            absl::flags
            absl::flags_parse
            absl::log
            absl::log_initialize
            ${_REFLECTION}
            ${_GRPC_GRPCPP}
            ${_PROTOBUF_LIBPROTOBUF}
)
target_include_directories(
    ${PROJECT_NAME}  PUBLIC ${CMAKE_CURRENT_BINARY_DIR} 
)

get_target_property(grpc_cpp_plugin_location gRPC::grpc_cpp_plugin LOCATION)
protobuf_generate(TARGET ${PROJECT_NAME}  LANGUAGE cpp)
protobuf_generate(TARGET ${PROJECT_NAME}  LANGUAGE grpc GENERATE_EXTENSIONS .grpc.pb.h .grpc.pb.cc PLUGIN "protoc-gen-grpc=${grpc_cpp_plugin_location}")