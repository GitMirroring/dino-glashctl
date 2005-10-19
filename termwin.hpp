#ifndef TERMWIN_HPP
#define TERMWIN_HPP

#include <gtkmm.h>
#include <vte/vte.h>

#include "terminal.hpp"
#include "lashwrapper.hpp"


using namespace std;
using namespace Gtk;
using namespace Glib;
using namespace sigc;


class TermWin : public Gtk::Window {
public:
  
  TermWin(LASHWrapper& lashd);
  
  void toggle_visibility();
  
private:
  
  Terminal m_term;
  LASHWrapper& m_lashd;
  
};


#endif

