#ifndef TERMINAL_HPP
#define TERMINAL_HPP

#include <string>

#include <gtkmm.h>
#include <vte/vte.h>


using namespace std;
using namespace Gtk;
using namespace Glib;
using namespace Gdk;


class Terminal {
public:
  Terminal();
  ~Terminal();
  
  pid_t fork_command(const string& command, char** argv, char** env = NULL,
		     const string& directory = "", bool lastlog = false, 
		     bool utmp = false, bool wtmp = false);
  
  pid_t forkpty(char** env = NULL, const string& directory = "", 
		bool lastlog = false, bool utmp = false, bool wtmp = false);
  
  void set_color_background(const Color& color);
  
  void feed(const string& data);
  
  void set_background_transparent(bool transparent = true);
  
  operator Widget& () { return *wrap((GtkWidget*)m_gobj); }
  
private:
  VteTerminal* m_gobj;
};


#endif
