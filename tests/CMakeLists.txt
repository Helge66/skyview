# Unit-Tests (Qt Test) — siehe specs/tech-stack.md "Test und Validierung".
# Ausführung lokal und in der CI über CTest; GUI-Tests laufen offscreen.
set(SKYVIEW_TESTS
  tst_fitsloader
  tst_mainwindow
  tst_errordialog
  tst_imageio
  tst_imageview
  tst_mtfstretch
  tst_histogram
  tst_hqmode
  tst_history
  tst_filepanel
  tst_debayerinfo
  tst_debayer
  tst_mcpserver
)
foreach(T IN LISTS SKYVIEW_TESTS)
  add_executable(${T} ${T}.cpp)
  target_link_libraries(${T} PRIVATE skyview_core Qt6::Test)
  # Testdaten-Pfad für MCP-Tests (AG4/AG5 öffnen testdata/linear-rgb-32f.fit)
  target_compile_definitions(${T} PRIVATE SKYVIEW_TESTDATA_DIR=\"${CMAKE_CURRENT_SOURCE_DIR}/../testdata\")
  # Absoluter Pfad zu manual.md (QFINDTESTDATA sucht nur im CWD, nicht im Source-Tree)
  target_compile_definitions(${T} PRIVATE SKYVIEW_MANUAL_PATH=\"${CMAKE_CURRENT_SOURCE_DIR}/../manual.md\")
  add_test(NAME ${T} COMMAND ${T})
  # Jeder Test bekommt ein eigenes XDG_CONFIG_HOME: Die GUI-Tests teilen sich
  # sonst eine QSettings-Datei (org/app "skyview-test") — bei parallelem
  # `ctest -j` (z. B. packaging-lin/build-deb.sh) Race auf der Settings-Datei,
  # Dadurch intermittierende Failures (tst_mainwindow/toolBarToggles).
  set_tests_properties(${T} PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen;XDG_CONFIG_HOME=${CMAKE_CURRENT_BINARY_DIR}/test-config/${T}")
  if(WIN32)
    set_tests_properties(${T} PROPERTIES
      ENVIRONMENT_MODIFICATION
        "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>;PATH=path_list_prepend:${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/bin")
  endif()
endforeach()
