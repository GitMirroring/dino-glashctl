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

#ifndef JACKWRAPPER_HPP
#define JACKWRAPPER_HPP

#include <map>
#include <set>
#include <string>

#include <semaphore.h>

#include <sigc++/sigc++.h>
#include <jack/jack.h>


class JACKWrapper : public sigc::trackable {
public:
  
  JACKWrapper(const std::string& client_name);
  ~JACKWrapper();

  void connect(const std::string& output, const std::string& input);
  void disconnect(const std::string& output, const std::string& input);
  
  void force_check();
  
  sigc::signal<void, const std::string&, const std::string&> signal_input_added;
  sigc::signal<void, const std::string&> signal_input_removed;
  sigc::signal<void, const std::string&,const std::string&>signal_output_added;
  sigc::signal<void, const std::string&> signal_output_removed;
  sigc::signal<void, const std::string&, const std::string&> signal_connected;
  sigc::signal<void, const std::string&,const std::string&> signal_disconnected;
  
protected:
  
  static void port_registration_callback(jack_port_id_t, int, void *arg);
  static int graph_order_callback(void* arg);

  bool check_portreg();
  
  jack_client_t* m_client;
  sem_t m_portreg_sem;
  
  struct PortInfo {
    std::string type;
    bool is_input;
    bool flag;
    std::map<std::string, bool> connections;
  };
  
  std::map<std::string, PortInfo> m_ports;
};


#endif
