# This adds module functionality to your keyboard (files found in users/halcyon_modules)
USER_NAME := halcyon_modules
TAP_DANCE_ENABLE = yes

ifeq ($(strip $(HLC_CIRQUE_TRACKPAD)), 1)
    SRC += trackpad.c
    # Build with SOLARIS_TP_DEBUG=1 to print raw sensor samples to `qmk console`
    # (only visible while the trackpad half is the one plugged in via USB).
    ifeq ($(strip $(SOLARIS_TP_DEBUG)), 1)
        CONSOLE_ENABLE = yes
        OPT_DEFS += -DSOLARIS_TP_DEBUG
    endif
endif
