
target_include_directories(esmDumper PRIVATE include)
target_include_directories(esmRetort PRIVATE include)
target_include_directories(esmAlembic PRIVATE include)

set(SOURCES
    RecordCommon.cpp
    Record.cpp
    RecordHeader.cpp
    RecordGeneral.cpp
)

target_sources(esmDumper PRIVATE ${SOURCES})
target_sources(esmRetort PRIVATE ${SOURCES})
target_sources(esmAlembic PRIVATE ${SOURCES})
