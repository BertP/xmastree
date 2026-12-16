# .env lesen (nicht im Repo, Vorlage .env.example) und als Header mit Standardwerten erzeugen.
idf_build_get_property(proj_dir PROJECT_DIR)
set(ENV_FILE "${proj_dir}/.env")

function(env_get key out)
    set(val "")
    if(EXISTS "${ENV_FILE}")
        file(READ "${ENV_FILE}" content)
        string(REGEX MATCH "(^|\n)[ \t]*${key}=([^\r\n]*)" m "${content}")
        if(m)
            set(val "${CMAKE_MATCH_2}")
            string(STRIP "${val}" val)
            if(val MATCHES "^\"(.*)\"$")
                set(val "${CMAKE_MATCH_1}")
            endif()
        endif()
    endif()
    # fuer C-Stringliteral escapen
    string(REPLACE "\\" "\\\\" val "${val}")
    string(REPLACE "\"" "\\\"" val "${val}")
    set(${out} "${val}" PARENT_SCOPE)
endfunction()

env_get(WIFI_SSID env_ssid)
env_get(WIFI_PASS env_pass)
env_get(HOSTNAME env_host)
env_get(OTA_PIN env_pin)
if(env_host STREQUAL "")
    set(env_host "xmastree")
endif()

if(NOT EXISTS "${ENV_FILE}")
    # leere .env anlegen, damit CMake sie beobachten kann und bei spaeterem Ausfuellen automatisch neu konfiguriert
    message(STATUS "xmastree: keine .env gefunden, lege eine leere an (Vorlage: .env.example). Ohne SSID startet die Firmware ohne WLAN.")
    file(WRITE "${ENV_FILE}" "# xmastree: Werte eintragen, Vorlage siehe .env.example. Diese Datei nicht einchecken.\n")
endif()
if(NOT CMAKE_BUILD_EARLY_EXPANSION)
    set_property(DIRECTORY "${proj_dir}" APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${ENV_FILE}")
endif()

set(gen_dir "${CMAKE_CURRENT_BINARY_DIR}/gen")
file(MAKE_DIRECTORY "${gen_dir}")
file(WRITE "${gen_dir}/env_config.h"
"// Erzeugt aus .env, nicht einchecken, nicht von Hand aendern.
#pragma once
#define ENV_WIFI_SSID \"${env_ssid}\"
#define ENV_WIFI_PASS \"${env_pass}\"
#define ENV_HOSTNAME \"${env_host}\"
#define ENV_OTA_PIN \"${env_pin}\"
")

idf_component_register(SRCS "main.cpp" "tree_anim.cpp" "fire_anim.cpp" "settings.cpp" "wifi.cpp" "web.cpp" "serial_cmd.cpp"
                       REQUIRES eely-smart-matrix esp_timer esp_wifi esp_netif esp_event nvs_flash
                                esp_http_server app_update esp_app_format driver
                       INCLUDE_DIRS "." "${gen_dir}"
                       EMBED_TXTFILES "web/index.html")
