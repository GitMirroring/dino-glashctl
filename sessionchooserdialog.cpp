#include <iostream>

#include <gtk/gtktreeitem.h>
#include <gtk/gtktreeview.h>
#include <glibmm/fileutils.h>

#include "sessionchooserdialog.hpp"


using namespace std;
using namespace Gtk;


SessionChooserDialog::SessionChooserDialog()
  : FileChooserDialog("Select session", FILE_CHOOSER_ACTION_SELECT_FOLDER) {
  
  signal_current_folder_changed().
    connect(mem_fun(*this, &SessionChooserDialog::current_folder_changed));
}


void SessionChooserDialog::current_folder_changed() {
  string dirname = get_current_folder();
  Glib::Dir dir(get_current_folder());
  for (Glib::DirIterator iter = dir.begin(); iter != dir.end(); ++iter) {
    if (*iter == ".lash_info") {
      response(RESPONSE_OK);
      return;
    }
  }
}

