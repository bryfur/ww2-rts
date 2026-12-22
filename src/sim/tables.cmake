# Puts the battle's tables, data/oob/{weapons,vehicles,company_types}.tsv, into the program as text: src/sim opens no files,
# and there is no second copy of the numbers to keep.   cmake -DOUT=tables.h -DDIR=data/oob -P tables.cmake
set(all "// Made from ${DIR} by src/sim/tables.cmake.\n#pragma once\n")
foreach(name weapons vehicles company_types)
  file(READ ${DIR}/${name}.tsv text)
  string(APPEND all "static const char* const k_${name} = R\"~tsv~(${text})~tsv~\";\n")
endforeach()
file(WRITE ${OUT} "${all}")
