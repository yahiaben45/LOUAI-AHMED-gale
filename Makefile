ifeq ($(strip $(PSL1GHT)),)
$(error "PSL1GHT is not set. Set export PSL1GHT=/usr/local/ps3dev/psl1ght")
endif

TARGET		:= $(notdir $(CURDIR))
BUILD		:= build
SOURCE		:= source/src
DATA		:= source/assets
INCLUDES	:= include

LIBS		:= -lio -lsysutil -lrsx -lgcm_sys -lm

TITLE_ID	:= ALOU00001
APP_TITLE	:= Ahmed & Louay Adventure
CONTENT_ID	:= UP9000-$(TITLE_ID)_00-AHMEDLOUAY000001

ifneq ($(BUILD),$(CURDIR))
export OUTPUT	:= $(CURDIR)/$(TARGET)
export VPATH	:= $(foreach dir,$(SOURCE),$(CURDIR)/$(dir)) $(foreach dir,$(DATA),$(CURDIR)/$(dir))
export BUILDDIR	:= $(CURDIR)/$(BUILD)

CFILES		:= $(foreach dir,$(SOURCE),$(notdir $(wildcard $(dir)/*.c)))
CPPFILES	:= $(foreach dir,$(SOURCE),$(notdir $(wildcard $(dir)/*.cpp)))
SFILES		:= $(foreach dir,$(SOURCE),$(notdir $(wildcard $(dir)/*.S)))

export OFILES	:= $(CFILES:.c=.o) $(CPPFILES:.cpp=.o) $(SFILES:.S=.o)

export _LDLIBS	:= $(LIBS)
export _CFLAGS	+= -O2 -Wall $(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir))

.PHONY: all clean pkg

all: pkg

pkg: $(OUTPUT).pkg

$(OUTPUT).pkg: $(OUTPUT).self
	@mkdir -p pkg_out/USRDIR
	@cp $(OUTPUT).self pkg_out/USRDIR/EBOOT.BIN
	@cp pkg_build/PARAM.SFO pkg_out/PARAM.SFO
	@cp pkg_build/ICON0.PNG pkg_out/ICON0.PNG
	@cp pkg_build/PIC1.PNG pkg_out/PIC1.PNG
	@pkg.py --contentid $(CONTENT_ID) pkg_out $(OUTPUT).pkg

clean:
	@rm -rf $(BUILD) $(OUTPUT).elf $(OUTPUT).self $(OUTPUT).pkg pkg_out

-include $(PSL1GHT)/ppu_rules

else

include $(PSL1GHT)/ppu_rules

endif
