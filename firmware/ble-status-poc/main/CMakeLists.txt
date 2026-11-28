if(CONFIG_QC_MODULE_SIMULATOR)
    set(control_source "module_simulator.c")
elseif(CONFIG_QC_V3_PCB)
    set(control_source "v3/app_main.cpp")
else()
    set(control_source "app_main.cpp")
endif()
idf_component_register(SRCS "${control_source}" "ble_status.c"
    INCLUDE_DIRS "." "../../../docs/validation/flywire-bench-20261123/firmware/main"
    PRIV_REQUIRES esp_driver_gpio esp_timer bt nvs_flash esp_hw_support)
