#ifndef LASHSERVERINTERFACE_HPP
#define LASHSERVERINTERFACE_HPP

#include <list>
#include <string>

#include <sigc++/sigc++.h>
#include <lash/lash.h>


using namespace sigc;
using namespace std;


/** This class wraps parts of the LASH server interface API in a
    convenient class. */
class LASHServerInterface : public trackable {
public:
  
  /** This constructor creates a new LASHServerInterface object and tries
      to connect to the LASH server. @c classname is the application class
      name that will be used when connecting, and @c timeout is the number
      of seconds it should try to connect before giving up .*/
  LASHServerInterface(lash_args_t* args, const string& classname, int timeout);
  ~LASHServerInterface();
  
  /** This returns @c true if the LASH client was initialised OK and still is
      connected to the LASH server. */
  bool is_valid() const;
  
  /** This returns @c true if there is an active session. */
  bool has_session() const;
  
  /** This tells the server to restore the session in the given directory. */
  void restore_session(const string& directory);
  
  /** This tells the server to save the current session. */
  void save_session();
  
  /** This tells the server to close the current session. */
  void close_session();
  
  /** This tells the server to close all open sessions. */
  void close_all_sessions();
  
  /** This tells the server to rename the current session. */
  void rename_session(const string& new_name);

  
  /** This signal is emitted when the active session changes, or its name
      changes. */
  sigc::signal<void, const string&> signal_session_changed;
  
  /** This signal is emitted when a session has been saved. The first
      parameter is the session name and the second is the directory it
      was saved in. */
  sigc::signal<void, const string&, const string&> signal_session_saved;
  
private:
  
  struct Project {
    string name;
    string dir;
  };
  
  bool check_events();
  
  list<Project> m_projects;
  
  connection m_connection;
  lash_client_t* m_client;
};


#endif
