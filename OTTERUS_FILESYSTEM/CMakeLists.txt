add_library(OTTERUS_FILESYSTEM STATIC
    # Dialogs
    include/OtterusFileSystem/Dialogs/FileDialog.h
    src/FileDialog.cpp

    # Serializers
    include/OtterusFileSystem/Serializers/JSONSerializer.h
    include/OtterusFileSystem/Serializers/JSONSerializer.inl
    include/OtterusFileSystem/Serializers/MetaSerializer.h
    src/JSONSerializer.cpp
    src/MetaSerializer.cpp
)

target_include_directories(OTTERUS_FILESYSTEM PUBLIC 
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_link_libraries(OTTERUS_FILESYSTEM
    PUBLIC
        OTTERUS_UTILITIES
    PRIVATE
        OTTERUS_LOGGER
        tinyfiledialogs
        RapidJSON
)
