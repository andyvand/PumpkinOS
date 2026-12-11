ifdef NODLIB
STATIC=1
endif

ifeq ($(OSNAME),msdosdjgpp)
STATIC=1
else ifeq ($(OSNAME),vita)
STATIC=1
else ifeq ($(OSNAME),switch)
STATIC=1
else ifeq ($(OSNAME),psp)
STATIC=1
else ifeq ($(OSNAME),ps2)
STATIC=1
else ifeq ($(OSNAME),gamecube)
STATIC=1
else ifeq ($(OSNAME),wii)
STATIC=1
else ifeq ($(OSNAME),ps3)
STATIC=1
else ifeq ($(OSNAME),wiiu)
STATIC=1
else ifeq ($(OSNAME),retro68)
STATIC=1
endif

OBJS=$(SOURCE:%.c=%.o)
LIB=$(BIN)/$(PROGRAM)
ARCMD=$(AR) -cr

ifeq ($(STATIC),1)
EXT=.a
else
EXT=$(SOEXT)
endif

$(LIB)$(EXT):

ifeq ($(STATIC),)
ifeq ($(OSNAME),Msys)
$(LIB)$(SOEXT): $(EXTDEPS) $(OBJS)
	@echo Linking $(PROGRAM)$(SOEXT)
	@$(CC) -shared -o $(LIB)$(SOEXT) -Wl,--out-implib,$(LIB).a $(OBJS) -L$(BIN) -lpit $(LIBS)
	@$(STRIP) $(LIB)$(SOEXT)
else ifeq ($(OSNAME),Darwin)
$(LIB)$(SOEXT): $(EXTDEPS) $(OBJS)
	@echo Linking $(PROGRAM)$(SOEXT)
	@$(CC) -dynamiclib -install_name @rpath/$(PROGRAM)$(SOEXT) -o $(LIB)$(SOEXT) $(OBJS) -L$(BIN) -lpit $(LIBS)
	@$(STRIP) $(LIB)$(SOEXT)
	@codesign -f -s "Developer ID Application" $(LIB)$(SOEXT)
else
$(LIB)$(SOEXT): $(EXTDEPS) $(OBJS)
	@echo Linking $(PROGRAM)$(SOEXT)
	@$(CC) $(OSDEFS) -shared -o $(LIB)$(SOEXT) $(OBJS) -L$(BIN) -lpit $(LIBS)
	@$(STRIP) $(LIB)$(SOEXT)
endif
endif

$(LIB).a: $(OBJS)
	@echo Creating $(PROGRAM).a
	@$(ARCMD) $(LIB).a $(OBJS)

clean: $(EXTCLEANDEPS)
	@rm -f $(LIB)$(SOEXT) $(LIB).a $(OBJS) $(EXTCLEAN)
