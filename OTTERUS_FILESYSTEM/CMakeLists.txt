add_library(OTTERUS_FILESYSTEM STATIC
    # Dialogs
    include/OtterusFileSystem/Dialogs/FileDialog.h
    src/FileDialog.cpp

    # Serializers
    include/OtterusFileSystem/Serializers/JSONSerializer.h
    include/OtterusFileSystem/Serializers/JSONSerializer.inl
    include/OtterusFileSystem/Serializers/JSONDeserializer.h
    include/OtterusFileSystem/Serializers/MetaSerializer.h
    src/JSONSerializer.cpp
    src/JSONDeserializer.cpp
    src/MetaSerializer.cpp

    # Utilities
    include/OtterusFileSystem/Utilities/PathUtilities.h
    src/PathUtilities.cpp
)

target_include_directories(OTTERUS_FILESYSTEM PUBLIC 
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

target_link_libraries(OTTERUS_FILESYSTEM
    PUBLIC
        OTTERUS_UTILITIES
        RapidJSON
    PRIVATE
        OTTERUS_LOGGER
        tinyfiledialogs
)
