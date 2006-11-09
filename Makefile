PACKAGE_NAME = glashctl
PACKAGE_VERSION = 0.3.668
PKG_DEPS = gtkmm-2.4>=2.10.1 lash-1.0>=0.5.1 jack>=0.100.0

DATA = lash_96px.png tinykeyboard.png tinywave.png
DOCS = AUTHORS COPYING README ChangeLog

PROGRAMS = glashctl
glashctl_SOURCES = \
	jackwrapper.cpp jackwrapper.hpp \
	lashserverinterface.cpp lashserverinterface.hpp \
	lashwrapper.cpp lashwrapper.hpp \
	main.cpp \
	sessionchooserdialog.cpp sessionchooserdialog.hpp \
	trayicon.cpp trayicon.hpp
trayicon_cpp_CFLAGS = -DDATA_DIR=\"$(pkgdatadir)\"
glashctl_CFLAGS = `pkg-config --cflags gtkmm-2.4 lash-1.0 jack`
glashctl_LDFLAGS = `pkg-config --libs gtkmm-2.4 lash-1.0 jack`


include Makefile.template
