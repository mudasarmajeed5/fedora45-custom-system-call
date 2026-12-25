CC ?= cc
CFLAGS ?= -O2 -Wall
PKG_CONFIG ?= pkg-config

.PHONY: all clean
all: family_test famgui

family_test: userspace/family_test.c
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -pthread -o $@ $< $(LDLIBS)

famgui: userspace/famgui.c
	$(PKG_CONFIG) --exists gtk4
	$(CC) $(CPPFLAGS) $(CFLAGS) -Wno-deprecated-declarations \
		$$($(PKG_CONFIG) --cflags gtk4) $(LDFLAGS) -o $@ $< \
		$$($(PKG_CONFIG) --libs gtk4) $(LDLIBS)

clean:
	$(RM) family_test famgui
