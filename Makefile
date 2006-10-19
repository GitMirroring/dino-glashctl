PACKAGE_NAME = glashctl
PACKAGE_VERSION = 0.3.3
PKG_DEPS = gtkmm-2.4>=2.10.1 lash-1.0>=0.5.1

DATA = lash_96px.png
DOCS = AUTHORS COPYING README

PROGRAMS = glashctl
glashctl_SOURCES = \
	lashserverinterface.cpp lashserverinterface.hpp \
	lashwrapper.cpp lashwrapper.hpp \
	main.cpp \
	sessionchooserdialog.cpp sessionchooserdialog.hpp \
	trayicon.cpp trayicon.hpp
trayicon_cpp_CFLAGS = -DDATA_DIR=\"$(pkgdatadir)\"
glashctl_CFLAGS = `pkg-config --cflags gtkmm-2.4 lash-1.0`
glashctl_LDFLAGS = `pkg-config --libs gtkmm-2.4 lash-1.0`


include Makefile.template
