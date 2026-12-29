cmake_minimum_required(VERSION 3.14.0)
project(interrupt VERSION 2.1.0)

include(cmake/sfdc.cmake)

sfdc(sfd/interrupt.sfd)

target_include_directories(interrupt INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)

# no install for interrupt.library itself, it goes to ROM
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/sfd DESTINATION Developer)
install(DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}/include DESTINATION Developer)
install(DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/include DESTINATION Developer)
