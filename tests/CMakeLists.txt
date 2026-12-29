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
)
foreach(T IN LISTS SKYVIEW_TESTS)
  add_executable(${T} ${T}.cpp)
  target_link_libraries(${T} PRIVATE skyview_core Qt6::Test)
  add_test(NAME ${T} COMMAND ${T})
  set_tests_properties(${T} PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
  if(WIN32)
    set_tests_properties(${T} PROPERTIES
      ENVIRONMENT_MODIFICATION
        "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>;PATH=path_list_prepend:${VCPKG_INSTALLED_DIR}/${VCPKG_TARGET_TRIPLET}/bin")
  endif()
endforeach()
