// -*- Mode: C++ ; c-basic-offset: 2 -*-
/****************************************************************************
   GLASHCtl - a simple tray applet for controlling lashd
   
   Copyright (C) 2006 Nedko Arnaudov <nedko@arnaudov.name>
   Modified by Lars Luthman (blame all bugs on me!)
   
   This program is free software; you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation; version 2 of the License.
   
   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.
   
   You should have received a copy of the GNU General Public License
   along with this program; if not, write to the Free Software Foundation, 
   Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301  USA
****************************************************************************/

#ifndef WMDOCKICON_HPP__BFA76043_95E1_4CDC_BFE6_7FF1A53BFB23__INCLUDED
#define WMDOCKICON_HPP__BFA76043_95E1_4CDC_BFE6_7FF1A53BFB23__INCLUDED

#include <gtkmm/window.h>


class WMDockIcon : public Gtk::Window {
public:

  WMDockIcon();
  
  void lashd_started();
  void lashd_stopped();
  
  sigc::signal<void, guint, guint> signal_popup;
  
private:
  
  void set_active_icon();
  void set_inactive_icon();
  
  void set_icon(GdkPixmap * pixmap_ptr);

  static void on_button_press(GtkWidget * widget_ptr, GdkEvent * event, WMDockIcon * this_ptr);
  
  GdkPixmap * m_active_pixmap_ptr;
  GdkPixmap * m_inactive_pixmap_ptr;
  GtkStyle  * m_style_ptr;
};

#endif // #ifndef WMDOCKICON_HPP__BFA76043_95E1_4CDC_BFE6_7FF1A53BFB23__INCLUDED
