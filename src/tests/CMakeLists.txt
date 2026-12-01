# Unit tests
add_subdirectory(units)

if(NOT MSVC)
  # Testing apps
  set(APP_TESTS
      logger
      dropout
      prod
      cli
      pooling
      sentencepiece_norm
  )

  foreach(test ${APP_TESTS})
    add_executable("test_${test}" "${test}.cpp")

    if(CUDA_FOUND)
      target_link_libraries("test_${test}" ${EXT_LIBS} marian ${EXT_LIBS} marian_cuda ${EXT_LIBS})
    else(CUDA_FOUND)
      target_link_libraries("test_${test}" marian ${EXT_LIBS})
    endif(CUDA_FOUND)

    set_target_properties("test_${test}" PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}")
  endforeach(test)
endif(NOT MSVC)

# marian-conv, and `marian convert` through the dispatcher, must install Marian's
# error handlers before createLoggers(). Not on MSVC, where the abort() that
# Marian's handler ends in can stop ctest at an error-reporting dialog.
if(NOT MSVC AND TARGET marian_conv AND TARGET marian_train)
  add_test(NAME conv_error_handlers
           COMMAND ${CMAKE_COMMAND} -DMARIAN=$<TARGET_FILE:marian_conv>
                   -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}
                   -P ${CMAKE_CURRENT_SOURCE_DIR}/conv_error_handlers.cmake)
  add_test(NAME conv_error_handlers_dispatcher
           COMMAND ${CMAKE_COMMAND} -DMARIAN=$<TARGET_FILE:marian_train> -DSUBCOMMAND=convert
                   -DWORK_DIR=${CMAKE_CURRENT_BINARY_DIR}
                   -P ${CMAKE_CURRENT_SOURCE_DIR}/conv_error_handlers.cmake)
endif()
