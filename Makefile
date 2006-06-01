PACKAGE_NAME = glashctl
PACKAGE_VERSION = 0.1.668
PKG_DEPS = gtkmm-2.4>=2.6.4 vte>=0.11.15 lash-1.0>=0.5.1

DATA = lash_96px.png
DOCS = AUTHORS COPYING README

PROGRAMS = glashctl
glashctl_SOURCES = \
	eggtrayicon.c eggtrayicon.h \
	lashserverinterface.cpp lashserverinterface.hpp \
	lashwrapper.cpp lashwrapper.hpp \
	main.cpp \
	terminal.cpp terminal.hpp \
	termwin.cpp termwin.hpp \
	trayicon.cpp trayicon.hpp
trayicon_cpp_CFLAGS = -DDATA_DIR=\"$(pkgdatadir)\"
glashctl_CFLAGS = `pkg-config --cflags gtkmm-2.4 vte lash-1.0`
glashctl_LDFLAGS = `pkg-config --libs gtkmm-2.4 vte lash-1.0`


include Makefile.template
