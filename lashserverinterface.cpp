#include <iostream>
#include <unistd.h>

#include <glibmm.h>
#include <sigc++/sigc++.h>

#include "lashserverinterface.hpp"


using namespace Glib;
using namespace sigc;


LASHServerInterface::LASHServerInterface(lash_args_t* args,
					 const string& classname,
					 int timeout) : m_client(NULL) {
  char* dummy_arg = strdup("thisisnotarealprogramname_q238dnvsd9824fj");
  char** dummy_argv = &dummy_arg;
  int dummy_argc = 1;
  time_t now = time(NULL);
  do {
    m_client = lash_init(lash_extract_args(&dummy_argc, &dummy_argv), 
			 classname.c_str(), LASH_Server_Interface, 
			 LASH_PROTOCOL(2, 0));
    if (m_client || time(NULL) >= now + timeout)
      break;
    ::usleep(500000);
  } while (time(NULL) < now + timeout);
  
  m_connection = signal_timeout().
    connect(mem_fun(*this, &LASHServerInterface::check_events), 200);
}


LASHServerInterface::~LASHServerInterface() {
  m_connection.disconnect();
}


bool LASHServerInterface::is_valid() const {
  return lash_enabled(m_client);
}


bool LASHServerInterface::has_session() const {
  return m_projects.size() > 0;
}

  
void LASHServerInterface::restore_session(const string& directory) {
  if (is_valid()) {
    lash_event_t* event = lash_event_new_with_type(LASH_Project_Add);
    lash_event_set_string(event, directory.c_str());
    lash_send_event(m_client, event);
  }
}


void LASHServerInterface::save_session() {
  if (is_valid() && has_session()) {
    lash_event_t* event = lash_event_new_with_type(LASH_Save);
    lash_event_set_project(event, m_projects.begin()->name.c_str());
    lash_send_event(m_client, event);
  }
}


void LASHServerInterface::close_session() {
  if (is_valid() && has_session()) {
    lash_event_t* event = lash_event_new_with_type(LASH_Project_Remove);
    lash_event_set_project(event, m_projects.begin()->name.c_str());
    lash_send_event(m_client, event);
  }
}


void LASHServerInterface::close_all_sessions() {
  if (is_valid()) {
    list<Project>::iterator iter;
    for (iter = m_projects.begin(); iter != m_projects.end(); ++iter) {
      lash_event_t* event = lash_event_new_with_type(LASH_Project_Remove);
      lash_event_set_project(event, m_projects.begin()->name.c_str());
      lash_send_event(m_client, event);
    }
  }
}


void LASHServerInterface::rename_session(const string& new_name) {
  if (is_valid() && has_session()) {
    lash_event_t* event = lash_event_new_with_type(LASH_Project_Name);
    lash_event_set_project(event, m_projects.begin()->name.c_str());
    lash_event_set_string(event, new_name.c_str());
    lash_send_event(m_client, event);
  }
}


bool LASHServerInterface::check_events() {

  lash_event_t* event;
  while ((event = lash_get_event(m_client))) {
	
    switch (lash_event_get_type(event)) {
      
    case LASH_Project_Add: {
      cerr<<"Project '"<<lash_event_get_string(event)<<"' added"<<endl;
      Project p = { lash_event_get_string(event), "" };
      m_projects.push_front(p);
      signal_session_changed(lash_event_get_string(event));
      break;
    }
      
    case LASH_Project_Remove: {
      cerr<<"Project '"<<lash_event_get_project(event)<<"' removed"<<endl;
      list<Project>::iterator iter;
      for (iter = m_projects.begin(); iter != m_projects.end(); ++iter) {
	if (iter->name == lash_event_get_project(event)) {
	  bool active = false;
	  if (iter == m_projects.begin())
	    active = true;
	  m_projects.erase(iter);
	  if (has_session())
	    signal_session_changed(m_projects.begin()->name);
	  else
	    signal_session_changed("");
	  break;
	}
      }
      break;
    }
      
    case LASH_Project_Dir: {
      cerr<<"Project '"<<lash_event_get_project(event)<<"' has been moved to '"
	  <<lash_event_get_string(event)<<"'"<<endl;
      list<Project>::iterator iter;
      for (iter = m_projects.begin(); iter != m_projects.end(); ++iter) {
	if (iter->name == lash_event_get_project(event)) {
	  iter->dir = lash_event_get_string(event);
	  break;
	}
      }
      break;
    }
      
    case LASH_Project_Name: {
      cerr<<"Project '"<<lash_event_get_project(event)
	  <<"' has changed name to '"<<lash_event_get_string(event)<<"'"<<endl;
      list<Project>::iterator iter;
      for (iter = m_projects.begin(); iter != m_projects.end(); ++iter) {
	if (iter->name == lash_event_get_project(event)) {
	  iter->name = lash_event_get_string(event);
	  if (iter == m_projects.begin())
	    signal_session_changed(iter->name);
	  break;
	}
      }
      break;
    }
      
    case LASH_Percentage: {
      cerr<<"LASH_Percentage event: "<<lash_event_get_project(event)<<" "
	  <<lash_event_get_string(event)<<endl;
      if (string("100") == lash_event_get_string(event)) {
	cerr<<"Project '"<<lash_event_get_project(event)<<"' saved"<<endl;
	list<Project>::const_iterator iter;
	for (iter = m_projects.begin(); iter != m_projects.end(); ++iter) {
	  if (iter->name == lash_event_get_project(event)) {
	    signal_session_saved(iter->name, iter->dir);
	    break;
	  }
	}
      }
      break;
    }

    default:
      printf("Got unhandled CCA event\n");
    }
    
    lash_event_destroy(event);
  }
  
  return true;
}
