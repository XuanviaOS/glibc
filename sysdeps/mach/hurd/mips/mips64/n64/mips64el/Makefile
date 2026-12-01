sysdep-CFLAGS += -msynci

ifeq ($(subdir),csu)
aux += hurd-mips-set-tp
gen-as-const-headers += hurd-mips-thread-state.sym
endif

ifeq ($(subdir),elf)
sysdep-rtld-routines += hurd-mips-set-tp
gen-as-const-headers += hurd-mips-thread-state.sym
endif
