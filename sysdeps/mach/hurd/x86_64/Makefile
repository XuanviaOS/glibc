ifeq ($(subdir),hurd)
tests += tst-sig-redzone
$(objpfx)tst-sig-redzone: $(shared-thread-library)
endif

ifeq ($(subdir),stdlib)
sysdep_routines += __start_context
endif
