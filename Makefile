CFLAGS = -ansi -pedantic -Wall -Werror -g -O2 `pkg-config --cflags gtk+-2.0 gtkmm-2.4 vte lash-1.0 libxml-2.0`
LDFLAGS = -lrt `pkg-config --libs gtk+-2.0 gtkmm-2.4 vte lash-1.0 libxml-2.0`

glashctl: eggtrayicon.o main.o trayicon.o termwin.o terminal.o lashwrapper.o lashserverinterface.o lashprogramlist.o
	g++ -o glashctl $^ $(LDFLAGS)

eggtrayicon.o: eggtrayicon.c eggtrayicon.h
	gcc $(CFLAGS) -c $^

main.o: main.cpp eggtrayicon.h lashwrapper.hpp jackwrapper.hpp trayicon.hpp
	g++ $(CFLAGS) -c main.cpp

trayicon.o: trayicon.cpp trayicon.hpp
	g++ $(CFLAGS) -c trayicon.cpp

termwin.o: termwin.cpp termwin.hpp
	g++ $(CFLAGS) -c termwin.cpp

terminal.o: terminal.cpp terminal.hpp
	g++ $(CFLAGS) -c terminal.cpp

lashwrapper.o: lashwrapper.cpp lashwrapper.hpp
	g++ $(CFLAGS) -c lashwrapper.cpp

lashserverinterface.o: lashserverinterface.cpp lashserverinterface.hpp
	g++ $(CFLAGS) -c lashserverinterface.cpp

lashprogramlist.o: lashprogramlist.cpp lashprogramlist.hpp
	g++ $(CFLAGS) -c lashprogramlist.cpp

clean:
	rm -f *.o *.gch glashctl