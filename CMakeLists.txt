add_subdirectory(firmware/display-themes)
add_subdirectory(firmware/codex)
add_subdirectory(scanner)

if(CONFIG_ZMK_KEY_STATS)
  target_include_directories(app PRIVATE include)
  target_sources(app PRIVATE src/key_stats.c)
endif()
add_subdirectory(modules/zmk-feature-runtime-macro)
