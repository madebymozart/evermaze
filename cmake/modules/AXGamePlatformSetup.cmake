if(APPLE)
  set_target_properties(${APP_NAME} PROPERTIES RESOURCE "${APP_UI_RES}")
  set_xcode_property(${APP_NAME} INSTALL_PATH "\$(LOCAL_APPS_DIR)")
  set_xcode_property(${APP_NAME} PRODUCT_BUNDLE_IDENTIFIER "com.mz3games.evermaze")
  set_xcode_property(${APP_NAME} PRODUCT_NAME "Evermaze")

  if(MACOSX)
    set_xcode_property(${APP_NAME} MACOSX_DEPLOYMENT_TARGET "13.0")
    set_xcode_property(${APP_NAME} ARCHS "arm64")
    set_target_properties(${APP_NAME} PROPERTIES MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/proj.ios_mac/mac/Info.plist")
  elseif(TVOS)
    set_target_properties(${APP_NAME} PROPERTIES MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/proj.ios_mac/ios/targets/tvos/Info.plist")
    set_xcode_property(${APP_NAME} ASSETCATALOG_COMPILER_APPICON_NAME "Brand Assets")
  elseif(IOS)
    set_xcode_property(${APP_NAME} IPHONEOS_DEPLOYMENT_TARGET "15.0")
    set_target_properties(${APP_NAME} PROPERTIES MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/proj.ios_mac/ios/targets/ios/Info.plist")
    set_xcode_property(${APP_NAME} ASSETCATALOG_COMPILER_APPICON_NAME "AppIcon")
    set_xcode_property(${APP_NAME} TARGETED_DEVICE_FAMILY "1,2")
  endif()

# For code-signing, set the DEVELOPMENT_TEAM:
# set_xcode_property(${APP_NAME} DEVELOPMENT_TEAM "GRLXXXX2K9")
elseif(WINDOWS)
  # config quick starter batch script run.bat for windows
  if(WIN32)
    file(RELATIVE_PATH CMAKE_BUILD_RELATIVE_DIR "${CMAKE_CURRENT_SOURCE_DIR}" "${PROJECT_BINARY_DIR}")
    configure_file("${CMAKE_CURRENT_SOURCE_DIR}/run.bat.in" "${CMAKE_CURRENT_SOURCE_DIR}/run.bat" @ONLY)
  endif()

  if(NOT _AX_USE_PREBUILT)
    ax_sync_target_dlls(${APP_NAME})
  endif()
endif()

if(MACOSX AND NOT XCODE)
  function(evermaze_bundle_openal target_name)
    add_custom_command(
      TARGET ${target_name}
      POST_BUILD
      COMMAND
        ${CMAKE_COMMAND} -E make_directory
        "$<TARGET_BUNDLE_DIR:${target_name}>/Contents/Frameworks"
      COMMAND
        ${CMAKE_COMMAND} -E copy_directory
        "${PROJECT_BINARY_DIR}/engine/3rdparty/openal/soft_oal.framework"
        "$<TARGET_BUNDLE_DIR:${target_name}>/Contents/Frameworks/soft_oal.framework"
      VERBATIM
    )
  endfunction()

  evermaze_bundle_openal(${APP_NAME})
  if(_AX_TESTS)
    evermaze_bundle_openal(${TEST_TARGET_NAME})
  endif()
endif()

if (_AX_TESTS)
  if(MACOSX)
    set_target_properties(${TEST_TARGET_NAME} PROPERTIES RESOURCE "${APP_UI_RES}")
    set_xcode_property(${TEST_TARGET_NAME} INSTALL_PATH "\$(LOCAL_APPS_DIR)")
    set_xcode_property(${TEST_TARGET_NAME} PRODUCT_BUNDLE_IDENTIFIER "com.mz3games.evermaze-test")
    set_target_properties(${TEST_TARGET_NAME} PROPERTIES MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/proj.ios_mac/mac/Info.plist")

    # For code-signing, set the DEVELOPMENT_TEAM:
    # set_xcode_property(${TEST_TARGET_NAME} DEVELOPMENT_TEAM "GRLXXXX2K9")
  elseif(WINDOWS)
    if(NOT _AX_USE_PREBUILT)
      ax_sync_target_dlls(${TEST_TARGET_NAME})
    endif()
  endif()
endif()
