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

#include <gtk/gtk.h>

#include "trayicon.hpp"         // GLASHCtlIcon
#include "wmdockicon.hpp"

#include "lash_active.xpm"
#include "lash_inactive.xpm"


WMDockIcon::WMDockIcon() {

  GdkPixbuf * pixbuf_ptr;
  GdkBitmap * bitmap_ptr;

  set_type_hint(Gdk::WINDOW_TYPE_HINT_DOCK);
  set_default_size(64, 64);

  set_events(Gdk::BUTTON_PRESS_MASK);

  present();
  
  m_active_pixmap_ptr = gdk_pixmap_create_from_xpm_d(GTK_WIDGET(gobj())->window, &bitmap_ptr, NULL, lash_active_xpm);
  m_inactive_pixmap_ptr = gdk_pixmap_create_from_xpm_d(GTK_WIDGET(gobj())->window, NULL, NULL, lash_inactive_xpm);
  
  gtk_widget_shape_combine_mask(GTK_WIDGET(gobj()), bitmap_ptr, 0, 0);

  g_signal_connect(G_OBJECT(gobj()), "button-press-event", GTK_SIGNAL_FUNC(&WMDockIcon::on_button_press), (void *)this);

  m_style_ptr = gtk_style_copy(gtk_widget_get_style(GTK_WIDGET(gobj())));
  gtk_widget_set_style(GTK_WIDGET(gobj()), m_style_ptr);

  set_inactive_icon();
}


void WMDockIcon::lashd_started() {
  set_active_icon();
}


void WMDockIcon::lashd_stopped() {
  set_inactive_icon();
}


void WMDockIcon::on_button_press(GtkWidget * widget_ptr, GdkEvent * event, WMDockIcon * this_ptr) {
  //g_warning("on_button_press");

  if (event->type == GDK_BUTTON_PRESS) {
    if (event->button.button == 3) {
      //g_warning("right click!");
      this_ptr->signal_popup(event->button.button, event->button.time);
    }
  }
}

void WMDockIcon::set_icon(GdkPixmap * pixmap_ptr) {
  m_style_ptr->bg_pixmap[GTK_STATE_NORMAL] = pixmap_ptr;
  queue_draw();
}

void WMDockIcon::set_active_icon() {
  //g_warning("set_active_icon!");
  set_icon(m_active_pixmap_ptr);
}

void WMDockIcon::set_inactive_icon() {
  //g_warning("set_inactive_icon!");
  set_icon(m_inactive_pixmap_ptr);
}
