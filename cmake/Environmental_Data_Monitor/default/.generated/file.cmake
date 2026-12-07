# The following variables contains the files used by the different stages of the build process.
set(Environmental_Data_Monitor_default_default_XC8_FILE_TYPE_assemble)
set_source_files_properties(${Environmental_Data_Monitor_default_default_XC8_FILE_TYPE_assemble} PROPERTIES LANGUAGE ASM)

# For assembly files, add "." to the include path for each file so that .include with a relative path works
foreach(source_file ${Environmental_Data_Monitor_default_default_XC8_FILE_TYPE_assemble})
        set_source_files_properties(${source_file} PROPERTIES INCLUDE_DIRECTORIES "$<PATH:NORMAL_PATH,$<PATH:REMOVE_FILENAME,${source_file}>>")
endforeach()

set(Environmental_Data_Monitor_default_default_XC8_FILE_TYPE_assemblePreprocess)
set_source_files_properties(${Environmental_Data_Monitor_default_default_XC8_FILE_TYPE_assemblePreprocess} PROPERTIES LANGUAGE ASM)

# For assembly files, add "." to the include path for each file so that .include with a relative path works
foreach(source_file ${Environmental_Data_Monitor_default_default_XC8_FILE_TYPE_assemblePreprocess})
        set_source_files_properties(${source_file} PROPERTIES INCLUDE_DIRECTORIES "$<PATH:NORMAL_PATH,$<PATH:REMOVE_FILENAME,${source_file}>>")
endforeach()

set(Environmental_Data_Monitor_default_default_XC8_FILE_TYPE_compile
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../adc.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../calibration.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../csv_logger.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../datetime.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../dht11.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../diskio.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../eeprom.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../ff.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../file_manager.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../gpio.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../logger.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../main.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../ph_sensor.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../sd_card.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../soil_sensor.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../spi.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../system.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../timer.c"
    "${CMAKE_CURRENT_SOURCE_DIR}/../../../uart.c")
set_source_files_properties(${Environmental_Data_Monitor_default_default_XC8_FILE_TYPE_compile} PROPERTIES LANGUAGE C)
set(Environmental_Data_Monitor_default_default_XC8_FILE_TYPE_link)
set(Environmental_Data_Monitor_default_image_name "default.elf")
set(Environmental_Data_Monitor_default_image_base_name "default")

# The output directory of the final image.
set(Environmental_Data_Monitor_default_output_dir "${CMAKE_CURRENT_SOURCE_DIR}/../../../out/Environmental_Data_Monitor")

# The full path to the final image.
set(Environmental_Data_Monitor_default_full_path_to_image ${Environmental_Data_Monitor_default_output_dir}/${Environmental_Data_Monitor_default_image_name})

# Potential output file extensions
set(output_extensions
    .hex
    .hxl
    .mum
    .o
    .sdb
    .sym
    .cmf)
list(TRANSFORM output_extensions PREPEND "${Environmental_Data_Monitor_default_output_dir}/${Environmental_Data_Monitor_default_image_base_name}")
