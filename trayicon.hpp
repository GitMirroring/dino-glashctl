#ifndef TRAYICON_HPP
#define TRAYICON_HPP

#include <string>

#include <gtkmm/eventbox.h>
#include <gtkmm/iconset.h>
#include <gtkmm/image.h>
#include <gtkmm/menu.h>
#include <gtkmm/filechooserdialog.h>

#include "lashprogram.hpp"


using namespace Gdk;
using namespace Gtk;
using namespace Glib;
using namespace sigc;
using namespace std;


class TrayIcon : public EventBox {
public:

  TrayIcon();
  
  bool on_button_press_event(GdkEventButton* event);
  
  void lashd_started();
  void lashd_stopped();
  void session_changed(const string& name);
  void programs_changed(const vector<LASHProgram>& programs);
  
  sigc::signal<void> signal_start_lashd;
  sigc::signal<void> signal_stop_lashd;
  sigc::signal<void> signal_save_session;
  sigc::signal<void> signal_close_session;
  sigc::signal<void, const string&> signal_restore_session;
  sigc::signal<void> signal_toggle_window;
  
private:
  
  void do_restore();
  void launch_program(LASHProgram program);
  
  RefPtr<Pixbuf> m_pixbuf;
  IconSet m_iconset;
  Gtk::Image m_image;
  Menu m_menu;
  MenuItem m_startitem;
  MenuItem m_stopitem;
  MenuItem m_restoreitem;
  MenuItem m_saveitem;
  MenuItem m_closeitem;
  MenuItem m_launchitem;
  Menu m_launchermenu;
  FileChooserDialog m_session_dialog;
};


#endif
