include("${CMAKE_CURRENT_LIST_DIR}/rule.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/file.cmake")

set(Environmental_Data_Monitor_default_library_list )

set(OUTPUT_SUFFIX elf)
# Handle files with suffix (s|as|asm|AS|ASM|As|aS|Asm), for group default-XC8
if(Environmental_Data_Monitor_default_default_XC8_FILE_TYPE_assemble)
add_library(Environmental_Data_Monitor_default_default_XC8_assemble OBJECT ${Environmental_Data_Monitor_default_default_XC8_FILE_TYPE_assemble})
    Environmental_Data_Monitor_default_default_XC8_assemble_rule(Environmental_Data_Monitor_default_default_XC8_assemble)
    list(APPEND Environmental_Data_Monitor_default_library_list "$<TARGET_OBJECTS:Environmental_Data_Monitor_default_default_XC8_assemble>")

endif()

# Handle files with suffix S, for group default-XC8
if(Environmental_Data_Monitor_default_default_XC8_FILE_TYPE_assemblePreprocess)
add_library(Environmental_Data_Monitor_default_default_XC8_assemblePreprocess OBJECT ${Environmental_Data_Monitor_default_default_XC8_FILE_TYPE_assemblePreprocess})
    Environmental_Data_Monitor_default_default_XC8_assemblePreprocess_rule(Environmental_Data_Monitor_default_default_XC8_assemblePreprocess)
    list(APPEND Environmental_Data_Monitor_default_library_list "$<TARGET_OBJECTS:Environmental_Data_Monitor_default_default_XC8_assemblePreprocess>")

endif()

# Handle files with suffix [cC], for group default-XC8
if(Environmental_Data_Monitor_default_default_XC8_FILE_TYPE_compile)
add_library(Environmental_Data_Monitor_default_default_XC8_compile OBJECT ${Environmental_Data_Monitor_default_default_XC8_FILE_TYPE_compile})
    Environmental_Data_Monitor_default_default_XC8_compile_rule(Environmental_Data_Monitor_default_default_XC8_compile)
    list(APPEND Environmental_Data_Monitor_default_library_list "$<TARGET_OBJECTS:Environmental_Data_Monitor_default_default_XC8_compile>")

endif()


# Main target for this project
add_executable(Environmental_Data_Monitor_default_image_Io9PUcOR ${Environmental_Data_Monitor_default_library_list})

set_target_properties(Environmental_Data_Monitor_default_image_Io9PUcOR PROPERTIES
    OUTPUT_NAME "default"
    SUFFIX ".elf"
    ADDITIONAL_CLEAN_FILES "${output_extensions}"
    RUNTIME_OUTPUT_DIRECTORY "${Environmental_Data_Monitor_default_output_dir}")
target_link_libraries(Environmental_Data_Monitor_default_image_Io9PUcOR PRIVATE ${Environmental_Data_Monitor_default_default_XC8_FILE_TYPE_link})
# Add the link options from the rule file.
Environmental_Data_Monitor_default_link_rule( Environmental_Data_Monitor_default_image_Io9PUcOR)



