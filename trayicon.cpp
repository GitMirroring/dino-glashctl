#include <algorithm>
#include <iostream>
#include <ctime>
#include <map>
#include <string>
#include <unistd.h>

#include <gtkmm/stock.h>
#include <gtkmm/main.h>

#include <sigc++/sigc++.h>

#include "trayicon.hpp"


using namespace sigc;
using namespace std;


TrayIcon::TrayIcon() 
  : m_pixbuf(Pixbuf::create_from_file("lash_96px.png")),
    m_iconset(m_pixbuf),
    m_image(m_iconset, ICON_SIZE_LARGE_TOOLBAR),
    m_startitem("Start session handler"),
    m_stopitem("Stop session handler"),
    m_restoreitem("Restore session"),
    m_saveitem("Save session"),
    m_closeitem("Close session"),
    m_launchitem("Launch program"),
    m_session_dialog("Select session", FILE_CHOOSER_ACTION_SELECT_FOLDER) {
  
  m_session_dialog.add_button(Stock::OK, RESPONSE_OK);
  m_session_dialog.add_button(Stock::CANCEL, RESPONSE_CANCEL);
  m_session_dialog.set_default_response(RESPONSE_OK);
  
  m_image.set_sensitive(false);
  add(m_image);
  show_all();
  
  set_events(BUTTON_PRESS_MASK);
  
  m_menu.append(m_restoreitem);
  m_restoreitem.set_sensitive(false);
  m_restoreitem.signal_activate().connect(mem_fun(*this, 
						  &TrayIcon::do_restore));
  m_menu.append(m_saveitem);
  m_saveitem.set_sensitive(false);
  m_saveitem.signal_activate().connect(signal_save_session);
  m_menu.append(m_closeitem);
  m_closeitem.set_sensitive(false);
  m_closeitem.signal_activate().connect(signal_close_session);
  m_menu.append(*manage(new SeparatorMenuItem));

  m_launchitem.set_sensitive(false);
  m_launchitem.set_submenu(m_launchermenu);
  m_menu.append(m_launchitem);
  m_menu.append(*manage(new SeparatorMenuItem));
  
  m_startitem.signal_activate().connect(signal_start_lashd);
  m_menu.append(m_startitem);
  m_stopitem.signal_activate().connect(signal_stop_lashd);
  m_stopitem.set_sensitive(false);
  m_menu.append(m_stopitem);
  m_menu.append(*manage(new SeparatorMenuItem));
  
  MenuItem* quititem = manage(new MenuItem("Quit"));
  quititem->signal_activate().connect(&Main::quit);
  m_menu.append(*quititem);
  
  m_menu.show_all();
}


bool TrayIcon::on_button_press_event(GdkEventButton* event) {
  if (event->button == 1)
    signal_toggle_window();
  if (event->button == 3)
    m_menu.popup(event->button, event->time);
  return true;
}


void TrayIcon::lashd_started() {
  m_image.set_sensitive(true);
  m_startitem.set_sensitive(false);
  m_stopitem.set_sensitive(true);
  m_restoreitem.set_sensitive(true);
  m_launchitem.set_sensitive(true);
}


void TrayIcon::lashd_stopped() {
  m_image.set_sensitive(false);
  m_stopitem.set_sensitive(false);
  m_startitem.set_sensitive(true);
  m_restoreitem.set_sensitive(false);
  m_saveitem.set_sensitive(false);
  m_closeitem.set_sensitive(false);
  m_launchitem.set_sensitive(false);
  dynamic_cast<Label*>(m_saveitem.get_child())->set_text("Save session");
  dynamic_cast<Label*>(m_closeitem.get_child())->set_text("Close session");
}


void TrayIcon::session_changed(const string& name) {
  if (name == "") {
    m_saveitem.set_sensitive(false);
    m_closeitem.set_sensitive(false);
    dynamic_cast<Label*>(m_saveitem.get_child())->set_text("Save session");
    dynamic_cast<Label*>(m_closeitem.get_child())->set_text("Close session");
  }
  else {
    dynamic_cast<Label*>(m_saveitem.get_child())->
      set_text(string("Save '") + name + "'");
    dynamic_cast<Label*>(m_closeitem.get_child())->
      set_text(string("Close '") + name + "'");
    m_saveitem.set_sensitive(true);
    m_closeitem.set_sensitive(true);
  }
}


void TrayIcon::programs_changed(const vector<LASHProgram>& programs) {

  std::map<string, const LASHProgram*> uniq;
  for (size_t i = 0; i < programs.size(); ++i)
    uniq[programs[i].name] = &programs[i];
  
  m_launchermenu.items().clear();
  std::map<string, const LASHProgram*>::const_iterator iter;
  for (iter = uniq.begin(); iter != uniq.end(); ++iter) {
    MenuItem* programlauncher = manage(new MenuItem(iter->second->name));
    programlauncher->signal_activate().
      connect(bind(mem_fun(*this, &TrayIcon::launch_program), *iter->second));
    m_launchermenu.append(*programlauncher);
  }
  m_launchermenu.show_all();
}


void TrayIcon::do_restore() {
  if (m_session_dialog.run() == RESPONSE_OK) {
    signal_restore_session(m_session_dialog.get_filename());
  }
  m_session_dialog.hide();
}


void TrayIcon::launch_program(LASHProgram program) {
  if (fork() == 0) {
    if (chdir(program.dir.c_str()))
      cerr<<"Could not change directory to '"<<program.dir.c_str()<<"'"<<endl;
    else {
      const char** argv = new const char*[program.args.size() + 1];
      for (size_t i = 0; i < program.args.size(); ++i)
	argv[i] = program.args[i].c_str();
      argv[program.args.size()] = NULL;
      execvp(argv[0], (char* const*)argv);
      perror((string("Could not execute ") + argv[0]).c_str());
      exit(0);
    }
  }
}
