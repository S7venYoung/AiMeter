if(CONFIG_ZMK_AIMETER_CODEX)
  target_include_directories(app PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src)
  target_sources(app PRIVATE src/codex_data.c src/codex_theme.c)
endif()
