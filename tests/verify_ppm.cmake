if(NOT DEFINED PPM)
  message(FATAL_ERROR "PPM variable is required")
endif()

if(NOT EXISTS "${PPM}")
  message(FATAL_ERROR "expected output image '${PPM}' was not created")
endif()

file(SIZE "${PPM}" size)
if(size LESS 100)
  message(FATAL_ERROR "output image '${PPM}' is suspiciously small (${size} bytes)")
endif()
