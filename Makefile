ifeq ($(strip $(DEVKITPPC)),)
$(error "Falta DEVKITPPC: instala devkitPro con el paquete wii-dev")
endif

include $(DEVKITPPC)/wii_rules

TARGET  := boot
BUILD   := build
SOURCES := source

CFLAGS  = -g -O2 -Wall $(MACHDEP) $(INCLUDE)
LDFLAGS = -g $(MACHDEP) -Wl,-Map,$(notdir $@).map
LIBS    := -lwiiuse -lbte -lasnd -logc -lm

ifneq ($(BUILD),$(notdir $(CURDIR)))

export OUTPUT  := $(CURDIR)/apps/crtdrumtv/$(TARGET)
export VPATH   := $(foreach dir,$(SOURCES),$(CURDIR)/$(dir))
export DEPSDIR := $(CURDIR)/$(BUILD)
export OFILES  := $(patsubst %.c,%.o,$(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c))))
export LD      := $(CC)
export INCLUDE := -I$(CURDIR)/source -I$(LIBOGC_INC)
export LIBPATHS := -L$(LIBOGC_LIB)

.PHONY: $(BUILD) clean

$(BUILD):
	@[ -d $@ ] || mkdir -p $@
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile

clean:
	@rm -rf $(BUILD) $(OUTPUT).elf $(OUTPUT).dol

else

DEPENDS := $(OFILES:.o=.d)

$(OUTPUT).dol: $(OUTPUT).elf
$(OUTPUT).elf: $(OFILES)

-include $(DEPENDS)

endif
