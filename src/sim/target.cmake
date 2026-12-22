# What the library sim needs besides its sources, for the native build and the browser's.
set(TABLES ${CMAKE_BINARY_DIR}/tables)          # its weapons, vehicles and companies, from data/oob into the program
add_custom_command(OUTPUT ${TABLES}/tables.h COMMAND ${CMAKE_COMMAND} -DOUT=${TABLES}/tables.h -DDIR=${CMAKE_SOURCE_DIR}/data/oob -P ${CMAKE_SOURCE_DIR}/src/sim/tables.cmake
  DEPENDS data/oob/weapons.tsv data/oob/vehicles.tsv data/oob/company_types.tsv src/sim/tables.cmake VERBATIM)
target_sources(sim PRIVATE ${TABLES}/tables.h)
target_include_directories(sim PRIVATE ${TABLES})
