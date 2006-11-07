/****************************************************************************
   GLASHCtl - a simple tray applet for controlling lashd
   
   Copyright (C) 2006  Lars Luthman <lars.luthman@gmail.com>
   
   This program is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; either version 2 of the License, or
   (at your option) any later version.
   
   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.
   
   You should have received a copy of the GNU General Public License
   along with this program; if not, write to the Free Software Foundation, 
   Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
****************************************************************************/

#include <algorithm>
#include <ctime>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <unistd.h>

#include <sys/types.h>
#include <sys/stat.h>
#include <sys/errno.h>

#include <gtkmm/stock.h>
#include <gtkmm/main.h>
#include <gtkmm/messagedialog.h>
#include <gtkmm/entry.h>
#include <gtk/gtksignal.h>

#include <sigc++/sigc++.h>

#include <jack/types.h>

#include "trayicon.hpp"


using namespace Gdk;
using namespace Glib;
using namespace Gtk;
using namespace sigc;
using namespace std;


TrayIcon::TrayIcon() 
  : m_active_pixbuf(Pixbuf::create_from_file(DATA_DIR "/lash_96px.png")),
    m_midi_pixbuf(Pixbuf::create_from_file(DATA_DIR "/tinykeyboard.png")),
    m_audio_pixbuf(Pixbuf::create_from_file(DATA_DIR "/tinywave.png")),
    m_connectitem("Connect"),
    m_startitem("Start session handler"),
    m_stopitem("Stop session handler"),
    m_restoreitem("Restore session"),
    m_restorerecentitem("Restore recent"),
    m_saveitem("Save session"),
    m_closeitem("Close session"),
    m_setsessiondiritem("Move session directory"),
    m_setsessionnameitem("Rename session"),
    m_session_save_dialog("Enter directory name", FILE_CHOOSER_ACTION_SAVE),
    m_lashd_running(false) {
  
  // load the recent sessions
  ifstream ifs((Glib::getenv("HOME") + "/.glashctl_recent").c_str());
  while (ifs.good()) {
    string name, dir;
    getline(ifs, name);
    getline(ifs, dir);
    if (name != "") {
      m_recent_sessions.push_back(make_pair(name, dir));
      MenuItem* mi = manage(new MenuItem(name));
      mi->signal_activate().connect(bind(signal_restore_session, dir));
      m_restorerecentmenu.append(*mi);
    }
  }
  ifs.close();
  m_restorerecentmenu.show_all();
  
  m_inactive_pixbuf = m_active_pixbuf->copy();
  
  // create an "insensitive" version of the icon
  int n_channels = m_inactive_pixbuf->get_n_channels();
  if (m_inactive_pixbuf->get_colorspace() == COLORSPACE_RGB &&
      m_inactive_pixbuf->get_bits_per_sample() == 8 &&
      m_inactive_pixbuf->get_has_alpha() &&
      n_channels == 4) {
    
    int width = m_inactive_pixbuf->get_width();
    int height = m_inactive_pixbuf->get_height();
    int rowstride = m_inactive_pixbuf->get_rowstride();
    guint8* pixels = m_inactive_pixbuf->get_pixels();
    
    for (int y = 0; y < height; ++y) {
      for (int x = 0; x < width; ++x) {
        guint8* p = pixels + y * rowstride + x * n_channels;
        guint8& red = p[0];
        guint8& green = p[1];
        guint8& blue = p[2];
        guint8& alpha = p[3];
        guint8 average = guint8((float(red) + float(green) + float(blue)) / 3);
        red = average;
        green = average;
        blue = average;
        alpha /= 2;
      }
    }
  }
  
  set(m_inactive_pixbuf);
  set_tooltip("Linux Audio Session Handler");
  
  m_session_dialog.add_button(Stock::OK, RESPONSE_OK);
  m_session_dialog.add_button(Stock::CANCEL, RESPONSE_CANCEL);
  m_session_dialog.set_default_response(RESPONSE_OK);
  
  m_session_save_dialog.add_button(Stock::OK, RESPONSE_OK);
  m_session_save_dialog.add_button(Stock::CANCEL, RESPONSE_CANCEL);
  m_session_save_dialog.set_default_response(RESPONSE_OK);
  
  m_menu.append(m_connectitem);
  m_connectitem.set_submenu(m_connect_menu);
  m_menu.append(*manage(new SeparatorMenuItem));
  
  m_menu.append(m_restoreitem);
  m_restoreitem.set_sensitive(false);
  m_restoreitem.signal_activate().connect(mem_fun(*this, 
                                                  &TrayIcon::do_restore));
  m_menu.append(m_restorerecentitem);
  m_restorerecentitem.set_sensitive(false);
  m_restorerecentitem.set_submenu(m_restorerecentmenu);
  
  m_menu.append(m_setsessionnameitem);
  m_setsessionnameitem.set_sensitive(false);
  m_setsessionnameitem.signal_activate().
    connect(mem_fun(*this, &TrayIcon::do_set_session_name));
  
  m_menu.append(m_saveitem);
  m_saveitem.set_sensitive(false);
  m_saveitem.signal_activate().connect(signal_save_session);

  m_menu.append(m_setsessiondiritem);
  m_setsessiondiritem.set_sensitive(false);
  m_setsessiondiritem.signal_activate().
    connect(mem_fun(*this, &TrayIcon::do_set_session_dir));

  m_menu.append(m_closeitem);
  m_closeitem.set_sensitive(false);
  m_closeitem.signal_activate().connect(signal_close_session);
  m_menu.append(*manage(new SeparatorMenuItem));

  m_startitem.signal_activate().connect(signal_start_lashd);
  m_menu.append(m_startitem);
  m_stopitem.signal_activate().connect(signal_stop_lashd);
  m_stopitem.set_sensitive(false);
  m_menu.append(m_stopitem);
  m_menu.append(*manage(new SeparatorMenuItem));
  
  MenuItem* quititem = manage(new MenuItem("Quit"));
  quititem->signal_activate().connect(mem_fun(*this, &TrayIcon::do_quit));
  m_menu.append(*quititem);
  
  m_menu.show_all();
  
  // we need to use the C API here since the signal isn't wrapped (gtkmm 2.10.1)
  g_signal_connect(G_OBJECT(gobj()), "popup-menu",
                   GTK_SIGNAL_FUNC(&TrayIcon::popup_menu), (void*)this);
}


void TrayIcon::lashd_started() {
  set(m_active_pixbuf);
  m_startitem.set_sensitive(false);
  m_stopitem.set_sensitive(true);
  m_restoreitem.set_sensitive(true);
  m_restorerecentitem.set_sensitive(true);
  m_lashd_running = true;
}


void TrayIcon::lashd_stopped() {
  set(m_inactive_pixbuf);
  m_stopitem.set_sensitive(false);
  m_startitem.set_sensitive(true);
  m_restoreitem.set_sensitive(false);
  m_restorerecentitem.set_sensitive(false);
  m_saveitem.set_sensitive(false);
  m_setsessiondiritem.set_sensitive(false);
  m_setsessionnameitem.set_sensitive(false);
  m_closeitem.set_sensitive(false);
  dynamic_cast<Label*>(m_saveitem.get_child())->set_text("Save session");
  dynamic_cast<Label*>(m_setsessiondiritem.get_child())->
    set_text("Move session directory");
  dynamic_cast<Label*>(m_closeitem.get_child())->set_text("Close session");
  dynamic_cast<Label*>(m_setsessionnameitem.get_child())->
    set_text("Rename session");
  m_lashd_running = false;
  internal_signal_lashd_stopped();
}


void TrayIcon::session_changed(const string& name) {
  m_session_name = name;
  if (name == "") {
    m_saveitem.set_sensitive(false);
    m_setsessiondiritem.set_sensitive(false);
    m_setsessionnameitem.set_sensitive(false);
    m_closeitem.set_sensitive(false);
    m_stopitem.set_sensitive(true);
    m_restoreitem.set_sensitive(true);
    m_restorerecentitem.set_sensitive(true);
    dynamic_cast<Label*>(m_saveitem.get_child())->set_text("Save session");
    dynamic_cast<Label*>(m_closeitem.get_child())->set_text("Close session");
    dynamic_cast<Label*>(m_setsessiondiritem.get_child())->
      set_text("Move session directory");
    dynamic_cast<Label*>(m_setsessionnameitem.get_child())->
      set_text("Rename session");
  }
  else {
    dynamic_cast<Label*>(m_saveitem.get_child())->
      set_text(string("Save '") + name + "'");
    dynamic_cast<Label*>(m_closeitem.get_child())->
      set_text(string("Close '") + name + "'");
    dynamic_cast<Label*>(m_setsessiondiritem.get_child())->
      set_text(string("Move '") + name + "' directory");
    dynamic_cast<Label*>(m_setsessionnameitem.get_child())->
      set_text(string("Rename '") + name + "'");
    m_saveitem.set_sensitive(true);
    m_setsessiondiritem.set_sensitive(true);
    m_setsessionnameitem.set_sensitive(true);
    m_closeitem.set_sensitive(true);
    m_stopitem.set_sensitive(false);
    m_restoreitem.set_sensitive(false);
    m_restorerecentitem.set_sensitive(false);
  }
}


void TrayIcon::session_saved(const std::string& name, const std::string& dir) {

  vector<pair<string, string> >::iterator iter;
  bool old = false;
  for (iter = m_recent_sessions.begin(); 
       iter != m_recent_sessions.end(); ++iter) {
    if (iter->first == name && iter->second == dir) {
      m_recent_sessions.erase(iter);
      old = true;
      break;
    }
  }
  
  if (!old) {
    MenuItem* mi = manage(new MenuItem(name));
    mi->signal_activate().connect(bind(signal_restore_session, dir));
    m_restorerecentmenu.append(*mi);
    m_restorerecentmenu.show_all();
  }

  m_recent_sessions.push_back(make_pair(name, dir));
  dump_recent();
}


void TrayIcon::do_set_session_dir() {
  struct stat stats;
  if (m_session_save_dialog.run() == RESPONSE_OK) {
    if ((stat(m_session_save_dialog.get_filename().c_str(), &stats) == -1) 
        && (errno == ENOENT)) {
      signal_set_session_dir(m_session_save_dialog.get_filename());
    }
    else {
      // TODO: this case will never happen as the filechooser won't let us 
      // choose existing directories. it rather enters them upon pressing
      // return.
      MessageDialog dialog("Couldn't move session directory. "
                           "Directory exists."); 
      dialog.run();
    }
  }
  m_session_save_dialog.hide();
}


void TrayIcon::do_set_session_name() {
  Gtk::Dialog dialog("Enter new session name");

  dialog.add_button(Gtk::Stock::OK, Gtk::RESPONSE_OK);
  dialog.add_button(Gtk::Stock::CANCEL, Gtk::RESPONSE_CANCEL);
  dialog.set_default_response(Gtk::RESPONSE_OK);
  Gtk::Entry entry;
  dialog.get_vbox()->pack_end(entry);
  entry.show();
  entry.set_text(m_session_name);
  entry.signal_activate().
    connect(bind<int>(mem_fun(dialog, &Gtk::Dialog::response), 
                      Gtk::RESPONSE_OK));
  if ((dialog.run() == Gtk::RESPONSE_OK) && (entry.get_text() != ""))
    signal_set_session_name(entry.get_text());
}


void TrayIcon::do_restore() {
  if (m_session_dialog.run() == RESPONSE_OK) {
    signal_restore_session(m_session_dialog.get_filename());
    m_session_dialog.set_filename(m_session_dialog.get_current_folder());
  }
  m_session_dialog.hide();
}


void TrayIcon::do_quit() {
  if (m_lashd_running) {
    MessageDialog dlg("Do you want to shut down the session handler?",
                      false, MESSAGE_QUESTION, BUTTONS_YES_NO);
    if (dlg.run() == RESPONSE_YES) {
      internal_signal_lashd_stopped.connect(&Main::quit);
      signal_stop_lashd();
    }
    else
      Main::quit();
  }
  else
    Main::quit();
}


void TrayIcon::popup_menu(GtkStatusIcon* obj, guint button, 
                          guint activate_time, gpointer data) {
  static_cast<TrayIcon*>(data)->m_menu.popup(button, activate_time);
}


void TrayIcon::add_input(const std::string& name, const std::string& type) {
  m_porttype[name] = type;
  m_inputs.insert(name);
  map<string, MenuItem*>::iterator iter;
  for (iter = m_outputs.begin(); iter != m_outputs.end(); ++iter) {
    if (m_porttype[iter->first] == type) {
      CheckMenuItem* mi = manage(new CheckMenuItem(name));
      iter->second->get_submenu()->append(*mi);
      m_inputitems[iter->second][name] = mi;
      iter->second->get_submenu()->show_all();
      mi->signal_activate().
        connect(bind(bind(mem_fun(*this, &TrayIcon::toggle_connection), name),
                     iter->first));
    }
  }
}


void TrayIcon::add_output(const std::string& name, const std::string& type) {
  m_porttype[name] = type;
  ImageMenuItem* mi = manage(new ImageMenuItem(name));
  if (type == JACK_DEFAULT_MIDI_TYPE)
    mi->set_image(*manage(new Gtk::Image(m_midi_pixbuf)));
  else if (type == JACK_DEFAULT_AUDIO_TYPE)
    mi->set_image(*manage(new Gtk::Image(m_audio_pixbuf)));
  Menu* m = manage(new Menu);
  std::set<string>::const_iterator siter;
  for (siter = m_inputs.begin(); siter != m_inputs.end(); ++siter) {
    if (m_porttype[*siter] == type) {
      CheckMenuItem* mi2 = manage(new CheckMenuItem(*siter));
      mi2->signal_activate().
        connect(bind(bind(mem_fun(*this, &TrayIcon::toggle_connection), *siter),
                     name));
      m_inputitems[mi][*siter] = mi2;
      m->append(*mi2);
    }
  }
  mi->set_submenu(*m);
  m_connect_menu.append(*mi);
  m_outputs[name] = mi;
  m_connect_menu.show_all();
}


void TrayIcon::remove_input(const std::string& name) {
  map<string, string>::iterator titer = m_porttype.find(name);
  m_porttype.erase(titer);
  
  map<MenuItem*, map<string, CheckMenuItem*> >::iterator iter;
  for (iter = m_inputitems.begin(); iter != m_inputitems.end(); ++iter) {
    map<string, CheckMenuItem*>::iterator iter2 = iter->second.find(name);
    if (iter2 != iter->second.end()) {
      iter->first->get_submenu()->remove(*iter2->second);
      iter->second.erase(iter2);
    }
  }
  std::set<string>::iterator iter3 = m_inputs.find(name);
  if (iter3 != m_inputs.end())
    m_inputs.erase(iter3);
}


void TrayIcon::remove_output(const std::string& name) {
  map<string, string>::iterator titer = m_porttype.find(name);
  m_porttype.erase(titer);

  map<string, MenuItem*>::iterator iter = m_outputs.find(name);
  if (iter != m_outputs.end()) {
    map<MenuItem*, map<string, CheckMenuItem*> >::iterator iter2;
    iter2 = m_inputitems.find(m_outputs[name]);
    if (iter2 != m_inputitems.end())
      m_inputitems.erase(iter2);
    m_connect_menu.items().remove(*m_outputs[name]);
    m_outputs.erase(iter);
  }
}


void TrayIcon::toggle_connection(const std::string& output, 
                                 const std::string& input) {
  map<string, MenuItem*>::const_iterator iter = m_outputs.find(output);
  if (iter != m_outputs.end()) {
    map<string, CheckMenuItem*>::const_iterator iter2;
    iter2 = m_inputitems[iter->second].find(input);
    if (iter2 != m_inputitems[iter->second].end()) {
      CheckMenuItem* cmi = iter2->second;
      if (!cmi->get_active())
        signal_disconnect(output, input);
      else
        signal_connect(output, input);
    }
  }
}


void TrayIcon::connect(const std::string& output, const std::string& input) {
  map<string, MenuItem*>::iterator oiter = m_outputs.find(output);
  if (oiter != m_outputs.end()) {
    map<MenuItem*, map<string, CheckMenuItem*> >::iterator iter;
    if ((iter = m_inputitems.find(oiter->second)) != m_inputitems.end()) {
      map<string, CheckMenuItem*>::iterator iter2;
      if ((iter2 = iter->second.find(input)) != iter->second.end())
        iter2->second->set_active(true);
    }
  }
}


void TrayIcon::disconnect(const std::string& output, const std::string& input) {
  map<string, MenuItem*>::iterator oiter = m_outputs.find(output);
  if (oiter != m_outputs.end()) {
    map<MenuItem*, map<string, CheckMenuItem*> >::iterator iter;
    if ((iter = m_inputitems.find(oiter->second)) != m_inputitems.end()) {
      map<string, CheckMenuItem*>::iterator iter2;
      if ((iter2 = iter->second.find(input)) != iter->second.end())
        iter2->second->set_active(false);
    }
  }
}


void TrayIcon::dump_recent() {
  ofstream ofs((Glib::getenv("HOME") + "/.glashctl_recent").c_str());
  int i = m_recent_sessions.size() - 10;
  i = (i < 0 ? 0 : i);
  for ( ; i < m_recent_sessions.size(); ++i)
    ofs<<m_recent_sessions[i].first<<endl<<m_recent_sessions[i].second<<endl;
}

