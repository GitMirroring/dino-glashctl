#include <cstdio>
#include <cstdlib>
#include <iostream>
#include <string>
#include <unistd.h>
#include <sys/types.h>
#include <sys/mman.h>
#include <fcntl.h>

#include "termwin.hpp"


TermWin::TermWin(LASHWrapper& lashd) : m_lashd(lashd) {
  set_title("LASH");
  //ScrolledWindow* scr_win = manage(new ScrolledWindow);
  //scr_win->add(m_term);
  Notebook* notebook = manage(new Notebook);
  notebook->append_page(m_term, "Server messages");
  //notebook->append_page(*scr_win, "Server messages");
  //notebook->append_page(*manage(new Label("testing")), "Settings");
  add(*notebook);
  notebook->show_all();
  if (m_term.forkpty() == 0)
    m_lashd.run_loop();
}


void TermWin::toggle_visibility() {
  if (is_visible())
    hide();
  else
    show_all();
}
